/* party_arrival.c: the party's leader on entering a map: his place, facing and level. */
#include "data/field_objects_tables.h"
#include "field/field_map.h"
#include "field/field_objects.h"

/*
 * @routine C0:4627 FieldPartyPlaceOnMap
 * WHAT IT DOES: Puts the leader on the tile where the party is to enter the map.
 */
void FieldPartyPlaceOnMap(void)
{
    object_put(leader_object(), game.arrival);
}

/*
 * @routine C0:4651 FieldPartyStandStill
 * WHAT IT DOES: Turns the leader the way he is to face on the new map and has him stand still, at the usual speed.
 */
void FieldPartyStandStill(void)
{
    enum { NORMAL_SPEED = 2 };
    Object *leader = leader_object();

    if (!arrival_facing_kept) {
        ObjectFace(leader, arrival_facing);
        leader->pose_drawn = leader->pose;
    }
    leader->direction = DIRECTION_NONE;
    leader->steps_left = 0;
    object_stop(leader);
    leader->speed = NORMAL_SPEED;
}

/*
 * @routine C0:467E FieldPartySetLevel
 * WHAT IT DOES: Works out which floor of the map the party arrives on, and how far in front the leader's two halves
 * are.
 * HOW: On a bridge the ground does not tell, so the floor comes with the entrance: on the lower one he is under the
 * bridge and wholly behind.
 */
void FieldPartySetLevel(void)
{
    Object *leader = leader_object();

    FieldTilesRoundLeader();
    leader_head_behind = false;
    leader->lower_priority = PRIORITY_BEHIND;
    if (leader_tile_floors & FLOOR_BRIDGE) {
        party_level = arrival_level;
        leader_head_behind = party_level == FLOOR_LOWER;
        leader->upper_priority = leader_head_behind ? PRIORITY_BEHIND : PRIORITY_FRONT;
    } else {
        party_level = leader_tile_floors & FLOOR_EITHER;
        leader->upper_priority = leader_tile_floors & FLOOR_HEAD_IN_FRONT ? PRIORITY_FRONT : PRIORITY_BEHIND;
    }
}
