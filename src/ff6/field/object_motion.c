/* Moving the objects by their speeds, once a frame, and choosing the picture
   that goes with it. */
#include "ff6.h"

enum { OBJECTS_AT_ONCE = 24 };

/*
 * @routine C0:573C ObjectMoveAll
 * WHAT IT DOES: Moves every object on the list for this frame.
 * HOW: Sets the loop's two counts, the place in the list at $DC and the
 * number left at $DE, and goes into the loop.
 * WAITS: no.
 * Entry: A, whose high byte goes along. Exit: A as the last object left it.
 */
u16 ObjectMoveAll(u16 a)
{
    wr8(object_list_place, 0);
    wr8(object_list_left, OBJECTS_AT_ONCE);
    return ObjectMoveNext(W(HI(a), OBJECTS_AT_ONCE));
}

/*
 * @routine C0:5742 ObjectMoveNext
 * WHAT IT DOES: The head of the loop: is there still an object on the list?
 * HOW: Compares the place at $DC with the list's length at $DD.
 * WAITS: no.
 * Entry: A, whose high byte goes along. Exit: A as the last object left it.
 */
u16 ObjectMoveNext(u16 a)
{
    u8 place = rd8(object_list_place);
    u8 length = rd8(object_list_length);

    return ObjectMoveIfListed(W(HI(a), place), place >= length);
}

/*
 * @routine C0:5746 ObjectMoveIfListed
 * WHAT IT DOES: Moves the object at this place, or goes past it when the list
 * has ended.
 * HOW: The branch that ends the comparison before it.
 * WAITS: no.
 * Entry: A the place in the list; carry set when that is past the end. Exit:
 * A as the last object left it.
 */
u16 ObjectMoveIfListed(u16 a, bool c)
{
    if (!c) {
        return ObjectMoveOne(a);
    }
    return ObjectMoveSkip(a);
}

/*
 * @routine C0:5748 ObjectMoveSkip
 * WHAT IT DOES: Goes past a place with no object.
 * HOW: A jump to the loop's end. The 24 rounds are made all the same.
 * WAITS: no.
 * Entry: A. Exit: A as the last object left it.
 */
u16 ObjectMoveSkip(u16 a)
{
    return ObjectMoveLoopEnd(a);
}

/* Adds a speed to a 24-bit place whose lowest byte is a part of a pixel. A
   negative speed is turned round and taken away: $0002 holds $FFFF for that
   and $0000 zero. */
static void add_speed(u32 place, u32 place_top, u32 speed)
{
    bool carry = false;
    u16 v, step;
    u8 top;

    if ((rd16(speed) & 0x8000) == 0) {
        v = rd16(place);
        step = rd16(speed);
        wr16(place, add16(v, step, &carry));
        wr8(place_top, add8(0, rd8(place_top), &carry));
        return;
    }
    step = rd16(speed);
    step ^= rd16(all_ones_word);
    wr16(field_scratch_1, step);
    v = rd16(place);
    step = rd16(field_scratch_1);
    wr16(place, sub16(v, step, &carry));
    top = rd8(place_top);
    wr8(place_top, sub8(top, rd8(zero_word), &carry));
}

/*
 * @routine C0:574B ObjectMoveOne
 * WHAT IT DOES: Moves one object by its speeds, lets a jump go on, chooses
 * its picture, and stops it when it has come to a whole tile.
 * HOW: The places are 24-bit, the low byte being a part of a pixel. The jump
 * count at $0887 has its curve in the top two bits and runs down in the low
 * six; the height it gives from C0:59AD goes to $086F. An object at a whole
 * tile both ways has its speeds set to zero, a byte at a time.
 * WAITS: no.
 * Entry: A the place in the list. Exit: A as the last object left it.
 */
u16 ObjectMoveOne(u16 a)
{
    u16 y = rd16(leader_object + a);
    u8 v = 0;

    wr16(current_object, y);
    add_speed(object_x_part + y, object_x + 1 + y, object_speed_x + y);
    add_speed(object_y_part + y, object_y + 1 + y, object_speed_y + y);

    if (rd8(object_jump_count + y) & 0x3F) {
        u8 count = rd8(object_jump_count + y);

        wr8(object_jump_count + y, (u8)(count - 1));
        v = rd8(jump_curves + count);
    }
    wr8(object_height + y, v);
    a = ObjectChoosePicture(v, y);

    v = rd8(object_x_part + y);
    if (v == 0) {
        v = rd8(object_x + y) & 0x0F;
    }
    if (v == 0) {
        v = rd8(object_y_part + y);
    }
    if (v == 0) {
        v = rd8(object_y + y) & 0x0F;
    }
    if (v != 0) {
        return ObjectMoveLoopEnd(W(HI(a), v));
    }
    wr8(object_speed_x + y, 0);
    wr8(object_speed_x + 1 + y, 0);
    wr8(object_speed_y + y, 0);
    wr8(object_speed_y + 1 + y, 0);
    return ObjectMoveLoopEnd(0);
}

/*
 * @routine C0:5801 ObjectMoveLoopEnd
 * WHAT IT DOES: Goes on to the next place in the list, 24 times in all.
 * HOW: Two bytes on at $DC, one less at $DE.
 * WAITS: no.
 * Entry: A. Exit: A as it was on the last round.
 */
u16 ObjectMoveLoopEnd(u16 a)
{
    inc8(object_list_place);
    inc8(object_list_place);
    if (dec8(object_list_left) != 0) {
        return ObjectMoveNext(a);
    }
    return a;
}

/* The picture of an object that moves by the clock alone. */
static u8 clock_picture(u16 y, u8 high)
{
    enum { FLIPPED = 0x40 };
    u8 rate = (rd8(object_look + y) & 0x60) >> 5;
    u8 clock = rd8(field_frame_count) >> 2;
    u8 turn, picture;
    u16 halvings;

    for (halvings = W(high, rate); halvings != 0; halvings--) {
        clock >>= 1;
    }
    switch (rd8(object_draw_flags + y) & 0x18) {
    case 0x00:                          /* one picture */
        turn = 0;
        break;
    case 0x08:                          /* one, and the same turned round */
        turn = clock & 1 ? FLIPPED : 0;
        break;
    case 0x10:                          /* two */
        turn = clock & 1;
        break;
    default:                            /* four */
        turn = clock & 3;
        break;
    }
    wr8(field_scratch_1 + 1, turn);
    picture = rd8(object_draw_flags + y) & 0x07;
    picture = rd8(clock_pictures + W(high, picture));
    picture = (u8)(picture + rd8(field_scratch_1 + 1));
    wr8(object_pose + y, picture);
    return picture;
}

/* How far the walk is on foot: across or up and down by the place, slantwise
   on a slope tile by the frame count. False when the object stands. */
static bool walk_step(u16 y, u8 slope, u8 *step)
{
    bool across = rd16(object_speed_x + y) != 0;

    if (slope != 0 && across) {
        if (rd16(object_speed_y + y) != 0) {
            *step = rd8(field_frame_count_2) >> 2;
            return true;
        }
        across = rd16(object_speed_x + y) != 0;
    }
    if (across) {
        *step = rd8(object_x + y) >> 3;
        return true;
    }
    if (rd16(object_speed_y + y) != 0) {
        *step = rd8(object_y + y) >> 3;
        return true;
    }
    return false;
}

/* One of the four pictures of the facing whose row in the table is at $1A. */
static u8 step_picture(u32 table, u8 high, u8 step)
{
    u8 at = (u8)((step & 0x03) + rd8(field_scratch_1));

    return rd8(table + W(high, at));
}

/*
 * @routine C0:5839 ObjectChoosePicture
 * WHAT IT DOES: Chooses the picture an object shows next: standing or walking
 * to one of four sides, on a mount, or one that changes by the clock.
 * HOW: Four pictures to a facing. On foot the step of the walk follows the
 * place, changing every 8 pixels, from the table at C0:581D; only an object
 * whose walking bit is set changes, and one that stands keeps what it has. On
 * a slope tile, where both speeds are there, the frame count is used instead.
 * Bits $60 of $0868 are the vehicle: $20 and $40 have their own table at
 * C0:580D and show the first picture at rest, $60 always shows the standing
 * one. The leader on a tile with $40 in $B9 (but not $FF) is shown from
 * behind whatever the facing, as on a ladder. Objects with $20 in $088C go by
 * the clock, at a rate that the vehicle bits give.
 * WAITS: no.
 * Entry: A, whose high byte takes part in the indexes and is 0 in the game; Y
 * the object. Exit: A the picture, or the last thing looked at.
 */
u16 ObjectChoosePicture(u16 a, u16 y)
{
    u8 high = HI(a);
    u8 facing, ladder, vehicle, step, picture;

    if (rd8(object_draw_flags + y) & 0x20) {
        return W(high, clock_picture(y, high));
    }

    ladder = y == rd16(leader_object) ? rd8(leader_tile_exits) : 0;
    if (ladder != 0xFF && (ladder & 0x40) != 0) {
        facing = 0;
        high = 0;
    } else {
        facing = rd8(object_facing + y);
    }
    wr8(field_scratch_1, (u8)(facing << 2));

    vehicle = rd8(object_look + y) & 0x60;
    switch (vehicle) {
    case 0x00: {
        u8 slope;

        if ((rd8(object_look + y) & 0x01) == 0) {
            return W(high, 0);
        }
        slope = rd8(leader_tile_floors) & 0xC0;
        if (!walk_step(y, slope, &step)) {
            return W(high, slope);
        }
        picture = step_picture(walk_pictures, high, step);
        break;
    }
    case 0x60:
        picture = step_picture(walk_pictures, high, 0);
        break;
    default:
        step = 0;
        if (rd16(object_speed_x + y) != 0) {
            step = rd8(object_x + y) >> 3;
        } else if (rd16(object_speed_y + y) != 0) {
            step = rd8(object_y + y) >> 3;
        }
        picture = step_picture(vehicle_pictures, high, step);
        break;
    }
    wr8(object_pose + y, picture);
    return W(high, picture);
}
