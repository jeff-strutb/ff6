/* New columns and rows of tiles for the map's layers 1 and 2, built in work RAM. */
#include "ff6.h"

/*
 * A layer's layout is one byte a tile, 256 to a line, in bank $7F: layer 1's
 * at $0000, layer 2's at $4000. A tile is 16 by 16 pixels, four words of the
 * tilemap. The tilemap in video memory holds 16 by 16 tiles and wraps, and the
 * view stands with 7 tiles before it and 8 after it.
 */
enum { STRIP_TILES = 16, TILES_BEFORE = 7, TILES_AFTER = 8, IN_TILEMAP = 0x0F };

/* Four words of a tile: where each is read, and its first place in the strip. */
struct tile_words {
    u32 from[4];
    u32 to[4];
};

struct strip_layer {
    u32 speed_x, drift_x, speed_y, drift_y;
    u32 tile_x, tile_y;             /* the tile the view stands on */
    u32 last_x, last_y;             /* the map's size less one, a mask */
    u8 first_line;                  /* high byte of the layout's address */
    u32 tilemap, tilemap_high;      /* where the tilemap is in video memory */
    u32 row_vram;                   /* where the built row goes */
    u32 column_vram[2];             /* where the column's left and right halves go */
    u32 column_vram_high[2];
    struct tile_words row, column;
};

static const struct strip_layer layer1 = {
    .speed_x = scroll_speed_1_x, .drift_x = pan_speed_1_x, .speed_y = scroll_speed_1_y, .drift_y = pan_speed_1_y,
    .tile_x = camera_tile_x, .tile_y = camera_tile_y,
    .last_x = layer1_mask_x, .last_y = layer1_mask_y,
    .first_line = 0x00,
    .tilemap = layer_tilemap_vram, .tilemap_high = layer1_tilemap_place,
    .row_vram = layer1_row_vram,
    .column_vram = { layer1_column_vram, (layer1_column_vram + 2) },
    .column_vram_high = { layer1_column_vram + 1, (layer1_column_vram + 3) },
    .row = { { layer1_tile_words, layer1_tile_words + 512, layer1_tile_words + 1024, (layer1_tile_words + 1536) },
             { layer1_tilemap_buffer, layer1_tilemap_buffer + 2, layer1_tilemap_buffer + 64, (layer1_tilemap_buffer + 66) } },
    .column = { { layer1_tile_words, layer1_tile_words + 1024, layer1_tile_words + 512, (layer1_tile_words + 1536) },
                { layer1_column_buffer, layer1_column_buffer + 2, layer1_column_buffer + 64, (layer1_column_buffer + 66) } },
};

static const struct strip_layer layer2 = {
    .speed_x = scroll_speed_2_x, .drift_x = pan_speed_2_x, .speed_y = scroll_speed_2_y, .drift_y = pan_speed_2_y,
    .tile_x = layer2_tile_x, .tile_y = layer2_tile_y,
    .last_x = layer2_mask_x, .last_y = layer2_mask_y,
    .first_line = 0x40,
    .tilemap = layer_tilemap_vram + 2, .tilemap_high = layer2_tilemap_place,
    .row_vram = layer2_row_vram,
    .column_vram = { layer2_column_vram, (layer2_column_vram + 2) },
    .column_vram_high = { layer2_column_vram + 1, (layer2_column_vram + 3) },
    .row = { { layer2_tile_words, layer2_tile_words + 512, layer2_tile_words + 1024, (layer2_tile_words + 1536) },
             { layer2_tilemap_buffer, layer2_tilemap_buffer + 2, layer2_tilemap_buffer + 64, (layer2_tilemap_buffer + 66) } },
    .column = { { layer2_tile_words, layer2_tile_words + 1024, layer2_tile_words + 512, (layer2_tile_words + 1536) },
                { layer2_column_buffer, layer2_column_buffer + 2, layer2_column_buffer + 64, (layer2_column_buffer + 66) } },
};

static u8 wrap_tile(int tile, u32 last)
{
    return (u8)tile & rd8(last);
}

/* Is the layer going up or left? */
static bool goes_back(u32 speed_place, u32 drift_place)
{
    u16 speed = rd16(speed_place);

    return ((speed + rd16(drift_place)) & 0x8000) != 0;
}

/* Puts the tile the pointer at $2A stands on into the strip. */
static void put_tile(const struct tile_words *words, u8 at)
{
    u16 tile = rd8(AT(0x7F, rd16(field_scratch_pointer)));

    for (int i = 0; i < 4; i++) {
        wr16(words->to[i] + at, rd16(words->from[i] + tile * 2));
    }
}

/* Builds the row of map line `a`. The high byte of `a`, always 0 here, would
   go into the row's address in video memory. */
static u16 build_row(const struct strip_layer *layer, u16 a)
{
    u8 line = (u8)(wrap_tile(LO(a), layer->last_y) + layer->first_line);
    wr8(field_scratch_pointer + 1, line);
    u16 rows_down = W(line & IN_TILEMAP, HI(a)) >> 2;
    wr16(layer->row_vram, (u16)(rows_down + rd16(layer->tilemap)));

    wr8(field_scratch_pointer, wrap_tile(rd8(layer->tile_x) - TILES_BEFORE, layer->last_x));
    u8 at = (u8)((rd8(field_scratch_pointer) & IN_TILEMAP) * 4);

    wr8(field_scratch_1 + 1, STRIP_TILES);
    do {
        put_tile(&layer->row, at);
        at = (u8)(at + 4) & 0xBF;
        wr8(field_scratch_pointer, wrap_tile(rd8(field_scratch_pointer) + 1, layer->last_x));
    } while (dec8(field_scratch_1 + 1) != 0);
    return 0;
}

/* Builds the column that comes into view, in two halves of 32 words each. */
static u16 build_column(const struct strip_layer *layer)
{
    int ahead = goes_back(layer->speed_x, layer->drift_x) ? -TILES_BEFORE : TILES_AFTER;

    wr8(field_scratch_pointer, wrap_tile(rd8(layer->tile_x) + ahead, layer->last_x));
    u8 line = (u8)(wrap_tile(rd8(layer->tile_y) - TILES_BEFORE, layer->last_y) + layer->first_line);
    wr8(field_scratch_pointer + 1, line);
    u8 at = (u8)((line & IN_TILEMAP) * 4);
    wr16(field_scratch_pointer_2, rd16(field_scratch_pointer));

    wr8(field_scratch_1 + 1, STRIP_TILES);
    do {
        put_tile(&layer->column, at);
        at = (u8)(at + 4) & 0x3F;
        wr8(field_scratch_pointer + 1, wrap_tile(rd8(field_scratch_pointer + 1) + 1, layer->last_y) | layer->first_line);
    } while (dec8(field_scratch_1 + 1) != 0);

    u8 left = (u8)((rd8(field_scratch_pointer_2) & IN_TILEMAP) * 2);
    wr8(layer->column_vram[0], left);
    wr8(layer->column_vram[1], (u8)(left + 1));
    u8 high = rd8(layer->tilemap_high);
    wr8(layer->column_vram_high[0], high);
    wr8(layer->column_vram_high[1], high);
    return high;
}

/*
 * @routine C0:2154 MapLayer1BuildRow
 * WHAT IT DOES: Builds layer 1's row of tiles that comes into view when it scrolls up or down.
 * HOW: The sign of the layer's speed says which edge: the row 7 above the view's tile or 8 below it.
 * WAITS: no.
 * Entry: nothing. Exit: 0.
 */
u16 MapLayer1BuildRow(void)
{
    if (goes_back(layer1.speed_y, layer1.drift_y)) {
        return MapLayer1BuildTopRow();
    }
    return MapLayer1BuildBottomRow();
}

/*
 * @routine C0:215D MapLayer1BuildBottomRow
 * WHAT IT DOES: Builds layer 1's row of tiles below the view.
 * HOW: Line 8 below the view's tile. The first drawing of a map uses it too, line after line.
 * WAITS: no.
 * Entry: nothing. Exit: 0.
 */
u16 MapLayer1BuildBottomRow(void)
{
    return MapLayer1BuildRowAt((u8)(rd8(camera_tile_y) + TILES_AFTER));
}

/*
 * @routine C0:2168 MapLayer1BuildTopRow
 * WHAT IT DOES: Builds layer 1's row of tiles above the view.
 * HOW: Line 7 above the view's tile.
 * WAITS: no.
 * Entry: nothing. Exit: 0.
 */
u16 MapLayer1BuildTopRow(void)
{
    return MapLayer1BuildRowAt((u8)(rd8(camera_tile_y) - TILES_BEFORE));
}

/*
 * @routine C0:2171 MapLayer1BuildRowAt
 * WHAT IT DOES: Builds one row of layer 1, 16 tiles of a map line as two lines of 32 tilemap words.
 * HOW: The line wraps at the map's height and its place in the 16 line
 * tilemap gives the address the vertical blank sends to, kept at $91. The
 * tiles go to $7F:D9C0 and $7F:DA00 at the column they have in the tilemap,
 * which wraps too. A tile's four words are in four tables 512 bytes apart
 * from $7F:C000. The original has the loop twice, for tiles below and above $80.
 * WAITS: no.
 * Entry: a the map line, high byte 0. Exit: 0.
 */
u16 MapLayer1BuildRowAt(u16 a)
{
    return build_row(&layer1, a);
}

/*
 * @routine C0:2210 MapLayer1BuildColumn
 * WHAT IT DOES: Builds layer 1's column of tiles that comes into view when it scrolls left or right.
 * HOW: The column 7 before the view's tile or 8 after it, by the sign of the
 * speed. Its left halves go to $7F:D840 and its right halves to $7F:D880, and
 * the addresses to send them to are left at $93 and $95.
 * WAITS: no.
 * Entry: nothing. Exit: the high byte of the tilemap's address.
 */
u16 MapLayer1BuildColumn(void)
{
    return build_column(&layer1);
}

/*
 * @routine C0:22CF MapLayer2BuildRow
 * WHAT IT DOES: Builds layer 2's row of tiles that comes into view when it scrolls up or down.
 * HOW: As for layer 1, by the sign of the layer's speed.
 * WAITS: no.
 * Entry: nothing. Exit: 0.
 */
u16 MapLayer2BuildRow(void)
{
    if (goes_back(layer2.speed_y, layer2.drift_y)) {
        return MapLayer2BuildTopRow();
    }
    return MapLayer2BuildBottomRow();
}

/*
 * @routine C0:22D8 MapLayer2BuildBottomRow
 * WHAT IT DOES: Builds layer 2's row of tiles below the view.
 * HOW: Line 8 below the view's tile. The first drawing of a map uses it too, line after line.
 * WAITS: no.
 * Entry: nothing. Exit: 0.
 */
u16 MapLayer2BuildBottomRow(void)
{
    return MapLayer2BuildRowAt((u8)(rd8(layer2_tile_y) + TILES_AFTER));
}

/*
 * @routine C0:22E3 MapLayer2BuildTopRow
 * WHAT IT DOES: Builds layer 2's row of tiles above the view.
 * HOW: Line 7 above the view's tile.
 * WAITS: no.
 * Entry: nothing. Exit: 0.
 */
u16 MapLayer2BuildTopRow(void)
{
    return MapLayer2BuildRowAt((u8)(rd8(layer2_tile_y) - TILES_BEFORE));
}

/*
 * @routine C0:22EC MapLayer2BuildRowAt
 * WHAT IT DOES: Builds one row of layer 2, 16 tiles of a map line as two lines of 32 tilemap words.
 * HOW: As for layer 1, with the layout at $7F:4000, the tiles' words from
 * $7F:C800, the row at $7F:E1C0 and its address in video memory at $97.
 * WAITS: no.
 * Entry: a the map line, high byte 0. Exit: 0.
 */
u16 MapLayer2BuildRowAt(u16 a)
{
    return build_row(&layer2, a);
}

/*
 * @routine C0:238B MapLayer2BuildColumn
 * WHAT IT DOES: Builds layer 2's column of tiles that comes into view when it scrolls left or right.
 * HOW: As for layer 1. The halves go to $7F:D8C0 and $7F:D900, their addresses to $99 and $9B.
 * WAITS: no.
 * Entry: nothing. Exit: the high byte of the tilemap's address.
 */
u16 MapLayer2BuildColumn(void)
{
    return build_column(&layer2);
}
