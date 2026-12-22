/* What events have changed on the world map: pieces of the map, and colours. */
#include "system/game.h"
#include "world/world_ground.h"

#include <string.h>

/*
 * @routine EE:942F WorldApplyMapChanges
 * WHAT IT DOES: Puts the changes that the story has made to the world into the freshly loaded map.
 * HOW: Each world has a list of pieces of map, and each piece an event flag; those whose flag is set are laid over the
 * map in the list's order.
 */
void WorldApplyMapChanges(void)
{
    for (u32 i = world_map_change_starts[game.map]; i < world_map_change_starts[game.map + 1]; i++) {
        const WorldMapChange *change = &world_map_changes[i];
        const u8 *squares = &world_map_change_squares[change->first_square];

        if (event_flag(change->flag)) {
            for (unsigned row = 0; row < change->height; row++) {
                memcpy(&world_map[change->y + row][change->x], squares, change->width);
                squares += change->width;
            }
        }
    }
}

/*
 * @routine EE:9AF1 WorldApplyColourChange
 * WHAT IT DOES: In the World of Balance, once an event flag is set, gives three colours of a sprite palette the value
 * of a fourth, so that what they draw can no longer be told apart.
 */
void WorldApplyColourChange(void)
{
    enum { FLAG_DRAWN_OVER = 0x9E, PALETTE = 5, COPIED = 1, FIRST_LOST = 6, COLOURS_LOST = 3 };
    u16 *colours = &picture.colours[WORLD_SPRITE_COLOURS + PALETTE * SET_COLOURS];

    if (game.map == WORLD_OF_BALANCE && event_flag(FLAG_DRAWN_OVER)) {
        for (unsigned i = 0; i < COLOURS_LOST; i++) {
            colours[FIRST_LOST + i] = colours[COPIED];
        }
    }
}
