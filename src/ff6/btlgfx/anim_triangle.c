/* Battle animations: the three cornered window that moves, turns and grows. */
#include "ff6.h"

/* $6154 and $6155 are the triangle's middle, $6156 its size from there to a corner, $6157
   how far it is turned. $615B to $6160 are the three corners, across and down for each,
   counted from a middle at $80. */

/* The byte `at` places after the script command at work. */
static u8 script_byte(u16 at)
{
    return rd8(rd24(anim_script_at) + at);
}

/* Moves the script by some bytes; -1 is for commands that have no parameter. */
static void move_script(int bytes)
{
    wr16(anim_script_at, (u16)(rd16(anim_script_at) + bytes));
}

/*
 * @routine C1:E3B3 BattleGfxAnimTriangleChange
 * WHAT IT DOES: Script command: moves, sizes and turns the triangle by some amounts.
 * HOW: Four parameters are added: across, down, size, angle. Across is turned about when bit
 * 0 of $6F87 is set.
 * WAITS: no.
 * Entry: nothing. Exit: the slot.
 */
u16 BattleGfxAnimTriangleChange(void)
{
    u16 slot = rd16(animation_slot);
    u8 value;

    wr8(display_scratch_10, script_byte(0));
    wr8(display_scratch_11, script_byte(1));
    if ((rd8(slot_facing + slot) & 1) != 0) {
        wr8(display_scratch_10, 0 - rd8(display_scratch_10));
    }
    value = rd8(anim_mark_across);
    value += rd8(display_scratch_10);
    wr8(anim_mark_across, value);
    value = rd8(anim_mark_down);
    value += rd8(display_scratch_11);
    wr8(anim_mark_down, value);
    value = rd8(triangle_size);
    value += script_byte(2);
    wr8(triangle_size, value);
    value = rd8(triangle_angle);
    value += script_byte(3);
    wr8(triangle_angle, value);
    move_script(3);
    return slot;
}

/*
 * @routine C1:E3FF BattleGfxAnimTriangleToTarget
 * WHAT IT DOES: Script command: puts the triangle's middle at the slot's target.
 * HOW: Copies the place at $6F82 and $6F84.
 * WAITS: no.
 * Entry: nothing. Exit: the slot.
 */
u16 BattleGfxAnimTriangleToTarget(void)
{
    u16 slot = rd16(animation_slot);

    wr8(anim_mark_across, rd8(slot_end_x + slot));
    wr8(anim_mark_down, rd8(slot_end_y + slot));
    move_script(-1);
    return slot;
}

/*
 * @routine C1:E414 BattleGfxAnimTriangleToOwner
 * WHAT IT DOES: Script command: puts the triangle's middle at the slot's owner.
 * HOW: Copies the place at $6F7E and $6F80. The command has no parameter, so the script is
 * set back by one.
 * WAITS: no.
 * Entry: nothing. Exit: the slot.
 */
u16 BattleGfxAnimTriangleToOwner(void)
{
    u16 slot = rd16(animation_slot);

    wr8(anim_mark_across, rd8(slot_start_x + slot));
    wr8(anim_mark_down, rd8(slot_start_y + slot));
    move_script(-1);
    return slot;
}

/*
 * @routine C1:E429 BattleGfxAnimTriangleSet
 * WHAT IT DOES: Script command: gives the triangle a place, a size and an angle.
 * HOW: Four parameters: across, down, size, angle.
 * WAITS: no.
 * Entry: nothing. Exit: the angle and the slot.
 */
struct r_a16_x16 BattleGfxAnimTriangleSet(void)
{
    u8 angle;

    wr8(anim_mark_across, script_byte(0));
    wr8(anim_mark_down, script_byte(1));
    wr8(triangle_size, script_byte(2));
    angle = script_byte(3);
    wr8(triangle_angle, angle);
    move_script(3);
    return (struct r_a16_x16){ angle, rd16(animation_slot) };
}

/* The sine of an angle times the size at $24, counted from a middle at $80. */
static u8 corner(u16 acc, u8 angle)
{
    return BattleGfxSineTimesByte(W(HI(acc), angle)).a + 0x80;
}

/*
 * @routine C1:E44D BattleGfxAnimTriangleDraw
 * WHAT IT DOES: Script command: works out the triangle's corners and makes the window of it.
 * HOW: Sine and cosine at the angle, and at a third and two thirds of a turn more, times the
 * size. C2:DA6D turns the corners into the window's lines.
 * WAITS: no.
 * Entry: acc: high byte 0. Exit: A as C2:DA6D leaves it, and the slot.
 */
struct r_a16_x16 BattleGfxAnimTriangleDraw(u16 acc)
{
    struct r_a16_x16 r;

    wr8(display_scratch_11, rd8(triangle_size));
    wr8(triangle_corners, corner(acc, rd8(triangle_angle)));
    wr8(triangle_corners + 1, corner(acc, rd8(triangle_angle) + 0x40));
    wr8(triangle_corners + 2, corner(acc, rd8(triangle_angle) + 0x55));
    wr8(triangle_corners + 3, corner(acc, rd8(triangle_angle) + 0x95));
    wr8(triangle_corners + 4, corner(acc, rd8(triangle_angle) + 0xAA));
    wr8(triangle_corners + 5, corner(acc, rd8(triangle_angle) + 0xEA));
    r.a = BattleGfxDrawTriangleWindow();
    move_script(-1);
    r.x = rd16(animation_slot);
    return r;
}

/*
 * @routine C1:E4B5 BattleGfxAnimTriangleDrawSkewed
 * WHAT IT DOES: Script command: as C1:E44D, for a triangle that turns the other way and has
 * unequal sides.
 * HOW: Uses the angle's complement. The second corner is $50 further on; the third takes its
 * sine at $90 and its cosine at $4A minus a quarter turn, two angles that do not belong
 * together, so that it is no longer on the circle.
 * WAITS: no.
 * Entry: acc: high byte 0. Exit: A as C2:DA6D leaves it, and the slot.
 */
struct r_a16_x16 BattleGfxAnimTriangleDrawSkewed(u16 acc)
{
    struct r_a16_x16 r;
    u8 angle;

    wr8(display_scratch_11, rd8(triangle_size));
    angle = rd8(triangle_angle) ^ 0xFF;
    wr8(display_scratch_1, angle);
    wr8(triangle_corners, corner(acc, angle));
    wr8(triangle_corners + 1, corner(acc, rd8(display_scratch_1) + 0x40));
    wr8(triangle_corners + 2, corner(acc, rd8(display_scratch_1) + 0x50));
    wr8(triangle_corners + 3, corner(acc, rd8(display_scratch_1) + 0x90));
    wr8(triangle_corners + 4, corner(acc, rd8(display_scratch_1) + 0x90));
    wr8(triangle_corners + 5, corner(acc, rd8(display_scratch_1) + 0x4A));
    r.a = BattleGfxDrawTriangleWindow();
    move_script(-1);
    r.x = rd16(animation_slot);
    return r;
}
