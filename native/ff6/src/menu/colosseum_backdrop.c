/* The arena behind the two fighters on the colosseum's screen. */
#include <string.h>

#include "menu/arena_sides.h"
#include "menu/menu_shops.h"

/* The first of the arena's three palettes, and the row of the layer that its picture begins in. */
enum { ARENA_PALETTE = 4, FIRST_ROW = 4, ARENA_SAND_LAST = 18 };

/* A cell of the arena past its picture, the row counted from its first one. */
static Cell cell_past(int row, int column)
{
    enum { ABOVE = WINDOWS_ARENA_BESIDE + ARENA_SIDE_TILES };
    bool right = column >= ARENA_COLUMNS;
    unsigned past = (unsigned)(right ? column - ARENA_COLUMNS : -1 - column), sand;
    unsigned from_left = ARENA_SIDE_COLUMNS - 1 - past;         /* beside it */
    Cell cell;

    if (row < 0) {
        from_left = right ? from_left : (unsigned)(column + ARENA_SIDE_COLUMNS);
        return (Cell){
            .tile = (u16)(ABOVE + (unsigned)(row + ARENA_ABOVE_ROWS) * ARENA_ABOVE_COLUMNS + from_left),
            .palette = ARENA_PALETTE + ARENA_STANDS_COLOURS, .hflip = right
        };
    }
    if (column < 0 || right) {
        if (row < ARENA_SIDE_ROWS) {
            return (Cell){
                .tile = (u16)(WINDOWS_ARENA_BESIDE + (unsigned)row * ARENA_SIDE_COLUMNS + from_left),
                .palette = ARENA_PALETTE + arena_side_colours(row), .hflip = right
            };
        }
        sand = arena_sand_column(past);
        column = (int)(right ? ARENA_COLUMNS - 1 - sand : sand);
    }
    /* below the picture's last row of sand it is there again from further up, in turn */
    while (row > ARENA_SAND_LAST) {
        row -= ARENA_SAND_LAST - ARENA_SIDE_ROWS;
    }
    cell = arena_map[row * ARENA_COLUMNS + column];
    cell.hflip ^= (past < ARENA_SIDE_COLUMNS && arena_sand_turned(past));
    return cell;
}

/* What a window of another shape shows round the menu's screen: the arena goes on there, and the windows lie over
   it. */
static void arena_all_round(void)
{
    static Cell cells[SIDE_PICTURE_ROWS * SIDE_PICTURE_COLUMNS];

    arena_sides_draw(tile_at(&menu_windows, WINDOWS_ARENA_BESIDE));
    arena_above_draw(tile_at(&menu_windows, WINDOWS_ARENA_BESIDE + ARENA_SIDE_TILES));
    tiles_changed(&menu_windows, WINDOWS_ARENA_BESIDE, ARENA_SIDE_TILES + ARENA_ABOVE_TILES);
    for (int row = 0; row < SIDE_PICTURE_ROWS; row++) {
        for (int n = 0; n < SIDE_PICTURE_COLUMNS; n++) {
            int column = n < SIDE_PICTURE_COLUMNS - ARENA_SIDE_COLUMNS ? n : n - SIDE_PICTURE_COLUMNS;

            cells[row * SIDE_PICTURE_COLUMNS + n] = cell_past(row - SIDE_PICTURE_ABOVE - FIRST_ROW, column);
        }
    }
    picture.side_picture = cells;
}

/*
 * @routine C3:B34B MenuArenaBackdrop
 * @routine C3:B3D8 MenuArenaMap
 * WHAT IT DOES: Brings in the arena's picture: tiles, map and colours. The windows are drawn over it.
 */
void MenuArenaBackdrop(void)
{
    unsigned x, y;

    tiles_write(&menu_windows, WINDOWS_ARENA, arena_tiles, ARENA_TILES);
    for (y = 0; y < ARENA_ROWS; y++) {
        for (x = 0; x < ARENA_COLUMNS; x++) {
            map_put(&menu_maps[LAYER_2], x, FIRST_ROW + y, arena_map[y * ARENA_COLUMNS + x]);
        }
    }
    memcpy(&picture.colours[COLOURS_WINDOWS], arena_colours, ARENA_COLOURS * sizeof *arena_colours);
    arena_all_round();
}
