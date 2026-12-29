/* object_moves.c: each frame's round of the map objects: who may start a new step, and by what way of moving. */
#include "data/field_objects_tables.h"
#include "field/field_events.h"
#include "field/field_frame.h"
#include "field/field_map.h"
#include "field/field_objects.h"
#include "field/field_walkers.h"
#include "field/kefka_narshe.h"

u8 current_object;

/*
 * @routine C0:7BB1 ObjectWanderStep
 * WHAT IT DOES: Tries one step in a random direction; if the way is not free the object stands.
 * HOW: The step needs an empty tile ahead that wanderers may step on, on the floor the object is on: from the upper or
 * a bridge onto the upper or a bridge, from any other onto the lower alone. The tile ahead is taken at once, but not by
 * an object that takes up none.
 */
static void ObjectWanderStep(Object *object)
{
    Direction direction = (Direction)(DIRECTION_UP + (FieldRandom() & 3));
    MapPlace ahead = ObjectTileAhead(object, direction);
    u8 kind = layer_layouts[LAYER_1][ahead.y][ahead.x];
    u8 floors = tile_floors[kind] & FLOOR_BITS;
    bool is_up = object->level == FLOOR_UPPER || object->level == FLOOR_BRIDGE;
    bool same_floor = is_up ? floors == FLOOR_UPPER || floors == FLOOR_BRIDGE : floors == FLOOR_LOWER;

    if (object_on_tile[ahead.y][ahead.x] != TILE_FREE || !(tile_exit_bits[kind] & EXIT_WANDERERS) || !same_floor) {
        object_stop(object);
        return;
    }
    ObjectLowerLayer(object, kind);
    if (object_takes_tile(object)) {
        object_on_tile[ahead.y][ahead.x] = object_number(object);
    }
    object->direction = direction;
    object->facing = (Facing)(direction - DIRECTION_UP);
    ObjectSetSpeed(object);
}

/*
 * @routine C0:7667 ObjectMoveHeld
 * WHAT IT DOES: The turn of an object that is held still: it stops, and once no event runs any more it gets its own
 * way of moving back.
 * HOW: The leader of the active party always goes under the player's control, and any other object that was under it
 * gets none. An object that comes back to its own way turns as it stood before the event, unless it keeps its
 * facing.
 */
static void ObjectMoveHeld(Object *object)
{
    object_stop(object);
    if (event_running()) {
        return;
    }
    if (object == leader_object() && object->state.party == game.party) {
        object->movement.mover = MOVED_BY_PLAYER;
        return;
    }
    if (object->movement_kept.mover == MOVED_BY_PLAYER) {
        object->movement.mover = MOVED_BY_NOTHING;
        return;
    }
    object->movement.mover = object->movement_kept.mover;
    if (!object->movement.keeps_facing) {
        ObjectFace(object, object->look.facing_kept);
    }
}

/* Its depth on the ground it stands on, and whether somebody touches it, which ends its turn. */
static bool layer_and_touch(Object *object)
{
    ObjectRaiseLayer(object);
    return ObjectCheckTouched(object);
}

/* The floor an object is on; on a bridge it counts as up there. */
static u8 floor_of(u8 floors)
{
    return floors & FLOOR_EITHER ? floors & FLOOR_EITHER : floors & FLOOR_BRIDGE;
}

/* Puts the map of who stands where right for an object that has come to a tile. True when its turn is over. */
static bool settle_on_tile(Object *object)
{
    u8 number = object_number(object);

    object_leave_tile(object);
    if (!object->state.shown) {
        return false;
    }
    ObjectFindTile(object);
    object->level = floor_of(tile_floors[layer_layouts[LAYER_1][object->tile.y][object->tile.x]]);

    if (object == leader_object() && object->movement.mover == MOVED_BY_PLAYER) {
        /* Under a bridge he is in nobody's way. */
        if (!(leader_tile_floors & FLOOR_BRIDGE) || party_level != FLOOR_LOWER) {
            object_on_tile[object->tile.y][object->tile.x] = number;
        }
        return false;
    }
    object_on_tile[object->tile.y][object->tile.x] = number;
    return layer_and_touch(object);
}

/*
 * @routine C0:7587 ObjectHandleOne
 * @routine C0:7662 ObjectMoveRandom
 * @routine C0:76DE ObjectMovePlayer
 * WHAT IT DOES: Lets the current object start its next step, if it has finished the last.
 * HOW: It is noted on the tile it stands on, unless it takes up none, and then its way of moving decides; the leader
 * with no way of his own counts as held. An object that a character was just found touching stands this turn.
 */
static void ObjectHandleOne(void)
{
    Object *object = &objects[current_object];
    bool turn_over = false;

    if (!object_on_whole_tile(object)) {
        return;
    }
    if (!object_takes_tile(object)) {
        turn_over = layer_and_touch(object);
    } else if (current_object != OBJECT_CAMERA) {
        turn_over = settle_on_tile(object);
    }
    if (turn_over) {
        return;
    }

    switch (object->movement.mover) {
    case MOVED_BY_SCRIPT:
        ObjectMoveScript(object);
        break;
    case MOVED_BY_PLAYER:
        if (object == leader_object() && !event_flag(FLAG_ENTRANCE_RUNS)) {
            FieldPartyControl();
        }
        break;
    case MOVED_BY_CHANCE:
        ObjectWanderStep(object);
        break;
    case MOVED_BY_ROUNDS:
        ObjectWalkRounds(object);
        break;
    case MOVED_BY_HOLDING:
        ObjectHoldWay(object);
        break;
    case MOVED_BY_EVENT:
        ObjectMoveHeld(object);
        break;
    case MOVED_BY_NOTHING:
        if (object == leader_object()) {
            ObjectMoveHeld(object);
        }
        break;
    }
}

/*
 * @routine C0:7578 ObjectMoveSome
 * @routine C0:7656 ObjectHandleNext
 * WHAT IT DOES: Handles the moves of six objects of the order; four frames go round them all.
 */
void ObjectMoveSome(void)
{
    enum { OBJECTS_A_FRAME = 6 };
    unsigned first = (object_frame_count & 3) * OBJECTS_A_FRAME;

    for (unsigned i = first; i < first + OBJECTS_A_FRAME && i < object_order_length; i++) {
        current_object = object_order[i];
        ObjectHandleOne();
    }
}
