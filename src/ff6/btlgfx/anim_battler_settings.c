/* Battle animations: what the script sets for the battlers themselves. */
#include "ff6.h"

/* A slot's owner is at $6A38 and its target at $6A39: 0 to 3 for the party, from $84 on for
   enemies. A party member's record at $61B7 has 32 bytes. */
enum { IS_ENEMY = 0x80, FIRST_ENEMY = 4, RECORD_SHIFT = 5, PRIORITY = 0x30 };

/* The byte `at` places after the script command at work. */
static u8 script_byte(u16 at)
{
    return rd8(rd24(anim_script_at) + at);
}

/* Shows or hides a battler by bit 0 of the parameter: his bit in one of the two bytes that
   say who is shown. Says whether he is shown now. */
static bool show_or_hide(u32 shown, u16 number)
{
    u8 now;

    wr8(display_scratch_1, rd8(number_bits + number));
    if ((script_byte(0) & 1) != 0) {
        now = rd8(shown);
        now |= rd8(display_scratch_1);
        wr8(shown, now);
        return true;
    }
    wr8(display_scratch_1, rd8(display_scratch_1) ^ 0xFF);
    now = rd8(shown);
    now &= rd8(display_scratch_1);
    wr8(shown, now);
    return false;
}

/*
 * @routine C1:E2D3 BattleGfxAnimShowTarget
 * WHAT IT DOES: Script command: shows or hides the slot's target.
 * HOW: Bit 0 of the parameter shows, bit 7 says that the command is for an enemy; it does
 * nothing if the target is of the other side. $61AB has a bit for each enemy shown, $61AC
 * one for each party member.
 * WAITS: no.
 * Entry: acc: high byte 0. Exit: the slot.
 */
u16 BattleGfxAnimShowTarget(u16 acc)
{
    u16 slot = BattleGfxAnimFindOwnerRecord(acc).x;
    bool for_enemy = (script_byte(0) & IS_ENEMY) != 0;
    u8 target = rd8(slot_target + slot);
    bool is_enemy = (target & IS_ENEMY) != 0;

    if (for_enemy && is_enemy) {
        (void)show_or_hide(enemies_shown, W(HI(acc), (target & 0x0F) - FIRST_ENEMY));
    } else if (!for_enemy && !is_enemy) {
        (void)show_or_hide(members_targetable_a, W(HI(acc), target & 3));
    }
    return rd16(animation_slot);
}

/*
 * @routine C1:E33B BattleGfxAnimShowOwner
 * WHAT IT DOES: Script command: shows or hides the slot's owner.
 * HOW: As C1:E2D3. For a party member the Hide status in the display's copy of his record,
 * bit 5 of $2EC0, goes along with it.
 * WAITS: no.
 * Entry: acc: high byte 0. Exit: the slot.
 */
u16 BattleGfxAnimShowOwner(u16 acc)
{
    enum { STATUS_HIDE = 0x20 };
    struct r_x16_y16 at = BattleGfxAnimFindOwnerRecord(acc);
    bool for_enemy = (script_byte(0) & IS_ENEMY) != 0;
    u8 owner = rd8(slot_owner + at.x);
    bool is_enemy = (owner & IS_ENEMY) != 0;

    if (for_enemy && is_enemy) {
        (void)show_or_hide(enemies_shown, W(HI(acc), (owner & 0x0F) - FIRST_ENEMY));
    } else if (!for_enemy && !is_enemy) {
        if (show_or_hide(members_targetable_a, W(HI(acc), owner & 3))) {
            clear8(party_display_records + 18 + at.y, STATUS_HIDE);
        } else {
            set8(party_display_records + 18 + at.y, STATUS_HIDE);
        }
    }
    return rd16(animation_slot);
}

/* Puts the parameter in place of a sprite priority. */
static void set_priority(u32 attributes)
{
    u8 bits = rd8(attributes);

    bits &= (u8)~PRIORITY;
    bits |= script_byte(0);
    wr8(attributes, bits);
}

/*
 * @routine C1:E5D8 BattleGfxAnimSetTargetPriority
 * WHAT IT DOES: Script command: sets before or behind which layers the slot's target is
 * drawn.
 * HOW: The parameter replaces the priority bits, $30, of $61BD for a party member or of
 * $80DC for an enemy.
 * WAITS: no.
 * Entry: acc: high byte 0. Exit: the slot.
 */
u16 BattleGfxAnimSetTargetPriority(u16 acc)
{
    u16 slot = rd16(animation_slot);
    u8 target = rd8(slot_target + slot);

    if ((target & IS_ENEMY) != 0) {
        set_priority(enemy_layer + W(HI(acc), ((target & 0x7F) - FIRST_ENEMY) << 1));
    } else {
        set_priority(member_priority + W(HI(acc), target << RECORD_SHIFT));
    }
    return slot;
}

/*
 * @routine C1:E603 BattleGfxAnimSetOwnerPriority
 * WHAT IT DOES: Script command: sets before or behind which layers the slot's owner, a party
 * member, is drawn.
 * HOW: The parameter goes to $61BD of his record.
 * WAITS: no.
 * Entry: acc: high byte 0. Exit: the slot.
 */
u16 BattleGfxAnimSetOwnerPriority(u16 acc)
{
    struct r_x16_y16 at = BattleGfxAnimFindOwnerRecord(acc);

    wr8(member_priority + at.y, script_byte(0));
    return at.x;
}

/*
 * @routine C1:E71A BattleGfxAnimTurnTarget
 * WHAT IT DOES: Script command: sets which way an enemy that is the slot's target looks.
 * HOW: $80F3 becomes itself, the parameter and $617E, one exclusive or the other: with $617E
 * as it stands the enemy is turned round by a parameter of 1. Does nothing to party members.
 * WAITS: no.
 * Entry: acc: high byte 0. Exit: the slot.
 */
u16 BattleGfxAnimTurnTarget(u16 acc)
{
    u16 slot = rd16(animation_slot);
    u8 target = rd8(slot_target + slot);

    if ((target & IS_ENEMY) != 0) {
        u16 enemy = W(HI(acc), ((target & 0x0F) - FIRST_ENEMY) << 1);
        u8 facing = rd8(enemy_facing + enemy);

        facing ^= script_byte(0);
        facing ^= rd8(enemy_mirror_now + enemy);
        wr8(enemy_facing + enemy, facing);
    }
    return slot;
}

/*
 * @routine C1:E759 BattleGfxAnimSetAllPriorities
 * WHAT IT DOES: Script command: sets before or behind which layers all battlers are drawn.
 * HOW: The parameter goes to $61BD of the four party members, and with bit 0 set, for the
 * second half of the sprite tiles, to $80DC of the six enemies.
 * WAITS: no.
 * Entry: nothing. Exit: the value the enemies got, and the slot.
 */
struct r_a16_x16 BattleGfxAnimSetAllPriorities(void)
{
    enum { ENEMY_BYTES = 6 * 2 };
    u8 bits = script_byte(0);
    u16 i;

    wr8(member_priority, bits);
    wr8(member_1_priority, bits);
    wr8(member_2_priority, bits);
    wr8(member_3_priority, bits);
    bits = script_byte(0) | 1;
    for (i = 0; i != ENEMY_BYTES; i += 2) {
        wr8(enemy_layer + i, bits);
    }
    return (struct r_a16_x16){ bits, rd16(animation_slot) };
}

/*
 * @routine C1:E77B BattleGfxClearTrail
 * WHAT IT DOES: Forgets the past places of a party member's trail.
 * HOW: Clears the eight pairs of sprites at $62D6.
 * WAITS: no.
 * Entry: nothing. Exit: 0.
 */
u16 BattleGfxClearTrail(void)
{
    u16 i;

    for (i = 0; i != 0x40; i += 2) {
        wr16(trail_sprites + i, 0);
    }
    return 0;
}

/*
 * @routine C1:E78C BattleGfxAnimSetTrail
 * WHAT IT DOES: Script command: lets the slot's owner, if a party member, leave a trail of
 * his own images, or ends it.
 * HOW: Bit 7 of the parameter turns the trail on, the rest is the mask that says every how
 * many frames an image is kept. Turning it off clears the images.
 * WAITS: no.
 * Entry: acc: high byte 0. Exit: the owner for an enemy, else bit 7 of the parameter; the
 * slot.
 */
struct r_a16_x16 BattleGfxAnimSetTrail(u16 acc)
{
    enum { TRAIL_ON = 0x80 };
    u16 slot = rd16(animation_slot);
    u8 owner = rd8(slot_owner + slot);
    u8 on;

    if ((owner & IS_ENEMY) != 0) {
        return (struct r_a16_x16){ W(HI(acc), owner), slot };
    }
    wr8(trail_member, owner);
    wr8(trail_frame_mask, script_byte(0) & 0x7F);
    on = script_byte(0) & TRAIL_ON;
    wr8(trail_on, on);
    if (on != 0) {
        return (struct r_a16_x16){ W(HI(acc), on), slot };
    }
    return (struct r_a16_x16){ BattleGfxClearTrail(), slot };
}

/*
 * @routine C1:E7AB BattleGfxAnimSetFastSteps
 * WHAT IT DOES: Script command: sets whether the slot's owner, a party member, goes through
 * his poses twice as fast.
 * HOW: The parameter goes to $61D0 of his record.
 * WAITS: no.
 * Entry: acc: high byte 0. Exit: the slot.
 */
u16 BattleGfxAnimSetFastSteps(u16 acc)
{
    struct r_x16_y16 at = BattleGfxAnimFindOwnerRecord(acc);

    wr8(member_fast_steps + at.y, script_byte(0));
    return at.x;
}

/*
 * @routine C1:E7B4 BattleGfxAnimFindOwnerRecord
 * WHAT IT DOES: Finds the display record of the party member the slot belongs to.
 * HOW: 32 bytes for each member, counted from $61B7; the offset is also kept at $7AF8.
 * WAITS: no.
 * Entry: acc: high byte 0. Exit: x, the slot; y, the record's offset.
 */
struct r_x16_y16 BattleGfxAnimFindOwnerRecord(u16 acc)
{
    u16 slot = rd16(animation_slot);
    u16 record = W(HI(acc), rd8(slot_owner + slot) << RECORD_SHIFT);

    wr16(anim_owner_record, record);
    return (struct r_x16_y16){ slot, record };
}

/*
 * @routine C1:E7C4 BattleGfxAnimSetPoseRow
 * WHAT IT DOES: Script command: asks for a row of poses for the slot's owner, a party member.
 * HOW: The parameter goes to $61C0 of his record; 0 asks for none.
 * WAITS: no.
 * Entry: acc: high byte 0. Exit: the slot.
 */
u16 BattleGfxAnimSetPoseRow(u16 acc)
{
    struct r_x16_y16 at = BattleGfxAnimFindOwnerRecord(acc);

    wr8(member_asked_pose_row + at.y, script_byte(0));
    return at.x;
}
