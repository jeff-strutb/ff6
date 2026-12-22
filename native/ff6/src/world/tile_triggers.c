/* What lies in wait on the world map's squares: entrances to other maps, and events. */
#include "data/field_map_tables.h"
#include "field/field.h"
#include "system/game.h"
#include "world/world_flight.h"
#include "world/world_ground.h"

u16 world_next_map;
u8 world_next_map_flags;

/* The square the party stands on. */
static bool party_stands_at(u8 x, u8 y)
{
    return world_party_place_x >> 8 == x && world_party_place_y >> 8 == y;
}

/*
 * @routine EE:20DF WorldFindEntrance
 * WHAT IT DOES: Looks whether the party stands on an entrance, and if so makes the change to the map behind it ready.
 * HOW: An entrance can ask that this map, place and facing are kept as the way back. The new map opens with its own
 * script, and none is handed over to it.
 */
void WorldFindEntrance(void)
{
    for (u32 i = tile_exit_starts[world_next_map]; i < tile_exit_starts[world_next_map + 1]; i++) {
        const TileExit *entrance = &tile_exits[i];

        if (party_stands_at(entrance->at.x, entrance->at.y)) {
            world_next_map = entrance->to.map;
            world_next_map_flags = entrance->to.flags;
            if (entrance->to.flags & ENTER_NOTES_PARENT) {
                game.parent_map = game.map;
                game.parent_place = entrance->at;
                game.parent_facing = world_party_facing;
            }
            world_next_map_place = entrance->to.place;
            world_next_map_how = OPEN_RUNS_SCRIPT;
            world_script = NO_SCRIPT;
            world_leave = WORLD_LEAVES;
            world_found_on_tile = true;
            world_requests.tile_done = true;
            return;
        }
    }
}

/*
 * @routine EE:216C WorldFindEvent
 * WHAT IT DOES: Looks whether the party stands on a square that starts an event, and if so starts its script.
 */
void WorldFindEvent(void)
{
    for (u32 i = map_trigger_starts[world_next_map]; i < map_trigger_starts[world_next_map + 1]; i++) {
        if (party_stands_at(map_triggers[i].x, map_triggers[i].y)) {
            ground_script_start(map_triggers[i].script);
            world_found_on_tile = true;
            world_requests.tile_done = true;
            return;
        }
    }
}
