/* Battle animations: the round window that some of them open in the picture. */
#include "ff6.h"

/*
 * The window's middle is at $9614 across and $9615 down, its size at $9613. The bytes at
 * $9617, $9618 and $9616 are the most each may grow to, and also what the size and the
 * middle stop at. $9619 and $961A are a second measure and an angle, which only some of
 * the window's forms look at.
 */
enum { ENEMY = 0x80, FIRST_ENEMY = 4 };

static u8 script_byte(u16 i)
{
    return rd8(rd24(anim_script_at) + i);
}

static void script_on(s16 bytes)
{
    wr16(anim_script_at, (u16)(rd16(anim_script_at) + bytes));
}

/* Which way the slot's owner looks, in bit 0. For an enemy it is his facing, turned if he
   is mirrored, and counted the other way round, so that 1 means the same for both. */
static u8 owner_side(u16 slot, u8 high)
{
    u8 owner = rd8(slot_owner + slot);
    u16 enemy;
    u8 side;

    if ((owner & ENEMY) == 0) {
        return rd8(member_facing_right + W(high, owner));
    }
    enemy = W(high, ((owner & 0x7F) - FIRST_ENEMY) << 1);
    side = rd8(enemy_facing + enemy);
    side ^= rd8(enemy_mirror_now + enemy);
    return side ^ 1;
}

/* Adds to one of the window's measures, up to its limit. */
static void grow(u32 place, u32 by, u32 limit)
{
    u8 value = rd8(place);

    value += rd8(by);
    if (value >= rd8(limit)) {
        value = rd8(limit);
    }
    wr8(place, value);
}

/* Moves the middle by the bytes at $22 and $24. To the left it stops short of $21. */
static void move_middle(void)
{
    enum { LEFT_EDGE = 0x21 };

    if ((rd8(display_scratch_10) & 0x80) != 0) {
        u8 across = rd8(round_window_across);

        if (across < LEFT_EDGE) {
            wr8(round_window_across, across);
        } else {
            grow(round_window_across, display_scratch_10, round_window_across_limit);
        }
    } else {
        grow(round_window_across, display_scratch_10, round_window_across_limit);
    }
    grow(round_window_down, display_scratch_11, round_window_down_limit);
}

/*
 * @routine C1:EFDB BattleGfxAnimMoveRoundWindow
 * WHAT IT DOES: Script command: moves the round window's middle, forward as the slot's
 * owner looks.
 * HOW: Two signed parameters, across and down. The first is turned round for an owner
 * whose side is 1. Neither goes past its limit; going left stops when the middle is left
 * of $21. The sums are bytes: one that falls below 0 counts as past the limit.
 * WAITS: no.
 * Entry: acc: high byte 0. Exit: the slot.
 */
u16 BattleGfxAnimMoveRoundWindow(u16 acc)
{
    u16 slot = rd16(animation_slot);

    wr8(display_scratch_10, script_byte(0));
    wr8(display_scratch_11, script_byte(1));
    if ((owner_side(slot, HI(acc)) & 1) != 0) {
        wr8(display_scratch_10, (u8)(0 - rd8(display_scratch_10)));
    }
    move_middle();
    script_on(1);
    return slot;
}

/*
 * @routine C1:F042 BattleGfxAnimRoundWindowOnGoal
 * WHAT IT DOES: Script command: puts the round window's middle on the place the slot is
 * bound for.
 * HOW: The low bytes of $6F82 and $6F84. No parameter, so the pointer goes back one.
 * WAITS: no.
 * Entry: nothing. Exit: the slot.
 */
u16 BattleGfxAnimRoundWindowOnGoal(void)
{
    u16 slot = rd16(animation_slot);

    wr8(round_window_across, rd8(slot_end_x + slot));
    wr8(round_window_down, rd8(slot_end_y + slot));
    script_on(-1);
    return slot;
}

/*
 * @routine C1:F057 BattleGfxAnimRoundWindowOnMember
 * WHAT IT DOES: Script command: puts the round window's middle on the party member the
 * slot belongs to, wherever he has moved.
 * HOW: Across: his place, both his shifts and 8, half his width. Down: the line he stands
 * on and one shift. The low bytes of the sums are used.
 * WAITS: no.
 * Entry: acc: high byte 0. Exit: the lower byte of the place down, and the slot.
 */
struct r_a16_x16 BattleGfxAnimRoundWindowOnMember(u16 acc)
{
    struct r_x16_y16 at = BattleGfxAnimFindOwnerRecord(acc);
    u16 across = rd16(member_x + at.y);
    u16 down;
    u8 middle;

    across += rd16(member_leap_x + at.y);
    across += rd16(member_shift_x_b + at.y);
    wr16(display_scratch_10, across + 8);
    down = rd16(member_y + at.y);
    down += rd16(member_leap_y + at.y);
    wr16(display_scratch_11, down);
    script_on(-1);
    wr8(round_window_across, rd8(display_scratch_10));
    middle = rd8(display_scratch_11);
    wr8(round_window_down, middle);
    return (struct r_a16_x16){ middle, at.x };
}

/*
 * @routine C1:F086 BattleGfxAnimRoundWindowOnStart
 * WHAT IT DOES: Script command: puts the round window's middle on the place the slot
 * started from.
 * HOW: The low bytes of $6F7E and $6F80. No parameter, so the pointer goes back one.
 * WAITS: no.
 * Entry: nothing. Exit: the slot.
 */
u16 BattleGfxAnimRoundWindowOnStart(void)
{
    u16 slot = rd16(animation_slot);

    wr8(round_window_across, rd8(slot_start_x + slot));
    wr8(round_window_down, rd8(slot_start_y + slot));
    script_on(-1);
    return slot;
}

/*
 * @routine C1:F09B BattleGfxAnimDrawRoundWindow
 * WHAT IT DOES: Script command: works the round window's edges out anew.
 * HOW: Calls the routine that makes the table. No parameter, so the pointer goes back one.
 * WAITS: no.
 * Entry: nothing. Exit: A as the drawing leaves it, and the slot.
 */
struct r_a16_x16 BattleGfxAnimDrawRoundWindow(void)
{
    u16 acc = BattleGfxDrawRoundWindow();

    script_on(-1);
    return (struct r_a16_x16){ acc, rd16(animation_slot) };
}

/*
 * @routine C1:F0A7 BattleGfxAnimChangeRoundWindow
 * WHAT IT DOES: Script command: moves the round window's middle and changes its size.
 * HOW: Three signed parameters: across, down and size. Nothing is turned round here. Each
 * stops at its limit, and going left stops when the middle is left of $21.
 * WAITS: no.
 * Entry: nothing. Exit: the slot.
 */
u16 BattleGfxAnimChangeRoundWindow(void)
{
    wr8(display_scratch_10, script_byte(0));
    wr8(display_scratch_11, script_byte(1));
    wr8(display_scratch_12, script_byte(2));
    script_on(2);
    move_middle();
    grow(round_window_size, display_scratch_12, round_window_size_limit);
    return rd16(animation_slot);
}

/*
 * @routine C1:F0FF BattleGfxAnimSetRoundWindowAll
 * WHAT IT DOES: Script command: sets the round window's middle, size and limits.
 * HOW: Seven parameters: middle across and down, size, the three limits in the same order,
 * and the second measure. The angle starts at a quarter turn, or at three quarters if the
 * slot's owner looks the other way.
 * WAITS: no.
 * Entry: acc: high byte 0. Exit: 0 and the slot.
 */
struct r_a16_x16 BattleGfxAnimSetRoundWindowAll(u16 acc)
{
    u16 slot;

    wr8(round_window_across, script_byte(0));
    wr8(round_window_down, script_byte(1));
    wr8(round_window_size, script_byte(2));
    wr8(round_window_across_limit, script_byte(3));
    wr8(round_window_down_limit, script_byte(4));
    wr8(round_window_size_limit, script_byte(5));
    wr8(round_window_second_size, script_byte(6));
    slot = rd16(animation_slot);
    wr8(round_window_angle, (owner_side(slot, HI(acc)) & 1) != 0 ? 0xC0 : 0x40);
    script_on(6);
    return (struct r_a16_x16){ 0, rd16(animation_slot) };
}
