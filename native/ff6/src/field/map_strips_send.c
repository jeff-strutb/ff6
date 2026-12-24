/* map_strips_send.c: putting the built columns and rows of the map's layers into their pages. */
#include <string.h>

#include "field/field_map.h"

TileMap map_layer_maps[MAP_LAYERS][MAP_PAGES] = {
    { MAP(PAGE_COLUMNS, PAGE_MAP_ROWS), MAP(PAGE_COLUMNS, PAGE_MAP_ROWS) },
    { MAP(PAGE_COLUMNS, PAGE_MAP_ROWS), MAP(PAGE_COLUMNS, PAGE_MAP_ROWS) },
    { MAP(PAGE_COLUMNS, PAGE_MAP_ROWS), MAP(PAGE_COLUMNS, PAGE_MAP_ROWS) }
};

/* Puts a built row of tiles, two lines of cells, into one of a layer's pages. `row` is its row on the map; a layer
   lower than the page is there several times. */
void MapPutTileRow(unsigned layer, unsigned page, u8 row, const TileRow *built)
{
    TileMap *map = &map_layer_maps[layer][page];
    unsigned layer_lines = (map_last_row(layer) + 1u) * 2;

    for (unsigned line = row * 2u; line < PAGE_ROWS; line += layer_lines) {
        memcpy(map_at(map, 0, line), built->lines, sizeof built->lines);
        map_changed(map, line, 2);
    }
}

static void put_row(unsigned layer)
{
    const LayerDrawing *drawing = &layer_drawings[layer];

    MapPutTileRow(layer, drawing->row_page, drawing->row_to, &drawing->row);
}

/* Both halves of a column of tiles, wherever the page has it. */
static void put_column(unsigned layer)
{
    const LayerDrawing *drawing = &layer_drawings[layer];
    TileMap *map = &map_layer_maps[layer][drawing->column_page];

    for (unsigned column = 0; column < PAGE_COLUMNS / 2; column++) {
        PageColumn shown = map_page_column(layer, column);

        if (shown.side != SIDE_NONE || shown.column != drawing->column_to) {
            continue;
        }
        for (unsigned line = 0; line < PAGE_ROWS; line++) {
            Cell *cells = map_at(map, column * 2, line);

            cells[0] = drawing->column[line][0];
            cells[1] = drawing->column[line][1];
        }
    }
    map_changed(map, 0, PAGE_ROWS);
}

/*
 * @routine C0:2A47 MapLayer1SendRow
 * WHAT IT DOES: Puts layer 1's built row of tiles into its page.
 */
void MapLayer1SendRow(void)
{
    put_row(LAYER_1);
}

/*
 * @routine C0:2A78 MapLayer1SendColumn
 * WHAT IT DOES: Puts layer 1's built column of tiles into its page.
 */
void MapLayer1SendColumn(void)
{
    put_column(LAYER_1);
}

/*
 * @routine C0:2ACA MapLayer2SendRow
 * WHAT IT DOES: Puts layer 2's built row of tiles into its page.
 */
void MapLayer2SendRow(void)
{
    put_row(LAYER_2);
}

/*
 * @routine C0:2AFB MapLayer2SendColumn
 * WHAT IT DOES: Puts layer 2's built column of tiles into its page.
 */
void MapLayer2SendColumn(void)
{
    put_column(LAYER_2);
}

/*
 * @routine C0:2B4D MapLayer3SendRow
 * WHAT IT DOES: Puts layer 3's built row of tiles into its page.
 */
void MapLayer3SendRow(void)
{
    put_row(LAYER_3);
}

/*
 * @routine C0:2B7E MapLayer3SendColumn
 * WHAT IT DOES: Puts layer 3's built column of tiles into its page.
 */
void MapLayer3SendColumn(void)
{
    put_column(LAYER_3);
}
