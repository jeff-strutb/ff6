/* Each frame's round of the map objects: who may start a new step, and by what way of moving. */
#include "ff6.h"

enum {
    OBJECT_SIZE = 0x29,
    CAMERA = 0x07B0,
    NOBODY = 0xFF, /* a tile where no object stands */
    EVENT_BANK = 0xCA,
    OBJECTS_A_FRAME = 6
};

/* The low half of an object's $087C: its way of moving. */
enum { MODE_BITS = 0x0F, MODE_NONE = 0, MODE_SCRIPT = 1, MODE_PLAYER = 2, MODE_RANDOM = 3, MODE_HELD = 4 };

/* Zero if the object stands exactly on a tile, else the first part of its place that says it does not. */
static u8 off_tile(u16 object)
{
    u8 part = rd8(object_x_part + object);

    if (part == 0) {
        part = rd8(object_x + object) & 0x0F;
    }
    if (part == 0) {
        part = rd8(object_y_part + object);
    }
    if (part == 0) {
        part = rd8(object_y + object) & 0x0F;
    }
    return part;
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

/* Marks the object's tile with its doubled number, which the divider still holds undoubled. */
static void take_tile(u16 object)
{
    u16 tile = rd16(object_tile_x + object);

    wr8(object_on_tile + tile, (u8)(rd8(RDDIVL) << 1));
}

/* Its place among the layers, and whether somebody touches it. The object may change. */
static u16 layer_and_touch(u16 object)
{
    ObjectRaiseLayer(0, object);
    return ObjectCheckTouched(0, object).y;
}

/* Puts a new way of moving into $087C and leaves its high half alone. */
static u8 set_mode(u16 object, u8 mode)
{
    u8 status;

    wr8(field_scratch_1, mode);
    status = rd8(object_movement + object) & (u8)~MODE_BITS;
    status |= rd8(field_scratch_1);
    wr8(object_movement + object, status);
    return status;
}

/*
 * @routine C0:7578 ObjectMoveSome
 * WHAT IT DOES: Handles the moves of six objects of the list; four frames go round it all.
 * HOW: The frame count's low two bits pick the start from a table (0, 12, 24 or 36, as the
 * list has words), then the round begins.
 * WAITS: no.
 * Entry: A, whose high byte is part of the table's index (0 in the game). Exit: A.
 */
u16 ObjectMoveSome(u16 a)
{
    u8 quarter = rd8(object_frame_count) & 3;

    wr8(object_list_place, rd8(object_quarter_starts + W(HI(a), quarter)));
    wr8(object_list_left, OBJECTS_A_FRAME);
    return ObjectHandleOne();
}

/*
 * @routine C0:7587 ObjectHandleOne
 * WHAT IT DOES: Lets one object of the list start its next step, if it has finished the last.
 * HOW: Skips what lies past the list's end and objects between two tiles. Then the map of
 * who stands where is put right: its own mark is taken off, its tile worked out anew, the
 * height of the ground noted, and the mark set again. Hidden objects set none, and neither
 * does the first object under the player's control while $B8 bit 2 is set and $B2 is 2.
 * Its number is its offset divided by $29. Objects that take up no tile leave all that out.
 * Then its way of moving decides: script, player, random or held; the party's first object
 * with any other way is treated as held. When a character was found touching the object,
 * the rest is done for that character in its place.
 * WAITS: no.
 * Entry: the place in the list at $DC. Exit: A.
 */
u16 ObjectHandleOne(void)
{
    u8 place = rd8(object_list_place);
    u16 object = rd16(leader_object + place);
    u8 value;

    wr16(current_object, object);
    if (place >= rd8(object_list_length)) {
        return ObjectHandleNext(place);
    }
    value = off_tile(object);
    if (value != 0) {
        return ObjectHandleNext(value);
    }

    if (takes_no_tile(object)) {
        object = layer_and_touch(object);
    } else if (object != CAMERA) {
        u16 tile = rd16(object_tile_x + object);

        wr16(WRDIVL, object);
        wr8(WRDIVB, OBJECT_SIZE);
        value = (u8)(rd8(RDDIVL) << 1);
        if (value == rd8(object_on_tile + tile)) {
            wr8(object_on_tile + tile, NOBODY);
        }
        if (rd8(object_flags + object) & 0x80) {
            u8 kind;

            (void)ObjectFindTile(object);
            tile = rd16(object_tile_x + object);
            kind = rd8(layer1_layout + tile);
            wr8(object_level + object, rd8(tile_floors + kind) & 3);
            if (rd8(object_list_place) == 0 && (rd8(object_movement + object) & MODE_BITS) == MODE_PLAYER) {
                if (!(rd8(leader_tile_floors) & 0x04) || rd8(party_level) != 2) {
                    take_tile(object);
                }
            } else {
                take_tile(object);
                object = layer_and_touch(object);
            }
        }
    }

    value = rd8(object_movement + object) & MODE_BITS;
    switch (value) {
    case MODE_SCRIPT:
        return ObjectMoveScript(0, object);
    case MODE_PLAYER:
        return ObjectMovePlayer(0);
    case MODE_RANDOM:
        return ObjectMoveRandom(0, object);
    case MODE_HELD:
        return ObjectMoveHeld(object);
    default:
        if (object == rd16(leader_object)) {
            return ObjectMoveHeld(object);
        }
        return ObjectHandleNext((u8)(value - MODE_HELD));
    }
}

/*
 * @routine C0:7656 ObjectHandleNext
 * WHAT IT DOES: Goes on to the next object of this frame's six.
 * HOW: Steps the place in the list and counts down; after the last one the round is over.
 * WAITS: no.
 * Entry: A, handed on. Exit: A.
 */
u16 ObjectHandleNext(u16 a)
{
    inc8(object_list_place);
    inc8(object_list_place);
    if (dec8(object_list_left) != 0) {
        return ObjectHandleOne();
    }
    return a;
}

/*
 * @routine C0:7662 ObjectMoveRandom
 * WHAT IT DOES: The turn of an object that wanders about.
 * HOW: One try at a random step, then the next object.
 * WAITS: no.
 * Entry: A and the object. Exit: A.
 */
u16 ObjectMoveRandom(u16 a, u16 object)
{
    return ObjectHandleNext(ObjectWanderStep(a, object));
}

/*
 * @routine C0:7667 ObjectMoveHeld
 * WHAT IT DOES: The turn of an object that is held still: it stops, and once no event runs
 * any more it gets its own way of moving back.
 * HOW: Speed zero. If the event place is CA:0000 again, the way kept at $087D returns;
 * but the first object of the active party always goes under the player's control, and any
 * other object that was under it gets none. An object that comes back to its own way turns
 * as it stood before the event, by the direction kept in bits 3 and 4 of $0868, unless
 * bit 5 of $087C forbids it.
 * WAITS: no.
 * Entry: the object. Exit: A.
 */
u16 ObjectMoveHeld(u16 object)
{
    u8 value;

    wr16(object_speed_x + object, 0);
    wr16(object_speed_y + object, 0);
    value = rd8(event_pointer);
    if (value != 0) {
        return ObjectHandleNext(value);
    }
    value = rd8(event_pointer + 1);
    if (value != 0) {
        return ObjectHandleNext(value);
    }
    value = rd8(event_pointer + 2);
    if (value != EVENT_BANK) {
        return ObjectHandleNext(value);
    }

    (void)rd8(object_movement_kept + object);
    if (object == rd16(leader_object)) {
        value = rd8(object_flags + object) & 0x07;
        if (value == rd8(party_number)) {
            return ObjectHandleNext(set_mode(object, MODE_PLAYER));
        }
    }
    value = rd8(object_movement_kept + object) & MODE_BITS;
    if (value == MODE_PLAYER) {
        return ObjectHandleNext(set_mode(object, MODE_NONE));
    }
    (void)set_mode(object, value);
    value = rd8(object_movement + object) & 0x20;
    if (value == 0) {
        u8 direction = (rd8(object_look + object) & 0x18) >> 3;

        wr8(object_facing + object, direction);
        value = rd8(standing_pictures + direction);
        wr8(object_pose + object, value);
    }
    return ObjectHandleNext(value);
}

/*
 * @routine C0:76DE ObjectMovePlayer
 * WHAT IT DOES: The turn of the object under the player's control.
 * HOW: Hands over to the walking code, unless the top bit of $1EB9 takes control away.
 * WAITS: no.
 * Entry: A, of which only the high byte lives on. Exit: A.
 */
u16 ObjectMovePlayer(u16 a)
{
    u8 flags = rd8(event_flags + 57);

    if (flags & 0x80) {
        return ObjectHandleNext(W(HI(a), flags));
    }
    return ObjectHandleNext(FieldPartyControl());
}

/* Whether a kind of ground can be stepped on from the height the object is at. */
static bool same_height(u16 object, u8 kind)
{
    u8 ground;

    if (rd8(object_level + object) != 1) {
        return (rd8(tile_floors + kind) & 0x07) == 2;
    }
    ground = rd8(tile_floors + kind) & 0x07;
    if (ground == 1) {
        return true;
    }
    ground = rd8(tile_floors + kind) & 0x07;
    return ground == 4;
}

static u16 stay(u16 object)
{
    wr8(object_speed_x + object, 0);
    wr8(object_speed_x + 1 + object, 0);
    wr8(object_speed_y + object, 0);
    wr8(object_speed_y + 1 + object, 0);
    return 0;
}

/*
 * @routine C0:7BB1 ObjectWanderStep
 * WHAT IT DOES: Tries one step in a random direction; if the way is not free the object stands.
 * HOW: The step needs an empty tile ahead, a kind of ground with bit 7 of its second byte
 * set, and the right height: from height 1 onto kinds 1 and 4, from others onto kind 2
 * alone. The tile ahead is taken at once, by the object's doubled number (its offset
 * divided by $29), then direction, facing and speed are set.
 * WAITS: no.
 * Entry: A, of which only the high byte lives on, and the object. Exit: A.
 */
u16 ObjectWanderStep(u16 a, u16 object)
{
    u8 direction = (u8)((FieldRandom(a) & 3) + 1);
    u8 kind, number;
    u16 ahead;

    wr8(step_direction, direction);
    (void)ObjectTileAhead(W(HI(a), direction), object);
    ahead = rd16(field_scratch_3);
    if (!(rd8(object_on_tile + ahead) & 0x80)) {
        return stay(object);
    }
    kind = rd8(layer1_layout + ahead);
    if (!(rd8(tile_exits + kind) & 0x80) || !same_height(object, kind)) {
        return stay(object);
    }

    ObjectLowerLayer(kind, object);
    wr16(WRDIVL, object);
    wr8(WRDIVB, OBJECT_SIZE);
    number = (u8)(rd8(RDDIVL) << 1);
    ahead = rd16(field_scratch_3);
    wr8(object_on_tile + ahead, number);
    direction = rd8(step_direction);
    wr8(object_direction + object, direction);
    direction--;
    wr8(object_facing + object, direction);
    return ObjectSetSpeed(direction, object);
}
