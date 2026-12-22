/* object_script_flow.c: object script commands for places, jumps, waits, event flags and the script's end. */
#include "field/field_events.h"
#include "field/field_frame.h"
#include "field/field_map.h"
#include "field/field_objects.h"

enum { FLAGS_IN_GROUP = 256, JUMP_FRAMES_LOW = 0x0F, JUMP_FRAMES_HIGH = 0x1F };

/* Sets or clears the event flag the operand names, in one of the groups of 256. */
static Object *put_event_bit(Object *object, unsigned group, bool on)
{
    event_flag_set(group * FLAGS_IN_GROUP + object_operand(object, 1), on);
    object->script += 2;
    return object;
}

/*
 * @routine C0:7969 ObjectCmdSetEventBit0
 * WHAT IT DOES: Script command $E1: sets one of the event flags 0 to 0xFF.
 */
Object *ObjectCmdSetEventBit0(Object *object)
{
    return put_event_bit(object, 0, true);
}

/*
 * @routine C0:7983 ObjectCmdSetEventBit1
 * WHAT IT DOES: Script command $E2: sets one of the event flags 0x100 to 0x1FF.
 */
Object *ObjectCmdSetEventBit1(Object *object)
{
    return put_event_bit(object, 1, true);
}

/*
 * @routine C0:799D ObjectCmdSetEventBit2
 * WHAT IT DOES: Script command $E3: sets one of the event flags 0x200 to 0x2FF.
 */
Object *ObjectCmdSetEventBit2(Object *object)
{
    return put_event_bit(object, 2, true);
}

/*
 * @routine C0:79B7 ObjectCmdClearEventBit0
 * WHAT IT DOES: Script command $E4: clears one of the event flags 0 to 0xFF.
 */
Object *ObjectCmdClearEventBit0(Object *object)
{
    return put_event_bit(object, 0, false);
}

/*
 * @routine C0:79D1 ObjectCmdClearEventBit1
 * WHAT IT DOES: Script command $E5: clears one of the event flags 0x100 to 0x1FF.
 */
Object *ObjectCmdClearEventBit1(Object *object)
{
    return put_event_bit(object, 1, false);
}

/*
 * @routine C0:79EB ObjectCmdClearEventBit2
 * WHAT IT DOES: Script command $E6: clears one of the event flags 0x200 to 0x2FF.
 */
Object *ObjectCmdClearEventBit2(Object *object)
{
    return put_event_bit(object, 2, false);
}

/* After an object was put somewhere: its tile, and its depth on the ground there. */
static void settle(Object *object)
{
    ObjectFindTile(object);
    ObjectPriorityFromTile(object);
}

/*
 * @routine C0:7A1E ObjectCmdPutAt
 * WHAT IT DOES: Script command $D5: puts the object on the tile the two operands name. Ends the turn.
 */
Object *ObjectCmdPutAt(Object *object)
{
    MapPlace tile = { object_operand(object, 1), object_operand(object, 2) };

    object_leave_tile(object);
    object_put(object, tile);
    object->placed_by_script = true;
    settle(object);
    object->script += 3;
    return NULL;
}

/*
 * @routine C0:7A65 ObjectCmdPutAtParty
 * WHAT IT DOES: Script command $D7: puts the object where the party's leader is, on a whole dot. Ends the turn.
 */
Object *ObjectCmdPutAtParty(Object *object)
{
    enum { WHOLE_DOTS = ~0xFF };

    object_leave_tile(object);
    object->x = leader_object()->x & WHOLE_DOTS;
    object->y = leader_object()->y & WHOLE_DOTS;
    settle(object);
    object->script++;
    return NULL;
}

/*
 * @routine C0:7A94 ObjectCmdJumpLow
 * WHAT IT DOES: Script command $DC: starts a low jump.
 */
Object *ObjectCmdJumpLow(Object *object)
{
    object->jump_left = JUMP_FRAMES_LOW;
    object->jump_high = false;
    object->script++;
    return object;
}

/*
 * @routine C0:7A9C ObjectCmdJumpHigh
 * WHAT IT DOES: Script command $DD: starts a high jump.
 */
Object *ObjectCmdJumpHigh(Object *object)
{
    object->jump_left = JUMP_FRAMES_HIGH;
    object->jump_high = true;
    object->script++;
    return object;
}

/*
 * @routine C0:7AA4 ObjectCmdWait
 * WHAT IT DOES: Script command $E0: the object, and the screen with it, stands for a number of its turns. Ends the
 * turn.
 */
Object *ObjectCmdWait(Object *object)
{
    object_stop(object);
    ObjectTakeScreenAlong(object);
    object->wait = object_operand(object, 1);
    object->script += 2;
    return NULL;
}

/*
 * @routine C0:7ACF ObjectCmdStartEvent
 * WHAT IT DOES: Script command $F9: starts the event the operand names. Ends the turn.
 * HOW: While a touch is noted or an event runs nothing happens, and the command comes up again next turn.
 */
Object *ObjectCmdStartEvent(Object *object)
{
    if (touch_state != TOUCH_NONE || event_running()) {
        return NULL;
    }
    event_start(script_place(&event_script[object->script + 1]));
    object->script += 4;
    return NULL;
}

/*
 * @routine C0:7B0C ObjectCmdMaybeJumpBack
 * WHAT IT DOES: Script command $FA: jumps back in the script half of the time.
 */
Object *ObjectCmdMaybeJumpBack(Object *object)
{
    if (FieldRandom() >= 0x80) {
        return ObjectCmdJumpBack(object);
    }
    object->script += 2;
    return object;
}

/*
 * @routine C0:7B19 ObjectCmdMaybeJumpAhead
 * WHAT IT DOES: Script command $FB: jumps ahead in the script half of the time.
 */
Object *ObjectCmdMaybeJumpAhead(Object *object)
{
    if (FieldRandom() >= 0x80) {
        return ObjectCmdJumpAhead(object);
    }
    object->script += 2;
    return object;
}

/*
 * @routine C0:7B26 ObjectCmdJumpBack
 * WHAT IT DOES: Script command $FC: jumps back in the script, by the operand from the command itself.
 */
Object *ObjectCmdJumpBack(Object *object)
{
    object->script -= object_operand(object, 1);
    return object;
}

/*
 * @routine C0:7B4B ObjectCmdJumpAhead
 * WHAT IT DOES: Script command $FD: jumps ahead in the script, by the operand from the command itself.
 */
Object *ObjectCmdJumpAhead(Object *object)
{
    object->script += object_operand(object, 1);
    return object;
}

/*
 * @routine C0:7B70 ObjectCmdEnd
 * WHAT IT DOES: Script command $FF: ends the script; the object, and the screen with it, stops. Ends the turn.
 */
Object *ObjectCmdEnd(Object *object)
{
    object->script = NO_SCRIPT;
    object->movement.mover = MOVED_BY_NOTHING;
    object_stop(object);
    ObjectTakeScreenAlong(object);
    return NULL;
}
