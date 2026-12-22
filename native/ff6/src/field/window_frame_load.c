/* The art of the dialogue window's frame and background on the map. */
#include "data/field_frame_tables.h"
#include "field/field_frame.h"
#include "field/field_map.h"

/*
 * @routine C0:2DE6 FieldLoadWindowGraphics
 * WHAT IT DOES: Puts the tiles of the window design the player has chosen behind the map's.
 * HOW: The window uses only the upper eight colours of its palette.
 */
void FieldLoadWindowGraphics(void)
{
    enum { UPPER_COLOURS = 8 };
    const Tile *art = window_graphics[game.settings.window_design % WINDOW_DESIGNS];
    Tile *tiles = tile_at(&field_map_tiles, WINDOW_TILES_FIRST);

    for (unsigned tile = 0; tile < WINDOW_ART_TILES; tile++) {
        for (unsigned row = 0; row < 8; row++) {
            for (unsigned column = 0; column < 8; column++) {
                tiles[tile].dots[row][column] = art[tile].dots[row][column] | UPPER_COLOURS;
            }
        }
    }
    tiles_changed(&field_map_tiles, WINDOW_TILES_FIRST, WINDOW_ART_TILES);
}
