/* Battle animations: scripts that call a part of their own, or go on by a count. */
#include "ff6.h"

/* The three bytes at $5B point to the last byte read of the slot's script. The loop that
   reads it goes on by one after each command, so a jump sets it one byte short. */

/* Goes on where one entry of the list of addresses after the command says. */
static void jump_by_list(u16 entry)
{
    u16 list;

    wr16(display_scratch_10, entry << 1);
    list = rd16(anim_script_at);
    list += rd16(display_scratch_10);
    wr16(anim_script_at, list);
    wr16(anim_script_at, rd16(rd24(anim_script_at)) - 1);
}

/*
 * @routine C1:DC79 BattleGfxAnimJumpBySlotCount
 * WHAT IT DOES: Script command: jumps to one of several places by the slot's own count.
 * HOW: A list of addresses follows; $6A36 picks the entry.
 * WAITS: no.
 * Entry: acc: high byte 0. Exit: 0 and the slot.
 */
struct r_a16_x16 BattleGfxAnimJumpBySlotCount(u16 acc)
{
    u16 slot = rd16(animation_slot);

    jump_by_list(W(HI(acc), rd8(slot_copy_number + slot)));
    return (struct r_a16_x16){ 0, slot };
}

/*
 * @routine C1:E51C BattleGfxAnimSkipUnlessInPlace
 * WHAT IT DOES: Script command: goes over a stretch of the script unless the slot's owner is
 * a party member who stands in his place.
 * HOW: $61AE is 0 for a member who has not stepped out. The parameter is the stretch's
 * length. For enemies it is always gone over.
 * WAITS: no.
 * Entry: acc: high byte 0. Exit: 0 and the slot.
 */
struct r_a16_x16 BattleGfxAnimSkipUnlessInPlace(u16 acc)
{
    enum { IS_ENEMY = 0x80 };
    u16 slot = rd16(animation_slot);
    u8 owner = rd8(slot_owner + slot);
    u16 place;

    if ((owner & IS_ENEMY) == 0 && rd8(member_stepped_out + W(HI(acc), owner)) == 0) {
        return (struct r_a16_x16){ W(HI(acc), 0), slot };
    }
    wr16(display_scratch_10, W(HI(acc), rd8(rd24(anim_script_at))));
    place = rd16(anim_script_at);
    place += rd16(display_scratch_10);
    wr16(anim_script_at, place);
    return (struct r_a16_x16){ 0, slot };
}

/*
 * @routine C1:E90E BattleGfxAnimJumpByBlow
 * WHAT IT DOES: Script command: jumps to one of several places, each time to the next.
 * HOW: A list of addresses follows; the count at $60AE picks the entry and goes up by one.
 * It lasts from one of the attack's blows to the next, so each blow plays another part.
 * WAITS: no.
 * Entry: acc: high byte 0. Exit: 0 and the slot.
 */
struct r_a16_x16 BattleGfxAnimJumpByBlow(u16 acc)
{
    u16 slot = rd16(animation_slot);

    jump_by_list(W(HI(acc), rd8(animation_tiles_kept)));
    inc8(animation_tiles_kept);
    return (struct r_a16_x16){ 0, slot };
}

/*
 * @routine C1:EA89 BattleGfxAnimReturn
 * WHAT IT DOES: Script command: ends a part of the script that was called, and goes on after
 * the call.
 * HOW: $64EC has the call's first parameter byte; the loop steps over the second.
 * WAITS: no.
 * Entry: nothing. Exit: 0 and the slot.
 */
struct r_a16_x16 BattleGfxAnimReturn(void)
{
    u16 slot = rd16(animation_slot);

    wr16(anim_script_at, rd16(slot_return_place + slot) + 1);
    return (struct r_a16_x16){ 0, slot };
}

/*
 * @routine C1:EA98 BattleGfxAnimCall
 * WHAT IT DOES: Script command: plays another part of the script and comes back.
 * HOW: The part's address follows. Where the script stands is kept at $64EC, one place to a
 * slot, so a part that was called cannot call another.
 * WAITS: no.
 * Entry: nothing. Exit: 0 and the slot.
 */
struct r_a16_x16 BattleGfxAnimCall(void)
{
    u16 slot = rd16(animation_slot);

    wr16(slot_return_place + slot, rd16(anim_script_at));
    wr16(anim_script_at, rd16(rd24(anim_script_at)) - 1);
    return (struct r_a16_x16){ 0, slot };
}
