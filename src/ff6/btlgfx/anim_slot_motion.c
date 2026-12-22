/* Battle animations: shaking, swaying, circling and flying past. */
#include "ff6.h"

/* The slot at $7AF6 has its picture's base place at $6A3A and $6A3C, and a shift that is
   added to it at $74CE and $74D0. */
enum { QUARTER_TURN = 0x40 };

/* The byte `at` places after the script command at work. */
static u8 script_byte(u16 at)
{
    return rd8(rd24(anim_script_at) + at);
}

static void skip_script(u16 bytes)
{
    wr16(anim_script_at, rd16(anim_script_at) + bytes);
}

/*
 * @routine C1:DCAE BattleGfxAnimShakePicture
 * WHAT IT DOES: Script command: shifts the slot's picture by chance.
 * HOW: Two random bytes, cut by the two parameters as masks, for across and down. Across it
 * goes to the other side when the slot's picture is mirrored ($6F87).
 * WAITS: no.
 * Entry: acc: high byte 0. Exit: the shift down and the slot.
 */
struct r_a16_x16 BattleGfxAnimShakePicture(u16 acc)
{
    u16 slot;
    u8 chance, high;

    chance = BattleGfxRandom(acc);
    wr8(display_scratch_1, chance);
    wr8(display_scratch_2, BattleGfxRandom(W(HI(acc), chance)));
    slot = rd16(animation_slot);
    chance = rd8(display_scratch_1);
    chance &= script_byte(0);
    wr8(slot_offset_x + slot, chance);
    wr8(slot_offset_x + 1 + slot, 0);
    high = HI(acc);
    if (rd8(slot_facing + slot) != 0) {
        wr16(slot_offset_x + slot, 0 - rd16(slot_offset_x + slot));
        high = 0;
    }
    chance = rd8(display_scratch_2);
    chance &= script_byte(1);
    wr8(slot_offset_y + slot, chance);
    wr8(slot_offset_y + 1 + slot, 0);
    skip_script(1);
    return (struct r_a16_x16){ W(high, chance), slot };
}

/*
 * @routine C1:DCEC BattleGfxAnimSwirlFlat
 * WHAT IT DOES: Script command: moves the slot's picture on along a flat ellipse, half as
 * high as it is wide.
 * HOW: Sets the mark at $1A and goes on in C1:DCF4.
 * WAITS: no.
 * Entry: acc: high byte 0. Exit: as C1:DCF4.
 */
struct r_a16_x16 BattleGfxAnimSwirlFlat(u16 acc)
{
    wr8(display_scratch_6, 1);
    return BattleGfxAnimSwirlStep(W(HI(acc), 1));
}

/*
 * @routine C1:DCF2 BattleGfxAnimSwirl
 * WHAT IT DOES: Script command: moves the slot's picture on along a circle or a spiral.
 * HOW: Clears the mark at $1A and goes on in C1:DCF4.
 * WAITS: no.
 * Entry: acc: high byte 0. Exit: as C1:DCF4.
 */
struct r_a16_x16 BattleGfxAnimSwirl(u16 acc)
{
    wr8(display_scratch_6, 0);
    return BattleGfxAnimSwirlStep(acc);
}

/*
 * @routine C1:DCF4 BattleGfxAnimSwirlStep
 * WHAT IT DOES: One step of a picture's turn around its base place.
 * HOW: Angle at $74D8, radius at $74D9. The shift across is the sine, turned about for a
 * mirrored picture by a plain complement, so that it is one dot off; the shift down is the
 * cosine, of half the radius if $1A is set. Two parameters are then added, to the radius and
 * to the angle.
 * WAITS: no.
 * Entry: acc: high byte 0; $1A, not 0 for the flat ellipse. Exit: the new angle and the slot.
 */
struct r_a16_x16 BattleGfxAnimSwirlStep(u16 acc)
{
    u16 slot = rd16(animation_slot);
    u16 shift;
    u8 angle, radius;

    wr8(display_scratch_11, rd8(slot_distance_gone + slot));
    BattleGfxAnimSine(W(HI(acc), rd8(slot_orbit_angle + slot)));
    slot = rd16(animation_slot);
    if ((rd16(slot_facing + slot) & 0x00FF) != 0) {
        wr16(display_scratch_10, ~rd16(display_scratch_10));
    }
    shift = rd16(display_scratch_10);
    wr16(slot_offset_x + slot, shift);
    if (rd8(display_scratch_6) != 0) {
        wr8(display_scratch_11, rd8(display_scratch_11) >> 1);
    }
    angle = rd8(slot_orbit_angle + slot);
    angle += QUARTER_TURN;
    BattleGfxAnimSine(angle);
    slot = rd16(animation_slot);
    wr16(slot_offset_y + slot, rd16(display_scratch_10));

    radius = rd8(slot_distance_gone + slot);
    radius += script_byte(0);
    wr8(slot_distance_gone + slot, radius);
    angle = rd8(slot_orbit_angle + slot);
    angle += script_byte(1);
    wr8(slot_orbit_angle + slot, angle);
    skip_script(1);
    return (struct r_a16_x16){ angle, slot };
}

/*
 * @routine C1:E60C BattleGfxAnimCircleMember
 * WHAT IT DOES: Script command: moves the slot's party member on along a flat ellipse around
 * the slot's place, wider or narrower with each step.
 * HOW: Angle at $6A3A, radius at $6A3B, the widest radius at $6A3C. Down the radius counts
 * half. Parameters: what is added to the radius, never below 0; the step of the angle, taken
 * the other way round for a member that stands on the other side ($7B10); and how many bytes
 * of the script to go over once the radius is at its widest.
 * WAITS: no.
 * Entry: acc: high byte 0. Exit: the new angle and the slot.
 */
struct r_a16_x16 BattleGfxAnimCircleMember(u16 acc)
{
    u16 slot = rd16(animation_slot);
    u16 owner = W(HI(acc), rd8(slot_owner + slot));
    struct r_x16_y16 at;
    u16 place;
    u8 angle, radius;

    wr8(display_scratch_1, 0);
    if (rd8(member_facing_right + owner) != 0) {
        dec8(display_scratch_1);
    }
    wr8(display_scratch_11, rd8(slot_x + 1 + slot));
    wr8(display_scratch_11 + 1, 0);
    angle = rd8(slot_x + slot);
    angle += QUARTER_TURN;
    at = BattleGfxAnimFindOwnerRecord(BattleGfxSineTimes(angle));
    place = rd16(slot_offset_x + at.x);
    place += rd16(display_scratch_13);
    wr16(member_leap_x + at.y, place);
    wr16(display_scratch_11, rd16(display_scratch_11) >> 1);
    at = BattleGfxAnimFindOwnerRecord(BattleGfxSineTimes(rd8(slot_x + at.x)));
    place = rd16(slot_offset_y + at.x);
    place += rd16(display_scratch_13);
    wr16(member_leap_y + at.y, place);

    slot = at.x;
    wr16(display_scratch_11, rd16(rd24(anim_script_at) + 2) & 0x00FF);
    wr16(display_scratch_10, rd16(rd24(anim_script_at)));
    inc16(anim_script_at);
    inc16(anim_script_at);
    radius = rd8(slot_x + 1 + slot);
    radius += rd8(display_scratch_10);
    if ((radius & 0x80) != 0) {
        radius = 0;
    }
    if (radius >= rd8(slot_y + slot)) {
        skip_script(rd16(display_scratch_11));
        radius = rd8(slot_y + slot);
    }
    wr8(slot_x + 1 + slot, radius);
    if (rd8(display_scratch_1) == 0) {
        angle = rd8(slot_x + slot);
        angle -= rd8(display_scratch_10 + 1);
    } else {
        angle = rd8(slot_x + slot);
        angle += rd8(display_scratch_10 + 1);
    }
    wr8(slot_x + slot, angle);
    return (struct r_a16_x16){ angle, slot };
}

/*
 * @routine C1:E6A0 BattleGfxAnimSway
 * WHAT IT DOES: Script command: lets the slot's picture sway about its base place.
 * HOW: The shift across is the sine of the angle at $74D8, the shift down that of the angle
 * at $74D9, both times the parameter. The first angle goes on by 4, the second by 6, which
 * makes the path cross itself.
 * WAITS: no.
 * Entry: acc: high byte 0. Exit: the new second angle and the slot.
 */
struct r_a16_x16 BattleGfxAnimSway(u16 acc)
{
    u16 slot;
    u8 angle;

    wr8(display_scratch_11, script_byte(0));
    slot = rd16(animation_slot);
    BattleGfxAnimSine(W(HI(acc), rd8(slot_orbit_angle + slot)));
    slot = rd16(animation_slot);
    wr16(slot_offset_x + slot, rd16(display_scratch_10));
    BattleGfxAnimSine(rd8(slot_distance_gone + slot));
    slot = rd16(animation_slot);
    wr16(slot_offset_y + slot, rd16(display_scratch_10));

    wr8(slot_orbit_angle + slot, rd8(slot_orbit_angle + slot) + 4);
    angle = rd8(slot_distance_gone + slot);
    angle += 6;
    wr8(slot_distance_gone + slot, angle);
    return (struct r_a16_x16){ angle, slot };
}

/* Takes a shift into the base place it belongs to. */
static void settle(u32 base, u32 shift)
{
    u16 place = rd16(base);

    place += rd16(shift);
    wr16(base, place);
    wr16(shift, 0);
}

/*
 * @routine C1:EA18 BattleGfxAnimFlyThrough
 * WHAT IT DOES: Script command: flies the slot's picture straight to its target and then on
 * past it, a little to one side.
 * HOW: C1:FA1C makes the shift from the way at $74DB and the distance gone at $74D9.
 * Parameters: the step in dots, and how far the script goes back for the next frame. When
 * the distance at $74DC is reached the picture's place there becomes its base, the way turns
 * by $18 and the distance starts again with $F0 to go. The script goes on after that step,
 * and also whenever $F0 dots are reached.
 * WAITS: no; the script comes round again in the next frame.
 * Entry: nothing. Exit: 0 and the slot.
 */
struct r_a16_x16 BattleGfxAnimFlyThrough(void)
{
    enum { FAR_AWAY = 0x00F0, TURN = 0x18 };
    u16 slot = rd16(animation_slot);
    u16 gone, step;
    u8 speed = script_byte(0);

    wr8(slot_orbit_angle + slot, speed);
    slot = BattleGfxAnimPlaceOnFlight(slot).x;
    step = rd16(slot_orbit_angle + slot) & 0x00FF;
    wr16(display_scratch_10, step);
    gone = rd16(slot_distance_gone + slot);
    gone += rd16(display_scratch_10);
    wr16(slot_distance_gone + slot, gone);

    if (gone < FAR_AWAY && gone < rd16(slot_distance + slot)) {
        u16 back = rd16(rd24(anim_script_at) + 1) & 0x00FF;

        wr16(display_scratch_10, back);
        wr16(anim_script_at, rd16(anim_script_at) - back);
        return (struct r_a16_x16){ 0, slot };
    }
    if (gone < FAR_AWAY) {
        wr16(slot_distance + slot, FAR_AWAY);
        wr16(slot_distance_gone + slot, 0);
        settle(slot_x + slot, slot_offset_x + slot);
        settle(slot_y + slot, slot_offset_y + slot);
        wr8(slot_direction + slot, rd8(slot_direction + slot) + TURN);
    }
    skip_script(1);
    return (struct r_a16_x16){ 0, slot };
}
