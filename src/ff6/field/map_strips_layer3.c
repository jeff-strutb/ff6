/* New columns, rows and half screens of tiles for the map's layer 3, built in work RAM. */
#include "ff6.h"

/*
 * Layer 3 has 64 tiles whose four characters follow each other, so no table
 * of words is needed. A byte of its layout at $7F:8000 is the tile in bits 0
 * to 5 and its mirroring in bits 6 and 7, across and down.
 */
enum { STRIP_TILES = 16, TILES_BEFORE = 7, TILES_AFTER = 8, IN_TILEMAP = 0x0F };

/* A tile's corners: upper left, upper right, lower left, lower right. */
static const u32 row_corners[4] = { layer3_tilemap_buffer, layer3_tilemap_buffer + 2, layer3_tilemap_buffer + 64, (layer3_tilemap_buffer + 66) };
static const u32 column_corners[4] = { layer3_column_buffer, layer3_column_buffer + 64, layer3_column_buffer + 2, (layer3_column_buffer + 66) };

static u8 wrap_tile(int tile, u32 last)
{
    return (u8)tile & rd8(last);
}

/* The map says whether layer 3 stands before everything else: bit 7 becomes
   the tilemap's priority bit. */
static void fetch_priority(void)
{
    wr8(layer3_priority_bit, (rd8(map_battle_background) & 0x80) >> 2);
    wr8(layer3_priority_bit + 1, 0);
}

/* Puts the tile the pointer at $2A stands on into the strip. A mirrored tile
   has its characters dealt out to the opposite corners. `rest` is what the
   original's A holds in its high byte; it goes to $22 and is cut off again. */
static void put_tile(const u32 corners[4], u16 at, u8 rest)
{
    u8 layout = rd8(layer3_layout + rd16(field_scratch_pointer));
    u8 tile = layout & 0x3F;
    u8 mirrored = layout >> 6;      /* bit 0 across, bit 1 down */
    u16 bits = (layout & 0xC0) | rd16(layer3_priority_bit);

    wr16(field_scratch_4, W(rest, layout));
    wr16(field_scratch_4, bits);
    bits = (u16)(((rd16(layer3_tile_palettes + tile) & 0x001C) | bits) << 8);
    wr16(field_scratch_5, bits);

    u16 word = (u16)(tile * 4) | bits;
    for (int corner = 0; corner < 4; corner++) {
        wr16(corners[corner ^ mirrored] + at, (u16)(word + corner));
    }
}

/*
 * @routine C0:2081 MapLayer3BuildHalfScreen
 * WHAT IT DOES: Builds half of the screen for layer 3 when its layout was
 * changed: the upper 8 lines of tiles in one frame, the lower 8 in the next.
 * HOW: The counter at $055C says what is to be done: 4 the upper half, 3 the
 * lower half. 5 waits, and what is below 3 belongs to the sending. The lines
 * go into a whole tilemap at $7F:E9C0, each where it stands in the 16 line
 * tilemap, and are to be sent to the tilemap that is not on show, which is
 * the one $0400 words from the other. The counter then goes down by one.
 * WAITS: no.
 * Entry: the high byte of a is handed back when nothing is done. Exit: the
 * counter if nothing was done, else 0.
 */
u16 MapLayer3BuildHalfScreen(u16 a)
{
    enum { UPPER_HALF = 4, LOWER_HALF = 3, NOT_YET = 5, HALF_LINES = 8 };

    u8 state = rd8(layer3_redraw_stage);
    if (state == NOT_YET || state < LOWER_HALF) {
        return W(HI(a), state);
    }

    int first = state == UPPER_HALF ? -TILES_BEFORE : 1;
    wr8(field_scratch_pointer + 1, wrap_tile(rd8(layer3_tile_y) + first, layer3_mask_y));
    u8 column = wrap_tile(rd8(layer3_tile_x) - TILES_BEFORE, layer3_mask_x);
    wr8(field_scratch_pointer, column);
    wr8(field_scratch_6, column);
    wr8(layer3_row_vram + 1, rd8(layer3_tilemap_place) ^ 0x04);
    wr8(layer3_row_vram, 0);

    wr8(field_scratch_3, (u8)((rd8(field_scratch_pointer) & IN_TILEMAP) * 4));
    wr8(field_scratch_3 + 1, 0);
    u16 line = rd8(field_scratch_pointer + 1) & IN_TILEMAP;
    wr16(field_scratch_3, (u16)(line << 7) | rd16(field_scratch_3));

    wr8(field_scratch_8, HALF_LINES);
    do {
        wr8(field_scratch_1 + 1, STRIP_TILES);
        u16 at = rd16(field_scratch_3);
        column = rd8(field_scratch_6);
        wr8(field_scratch_pointer, column);
        (void)MapLayer3BuildLine(column, at);
        wr8(field_scratch_pointer + 1, wrap_tile(rd8(field_scratch_pointer + 1) + 1, layer3_mask_y));
        wr16(field_scratch_3, (u16)(rd16(field_scratch_3) + 0x0080) & 0x07FF);
    } while (dec8(field_scratch_8) != 0);

    dec8(layer3_redraw_stage);
    return 0;
}

/*
 * @routine C0:244E MapLayer3BuildRow
 * WHAT IT DOES: Builds layer 3's row of tiles that comes into view when it scrolls up or down.
 * HOW: The sign of the layer's speed says which edge: the row 7 above the view's tile or 8 below it.
 * WAITS: no.
 * Entry: nothing. Exit: 0.
 */
u16 MapLayer3BuildRow(void)
{
    u16 speed = rd16(scroll_speed_3_y);

    if ((speed + rd16(pan_speed_3_y)) & 0x8000) {
        return MapLayer3BuildTopRow();
    }
    return MapLayer3BuildBottomRow();
}

/*
 * @routine C0:2457 MapLayer3BuildBottomRow
 * WHAT IT DOES: Builds layer 3's row of tiles below the view.
 * HOW: Line 8 below the view's tile. The first drawing of a map uses it too, line after line.
 * WAITS: no.
 * Entry: nothing. Exit: 0.
 */
u16 MapLayer3BuildBottomRow(void)
{
    u8 line = wrap_tile(rd8(layer3_tile_y) + TILES_AFTER, layer3_mask_y);

    wr8(field_scratch_pointer + 1, line);
    return MapLayer3BuildRowAt(line);
}

/*
 * @routine C0:2466 MapLayer3BuildTopRow
 * WHAT IT DOES: Builds layer 3's row of tiles above the view.
 * HOW: Line 7 above the view's tile.
 * WAITS: no.
 * Entry: nothing. Exit: 0.
 */
u16 MapLayer3BuildTopRow(void)
{
    u8 line = wrap_tile(rd8(layer3_tile_y) - TILES_BEFORE, layer3_mask_y);

    wr8(field_scratch_pointer + 1, line);
    return MapLayer3BuildRowAt(line);
}

/*
 * @routine C0:2473 MapLayer3BuildRowAt
 * WHAT IT DOES: Builds one row of layer 3 and the address it is to be sent to.
 * HOW: The line at $2B, its place in the 16 line tilemap, gives the address
 * at $9D; the column 7 before the view's tile is where the row starts.
 * WAITS: no.
 * Entry: the map line at $2B; a's high byte, always 0, would go into the address. Exit: 0.
 */
u16 MapLayer3BuildRowAt(u16 a)
{
    wr8(field_scratch_pointer, wrap_tile(rd8(layer3_tile_x) - TILES_BEFORE, layer3_mask_x));
    u16 rows_down = W(rd8(field_scratch_pointer + 1) & IN_TILEMAP, HI(a)) >> 2;
    wr16(layer3_row_vram, (u16)(rows_down + rd16(layer_tilemap_vram + 4)));

    u16 at = (rd8(field_scratch_pointer) & IN_TILEMAP) * 4;
    return MapLayer3BuildLine(at, at);
}

/*
 * @routine C0:249A MapLayer3BuildLine
 * WHAT IT DOES: Builds 16 tiles of a layer 3 map line as two lines of 32 tilemap words.
 * HOW: From the layout place at $2A on, wrapping at the map's width, into the
 * tilemap at $7F:E9C0, wrapping at the tilemap's line. A tile's palette is in
 * the table at $7F:D000. The original writes the four mirrorings out one by one.
 * WAITS: no.
 * Entry: y the first tile's place in the tilemap buffer, $2A the place in the layout. Exit: 0.
 */
u16 MapLayer3BuildLine(u16 a, u16 y)
{
    u16 at = y;
    u8 rest = HI(a);

    fetch_priority();
    wr16(field_scratch_pointer_2, rd16(field_scratch_pointer));

    wr8(field_scratch_1 + 1, STRIP_TILES);
    do {
        put_tile(row_corners, at, rest);
        rest = 0;
        at = (u16)(at + 4) & 0xFFBF;
        wr8(field_scratch_pointer, wrap_tile(rd8(field_scratch_pointer) + 1, layer3_mask_x));
    } while (dec8(field_scratch_1 + 1) != 0);
    return 0;
}

/*
 * @routine C0:2559 MapLayer3BuildColumn
 * WHAT IT DOES: Builds layer 3's column of tiles that comes into view when it scrolls left or right.
 * HOW: The column 7 before the view's tile or 8 after it, by the sign of the
 * speed. Its left halves go to $7F:D940 and its right halves to $7F:D980, and
 * the addresses to send them to are left at $9F and $A1.
 * WAITS: no.
 * Entry: nothing. Exit: the high byte of the tilemap's address.
 */
u16 MapLayer3BuildColumn(void)
{
    u16 speed = rd16(scroll_speed_3_x);
    int ahead = ((speed + rd16(pan_speed_3_x)) & 0x8000) ? -TILES_BEFORE : TILES_AFTER;

    wr8(field_scratch_pointer, wrap_tile(rd8(layer3_tile_x) + ahead, layer3_mask_x));
    u8 line = wrap_tile(rd8(layer3_tile_y) - TILES_BEFORE, layer3_mask_y);
    wr8(field_scratch_pointer + 1, line);
    u16 at = (line & IN_TILEMAP) * 4;
    fetch_priority();
    wr16(field_scratch_pointer_2, rd16(field_scratch_pointer));

    wr8(field_scratch_1 + 1, STRIP_TILES);
    do {
        put_tile(column_corners, at, 0);
        wr8(field_scratch_pointer + 1, wrap_tile(rd8(field_scratch_pointer + 1) + 1, layer3_mask_y));
        at = (at + 4) & 0x3F;
    } while (dec8(field_scratch_1 + 1) != 0);

    u8 left = (u8)((rd8(field_scratch_pointer_2) & IN_TILEMAP) * 2);
    wr8(layer3_column_vram, left);
    wr8(layer3_column_vram + 2, (u8)(left + 1));
    u8 high = rd8(layer3_tilemap_place);
    wr8(layer3_column_vram + 1, high);
    wr8(layer3_column_vram + 3, high);
    return high;
}
