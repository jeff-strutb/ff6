/* The dialogue window's colours, and the cells of its frame and its text. */
#include <string.h>

#include "data/field_frame_tables.h"
#include "field/field_events.h"
#include "field/field_frame.h"
#include "field/field_map.h"

/* The window's cells lie below the maps of layers 1 and 3, on both pages, twice over: for the window at the top of the
   screen and for the one at the bottom. Under them are those of the text of the list of chapters. */
enum { TOP_ROW = PAGE_ROWS + 1, BOTTOM_ROW = PAGE_ROWS + 18, LIST_ROW = PAGE_ROWS + WINDOW_PART_ROWS, LINE_ROWS = 2 };

static void put_frame(TileMap *map, u32 first_row)
{
    for (u32 row = 0; row < WINDOW_ART_ROWS; row++) {
        for (u32 column = 0; column < WINDOW_ART_COLUMNS; column++) {
            *map_at(map, column, first_row + row) = window_frame_cells[row][column];
        }
    }
    map_changed(map, first_row, WINDOW_ART_ROWS);
}

/*
 * @routine C0:369B FieldWindowTextCells
 * WHAT IT DOES: Puts in the cells for the lines of text, each two cells high. The letters themselves are drawn into the tiles these cells
 * name: 64 to a line.
 */
static void FieldWindowTextCells(TileMap *map, u32 first_row, u32 lines, Cell cell)
{
    enum { TILES_A_LINE = DIALOG_CELLS_IN_LINE * DIALOG_CELL_TILES };

    for (u32 text_line = 0; text_line < lines; text_line++) {
        for (u32 place = 0; place < DIALOG_LINE_CELLS; place++) {
            u8 tile = dialog_line_cells[place];

            if (tile != DIALOG_NO_TILE) {
                cell.tile = (u16)(DIALOG_FIRST_TILE + text_line * TILES_A_LINE + tile);
                map_put(map, place % SCREEN_COLUMNS, first_row + text_line * LINE_ROWS + place / SCREEN_COLUMNS, cell);
            }
        }
    }
}

/*
 * @routine C0:35FE FieldWindowLoad
 * WHAT IT DOES: Makes the dialogue window ready when a map is opened: its tiles, its colours, which are the player's
 * own for each design, and the cells of its frame and its text.
 */
void FieldWindowLoad(void)
{
    enum { WINDOW_COLOURS_FIRST = 121, BLANK_TILE = DIALOG_FIRST_TILE + 0xFF };
    const u16 *colours = game.settings.window_colours[game.settings.window_design % WINDOW_DESIGNS];
    size_t size = sizeof game.settings.window_colours[0];
    Cell blank = { .tile = BLANK_TILE, .palette = 0, .priority = 1 };

    FieldLoadWindowGraphics();
    memcpy(&field_colours_kept[WINDOW_COLOURS_FIRST], colours, size);
    memcpy(&field_colours[WINDOW_COLOURS_FIRST], colours, size);

    for (unsigned page = 0; page < MAP_PAGES; page++) {
        TileMap *frame = &map_layer_maps[LAYER_1][page];
        TileMap *text = &map_layer_maps[LAYER_3][page];

        put_frame(frame, TOP_ROW);
        put_frame(frame, BOTTOM_ROW);
        map_fill(text, 0, PAGE_ROWS, PAGE_COLUMNS, PAGE_MAP_ROWS - PAGE_ROWS, blank);
        FieldWindowTextCells(text, TOP_ROW, DIALOG_LINES, blank);
        FieldWindowTextCells(text, BOTTOM_ROW, DIALOG_LINES, blank);
        FieldWindowTextCells(text, LIST_ROW, CHAPTER_LINES, blank);
    }
}
