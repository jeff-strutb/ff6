/* world_touch.c: what the touch controls have to know of the world map, on foot and on a ride (input/touch_game.h). */
#include "world/world_flight.h"
#include "world/world_ground.h"

/* Who leads the party, as he came from the last map, and which world it is. */
static void add_leader(TouchGame *now)
{
    now->leader = (TouchFigure){
        .there = true, .pictures = map_change.leader_pictures, .colours = map_change.leader_colours & 7
    };
    now->world = game.map == WORLD_OF_BALANCE ? 0 : 1;
}

/* A touch on the small map puts it away, and a button brings it back. */
static void add_small_map(TouchGame *now)
{
    now->map = world_small_map_place();
    if (!now->map.shown) {
        now->spots |= SPOT_BIT(SPOT_MAP);
    }
}

TouchGame WorldTouchGame(void)
{
    TouchGame now = { .layout = TOUCH_WALK, .new_presses_only = true, .spots = SPOT_BIT(SPOT_MENU) };

    if (world_party_state.script_runs) {
        return (TouchGame){ .layout = TOUCH_WATCH, .may_pass = true };
    }
    if (world_airship_here()) {
        now.spots |= SPOT_BIT(SPOT_BOARD);
    }
    add_small_map(&now);
    add_leader(&now);
    return now;
}

/* Whether WorldLand would do anything here. */
static bool can_land(void)
{
    return (world_tile_properties & GROUND_BARS_LANDING) == 0;
}

/* Only the airship and a chocobo are steered. A script that asks for left or right goes on by itself after a while. */
TouchGame RideTouchGame(void)
{
    TouchGame now = { .layout = TOUCH_RIDE };

    if (world_requests.arrow_shown && world_requests.arrow_follows_pad) {
        return (TouchGame){ .layout = TOUCH_SIDES };
    }
    if (world_party_state.script_runs || (world_flight.off & FLIGHT_OFF_PAD) || world_leave != WORLD_STAYS
        || (world_view_mode != VIEW_AIRSHIP && world_view_mode != VIEW_CHOCOBO)) {
        return (TouchGame){ .layout = TOUCH_WATCH, .may_pass = true };
    }
    if (world_view_mode == VIEW_CHOCOBO) {
        now.spots = SPOT_BIT(SPOT_RIDE) | SPOT_BIT(SPOT_GET_OFF);
    } else {
        now.spots = SPOT_BIT(SPOT_FLY) | SPOT_BIT(SPOT_SLIDE) | SPOT_BIT(SPOT_DECK)
            | (can_land() ? SPOT_BIT(SPOT_LAND) : 0);
    }
    add_small_map(&now);
    add_leader(&now);
    return now;
}
