/* Battle animations: moving a slot's pictures step by step. */
#include "ff6.h"

/*
 * A step is one byte of the script: a direction in the top three bits, and in the low
 * five the distance less one. The direction is meant for a slot whose pictures are not
 * mirrored; for a mirrored one a second table exchanges left and right:
 *   0 down and left, 1 down, 2 down and right, 3 left, 4 right, 5 up and left, 6 up,
 *   7 up and right.
 * The step at work is at $12, its distance as a word at $10.
 */
enum { ENEMY = 0x80, DIRECTION = 0xE0, DISTANCE = 0x1F };

static u8 script_byte(void)
{
    return rd8(rd24(anim_script_at));
}

/* Changes a word in memory by the distance at $10. */
static void add_distance(u32 place)
{
    u16 value = rd16(place);

    wr16(place, (u16)(value + rd16(display_scratch_1)));
}

static void take_distance(u32 place)
{
    u16 value = rd16(place);

    wr16(place, (u16)(value - rd16(display_scratch_1)));
}

static struct r_a16_x16 done(u16 slot)
{
    return (struct r_a16_x16){ 0, slot };
}

/*
 * @routine C1:F276 BattleGfxAnimStepIfNearHand
 * WHAT IT DOES: Script command: moves the slot a step if its owner is a party member whose
 * side and striking hand are alike.
 * HOW: Compares bit 0 of $7B10 with that of $6F88; the step is the parameter.
 * WAITS: no.
 * Entry: acc: high byte 0. Exit: 0 after a step, else what was looked at; the slot.
 */
struct r_a16_x16 BattleGfxAnimStepIfNearHand(u16 acc)
{
    u16 slot = rd16(animation_slot);
    u8 owner = rd8(slot_owner + slot);
    u8 side;

    if ((owner & ENEMY) != 0) {
        return (struct r_a16_x16){ W(HI(acc), owner), slot };
    }
    side = rd8(member_facing_right + W(HI(acc), owner));
    side ^= rd8(slot_hand + slot);
    side &= 1;
    if (side != 0) {
        return (struct r_a16_x16){ W(HI(acc), side), slot };
    }
    return BattleGfxAnimStep(W(HI(acc), 0));
}

/*
 * @routine C1:F2B5 BattleGfxAnimStepIfTargetUsual
 * WHAT IT DOES: Script command: moves the slot a step if its target is a party member who
 * stands on side 0.
 * HOW: Bit 0 of $7B10; the step is the parameter.
 * WAITS: no.
 * Entry: acc: high byte 0. Exit: 0 after a step, else what was looked at; the slot.
 */
struct r_a16_x16 BattleGfxAnimStepIfTargetUsual(u16 acc)
{
    u16 slot = rd16(animation_slot);
    u8 target = rd8(slot_target + slot);
    u8 side;

    if ((target & ENEMY) != 0) {
        return (struct r_a16_x16){ W(HI(acc), target), slot };
    }
    side = rd8(member_facing_right + W(HI(acc), target)) & 1;
    if (side != 0) {
        return (struct r_a16_x16){ W(HI(acc), side), slot };
    }
    return BattleGfxAnimStep(W(HI(acc), 0));
}

/*
 * @routine C1:F38A BattleGfxAnimStep
 * WHAT IT DOES: Script command: moves the slot's pictures a step.
 * HOW: Takes the parameter apart into $12 and $10 and runs on.
 * WAITS: no.
 * Entry: acc: high byte 0. Exit: 0 and the slot.
 */
struct r_a16_x16 BattleGfxAnimStep(u16 acc)
{
    u8 step = script_byte();
    u8 distance = (step & DISTANCE) + 1;

    wr8(display_scratch_2, step);
    wr8(display_scratch_1, distance);
    wr8(display_scratch_1 + 1, 0);
    return BattleGfxAnimTakeStep(W(HI(acc), distance));
}

/*
 * @routine C1:F395 BattleGfxAnimTakeStep
 * WHAT IT DOES: Moves the slot's pictures by the step at $12, as they are mirrored.
 * HOW: The direction picks one of eight routines, from the table for mirrored pictures if
 * $6F87 is not 0.
 * WAITS: no.
 * Entry: acc: high byte 0; the direction at $12, the distance at $10. Exit: 0 and the slot.
 */
struct r_a16_x16 BattleGfxAnimTakeStep(u16 acc)
{
    u16 slot = rd16(animation_slot);
    u8 mirrored = rd8(slot_facing + slot);
    u16 index = W(HI(acc), (rd8(display_scratch_2) & DIRECTION) >> 4);

    if (mirrored != 0) {
        return BattleGfxAnimStepMirrorTable(index);
    }
    return BattleGfxAnimStepTable(index);
}

/*
 * @routine C1:F3D5 BattleGfxAnimStepDownLeft
 * WHAT IT DOES: Moves the slot's pictures down and to the left.
 * HOW: Changes the place at $6A3A and $6A3C by the word at $10.
 * WAITS: no.
 * Entry: the distance at $10. Exit: 0 and the slot.
 */
struct r_a16_x16 BattleGfxAnimStepDownLeft(void)
{
    u16 slot = rd16(animation_slot);

    take_distance(slot_x + slot);
    add_distance(slot_y + slot);
    return done(slot);
}

/*
 * @routine C1:F3F0 BattleGfxAnimStepDown
 * WHAT IT DOES: Moves the slot's pictures down.
 * HOW: Changes the place at $6A3C by the word at $10.
 * WAITS: no.
 * Entry: the distance at $10. Exit: 0 and the slot.
 */
struct r_a16_x16 BattleGfxAnimStepDown(void)
{
    u16 slot = rd16(animation_slot);

    add_distance(slot_y + slot);
    return done(slot);
}

/*
 * @routine C1:F402 BattleGfxAnimStepDownRight
 * WHAT IT DOES: Moves the slot's pictures down and to the right.
 * HOW: Changes the place at $6A3A and $6A3C by the word at $10.
 * WAITS: no.
 * Entry: the distance at $10. Exit: 0 and the slot.
 */
struct r_a16_x16 BattleGfxAnimStepDownRight(void)
{
    u16 slot = rd16(animation_slot);

    add_distance(slot_x + slot);
    add_distance(slot_y + slot);
    return done(slot);
}

/*
 * @routine C1:F41D BattleGfxAnimStepLeft
 * WHAT IT DOES: Moves the slot's pictures to the left.
 * HOW: Changes the place at $6A3A by the word at $10.
 * WAITS: no.
 * Entry: the distance at $10. Exit: 0 and the slot.
 */
struct r_a16_x16 BattleGfxAnimStepLeft(void)
{
    u16 slot = rd16(animation_slot);

    take_distance(slot_x + slot);
    return done(slot);
}

/*
 * @routine C1:F42F BattleGfxAnimStepRight
 * WHAT IT DOES: Moves the slot's pictures to the right.
 * HOW: Changes the place at $6A3A by the word at $10.
 * WAITS: no.
 * Entry: the distance at $10. Exit: 0 and the slot.
 */
struct r_a16_x16 BattleGfxAnimStepRight(void)
{
    u16 slot = rd16(animation_slot);

    add_distance(slot_x + slot);
    return done(slot);
}

/*
 * @routine C1:F441 BattleGfxAnimStepUpLeft
 * WHAT IT DOES: Moves the slot's pictures up and to the left.
 * HOW: Changes the place at $6A3A and $6A3C by the word at $10.
 * WAITS: no.
 * Entry: the distance at $10. Exit: 0 and the slot.
 */
struct r_a16_x16 BattleGfxAnimStepUpLeft(void)
{
    u16 slot = rd16(animation_slot);

    take_distance(slot_x + slot);
    take_distance(slot_y + slot);
    return done(slot);
}

/*
 * @routine C1:F45C BattleGfxAnimStepUp
 * WHAT IT DOES: Moves the slot's pictures up.
 * HOW: Changes the place at $6A3C by the word at $10.
 * WAITS: no.
 * Entry: the distance at $10. Exit: 0 and the slot.
 */
struct r_a16_x16 BattleGfxAnimStepUp(void)
{
    u16 slot = rd16(animation_slot);

    take_distance(slot_y + slot);
    return done(slot);
}

/*
 * @routine C1:F46E BattleGfxAnimStepUpRight
 * WHAT IT DOES: Moves the slot's pictures up and to the right.
 * HOW: Changes the place at $6A3A and $6A3C by the word at $10.
 * WAITS: no.
 * Entry: the distance at $10. Exit: 0 and the slot.
 */
struct r_a16_x16 BattleGfxAnimStepUpRight(void)
{
    u16 slot = rd16(animation_slot);

    add_distance(slot_x + slot);
    take_distance(slot_y + slot);
    return done(slot);
}

/*
 * @routine C1:F8B0 BattleGfxAnimPlaceOnStart
 * WHAT IT DOES: Script command: puts the slot's pictures back on the place they started from.
 * HOW: Copies $6F7E and $6F80 to $6A3A and $6A3C. No parameter, so the pointer goes back
 * one.
 * WAITS: no.
 * Entry: nothing. Exit: 0 and the slot.
 */
struct r_a16_x16 BattleGfxAnimPlaceOnStart(void)
{
    u16 slot = rd16(animation_slot);

    wr16(slot_x + slot, rd16(slot_start_x + slot));
    wr16(slot_y + slot, rd16(slot_start_y + slot));
    (void)dec16(anim_script_at);
    return done(slot);
}

/*
 * @routine C1:F8C7 BattleGfxAnimStartAsOwner
 * WHAT IT DOES: Script command: gives the slot the starting place of its owner's first
 * slot, and puts its pictures there.
 * HOW: A list at C2:CE8B has the first slot of each figure. No parameter, so the pointer
 * goes back one.
 * WAITS: no.
 * Entry: acc: high byte 0. Exit: 0 and the slot.
 */
struct r_a16_x16 BattleGfxAnimStartAsOwner(u16 acc)
{
    u16 slot = rd16(animation_slot);
    u8 owner = rd8(slot_owner + slot);
    u16 first = rd16(battler_slots + W(HI(acc), (owner & 0x7F) << 1));
    u16 place;

    slot = rd16(animation_slot);
    place = rd16(slot_start_x + first);
    wr16(slot_start_x + slot, place);
    wr16(slot_x + slot, place);
    place = rd16(slot_start_y + first);
    wr16(slot_start_y + slot, place);
    wr16(slot_y + slot, place);
    (void)dec16(anim_script_at);
    return done(slot);
}
