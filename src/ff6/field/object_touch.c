/* Map objects that start their event when a character stands next to them. */
#include "ff6.h"

enum {
    CHARACTER_OBJECTS_END = 0x0290,
    NO_OBJECT = 0x07D9,
    CHARACTERS_TWICE = 0x20,
    EVENT_BANK = 0xCA,
    ACTS_ON_TOUCH = 0x40,
    MODE_BITS = 0x0F,
    MODE_HELD = 4, /* the way of moving while an event has the object stand still */
    TILES_PAGE = 0x20, /* the map of who stands where is at $7E:2000 */
    FULL_SPEED = 0x0200
};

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

/* Turns the object: its direction (up, right, down, left) and the standing picture for it. */
static void face(u16 object, u8 direction)
{
    wr8(object_facing + object, direction);
    wr8(object_pose + object, rd8(standing_pictures + direction));
}

/* Has the object stand still for an event and keeps its own way of moving for afterwards. */
static void hold(u16 object)
{
    u8 mode = rd8(object_movement + object);

    wr8(object_movement_kept + object, mode);
    wr8(object_movement + object, (u8)((mode & ~MODE_BITS) | MODE_HELD));
}

/* The distance between two tile numbers; a negative one is counted at `negative`. */
static u8 distance(u8 to, u8 from, u32 negative)
{
    u8 way = (u8)(to - from);

    if (way & 0x80) {
        inc8(negative);
        way = (u8)((way ^ rd8(all_ones_word)) + 1);
    }
    return way;
}

/* The speed along the shorter way when the longer one goes at full speed. */
static u16 shorter_speed(u8 shorter, u32 longer)
{
    wr16(WRDIVL, (u16)(shorter << 9));
    wr8(WRDIVB, rd8(longer));
    return rd16(RDDIVL);
}

static void negate(u32 speed_at)
{
    u16 speed = rd16(speed_at);

    speed ^= rd16(all_ones_word);
    wr16(speed_at, (u16)(speed + 1));
}

/*
 * @routine C0:730E ObjectCheckTouched
 * WHAT IT DOES: For an object that acts when touched, looks whether a character stands on
 * one of the four tiles next to it, and if so notes both for its event to start.
 * HOW: Only when nothing else goes on: $59 clear, no event running (the event place is
 * still CA:0000), no map change, no touch noted yet; and only for objects that are not
 * characters. The four tiles (above, right, below, left) are looked up in the map of
 * who stands where at $7E:2000, through pointers built at $1E. A number under $20 is a
 * character. The object goes to $0562, the character to $0560, the side to $055F, and
 * $055E becomes 1.
 * WAITS: no.
 * Entry: A, of which only the high byte lives on, and the object. Exit: A, and the
 * object, which is the character's when one was found: the caller goes on with that one.
 */
struct r_a16_y16 ObjectCheckTouched(u16 a, u16 object)
{
    struct r_a16_y16 out = { a, object };
    u8 value, side, who;
    u16 character;

    value = rd8(field_menu_wanted);
    if (value != 0) {
        out.a = W(HI(a), value);
        return out;
    }
    value = rd8(object_movement + object) & ACTS_ON_TOUCH;
    out.a = W(HI(a), value);
    if (value == 0 || rd16(event_pointer) != 0) {
        return out;
    }
    value = rd8(event_pointer + 2);
    out.a = W(HI(a), value);
    if (value != EVENT_BANK) {
        return out;
    }
    value = rd8(map_wanted);
    out.a = W(HI(a), value);
    if (value != 0) {
        return out;
    }
    value = rd8(touch_state);
    out.a = W(HI(a), value);
    if (value != 0 || object < CHARACTER_OBJECTS_END) {
        return out;
    }

    value = rd8(object_tile_x + object);
    wr8(field_scratch_3, value);
    wr8(field_scratch_5, value);
    value++;
    wr8(field_scratch_4, value & rd8(layer1_mask_x));
    value = (u8)(rd8(field_scratch_3) - 1);
    wr8(field_scratch_6, value & rd8(layer1_mask_x));
    value = (u8)(rd8(object_tile_y + object) + TILES_PAGE);
    wr8(field_scratch_4 + 1, value);
    wr8(field_scratch_6 + 1, value);
    value = (u8)(rd8(object_tile_y + object) - 1);
    value &= rd8(layer1_mask_y);
    wr8(field_scratch_3 + 1, (u8)(value + TILES_PAGE));
    value = (u8)(rd8(object_tile_y + object) + 1);
    value &= rd8(layer1_mask_y);
    wr8(field_scratch_5 + 1, (u8)(value + TILES_PAGE));

    wr8(field_scratch_1 + 1, 0);
    for (side = 0;; side++) {
        who = rd8(AT(0x7E, rd16(field_scratch_3 + 2u * side)));
        if (who < CHARACTERS_TWICE) {
            break;
        }
        if (side == 3) {
            out.a = 0;
            return out;
        }
        inc8(field_scratch_1 + 1);
    }

    wr8(field_scratch_1, who);
    wr16(touch_object, object);
    character = rd16(object_offsets + rd8(field_scratch_1));
    wr16(touch_character, character);
    wr8(touch_side, rd8(field_scratch_1 + 1));
    wr8(touch_state, 1);
    out.a = 1;
    out.y = character;
    return out;
}

/*
 * @routine C0:73AC ObjectStartTouchEvent
 * WHAT IT DOES: Starts the event of an object that a character touched: the screen sets
 * off towards the character, the two turn to each other, and the object's event begins.
 * HOW: Waits, a frame at a time, until the party's first object stands exactly on a tile.
 * The way from the screen's middle to the character gives the scroll speeds of the three
 * layers: the longer way goes at $200, the shorter at the share of it that the ways have;
 * a way of under two tiles both across and down is left alone. The character faces
 * against the side it was found on, the object towards it. The character's party becomes
 * the active one (the old one is kept at $055D), both objects and the party's first one
 * are held still, and the event place is the object's own offset plus CA:0000.
 * WAITS: no.
 * Entry: A, of which only the high byte lives on. Exit: A.
 */
u16 ObjectStartTouchEvent(u16 a)
{
    u8 value, across, down, bank;
    u16 object, speed, zero;

    value = rd8(touch_state);
    if (value != 1) {
        return W(HI(a), value);
    }
    value = off_tile(rd16(leader_object));
    if (value != 0) {
        return W(HI(a), value);
    }

    wr8(touch_state, 2);
    object = rd16(touch_character);
    wr16(field_scratch_7, rd16(object_x + object) >> 4);
    wr16(field_scratch_8, rd16(object_y + object) >> 4);
    wr8(field_scratch_7 + 1, 0);
    wr8(field_scratch_8 + 1, 0);
    value = rd8(field_scratch_7);
    wr8(pan_target_x, value);
    wr8(field_scratch_7, distance(value, rd8(camera_tile_x), field_scratch_7 + 1));
    value = rd8(field_scratch_8);
    wr8(pan_target_y, value);
    down = distance(value, rd8(camera_tile_y), field_scratch_8 + 1);
    wr8(field_scratch_8, down);

    if (down >= 2 || rd8(field_scratch_7) >= 2) {
        down = rd8(field_scratch_8);
        across = rd8(field_scratch_7);
        if (down < across) {
            wr16(pan_speed_1_y, shorter_speed(down, field_scratch_7));
            wr16(pan_speed_1_x, FULL_SPEED);
        } else {
            across = rd8(field_scratch_7);
            wr16(pan_speed_1_x, shorter_speed(across, field_scratch_8));
            wr16(pan_speed_1_y, FULL_SPEED);
        }
        if (rd8(field_scratch_7 + 1) != 0) {
            negate(pan_speed_1_x);
        }
        if (rd8(field_scratch_8 + 1) != 0) {
            negate(pan_speed_1_y);
        }
        speed = rd16(pan_speed_1_x);
        wr16(pan_speed_2_x, speed);
        wr16(pan_speed_3_x, speed);
        speed = rd16(pan_speed_1_y);
        wr16(pan_speed_2_y, speed);
        wr16(pan_speed_3_y, speed);
        zero = rd16(zero_word);
        wr16(scroll_speed_1_x, zero);
        wr16(scroll_speed_1_y, zero);
        wr16(scroll_speed_2_x, zero);
        wr16(scroll_speed_2_y, zero);
        wr16(scroll_speed_3_x, zero);
        wr16(scroll_speed_3_y, zero);
    }

    /* The character: the direction it had is kept in its flags, then it turns. */
    wr8(field_scratch_1, (u8)(rd8(object_facing + object) << 3));
    value = rd8(object_look + object) & 0xE7;
    wr8(object_look + object, value | rd8(field_scratch_1));
    face(object, (rd8(touch_side) + 2) & 3);
    wr8(party_to_restore, rd8(party_number));
    wr8(party_number, rd8(object_flags + object) & 0x07);
    value = (u8)((rd8(object_movement + object) & ~MODE_BITS) | MODE_HELD);
    wr8(object_movement + object, value);
    wr8(object_movement_kept + object, value);
    wr16(party_objects + 2, NO_OBJECT);
    wr16(party_objects + 4, NO_OBJECT);
    wr16(party_objects + 6, NO_OBJECT);

    /* The object that was touched, and its event. */
    object = rd16(touch_object);
    wr8(object_wait + object, 0);
    face(object, rd8(touch_side));
    hold(object);
    value = rd8(object_event + object);
    wr8(event_pointer, value);
    wr8(event_stack_begin, value);
    value = rd8(object_event + 1 + object);
    wr8(event_pointer + 1, value);
    wr8(event_stack_begin + 1, value);
    bank = (u8)(rd8(object_event + 2 + object) + EVENT_BANK);
    wr8(event_pointer + 2, bank);
    wr8(event_stack_begin + 2, bank);
    wr16(event_stack_return, 0x0000);
    wr8(event_stack_return + 2, EVENT_BANK);
    wr8(event_stack_repeats + 3, 1);
    wr16(event_stack_depth, 3);

    hold(rd16(leader_object));
    set8(event_wait_for, 0x20);
    wr8(object_list_stale, 1);
    return MapNameCloseWindow(1);
}
