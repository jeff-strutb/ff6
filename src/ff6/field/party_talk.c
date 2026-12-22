/* The party speaking to, or examining, whatever stands before it. */
#include "ff6.h"

enum {
    BUTTON_A = 0x80,

    MOVES_BY = 0x0F, /* $087C: what moves an object */
    MOVED_BY_PLAYER = 2,
    MOVED_BY_EVENT = 4,
    KEEPS_FACING = 0x20,
    CANNOT_BE_SPOKEN_TO = 0x40,

    IMPASSABLE = 0xF7, /* a tile's properties, whole */
    COUNTER = 7,       /* and in its low three bits */

    NO_OBJECT = 0x80,
    OBJECT_BYTES = 41,

    EVENT_BANK = 0xCA,
};

/*
 * Whether the party can speak to an object from the ground it stands on.
 * Both have a level: 1 upper, 2 lower, 3 either, and 4 added for a bridge.
 */
static bool levels_meet(u16 object)
{
    switch (rd8(leader_tile_floors) & 7) {
    case 1:
        return (rd8(object_level + object) & 7) != 2;
    case 2:
        return (rd8(object_level + object) & 2) != 0;
    case 3:
        return (rd8(object_level + object) & 4) == 0;
    default: {
        u8 level = rd8(party_level);
        if (level == rd8(object_level + object)) {
            return true;
        }
        return level == 1 && (rd8(object_level + object) & 4) != 0;
    }
    }
}

/*
 * @routine C0:46F4 FieldPartyTalk
 * WHAT IT DOES: If button A was just pressed and the party is free to act,
 * starts the event of the person or thing on the tile in front of it, also
 * from the far side of a counter.
 * HOW: Free to act means: the screen is fully bright, no map change or menu
 * is due, no event is running, the player moves the party and no dialogue
 * window is up. The object map at $2000 has each tile's object number times 2;
 * the hardware's division of the party's offset by 41, started early, gives
 * the party's own, which does not count. If nobody is there, or their levels
 * do not meet, and the tile has a counter's properties, the tile beyond it is
 * looked at, without a look at levels. The object found turns towards the
 * party, unless it keeps its facing, and its old facing is kept in two bits
 * of $0868. Then the event pointer is set to its script, for the
 * event code to start, and both are handed over to the event.
 * An original slip: when an object was found but its level did not
 * meet, the step over the counter goes the way that object faces, not the way
 * the party does.
 * WAITS: no.
 * Entry: a, only its high byte counts; it is 0. Exit: A as the path taken
 * leaves it.
 */
u16 FieldPartyTalk(u16 a)
{
    enum { FULL_BRIGHTNESS = 0xF0, NO_EVENT = 0x0000, OPPOSITE = 2 };

    u8 high = HI(a);

    u8 v = rd8(fade_brightness);
    if (v != FULL_BRIGHTNESS) {
        return W(high, v);
    }
    v = rd8(field_menu_wanted);
    if (v != 0) {
        return W(high, v);
    }
    v = rd8(map_wanted);
    if (v != 0) {
        return W(high, v);
    }
    u16 party = rd16(leader_object);
    wr16(WRDIVL, party);
    wr8(WRDIVB, OBJECT_BYTES);
    if (rd16(event_pointer) != NO_EVENT) {
        return W(high, OBJECT_BYTES);
    }
    v = rd8(event_pointer + 2);
    if (v != EVENT_BANK) {
        return W(high, v);
    }
    v = rd8(object_movement + party) & MOVES_BY;
    if (v != MOVED_BY_PLAYER) {
        return W(high, v);
    }
    v = rd8(dialog_window_state);
    if (v != 0) {
        return W(high, v);
    }
    v = rd8(pad_pressed_low);
    if ((v & BUTTON_A) == 0) {
        return W(high, v);
    }

    /* The tile in front goes to $1E. */
    v = (u8)(rd8(object_facing + party) + 1);
    high = HI(ObjectTileAhead(W(high, v), party));
    u8 slot = rd8(object_on_tile + rd16(field_scratch_3));
    u16 number = 0;       /* the object's number, times 2 */
    u16 facing_from = party;
    bool found = false;
    if ((slot & NO_OBJECT) == 0 && slot >> 1 != rd8(RDDIVL)) {
        number = W(high, slot & 0xFE);
        u16 object = rd16(object_offsets + number);
        if ((rd8(object_movement + object) & CANNOT_BE_SPOKEN_TO) != 0) {
            return W(high, CANNOT_BE_SPOKEN_TO);
        }
        found = levels_meet(object);
        facing_from = object;
    }

    if (!found) {
        u8 tile = rd8(layer1_layout + rd16(field_scratch_3));
        u8 properties = rd8(tile_floors + W(high, tile));
        if (properties == IMPASSABLE) {
            return W(high, properties);
        }
        if ((properties & 7) != COUNTER) {
            return W(high, properties & 7);
        }
        u16 facing = W(high, rd8(object_facing + facing_from));
        u8 column = rd8(field_scratch_3);
        column = (u8)(column + rd8(counter_step_x + facing));
        wr8(field_scratch_3, column & rd8(layer1_mask_x));
        u8 row = rd8(field_scratch_3 + 1);
        row = (u8)(row + rd8(counter_step_y + facing));
        wr8(field_scratch_3 + 1, row & rd8(layer1_mask_y));
        slot = rd8(object_on_tile + rd16(field_scratch_3));
        if ((slot & NO_OBJECT) != 0) {
            return W(high, slot);
        }
        number = W(high, slot);
    }

    u16 object = rd16(object_offsets + number);
    v = rd8(object_movement + object) & MOVES_BY;
    if (v == MOVED_BY_EVENT) {
        return W(high, v);
    }
    wr8(object_movement_kept + object, v);

    party = rd16(current_object);
    wr8(field_scratch_1, (u8)(rd8(object_facing + party) + OPPOSITE) & 3);
    object = rd16(object_offsets + number);
    wr8(field_scratch_1 + 1, (u8)(rd8(object_facing + object) << 3));
    v = rd8(object_look + object) & 0xE7;
    wr8(object_look + object, v | rd8(field_scratch_1 + 1));
    if ((rd8(object_movement + object) & KEEPS_FACING) == 0) {
        u8 facing = rd8(field_scratch_1);
        wr8(object_facing + object, facing);
        wr8(object_pose + object, rd8(standing_pictures + W(high, facing)));
    }
    wr8(object_movement + object, (rd8(object_movement + object) & 0xF0) | MOVED_BY_EVENT);

    v = rd8(object_event + object);
    wr8(event_pointer, v);
    wr8(event_stack_begin, v);
    v = rd8(object_event + 1 + object);
    wr8(event_pointer + 1, v);
    wr8(event_stack_begin + 1, v);
    v = (u8)(rd8(object_event + 2 + object) + EVENT_BANK);
    wr8(event_pointer + 2, v);
    wr8(event_stack_begin + 2, v);
    wr16(event_stack_return, NO_EVENT);
    wr8(event_stack_return + 2, EVENT_BANK);
    wr8(event_stack_repeats + 3, 1);
    wr16(event_stack_depth, 3);

    party = rd16(current_object);
    wr8(object_movement_kept + party, rd8(object_movement + party));
    wr8(object_movement + party, MOVED_BY_EVENT);
    return MapNameCloseWindow(W(high, MOVED_BY_EVENT));
}
