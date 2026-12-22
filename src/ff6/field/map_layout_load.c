/* Unpacking the layouts of a map's three layers into bank $7F. */
#include "ff6.h"

/* Each layer has 64 lines of 256 bytes, however narrow its map is. */
enum { LAYOUT_BYTES = 0x4000, LINE_BYTES = 0x100, LINE_IN_LAYOUT = 0x3F };

/* Lets WMDATA start at a place in bank $7F. */
static void open_work_ram(u16 at)
{
    wr16(WMADDL, at);
    wr8(WMADDH, 0x7F);
}

/* Loads one layer; `entry` is the offset into the table of layouts, three
   bytes for each. Entry 0 is the empty layout. */
static void load_layer(u16 entry, u16 to, u32 last_column)
{
    enum { LAYOUTS = 0xD9D1B0 };

    bool carry = false;
    u16 from = add16(rd16(map_layout_offsets + entry), PTR(LAYOUTS), &carry);
    wr16(unpack_source, from);
    wr8(unpack_source + 2, add8(rd8(map_layout_offsets + 2 + entry), BANK(LAYOUTS), &carry));

    if (entry == rd16(zero_word)) {  /* a word that is always 0 */
        open_work_ram(to);
        for (u16 i = LAYOUT_BYTES; i != 0; i--) {
            wr8(WMDATA, 0);
        }
        return;
    }

    wr16(unpack_target, PTR(map_unpack_buffer));
    wr8(unpack_target + 2, BANK(map_unpack_buffer));
    (void)FieldUnpack();
    MapSpreadLayout(rd8(last_column), to);
}

/*
 * @routine C0:2883 MapLoadLayouts
 * WHAT IT DOES: Loads the layouts of the map's three layers to $7F:0000, $7F:4000 and $7F:8000.
 * HOW: The layouts' numbers are 10 bits each, packed from bit 0 of $052D on.
 * Each is unpacked and its lines are spread to 256 bytes apart. Layout 0
 * stands for an empty layer, which is cleared.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MapLoadLayouts(void)
{
    u16 layout = rd16(map_layouts) & 0x03FF;
    wr16(field_scratch_3, layout);
    load_layer((u16)(layout * 3), 0x0000, layer1_mask_x);

    u16 twice = (rd16(map_layouts + 1) >> 1) & 0x07FE;
    wr16(field_scratch_3, twice);
    load_layer((u16)((twice >> 1) + twice), 0x4000, layer2_mask_x);

    twice = (rd16(map_layouts + 2) >> 3) & 0x07FE;
    wr16(field_scratch_3, twice);
    load_layer((u16)((twice >> 1) + twice), 0x8000, layer3_mask_x);
}

/*
 * @routine C0:2980 MapSpreadLayout
 * WHAT IT DOES: Copies an unpacked layout to its layer, by the map's width.
 * HOW: The mask of the map's columns chooses the copy for 16, 32 or 64
 * columns; anything else is taken for 128.
 * WAITS: no.
 * Entry: a the map's width less one, x where the layer starts in bank $7F. Exit: nothing.
 */
void MapSpreadLayout(u8 a, u16 x)
{
    switch (a) {
    case 0x0F:
        MapSpreadLayout16(x);
        break;
    case 0x1F:
        MapSpreadLayout32(x);
        break;
    case 0x3F:
        MapSpreadLayout64(x);
        break;
    default:
        MapSpreadLayout128(x);
        break;
    }
}

/* Copies the unpacked layout, `width` bytes a line, into lines 256 bytes
   apart, until the layer's 64 lines are full. */
static void spread_lines(u16 to, u16 width)
{
    open_work_ram(PTR(map_unpack_buffer));
    do {
        for (u16 i = width; i != 0; i--) {
            u8 tile = rd8(WMDATA);
            wr8(layer1_layout + to, tile);
            to++;
        }
        to = (u16)(to + LINE_BYTES - width);
    } while ((HI(to) & LINE_IN_LAYOUT) != 0);
}

/*
 * @routine C0:2998 MapSpreadLayout64Unused
 * WHAT IT DOES: Spreads a layout 64 columns wide. Nothing calls it.
 * HOW: Sets the work RAM port and runs on into the copy, which sets it again.
 * WAITS: no.
 * Entry: x where the layer starts in bank $7F. Exit: nothing.
 */
void MapSpreadLayout64Unused(u16 x)
{
    open_work_ram(PTR(map_unpack_buffer));
    MapSpreadLayout64(x);
}

/*
 * @routine C0:29A3 MapSpreadLayout64
 * WHAT IT DOES: Spreads a layout 64 columns wide into lines 256 bytes apart.
 * HOW: Reads the unpacked bytes at $7F:D040 through the work RAM port, 64 to each of 64 lines.
 * WAITS: no.
 * Entry: x where the layer starts in bank $7F. Exit: nothing.
 */
void MapSpreadLayout64(u16 x)
{
    spread_lines(x, 64);
}

/*
 * @routine C0:29CC MapSpreadLayout32
 * WHAT IT DOES: Spreads a layout 32 columns wide into lines 256 bytes apart.
 * HOW: Reads the unpacked bytes at $7F:D040 through the work RAM port, 32 to each of 64 lines.
 * WAITS: no.
 * Entry: x where the layer starts in bank $7F. Exit: nothing.
 */
void MapSpreadLayout32(u16 x)
{
    spread_lines(x, 32);
}

/*
 * @routine C0:29F5 MapSpreadLayout16
 * WHAT IT DOES: Spreads a layout 16 columns wide into lines 256 bytes apart.
 * HOW: Reads the unpacked bytes at $7F:D040 through the work RAM port, 16 to each of 64 lines.
 * WAITS: no.
 * Entry: x where the layer starts in bank $7F. Exit: nothing.
 */
void MapSpreadLayout16(u16 x)
{
    spread_lines(x, 16);
}

/*
 * @routine C0:2A1E MapSpreadLayout128
 * WHAT IT DOES: Spreads a layout 128 columns wide into lines 256 bytes apart.
 * HOW: Reads the unpacked bytes at $7F:D040 through the work RAM port, 128 to
 * each of 64 lines, whatever the map's height, so that it reads on past a lower map's end.
 * WAITS: no.
 * Entry: x where the layer starts in bank $7F. Exit: nothing.
 */
void MapSpreadLayout128(u16 x)
{
    spread_lines(x, 128);
}
