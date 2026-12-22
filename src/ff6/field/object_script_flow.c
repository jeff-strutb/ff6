/* Object script commands for places, jumps, waits, event bits and the script's end. */
#include "ff6.h"

enum { CAMERA = 0x07B0, NOBODY = 0xFF, EVENT_BANK = 0xCA };

/* Byte n of the command being carried out. */
static u8 command_byte(u16 n)
{
    return rd8(rd24(field_scratch_pointer) + n);
}

/* The camera and the party's first object take the screen along. The object may change. */
static struct r_a16_y16 take_screen_along(u16 a, u16 object)
{
    struct r_a16_y16 same = { a, object };

    if (object == CAMERA || object == rd16(leader_object)) {
        return ScrollFollowObject(a, object);
    }
    return same;
}

/* Steps over the command's one operand and itself, and reads on. */
static u16 next_after_operand(u16 object)
{
    (void)ObjectScriptStep(object);
    return ObjectScriptNext(object);
}

/* Sets the event bit the operand names, in one of the groups of 256 bits. */
static u16 set_event_bit(u32 group, u16 a, u16 object)
{
    struct r_a16_x16_y16 bit = FieldSplitFlagNumber(W(HI(a), command_byte(1)));
    u8 bits = rd8(group + bit.y);

    wr8(group + bit.y, bits | rd8(bit_table + bit.x));
    return next_after_operand(object);
}

static u16 clear_event_bit(u32 group, u16 a, u16 object)
{
    struct r_a16_x16_y16 bit = FieldSplitFlagNumber(W(HI(a), command_byte(1)));
    u8 bits = rd8(group + bit.y);

    wr8(group + bit.y, bits & rd8(bit_clear_table + bit.x));
    return next_after_operand(object);
}

/* After an object was put somewhere: its tile and its layer for the ground there. */
static void settle(u16 object)
{
    ObjectPriorityFromTile(ObjectFindTile(object), object);
}

/*
 * @routine C0:7969 ObjectCmdSetEventBit0
 * WHAT IT DOES: Script command $E1: sets one of the event bits $000 to $0FF.
 * HOW: The byte after the command is the bit's number, counted from $1E80.
 * WAITS: no.
 * Entry: A, whose high byte is 0, and the object. Exit: A.
 */
u16 ObjectCmdSetEventBit0(u16 a, u16 object)
{
    return set_event_bit(event_flags, a, object);
}

/*
 * @routine C0:7983 ObjectCmdSetEventBit1
 * WHAT IT DOES: Script command $E2: sets one of the event bits $100 to $1FF.
 * HOW: The byte after the command is the bit's number, counted from $1EA0.
 * WAITS: no.
 * Entry: A, whose high byte is 0, and the object. Exit: A.
 */
u16 ObjectCmdSetEventBit1(u16 a, u16 object)
{
    return set_event_bit(event_flags + 32, a, object);
}

/*
 * @routine C0:799D ObjectCmdSetEventBit2
 * WHAT IT DOES: Script command $E3: sets one of the event bits $200 to $2FF.
 * HOW: The byte after the command is the bit's number, counted from $1EC0.
 * WAITS: no.
 * Entry: A, whose high byte is 0, and the object. Exit: A.
 */
u16 ObjectCmdSetEventBit2(u16 a, u16 object)
{
    return set_event_bit(event_flags + 64, a, object);
}

/*
 * @routine C0:79B7 ObjectCmdClearEventBit0
 * WHAT IT DOES: Script command $E4: clears one of the event bits $000 to $0FF.
 * HOW: The byte after the command is the bit's number, counted from $1E80.
 * WAITS: no.
 * Entry: A, whose high byte is 0, and the object. Exit: A.
 */
u16 ObjectCmdClearEventBit0(u16 a, u16 object)
{
    return clear_event_bit(event_flags, a, object);
}

/*
 * @routine C0:79D1 ObjectCmdClearEventBit1
 * WHAT IT DOES: Script command $E5: clears one of the event bits $100 to $1FF.
 * HOW: The byte after the command is the bit's number, counted from $1EA0.
 * WAITS: no.
 * Entry: A, whose high byte is 0, and the object. Exit: A.
 */
u16 ObjectCmdClearEventBit1(u16 a, u16 object)
{
    return clear_event_bit(event_flags + 32, a, object);
}

/*
 * @routine C0:79EB ObjectCmdClearEventBit2
 * WHAT IT DOES: Script command $E6: clears one of the event bits $200 to $2FF.
 * HOW: The byte after the command is the bit's number, counted from $1EC0.
 * WAITS: no.
 * Entry: A, whose high byte is 0, and the object. Exit: A.
 */
u16 ObjectCmdClearEventBit2(u16 a, u16 object)
{
    return clear_event_bit(event_flags + 64, a, object);
}

/*
 * @routine C0:7A1E ObjectCmdPutAt
 * WHAT IT DOES: Script command $D5: puts the object on a tile at once.
 * HOW: The two bytes after the command are the tile across and down; times sixteen they are
 * the place in dots. The old mark in the map of who stands where is taken off, the parts
 * under a dot are cleared, and the layer is set for the new ground. Ends the turn.
 * WAITS: no.
 * Entry: A, whose high byte is 0, and the object, also at $DA. Exit: A.
 */
u16 ObjectCmdPutAt(u16 a, u16 object)
{
    u8 down;

    wr8(object_on_tile + rd16(object_tile_x + object), NOBODY);
    wr16(field_scratch_3, (u16)(W(HI(a), command_byte(1)) << 4));
    down = command_byte(2);
    object = rd16(current_object);
    wr16(object_y + object, (u16)(down << 4));
    wr16(object_x + object, rd16(field_scratch_3));
    wr8(object_y_part + object, 0);
    wr8(object_x_part + object, 0);
    settle(object);
    (void)ObjectScriptStep(object);
    (void)ObjectScriptStep(object);
    return ObjectHandleNext(ObjectScriptStep(object));
}

/*
 * @routine C0:7A65 ObjectCmdPutAtParty
 * WHAT IT DOES: Script command $D7: puts the object where the party's first object is.
 * HOW: As ObjectCmdPutAt, with the place copied. Ends the turn.
 * WAITS: no.
 * Entry: the object. Exit: A.
 */
u16 ObjectCmdPutAtParty(u16 object)
{
    u16 first;

    wr8(object_on_tile + rd16(object_tile_x + object), NOBODY);
    first = rd16(leader_object);
    wr16(object_x + object, rd16(object_x + first));
    wr16(object_y + object, rd16(object_y + first));
    wr8(object_y_part + object, 0);
    wr8(object_x_part + object, 0);
    settle(object);
    return ObjectHandleNext(ObjectScriptStep(object));
}

/*
 * @routine C0:7A94 ObjectCmdJumpLow
 * WHAT IT DOES: Script command $DC: starts a low jump.
 * HOW: Sets the jump's count at $0887 to $0F.
 * WAITS: no.
 * Entry: the object. Exit: A.
 */
u16 ObjectCmdJumpLow(u16 object)
{
    wr8(object_jump_count + object, 0x0F);
    return ObjectScriptNext(object);
}

/*
 * @routine C0:7A9C ObjectCmdJumpHigh
 * WHAT IT DOES: Script command $DD: starts a high jump.
 * HOW: Sets the jump's count at $0887 to $5F.
 * WAITS: no.
 * Entry: the object. Exit: A.
 */
u16 ObjectCmdJumpHigh(u16 object)
{
    wr8(object_jump_count + object, 0x5F);
    return ObjectScriptNext(object);
}

/*
 * @routine C0:7AA4 ObjectCmdWait
 * WHAT IT DOES: Script command $E0: the object stands for a number of its turns.
 * HOW: Stops the object, and the screen with it, and puts the byte after the command in
 * $0882. The script moves past the command; the turn ends. If the camera waits while
 * the screen follows the party, the wait and the step go to the party's first object.
 * WAITS: no.
 * Entry: the object. Exit: A.
 */
u16 ObjectCmdWait(u16 object)
{
    wr16(object_speed_x + object, 0);
    wr16(object_speed_y + object, 0);
    object = take_screen_along(0, object).y;
    wr8(object_wait + object, command_byte(1));
    (void)ObjectScriptStep(object);
    return ObjectHandleNext(ObjectScriptStep(object));
}

/*
 * @routine C0:7ACF ObjectCmdStartEvent
 * WHAT IT DOES: Script command $F9: starts an event.
 * HOW: The three bytes after the command are its offset from CA:0000. If a touch is noted or an
 * event runs, nothing happens and the same command comes up again next turn. Ends the turn.
 * WAITS: no.
 * Entry: A, whose high byte is 0, and the object. Exit: A.
 */
u16 ObjectCmdStartEvent(u16 a, u16 object)
{
    u8 value = rd8(touch_state);

    if (value != 0 || rd16(event_pointer) != 0) {
        return ObjectHandleNext(W(HI(a), value));
    }
    value = rd8(event_pointer + 2);
    if (value != EVENT_BANK) {
        return ObjectHandleNext(W(HI(a), value));
    }
    wr8(event_pointer, command_byte(1));
    wr8(event_pointer + 1, command_byte(2));
    wr8(event_pointer + 2, (u8)(command_byte(3) + EVENT_BANK));
    wr16(event_stack_depth, 3);
    (void)ObjectScriptStep(object);
    (void)ObjectScriptStep(object);
    (void)ObjectScriptStep(object);
    return ObjectHandleNext(ObjectScriptStep(object));
}

/*
 * @routine C0:7B0C ObjectCmdMaybeJumpBack
 * WHAT IT DOES: Script command $FA: jumps back in the script half of the time.
 * HOW: A random number of $80 or more jumps, any other steps over the operand.
 * WAITS: no.
 * Entry: A, whose high byte is 0, and the object, also at $DA. Exit: A.
 */
u16 ObjectCmdMaybeJumpBack(u16 a, u16 object)
{
    u8 random = FieldRandom(a);

    if (random >= 0x80) {
        return ObjectCmdJumpBack(W(HI(a), random));
    }
    return next_after_operand(object);
}

/*
 * @routine C0:7B19 ObjectCmdMaybeJumpAhead
 * WHAT IT DOES: Script command $FB: jumps ahead in the script half of the time.
 * HOW: A random number of $80 or more jumps, any other steps over the operand.
 * WAITS: no.
 * Entry: A, whose high byte is 0, and the object, also at $DA. Exit: A.
 */
u16 ObjectCmdMaybeJumpAhead(u16 a, u16 object)
{
    u8 random = FieldRandom(a);

    if (random >= 0x80) {
        return ObjectCmdJumpAhead(W(HI(a), random));
    }
    return next_after_operand(object);
}

/*
 * @routine C0:7B26 ObjectCmdJumpBack
 * WHAT IT DOES: Script command $FC: jumps back in the script.
 * HOW: Takes the byte after the command from the 24-bit place of the command itself, and
 * reads on there in the same turn.
 * WAITS: no.
 * Entry: A, of which only the high byte lives on; the object at $DA. Exit: A.
 */
u16 ObjectCmdJumpBack(u16 a)
{
    bool carry = true;
    u16 object;
    u8 part;

    wr8(field_scratch_1, command_byte(1));
    object = rd16(current_object);
    part = rd8(object_script + object);
    wr8(object_script + object, sub8(part, rd8(field_scratch_1), &carry));
    wr8(object_script + 1 + object, sub8(rd8(object_script + 1 + object), 0, &carry));
    part = sub8(rd8(object_script + 2 + object), 0, &carry);
    wr8(object_script + 2 + object, part);
    return ObjectMoveScript(W(HI(a), part), object);
}

/*
 * @routine C0:7B4B ObjectCmdJumpAhead
 * WHAT IT DOES: Script command $FD: jumps ahead in the script.
 * HOW: Adds the byte after the command to the 24-bit place of the command itself, and
 * reads on there in the same turn.
 * WAITS: no.
 * Entry: A, of which only the high byte lives on; the object at $DA. Exit: A.
 */
u16 ObjectCmdJumpAhead(u16 a)
{
    bool carry = false;
    u16 object;
    u8 part;

    wr8(field_scratch_1, command_byte(1));
    object = rd16(current_object);
    part = rd8(object_script + object);
    wr8(object_script + object, add8(part, rd8(field_scratch_1), &carry));
    wr8(object_script + 1 + object, add8(rd8(object_script + 1 + object), 0, &carry));
    part = add8(rd8(object_script + 2 + object), 0, &carry);
    wr8(object_script + 2 + object, part);
    return ObjectMoveScript(W(HI(a), part), object);
}

/*
 * @routine C0:7B70 ObjectCmdEnd
 * WHAT IT DOES: Script command $FF: ends the script.
 * HOW: Clears the object's place in its script and its way of moving, and stops it, and the
 * screen with it. Ends the turn.
 * WAITS: no.
 * Entry: the object. Exit: A.
 */
u16 ObjectCmdEnd(u16 object)
{
    wr8(object_script + 2 + object, 0);
    clear8(object_movement + object, 0x0F);
    wr16(object_speed_x + object, 0);
    wr16(object_speed_y + object, 0);
    wr16(object_script + object, 0);
    return ObjectHandleNext(take_screen_along(0, object).a);
}
