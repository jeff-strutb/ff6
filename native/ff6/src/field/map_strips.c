/* map_strips.c: new columns and rows of tiles for the map's layers. */
#include "field/field_map.h"

u8 layer_layouts[MAP_LAYERS][LAYOUT_ROWS][LAYOUT_COLUMNS];
LayerDrawing layer_drawings[MAP_LAYERS];

/* A page holds 64 rows of 128 tiles. The original's screen stands with 7 tiles before its middle and 8 after it. */
enum { PAGE_TILES = PAGE_ROWS / 2, TILES_BEFORE = 7, TILES_AFTER = 8 };

/* The four cells of a layer's tile: upper left, upper right, lower left, lower right. */
void map_cells_of_tile(unsigned layer, u8 tile, Cell cells[CORNERS])
{
    if (layer == LAYER_3) {
        MapLayer3TileCells(tile, cells);
        return;
    }
    for (unsigned corner = 0; corner < CORNERS; corner++) {
        cells[corner] = map_tile_sets[map_properties.tile_sets[layer]].tiles[tile][corner];
    }
}

/* Those of the tile at a place of a layer. */
void MapTileCells(unsigned layer, u8 column, u8 row, Cell cells[CORNERS])
{
    if (layer != LAYER_3
        && (study_cells(layer, column, row, cells) || castle_dive_cells(layer, column, row, cells))) {
        return;
    }
    map_cells_of_tile(layer, layer_layouts[layer][row][column], cells);
}

/*
 * @routine C0:249A MapLayer3BuildLine
 * WHAT IT DOES: Builds one row of a layer's tiles, as two lines of cells.
 * HOW: Each column of the map has its fixed place across the page. A layer narrower than the page is there several
 * times, side by side, as it goes round. Beside some small maps the page has more to show (map_sides.c).
 */
void MapBuildTileRow(unsigned layer, u8 row, TileRow *built)
{
    for (unsigned column = 0; column < PAGE_COLUMNS / 2; column++) {
        unsigned to = column * 2;
        Cell cells[CORNERS];

        map_page_cells(layer, column, row, cells);
        built->lines[0][to] = cells[0];
        built->lines[0][to + 1] = cells[1];
        built->lines[1][to] = cells[2];
        built->lines[1][to + 1] = cells[3];
    }
}

/*
 * @routine C0:2171 MapLayer1BuildRowAt
 * @routine C0:22EC MapLayer2BuildRowAt
 * @routine C0:2473 MapLayer3BuildRowAt
 * WHAT IT DOES: Builds one row of a layer and notes the page and the row where it goes.
 */
static void build_row_at(unsigned layer, int row)
{
    LayerDrawing *drawing = &layer_drawings[layer];

    drawing->row_page = map_layers[layer].page;
    drawing->row_to = (u8)row & map_last_row(layer);
    MapBuildTileRow(layer, drawing->row_to, &drawing->row);
}

/*
 * @routine C0:215D MapLayer1BuildBottomRow
 * @routine C0:22D8 MapLayer2BuildBottomRow
 * @routine C0:2457 MapLayer3BuildBottomRow
 * WHAT IT DOES: Builds a layer's row of tiles below the view.
 */
static void build_bottom_row(unsigned layer)
{
    build_row_at(layer, map_layers[layer].middle.y + TILES_AFTER);
}

/*
 * @routine C0:2168 MapLayer1BuildTopRow
 * @routine C0:22E3 MapLayer2BuildTopRow
 * @routine C0:2466 MapLayer3BuildTopRow
 * WHAT IT DOES: Builds a layer's row of tiles above the view.
 */
static void build_top_row(unsigned layer)
{
    build_row_at(layer, map_layers[layer].middle.y - TILES_BEFORE);
}

/*
 * @routine C0:2154 MapLayer1BuildRow
 * @routine C0:22CF MapLayer2BuildRow
 * @routine C0:244E MapLayer3BuildRow
 * WHAT IT DOES: Builds the row of tiles that comes into view when a layer scrolls up or down, by the way it goes now.
 */
void MapBuildRow(unsigned layer)
{
    if ((s16)(scroll_speed[layer].y + pan_speed[layer].y) < 0) {
        build_top_row(layer);
    } else {
        build_bottom_row(layer);
    }
}

/*
 * @routine C0:2210 MapLayer1BuildColumn
 * @routine C0:238B MapLayer2BuildColumn
 * @routine C0:2559 MapLayer3BuildColumn
 * WHAT IT DOES: Builds the column of tiles that comes into view when a layer scrolls left or right, by the way it goes
 * now, and notes the page and the place where it goes.
 */
void MapBuildColumn(unsigned layer)
{
    LayerDrawing *drawing = &layer_drawings[layer];
    bool goes_left = (s16)(scroll_speed[layer].x + pan_speed[layer].x) < 0;
    int ahead = goes_left ? -TILES_BEFORE : TILES_AFTER;
    u8 column = (u8)(map_layers[layer].middle.x + ahead) & map_last_column(layer);

    for (unsigned n = 0; n < PAGE_TILES; n++) {
        unsigned to = n * 2;
        Cell cells[CORNERS];

        map_room_cells(layer, column, (u8)n & map_last_row(layer), cells);
        drawing->column[to][0] = cells[0];
        drawing->column[to][1] = cells[1];
        drawing->column[to + 1][0] = cells[2];
        drawing->column[to + 1][1] = cells[3];
    }
    drawing->column_page = map_layers[layer].page;
    drawing->column_to = column;
}
