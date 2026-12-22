/* Loading a map's colours, tile graphics and tile sets, as its properties name them. */
#include "ff6.h"

/* The map's properties were copied to $0520 before. They are packed bit fields:
   four sets of graphics for layers 1 and 2, one for layer 3, two tile sets. */

/* Data packed in ROM is unpacked here first. */
enum { UNPACK_AT = map_unpack_buffer };

/* Offset into a table of 24-bit pointers; 8 bits wide, so it wraps from entry 86 on. */
static u8 pointer_offset(u8 entry)
{
    return (u8)(entry * 3);
}

/*
 * @routine C0:265C MapLoadPalette
 * WHAT IT DOES: Loads the map's 128 background colours.
 * HOW: Copies 256 bytes from the palette table to both palettes in work RAM,
 * the one that is kept and the one that is shown, and makes colour 0 black in both.
 * WAITS: no.
 * Entry: a's high byte, 0 from the caller, would be added to the palette's address. Exit: nothing.
 */
void MapLoadPalette(u16 a)
{
    u16 from = W(rd8(map_palette), HI(a));
    u16 i = rd16(zero_word);         /* a word that is always 0 */

    do {
        u8 v = rd8(map_palettes + from);
        wr8(background_colours_kept + i, v);
        wr8(background_colours + i, v);
        from++;
        i++;
    } while (i != 0x0100);

    wr8(background_colours_kept, 0);
    wr8(background_colours_kept + 1, 0);
    wr8(background_colours, 0);
    wr8(background_colours + 1, 0);
}

/*
 * @routine C0:268D MapLoadGraphics
 * WHAT IT DOES: Loads the four sets of graphics for the map's layers 1 and 2.
 * HOW: The sets' numbers are 7 bits each, packed from bit 0 of $0527 on. They
 * go to $0000, $1000, $1800 and $2000 of video memory, 8 KB each, so that the
 * third writes over the second half of the second and the fourth over the
 * second half of the third. The fourth is left out when it is the same as the third.
 * WAITS: no.
 * Entry: a's high byte is handed on with the first number. Exit: nothing.
 */
void MapLoadGraphics(u16 a)
{
    MapSendGraphicsSet(W(HI(a), rd8(map_graphics_sets) & 0x7F), 0x0000);
    MapSendGraphicsSet((rd16(map_graphics_sets) >> 7) & 0x7F, 0x1000);

    u8 third = (rd16(map_graphics_sets + 1) >> 6) & 0x7F;
    wr8(field_scratch_1 + 1, third);
    MapSendGraphicsSet(third, 0x1800);

    u8 fourth = (rd16(map_graphics_sets + 2) >> 5) & 0x7F;
    if (fourth != rd8(field_scratch_1 + 1)) {
        MapSendGraphicsSet(fourth, 0x2000);
    }
}

/*
 * @routine C0:26D8 MapSendGraphicsSet
 * WHAT IT DOES: Sends one set of graphics, 8 KB, from ROM to video memory.
 * HOW: The set's address is $DF:DB00 plus its entry in the table at $DF:DA00.
 * DMA does not go on into the next bank, so a set that runs over the end of
 * one is sent in two parts, the second from the start of the next bank.
 * WAITS: no; the screen is off while a map is loaded.
 * Entry: a the set (the high byte, 0 from the caller, would be added to the table offset times 256),
 * y the address in video memory. Exit: nothing.
 */
void MapSendGraphicsSet(u16 a, u16 y)
{
    enum { GRAPHICS = 0xDFDB00, SET_BYTES = 0x2000 };

    wr16(VMADDL, y);
    wr8(field_scratch_1, LO(a));
    u16 entry = W(HI(a), pointer_offset(LO(a)));
    wr8(MDMAEN, 0);
    wr8(VMAIN, 0x80);
    wr8(DMAP0, 0x41);
    wr8(BBAD0, LO(VMDATAL));

    bool carry = false;
    u16 from = add16(rd16(map_graphics_offsets + entry), PTR(GRAPHICS), &carry);
    wr16(field_scratch_pointer, from);
    wr16(A1T0L, from);
    u8 bank = add8(rd8(map_graphics_offsets + 2 + entry), BANK(GRAPHICS), &carry);
    wr8(field_scratch_pointer + 2, bank);
    wr8(A1B0, bank);
    wr8(DASB0, bank);

    u16 left_in_bank = (u16)-from;
    if (from == 0 || left_in_bank >= SET_BYTES) {
        wr16(DAS0L, SET_BYTES);
        wr8(MDMAEN, 1);
        return;
    }

    wr16(DAS0L, left_in_bank);
    wr16(field_scratch_3, left_in_bank);
    wr16(field_scratch_3, SET_BYTES - rd16(field_scratch_3));
    wr8(MDMAEN, 1);

    bank = (u8)(rd8(field_scratch_pointer + 2) + 1);
    wr8(A1B0, bank);
    wr8(DASB0, bank);
    wr16(A1T0L, rd16(zero_word));    /* a word that is always 0 */
    wr16(DAS0L, rd16(field_scratch_3));
    wr8(MDMAEN, 1);
}

/* Hands the unpacker its two 24-bit pointers. */
static u16 unpack(u16 from, u8 bank)
{
    wr16(unpack_source, from);
    wr8(unpack_source + 2, bank);
    wr16(unpack_target, PTR(UNPACK_AT));
    wr8(unpack_target + 2, BANK(UNPACK_AT));
    return FieldUnpack();
}

/*
 * @routine C0:275F MapLoadLayer3Graphics
 * WHAT IT DOES: Loads the graphics of the map's layer 3 and the palettes of its tiles.
 * HOW: The set's number is 6 bits from bit 4 of $052A on. What is unpacked
 * starts with 64 bytes, a palette for each tile, which go to $7F:D000; the 4 KB
 * after them go to $3000 of video memory.
 * WAITS: no; the screen is off while a map is loaded.
 * Entry: nothing. Exit: 1.
 */
u16 MapLoadLayer3Graphics(void)
{
    enum { PACKED = 0xE68780, TILES = 0x40 };

    u8 set = (rd16(map_graphics_sets + 3) >> 4) & 0x3F;
    wr8(field_scratch_1, set);
    u16 from = (u16)(rd16(layer3_graphics_offsets + pointer_offset(set)) + PTR(PACKED));
    (void)unpack(from, BANK(PACKED));

    u16 i = rd16(zero_word);
    do {
        wr8(layer3_tile_palettes + i, rd8(map_unpack_buffer + i));
        i++;
    } while (i != TILES);

    wr8(MDMAEN, 0);
    wr8(VMAIN, 0x80);
    wr16(VMADDL, 0x3000);
    wr8(DMAP0, 0x41);
    wr8(BBAD0, LO(VMDATAL));
    wr16(A1T0L, PTR(UNPACK_AT + TILES));
    wr8(A1B0, 0x7F);
    wr8(DASB0, 0x7F);
    wr16(DAS0L, 0x1000);
    wr8(MDMAEN, 1);
    return 1;
}

/* Unpacks a tile set and lays it out as words at `to` in bank $7F. */
static u16 load_tile_set(u16 entry, u16 to)
{
    enum { PACKED_BANK = 0xDE, WORDS = 0x0400 };

    u16 from = rd16(map_tile_set_offsets + entry);
    u8 bank = (u8)(rd8(map_tile_set_offsets + 2 + entry) + PACKED_BANK);
    u16 a = unpack(from, bank);

    wr16(WMADDL, to);
    wr8(WMADDH, 0x7F);
    u16 i = rd16(zero_word);
    u8 high;
    do {
        wr8(WMDATA, rd8(map_unpack_buffer + i));
        high = rd8(map_unpack_buffer + 1024 + i);
        wr8(WMDATA, high);
        i++;
    } while (i != WORDS);
    return W(HI(a), high);
}

/*
 * @routine C0:27DA MapLoadTileSets
 * WHAT IT DOES: Loads the tile sets of layers 1 and 2: for each of 256 tiles
 * the four tilemap words it is made of.
 * HOW: The sets' numbers are 7 bits each, from bit 2 of $052B on. A set is
 * packed as 1,024 low bytes and then 1,024 high bytes; these are brought
 * together as words at $7F:C000 for layer 1 and $7F:C800 for layer 2.
 * WAITS: no.
 * Entry: nothing. Exit: the last byte copied.
 */
u16 MapLoadTileSets(void)
{
    u8 set = (rd16(map_tile_sets) >> 2) & 0x7F;
    wr8(field_scratch_1, set);
    u16 a = load_tile_set(pointer_offset(set), PTR(layer1_tile_words));

    set = rd8(map_tile_sets + 1) >> 1;
    wr8(field_scratch_1, set);
    return load_tile_set(W(HI(a), pointer_offset(set)), PTR(layer2_tile_words));
}
