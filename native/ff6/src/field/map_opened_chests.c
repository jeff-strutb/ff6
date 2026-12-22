/* map_opened_chests.c: showing the chests that were opened before as open when a map comes up. */
#include "field/field_map.h"

/*
 * @routine C0:15D7 MapOpenEmptiedChests
 * WHAT IT DOES: Swaps the closed chest's tile for the open one wherever this map's treasure has already been taken.
 */
void MapOpenEmptiedChests(void)
{
    enum { CHEST_CLOSED = 0x13, CHEST_OPEN = 0x12 };

    for (unsigned n = chest_starts[map_number]; n < chest_starts[map_number + 1]; n++) {
        const Chest *chest = &chests[n];
        u8 *tile = &layer_layouts[LAYER_1][chest->at.y % LAYOUT_ROWS][chest->at.x];

        if (bit_get(game.chests, chest->flag) && *tile == CHEST_CLOSED) {
            *tile = CHEST_OPEN;
        }
    }
}
