/* The arena behind the two fighters on the colosseum's screen. */
#include <string.h>

#include "menu/menu_shops.h"

/*
 * @routine C3:B34B MenuArenaBackdrop
 * @routine C3:B3D8 MenuArenaMap
 * WHAT IT DOES: Brings in the arena's picture: tiles, map and colours. The windows are drawn over it.
 */
void MenuArenaBackdrop(void)
{
    enum { FIRST_ROW = 4 };
    unsigned x, y;

    tiles_write(&menu_windows, WINDOWS_ARENA, arena_tiles, ARENA_TILES);
    for (y = 0; y < ARENA_ROWS; y++) {
        for (x = 0; x < ARENA_COLUMNS; x++) {
            map_put(&menu_maps[LAYER_2], x, FIRST_ROW + y, arena_map[y * ARENA_COLUMNS + x]);
        }
    }
    memcpy(&picture.colours[COLOURS_WINDOWS], arena_colours, ARENA_COLOURS * sizeof *arena_colours);
}
