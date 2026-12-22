/* world_quick.c: the world map noted for a quick save, and how it is gone back to (world_quick.h). */
#include "system/game.h"
#include "world/world_flight.h"
#include "world/world_ground.h"
#include "world/world_quick.h"
#include "world/world_rides.h"

bool WorldQuickAllowed(void)
{
    return world_view_mode != VIEW_SEA_FLOOR && !world_party_state.script_runs && world_leave == WORLD_STAYS
        && !world_requests.menu && !world_requests.board_airship && !world_requests.battle_met;
}

/* The square that a step on foot began on. What lies on the next is only found by stepping onto it, so the party is
   noted as not having done so yet. `place` in 256ths of a square; it goes round at the map's edge. */
static u8 square_left(u16 place, s16 speed)
{
    enum { SQUARE = 256 };

    if (speed > 0) {
        return (u8)((place + SQUARE - 1) / SQUARE - 1);
    }
    return (u8)(speed < 0 ? place / SQUARE + 1 : place / SQUARE);
}

/* The facing nearest to a heading. Headings go round to the left, facings to the right. */
static u8 facing_of(u16 heading)
{
    enum { WAYS = 4, QUARTER_TURN = WORLD_WHOLE_TURN / WAYS };

    return (u8)((WAYS - (heading + QUARTER_TURN / 2) / QUARTER_TURN % WAYS) % WAYS);
}

void WorldQuickNote(WorldQuickPlace *place)
{
    if (world_view_mode == VIEW_ON_FOOT) {
        bool stepping = world_party_state.step_taken;

        place->travel = TRAVEL_ON_FOOT;
        game.world_place = (MapPlace){
            square_left(world_party_place_x, stepping ? world_party_speed_x : 0),
            square_left(world_party_place_y, stepping ? world_party_speed_y : 0)
        };
        game.return_facing = world_party_facing;
    } else {
        place->travel = world_view_mode == VIEW_CHOCOBO ? TRAVEL_CHOCOBO : TRAVEL_AIRSHIP;
        place->heading = world_heading();
        place->height = world_flight.height;
        game.world_place = (MapPlace){ (u8)(world_place_x / WORLD_SQUARE), (u8)(world_place_y / WORLD_SQUARE) };
        game.return_facing = facing_of(world_heading());
    }
    game.returned_to_parent = true;     /* so that the facing is taken from there */
    place->small_map_hidden = (map_change.world_flags & WORLD_SMALL_MAP_HIDDEN) != 0;
}

void WorldQuickReturn(const WorldQuickPlace *place)
{
    map_change.how = place->travel;
    map_change.world_flags = place->small_map_hidden ? WORLD_SMALL_MAP_HIDDEN : 0;
    map_change.has_heading = place->travel == TRAVEL_AIRSHIP;
    map_change.heading = place->heading;
    map_change.height = place->height;
}
