/* event_tile_trigger.c: the scripts that start when the party steps on a tile. */
#include "data/world_ground_tables.h"
#include "field/field_frame.h"
#include "field/field_map.h"

bool tile_event_started;

/* Whether the map is running, no event is, and the leader, moved by the player, stands square on a tile. */
static bool leader_has_arrived(const Object *leader)
{
    return !map_wanted && !field_menu_wanted && object_on_whole_tile(leader) && !event_running()
        && leader->movement.mover == MOVED_BY_PLAYER;
}

/*
 * @routine C0:BC6F FieldTileTriggerStartEvent
 * WHAT IT DOES: Starts the script that belongs to the tile the party has stepped on, if there is one. The leader stops
 * and is put under the script's control.
 */
void FieldTileTriggerStartEvent(void)
{
    Object *leader = leader_object();

    if (!leader_has_arrived(leader)) {
        return;
    }
    for (unsigned n = map_trigger_starts[map_number]; n < map_trigger_starts[map_number + 1]; n++) {
        const MapTrigger *trigger = &map_triggers[n];

        if (trigger->x == leader_tile.x && trigger->y == leader_tile.y) {
            leader->speed_x = 0;
            leader->speed_y = 0;
            leader->direction = DIRECTION_NONE;
            tile_event_started = true;
            event_start(trigger->script);
            leader->movement_kept = leader->movement;
            leader->movement = (ObjectMovement){ .mover = MOVED_BY_EVENT };
            ScrollFollowObject(leader);
            MapNameCloseWindow();
            return;
        }
    }
}
