/* anim_script_jumps.c: animation scripts that call a part of their own, or go on by a count. */
#include "btlgfx/btlgfx_anim_player.h"

/*
 * @routine C1:DC79 BattleGfxAnimJumpBySlotCount
 * WHAT IT DOES: Script command: jumps to one of several places, by which copy of its animation the slot is.
 */
void BattleGfxAnimJumpBySlotCount(void)
{
    anim_script_jump(anim_script + anim_slot->copy_number * 2);
}

/*
 * @routine C1:E51C BattleGfxAnimSkipUnlessInPlace
 * WHAT IT DOES: Script command: goes over as many bytes as it says unless the slot's owner is a party member who stands
 * in his place.
 */
void BattleGfxAnimSkipUnlessInPlace(void)
{
    u8 owner = anim_slot->owner;

    if (owner >= MEMBERS || member_figures[owner].stepped_out) {
        anim_script += *anim_script;
    }
}

/*
 * @routine C1:E90E BattleGfxAnimJumpByBlow
 * WHAT IT DOES: Script command: jumps to one of several places, with each blow of the attack to the next.
 */
void BattleGfxAnimJumpByBlow(void)
{
    anim_script_jump(anim_script + animation_tiles_kept * 2);
    animation_tiles_kept++;
}

/*
 * @routine C1:EA89 BattleGfxAnimReturn
 * WHAT IT DOES: Script command: ends a part of the script that was called, and goes on after the call.
 */
void BattleGfxAnimReturn(void)
{
    anim_script = anim_slot->shown.return_script + 1;
}

/*
 * @routine C1:EA98 BattleGfxAnimCall
 * WHAT IT DOES: Script command: plays another part of the script and comes back. That part cannot call another.
 */
void BattleGfxAnimCall(void)
{
    anim_slot->shown.return_script = anim_script;
    anim_script_jump(anim_script);
}
