/* The scripts that move map objects: reading a command, and walking what it asks for. */
#include "ff6.h"

enum { OBJECT_SIZE = 0x29, CAMERA = 0x07B0 };

/* Commands by their first byte. Under $80 it is a picture to show. */
enum {
    CMD_WALK = 0x80,     /* bits 0-1 direction, bits 2-4 tiles less one */
    CMD_DIAGONAL = 0xA0, /* one step aslant, twelve ways */
    CMD_WALK_END = 0xB0,
    CMD_SPEED = 0xC0,
    CMD_OTHER = 0xC6     /* from here on through a table of routines */
};

/* The object stops, wherever it was going. */
static void stand_still(u16 object)
{
    wr16(object_speed_x + object, 0);
    wr16(object_speed_y + object, 0);
}

/* True for objects that do not take up the tile they stand on. */
static bool takes_no_tile(u16 object)
{
    if (rd8(object_movement + object) & 0x80) {
        return true;
    }
    if ((rd8(object_look + object) & 0xE0) == 0x80) {
        return true;
    }
    return (rd8(object_draw_flags + object) & 0xC0) != 0;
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

/* One tile of a walk that is under way. */
static u16 walk_on(u16 a, u16 object, u8 direction)
{
    struct r_a16_y16 after;
    u8 left;

    a = W(HI(a), direction);
    if (object != CAMERA) {
        wr8(step_direction, direction);
        if (direction < 5) {
            u16 ahead;
            u8 status;

            a = ObjectTileAhead(a, object);
            ahead = rd16(field_scratch_3);
            status = rd8(object_movement + object);
            if (!(status & 0x80)) {
                if (!(status & 0x10) && !(rd8(object_on_tile + ahead) & 0x80)) {
                    stand_still(object);
                    return ObjectHandleNext(take_screen_along(0, object).a);
                }
                wr16(WRDIVL, object);
                wr8(WRDIVB, OBJECT_SIZE);
                if (!takes_no_tile(object)) {
                    wr8(object_on_tile + ahead, (u8)(rd8(RDDIVL) << 1));
                    ObjectLowerLayer(rd8(layer1_layout + ahead), object);
                }
            }
        }
    }
    a = ObjectSetSpeed(a, object);
    after = take_screen_along(a, object);
    left = (u8)(rd8(object_steps_left + after.y) - 1);
    wr8(object_steps_left + after.y, left);
    return ObjectHandleNext(W(HI(after.a), left));
}

/*
 * @routine C0:76E9 ObjectMoveScript
 * WHAT IT DOES: The turn of an object that a script moves: it waits, walks on, or carries
 * out the script's next command.
 * HOW: A wait at $0882 is counted down. A walk with tiles left at $0886 goes one tile further:
 * straight steps (directions 1 to 4) need the tile ahead empty, or the object stands and tries
 * again next time; bit 4 of $087C walks through others, bit 7 leaves the marks of who stands
 * where alone too. The camera and slanting steps look at nothing. Otherwise the command at the
 * object's own 24-bit place ($0883) is read, with a copy of the place at $2A: a picture number,
 * a walk of 1 to 8 tiles, a slanting step, a speed, or one of the commands $C6 to $FF through
 * the table at C0:7807. The tables end with direction 16, so $AC to $AF would read past them,
 * and $B0 to $BF would set nonsense speeds. After a step in which the screen followed the
 * party's first object, the tiles left are counted for that object, even if it was the camera
 * that walked.
 * WAITS: no.
 * Entry: A, of which only the high byte lives on, and the object. Exit: A.
 */
u16 ObjectMoveScript(u16 a, u16 object)
{
    u8 command, value;

    value = rd8(object_wait + object);
    if (value != 0) {
        value--;
        wr8(object_wait + object, value);
        return ObjectHandleNext(W(HI(a), value));
    }
    if (rd8(object_steps_left + object) != 0) {
        value = rd8(object_direction + object);
        if (value != 0) {
            return walk_on(a, object, value);
        }
    }

    wr16(field_scratch_pointer, rd16(object_script + object));
    wr8(field_scratch_pointer + 2, rd8(object_script + 2 + object));
    command = rd8(rd24(field_scratch_pointer));

    if (command < CMD_WALK) {
        wr8(object_pose + object, command);
        return ObjectScriptNext(object);
    }
    if (command < CMD_DIAGONAL) {
        value = command - CMD_WALK;
        wr8(field_scratch_1, value);
        value &= 3;
        wr8(object_facing + object, value);
        wr8(object_direction + object, (u8)(value + 1));
        wr8(object_steps_left + object, (u8)((rd8(field_scratch_1) >> 2) + 1));
        return ObjectMoveScript(ObjectScriptStep(object), object);
    }
    if (command < CMD_WALK_END) {
        /* Directions 5 to 16; the facing for each comes from a table. */
        value = command - (CMD_DIAGONAL - 4);
        wr8(field_scratch_1, value);
        wr8(object_direction + object, (u8)(value + 1));
        value = rd8(field_scratch_1);
        wr8(object_facing + object, rd8(direction_facing + value));
        wr8(object_steps_left + object, 1);
        return ObjectMoveScript(ObjectScriptStep(object), object);
    }
    if (command < CMD_OTHER) {
        wr8(object_speed + object, (u8)(command - CMD_SPEED));
        return ObjectScriptNext(object);
    }
    value = (u8)((command - CMD_OTHER) << 1);
    wr16(field_scratch_pointer_2, rd16(object_command_table + value));
    return ObjectCommandJump(rd16(field_scratch_pointer_2), 0, object);
}

/*
 * @routine C0:7801 ObjectScriptNext
 * WHAT IT DOES: Goes on to the script's next command in the same turn.
 * HOW: Steps the object's place in its script by one byte and reads on.
 * WAITS: no.
 * Entry: the object. Exit: A.
 */
u16 ObjectScriptNext(u16 object)
{
    return ObjectMoveScript(ObjectScriptStep(object), object);
}

/*
 * @routine C0:7B9A ObjectScriptStep
 * WHAT IT DOES: Moves an object's place in its script one byte on.
 * HOW: A 24-bit count at $0883.
 * WAITS: no.
 * Entry: the object. Exit: A is the bank of the place.
 */
u16 ObjectScriptStep(u16 object)
{
    bool carry = false;
    u16 place = add16(rd16(object_script + object), 1, &carry);
    u8 bank;

    wr16(object_script + object, place);
    bank = add8(rd8(object_script + 2 + object), 0, &carry);
    wr8(object_script + 2 + object, bank);
    return bank;
}
