/* object_script.c: the scripts that move map objects: reading a command, and walking what it asks for. */
#include "data/field_objects_tables.h"
#include "field/field_map.h"
#include "field/field_objects.h"

#include <stdio.h>
#include <stdlib.h>

/* Commands by their first byte. Under CMD_WALK it is a pose to show. */
enum {
    CMD_WALK = 0x80,                    /* bits 0 and 1 the facing, bits 2 to 4 tiles less one */
    CMD_SLANTING = 0xA0,                /* one step in one of twelve ways, DIRECTION_UP_RIGHT the first */
    CMD_SLANTING_END = 0xAC,
    CMD_SPEED = 0xC0,
    CMD_SPEED_END = 0xC6,

    CMD_WALK_PICTURES_ON = 0xC6, CMD_WALK_PICTURES_OFF, CMD_SET_LAYER, CMD_SET_VEHICLE,
    CMD_FACE_UP = 0xCC, CMD_FACE_RIGHT, CMD_FACE_DOWN, CMD_FACE_LEFT, CMD_SHOW, CMD_HIDE,
    CMD_PUT_AT = 0xD5, CMD_PUT_AT_PARTY = 0xD7,
    CMD_JUMP_LOW = 0xDC, CMD_JUMP_HIGH,
    CMD_WAIT = 0xE0, CMD_SET_EVENT_BIT_0, CMD_SET_EVENT_BIT_1, CMD_SET_EVENT_BIT_2,
    CMD_CLEAR_EVENT_BIT_0, CMD_CLEAR_EVENT_BIT_1, CMD_CLEAR_EVENT_BIT_2,
    CMD_START_EVENT = 0xF9, CMD_MAYBE_JUMP_BACK, CMD_MAYBE_JUMP_AHEAD, CMD_JUMP_BACK, CMD_JUMP_AHEAD,
    CMD_END = 0xFF
};

void ObjectTakeScreenAlong(const Object *object)
{
    if (object == &objects[OBJECT_CAMERA] || object == leader_object()) {
        ScrollFollowObject(object);
    }
}

/* One tile of a walk that is under way. A straight step needs the tile ahead empty, or the object stands and tries
   again at its next turn; slanting steps and the camera look at nothing. */
void ObjectWalkOn(Object *object)
{
    if (object != &objects[OBJECT_CAMERA] && object->direction <= DIRECTION_LEFT) {
        MapPlace ahead = ObjectTileAhead(object, object->direction);
        u8 *who = &object_on_tile[ahead.y][ahead.x];

        if (!object->movement.on_layer_2 && !object->movement.passes_others && *who != TILE_FREE) {
            object_stop(object);
            ObjectTakeScreenAlong(object);
            return;
        }
        if (object_takes_tile(object)) {
            *who = object_number(object);
            ObjectLowerLayer(object, layer_layouts[LAYER_1][ahead.y][ahead.x]);
        }
    }
    ObjectSetSpeed(object);
    ObjectTakeScreenAlong(object);
    object->steps_left--;
}

/* The commands that have a routine of their own. */
static Object *other_command(Object *object, u8 command)
{
    switch (command) {
    case CMD_WALK_PICTURES_ON:
        return ObjectCmdWalkPicturesOn(object);
    case CMD_WALK_PICTURES_OFF:
        return ObjectCmdWalkPicturesOff(object);
    case CMD_SET_LAYER:
        return ObjectCmdSetLayer(object);
    case CMD_SET_VEHICLE:
        return ObjectCmdSetVehicle(object);
    case CMD_FACE_UP:
        return ObjectCmdFaceUp(object);
    case CMD_FACE_RIGHT:
        return ObjectCmdFaceRight(object);
    case CMD_FACE_DOWN:
        return ObjectCmdFaceDown(object);
    case CMD_FACE_LEFT:
        return ObjectCmdFaceLeft(object);
    case CMD_SHOW:
        return ObjectCmdShow(object);
    case CMD_HIDE:
        return ObjectCmdHide(object);
    case CMD_PUT_AT:
        return ObjectCmdPutAt(object);
    case CMD_PUT_AT_PARTY:
        return ObjectCmdPutAtParty(object);
    case CMD_JUMP_LOW:
        return ObjectCmdJumpLow(object);
    case CMD_JUMP_HIGH:
        return ObjectCmdJumpHigh(object);
    case CMD_WAIT:
        return ObjectCmdWait(object);
    case CMD_SET_EVENT_BIT_0:
        return ObjectCmdSetEventBit0(object);
    case CMD_SET_EVENT_BIT_1:
        return ObjectCmdSetEventBit1(object);
    case CMD_SET_EVENT_BIT_2:
        return ObjectCmdSetEventBit2(object);
    case CMD_CLEAR_EVENT_BIT_0:
        return ObjectCmdClearEventBit0(object);
    case CMD_CLEAR_EVENT_BIT_1:
        return ObjectCmdClearEventBit1(object);
    case CMD_CLEAR_EVENT_BIT_2:
        return ObjectCmdClearEventBit2(object);
    case CMD_START_EVENT:
        return ObjectCmdStartEvent(object);
    case CMD_MAYBE_JUMP_BACK:
        return ObjectCmdMaybeJumpBack(object);
    case CMD_MAYBE_JUMP_AHEAD:
        return ObjectCmdMaybeJumpAhead(object);
    case CMD_JUMP_BACK:
        return ObjectCmdJumpBack(object);
    case CMD_JUMP_AHEAD:
        return ObjectCmdJumpAhead(object);
    case CMD_END:
        return ObjectCmdEnd(object);
    default:
        /* No script has one: there is no routine for it. */
        fprintf(stderr, "object script: no command 0x%02X, at 0x%05X\n", (unsigned)command, (unsigned)object->script);
        abort();
    }
}

/* Carries out the command the object's script is at. */
static Object *carry_out(Object *object)
{
    u8 command = object_operand(object, 0);

    if (command < CMD_WALK) {
        object->pose = command;
    } else if (command < CMD_SLANTING) {
        object->facing = (Facing)(command & 3);
        object->direction = (Direction)(DIRECTION_UP + object->facing);
        object->steps_left = (u8)((command - CMD_WALK) / 4 + 1);
    } else if (command < CMD_SLANTING_END) {
        object->direction = (Direction)(DIRECTION_UP_RIGHT + (command - CMD_SLANTING));
        object->facing = (Facing)direction_moves[object->direction - DIRECTION_UP].facing;
        object->steps_left = 1;
    } else if (command >= CMD_SPEED && command < CMD_SPEED_END) {
        object->speed = command - CMD_SPEED;
    } else {
        return other_command(object, command);
    }
    object->script++;
    return object;
}

/*
 * @routine C0:76E9 ObjectMoveScript
 * @routine C0:7801 ObjectScriptNext
 * @routine C0:7B9A ObjectScriptStep
 * WHAT IT DOES: The turn of an object that a script moves: it waits, walks on, or carries out the script's next
 * commands until one of them takes the turn.
 */
void ObjectMoveScript(Object *object)
{
    while (object != NULL) {
        if (object->wait != 0) {
            object->wait--;
            return;
        }
        if (object->steps_left != 0 && object->direction != DIRECTION_NONE) {
            ObjectWalkOn(object);
            return;
        }
        object = carry_out(object);
    }
}
