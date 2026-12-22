/* Attacks that turn out otherwise than ordered: bounced, caught, followed by a second one, or fatal. */
#include "ff6.h"

enum {
    LAST_BATTLER = 0x12,    /* battlers are counted by twos: members 0 to 6, enemies 8 to 18 */
    NO_ATTACK = 0xFF
};

/*
 * @routine C2:3483 BattleBounceAttack
 * WHAT IT DOES: Lets every battler whose Reflect turned the attack back throw it at somebody else.
 * It also carries the further strokes of attacks that hit several times.
 * HOW: The battlers to act are the bits of $A6. The caller hands them over, for the record at $A0
 * is wiped here. The damage is halved. Each of them picks a target, and hit, status, special effect
 * and damage run as for a first attack. The record at $A0 gets the target of each battler, or of each
 * stroke while the counter at $3405 is running; a battler goes again until that counter is below zero.
 * WAITS: no.
 * Entry: the battlers who throw it back, x the battler whose attack it was. Exit: nothing.
 */
void BattleBounceAttack(u16 throwers, u8 x)
{
    u8 action, battler;
    int i;

    BattleActRecordClear();
    wr16(targets_missed, 0);
    set8(attack_flags_2, 0x22);
    wr8(act_aim, 0x40);
    set8(act_aim_bits, 0x50);
    wr8(display_order + 2, rd8(act_shown_number));
    if (rd8(strokes_left) & 0x80) {
        action = 0x09;
    } else {
        clear8(act_aim_bits, 0x10);
        action = 0x15;
    }
    BattleOrderAddKind(action);
    for (i = 9; i >= 0; i--) {
        wr8(act_record_flags + (u32)i, 0xFF);
    }
    wr16(attack_strength, rd16(attack_strength) >> 1);

    battler = LAST_BATTLER;
    for (;;) {
        u16 bits = rd16(battler_bit + battler) & throwers;
        u16 targets = 0;

        if (bits != 0) {
            BattleTargetsSettle(battler);
            targets = rd16(act_targets);
        }
        if (targets != 0) {
            u8 target = BattleSlotOfBit(targets);
            u8 slot = battler >> 1;
            u8 strokes = rd8(strokes_left);

            if (!(strokes & 0x80)) {
                dec8(strokes_left);
                slot = strokes;
            }
            wr8(DP(act_record_flags, slot), target >> 1);
            if (!BattleAttackAvoided(battler, target)) {
                wr16(target_missed, 0);
                BattleRememberAttack(battler, target);
                BattleMarkStatesOfAttack(target);
                /* the carry is still clear from the hit */
                BattleHitEffect(battler, target, false);
                if (rd16(target_missed) == 0) {
                    set16(act_record_throwers, rd16(battler_bit + battler));
                    BattleDamageToTarget(battler, target);
                }
            }
            if (!(rd8(strokes_left) & 0x80)) {
                continue;
            }
        }
        if (battler == 0) {
            break;
        }
        battler = (u8)(battler - 2);
    }

    if ((rd16(act_aim_bits) & 0x0010) == 0) {
        wr16(act_record_throwers, rd16(battler_bit + x));
        wr16(act_record_blocks, 0);
        wr16(act_record_blocks + 2, 0);
    }
    BattleDamageTakeAndShow(x);
    BattleActRecordAdd();
}

/*
 * @routine C2:352B BattleRunicCatchesSpell
 * WHAT IT DOES: For attacks with bit 3 of $11A3: looks for battlers who stand ready to catch a spell
 * (bits 1 or 2 at $3E4C) and, if any can still act, makes them the targets in place of the chosen ones.
 * HOW: Bit 2 of each is taken off, and those free of the bad states are gathered in $EE. The
 * attack then only gives them MP: it sets no status and has no special effect, and its power is
 * the MP cost at $11A5 divided by their number.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleRunicCatchesSpell(void)
{
    u8 battler, count, low, high;

    if (!(rd8(attack_flags_2) & 0x08)) {
        return;
    }
    wr8(battle_scratch_1, 0);
    wr8(battle_scratch_1 + 1, 0);
    for (battler = LAST_BATTLER;; battler = (u8)(battler - 2)) {
        if (rd8(fighter_marks + battler) & 0x01) {
            u8 marks = rd8(battler_act_marks + battler);

            if (marks & 0x06) {
                wr8(battler_act_marks + battler, marks & 0xFB);
                if (BattleStatusNoneOf(battler, 0x2210, 0x80C0)) {
                    set16(battle_scratch_1, rd16(battler_bit + battler));
                }
            }
        }
        if (battler == 0) {
            break;
        }
    }
    low = rd8(battle_scratch_1);
    high = rd8(battle_scratch_1 + 1);
    if ((low | high) == 0) {
        return;
    }

    (void)BattleKeepOrTakeTargets();
    wr8(targets_as_aimed, 0);
    {
        u16 catchers = rd16(battle_scratch_1);
        wr16(act_targets, catchers);
        count = BattleCountBits_a16(catchers);
    }
    wr16(attack_states, 0);
    wr16(hand_attack, 0);
    wr16(attack_flags_2, 0x2182);
    wr8(attack_flags_1, 0x60);
    wr8(attack_power, LO(BattleDivide(rd8(attack_mp_cost), count).a));
    BattleClearCasterStrength();
    wr8(damage_varies, 0);
    clear8(act_switches, 0x40);
    wr8(act_aim_bits, 0x04);
    clear8(attack_flags_4, 0x03);
    wr8(attack_effect, 0);
}

/*
 * @routine C2:363E BattleWeaponSpellMayFollow
 * WHAT IT DOES: One time in four, a weapon that can cast a spell gets to cast it after the blow.
 * HOW: Bit 6 of $3A89 says the weapon has a spell, its low six bits which one. Not when command
 * $16 still has blows to come. The spell's number goes to $3400 and one more blow to $3A70.
 * WAITS: no.
 * Entry: a, of which only the high byte lives on. Exit: what the last test left in A.
 */
u16 BattleWeaponSpellMayFollow(u16 a)
{
    enum { COMMAND_JUMP = 0x16 };
    u8 spell, roll;

    if (rd8(act_shown_kind) == COMMAND_JUMP) {
        u8 blows = rd8(strikes_left);
        if (blows != 0) {
            BattleAttackReturn();
            return W(HI(a), blows);
        }
    }
    spell = rd8(blow_spell);
    if (!(spell & 0x40)) {
        BattleAttackReturn();
        return W(HI(a), spell);
    }
    roll = BattleRandomByte();
    if (roll >= 0x40) {
        BattleAttackReturn();
        return W(spell, roll);
    }
    wr8(attack_waiting, spell & 0x3F);
    clear8(act_switches, 0x10);
    inc8(strikes_left);
    BattleAttackReturn();
    return W(roll, 0x10);
}

/*
 * @routine C2:3665 BattleAttackReturn
 * WHAT IT DOES: Nothing: the way out for the routines around it, and the entry in the table of
 * attack messages of a kind that is not used.
 * HOW: Returns.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleAttackReturn(void)
{
}

/*
 * @routine C2:37EB BattleTakeFollowingSpell
 * WHAT IT DOES: If a spell waits at $3400 (cast by a weapon, a Rage, a sketch or an effect), makes
 * it the attack to be carried out now.
 * HOW: Finds the command the spell belongs to, loads the spell and its caster's strength, and frees
 * the waiting place. A spell from a weapon (bit 4 of $B2 clear) keeps its target and can be
 * followed whether or not the target lives; unless its data has bit 4 of $11A4 it cannot miss.
 * WAITS: no.
 * Entry: x the attacker. Exit: nothing.
 */
void BattleTakeFollowingSpell(u8 x)
{
    u8 spell = rd8(attack_waiting);
    u16 command;
    bool may_miss = false;

    if (spell == NO_ATTACK) {
        return;
    }
    wr8(act_shown_number, spell);
    command = BattleCommandOfAttack(spell).a;
    wr8(act_shown_kind, LO(command));
    (void)BattleLoadCommand(command);
    BattleTakeAttackerStrength(x);
    wr8(attack_mp_cost, 0);
    wr8(attack_waiting, NO_ATTACK);
    set8(act_switches, 0x02);
    if (rd8(act_switches) & 0x10) {
        wr8(targets_as_aimed, 0);
    } else {
        clear8(attack_flags_2, 0x0C);
        set8(act_aim_bits, 0x0C);
        wr8(act_aim, 0x40);
        if (rd8(attack_flags_3) & 0x10) {
            wr8(misses_shown, 0);
            may_miss = true;
        }
    }
    if (!may_miss) {
        set8(attack_flags_3, 0x20);
    }
    set8(attack_flags_2, 0x02);
}

/*
 * @routine C2:3838 BattleDoomedAttackerDies
 * WHAT IT DOES: Makes this attack the last one of an attacker who is to fall apart when he next moves.
 * HOW: Bit 2 of $3205 is clear for such a one. It is set again, and bit 6 of $11A3 tells the attack to
 * kill the attacker afterwards.
 * WAITS: no.
 * Entry: x the attacker. Exit: nothing.
 */
void BattleDoomedAttackerDies(u8 x)
{
    u8 flags = rd8(battler_turn_bits + x);

    if (!(flags & 0x04)) {
        wr8(battler_turn_bits + x, flags | 0x04);
        set8(attack_flags_2, 0x40);
    }
}

/*
 * @routine C2:385E BattleClearCasterStrength
 * WHAT IT DOES: Sets the caster's level and power to zero, so that only the attack's own power counts.
 * HOW: Clears $11AF, then $11AE.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleClearCasterStrength(void)
{
    wr8(attack_level, 0);
    wr8(attack_stat, 0);
}

/*
 * @routine C2:3865 BattleKeepOrTakeTargets
 * WHAT IT DOES: Keeps the targets of an attack for a second one, or takes the kept ones back.
 * HOW: With the top bit of $3415 set, the targets at $B8 are kept at $3A30 and added to $3A4E;
 * without it, those at $3A30 are the targets again.
 * WAITS: no.
 * Entry: nothing. Exit: the targets.
 */
u16 BattleKeepOrTakeTargets(void)
{
    u16 targets;

    if (rd16(damage_varies) & 0x8000) {
        targets = rd16(act_targets);
        wr16(targets_kept, targets);
        set16(targets_spare, targets);
    } else {
        targets = rd16(targets_kept);
        wr16(act_targets, targets);
    }
    return targets;
}
