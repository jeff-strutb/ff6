/* world_touch.c: what the touch controls have to know of the world map on foot (input/touch_game.h). */
#include "world/world_flight.h"
#include "world/world_ground.h"

TouchGame WorldTouchGame(void)
{
    TouchGame now = { .layout = TOUCH_WALK, .new_presses_only = true, .spots = 1u << SPOT_MENU };

    if (world_party_state.script_runs) {
        return (TouchGame){ .layout = TOUCH_WATCH, .may_pass = true };
    }
    if (world_airship_here()) {
        now.spots |= 1u << SPOT_BOARD;
    }
    now.map = world_small_map_place();
    if (!now.map.shown) {
        now.spots |= 1u << SPOT_MAP;
    }
    return now;
}
