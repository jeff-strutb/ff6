/* repeated_attacks.c: attacks that turn out otherwise than ordered: thrown back, caught, followed by a second one, or
   fatal to who makes them. */
#include "battle/battle_commands.h"
#include "battle/battle_rules.h"
#include "battle/battle_script.h"
#include "battle/kefka_narshe.h"

s8 strokes_left;
bool targets_as_aimed;
bool misses_shown;
BattlerSet targets_kept;

/* One who throws an attack back, or strikes again, does so: at one target, if he finds any. False when he does not. */
static bool strike_again(u8 battler)
{
    u8 target;

    BattleTargetsSettle(battler);
    if (act_targets == 0) {
        return false;
    }
    target = BattleSlotOfBit(act_targets);
    if (strokes_left >= 0) {
        act_record.strokes.targets[strokes_left] = target;
        strokes_left--;
    } else {
        act_record.strokes.targets[battler] = target;
    }
    if (BattleAttackAvoided(battler, target)) {
        return true;
    }
    target_missed = false;
    strength_steps = 0;
    BattleRememberAttack(battler, target);
    BattleMarkStatesOfAttack(target);
    BattleHitEffect(battler, target);
    if (!target_missed) {
        act_record.throwers |= battler_bit(battler);
        BattleDamageToTarget(battler, target);
    }
    return true;
}

/*
 * @routine C2:3483 BattleBounceAttack
 * WHAT IT DOES: Lets every battler whose Reflect turned the attack back throw it at somebody else, with half its
 * strength. It also carries the further strokes of an attack that hits several times: the attacker is the only one of
 * `throwers` then, and goes on until none is left or he finds no target.
 * HOW: What makes the attack stronger holds for every stroke alike.
 */
void BattleBounceAttack(BattlerSet throwers, u8 attacker)
{
    bool many_strokes = strokes_left >= 0;

    BattleActRecordClear();
    targets_missed = 0;
    attack.flags_2 |= ATTACK_FINDS_OTHERS | ATTACK_NOT_REFLECTED;
    act_aim = AIM_OTHER_SIDE;
    act_aim_rules |= AIM_RULE_AFRESH | AIM_RULE_BOUNCED;
    if (many_strokes) {
        act_aim_rules &= (u8)~AIM_RULE_BOUNCED;
    }
    BattleOrderAdd((DisplayOrder){ .kind = many_strokes ? SHOW_STROKES : SHOW_THROWN_BACK,
                                   .number = act_shown_number });
    act_record.kind = many_strokes ? ACT_MANY_STROKES : ACT_THROWN_BACK;
    for (int i = 0; i < BATTLERS; i++) {
        act_record.strokes.targets[i] = NOBODY;
    }
    attack.strength /= 2;
    if (many_strokes) {
        attack.strength = BattleRaiseDamage(attack.strength);
    }

    for (int battler = BATTLERS - 1; battler >= 0; battler--) {
        if (throwers & battler_bit((u8)battler)) {
            while (strike_again((u8)battler) && strokes_left >= 0) {
            }
        }
    }
    strokes_left = -1;
    if (many_strokes) {
        act_record.throwers = battler_bit(attacker);
        for (int member = 0; member < MEMBERS; member++) {
            act_record.blocks[member] = 0;
        }
    }
    BattleDamageTakeAndShow(attacker);
    BattleActRecordAdd();
}

/* Who stands ready to catch a spell and can still act. Whoever was ready is so no more, unless he always is. */
static BattlerSet spell_catchers(void)
{
    BattlerSet catchers = 0;

    for (int battler = 0; battler < BATTLERS; battler++) {
        if (!(fighter_marks[battler] & MARK_HERE)
            || !(battler_act_marks[battler] & (ACT_MARK_RUNIC | ACT_MARK_RUNIC_ALWAYS))) {
            continue;
        }
        battler_act_marks[battler] &= (u8)~ACT_MARK_RUNIC;
        if (BattleStatusNoneOf((u8)battler, STATE_PETRIFY | STATE_WOUND | STATE_SLEEP | STATE_STOP | STATE_FREEZE
                                                | STATE_HIDDEN)) {
            catchers |= battler_bit((u8)battler);
        }
    }
    return catchers;
}

/*
 * @routine C2:385E BattleClearCasterStrength
 * WHAT IT DOES: Leaves the caster's level and magic out, so that only the attack's own power counts.
 */
static void BattleClearCasterStrength(void)
{
    attack.level = 0;
    attack.stat = 0;
}

/*
 * @routine C2:352B BattleRunicCatchesSpell
 * WHAT IT DOES: A spell that can be caught goes to those who stand ready for it, in place of its targets, and does
 * nothing but give them the magic points that it costs, dealt out among them.
 */
void BattleRunicCatchesSpell(u8 attacker)
{
    BattlerSet catchers;

    if (!(attack.flags_2 & ATTACK_CAN_BE_CAUGHT)) {
        return;
    }
    catchers = spell_catchers();
    if (catchers == 0) {
        return;
    }
    BattleNarsheSpellCaught(attacker);
    BattleKeepOrTakeTargets();
    targets_as_aimed = false;
    act_targets = catchers;
    attack.states = 0;
    attack.flags_1 = ATTACK_IGNORES_DEFENCE | ATTACK_NOT_SHARED;
    attack.flags_2 = ATTACK_NOT_REFLECTED | ATTACK_ON_MP;
    attack.flags_3 = ATTACK_HEALS | ATTACK_NEVER_MISSES;
    attack.flags_4 &= (u8)~(ATTACK_NEEDS_STATES | ATTACK_HAS_MESSAGE);
    attack.effect = EFFECT_NONE;
    attack.power = (u8)BattleDivide(attack.mp_cost, BattleCountBits(catchers), NULL);
    BattleClearCasterStrength();
    damage_varies = false;
    act_switches.start_shown_anew = true;
    act_aim_rules = AIM_RULE_NO_OTHERS;
}

/*
 * @routine C2:363E BattleWeaponSpellMayFollow
 * WHAT IT DOES: One time in four, a weapon that can cast a spell gets to cast it after the blow. Not while a jump still
 * has blows to come.
 */
void BattleWeaponSpellMayFollow(void)
{
    if ((act_shown_kind == COMMAND_JUMP && strikes_left != 0) || blow_spell == NOTHING) {
        return;
    }
    if (BattleRandomByte() < 0x40) {
        attack_waiting = blow_spell;
        act_switches.spell_follows = true;
        strikes_left++;
    }
}

/*
 * @routine C2:37EB BattleTakeFollowingSpell
 * WHAT IT DOES: If a spell waits, cast by a weapon, a rage, a sketch or an effect, makes it the attack to be carried
 * out now. It costs nothing and is not thrown back.
 * HOW: A weapon's spell keeps the blow's target, fallen or not, can be neither caught nor learnt, and always hits,
 * unless stamina can ward it off; then a miss is not shown. Nothing of the blow before holds for what follows: that it
 * hits hard, that the back row weakens it, or that the weapon is in both hands.
 */
void BattleTakeFollowingSpell(u8 attacker)
{
    u16 spell = attack_waiting;
    bool may_miss = false;

    if (spell == NOTHING) {
        return;
    }
    act_shown_number = spell;
    act_shown_kind = BattleCommandOfAttack(spell);
    BattleLoadCommand(act_shown_kind, spell);
    BattleTakeAttackerStrength(attacker);
    attack.mp_cost = 0;
    attack_waiting = NOTHING;
    act_switches.is_blow = false;
    act_switches.hits_hard = false;
    act_switches.back_row_weakens = false;
    act_switches.in_both_hands = false;
    act_switches.hurts_by_one = false;
    act_switches.after_blow = true;
    if (!act_switches.spell_follows) {
        targets_as_aimed = false;
    } else {
        act_switches.spell_follows = false;
        attack.flags_2 &= (u8)~(ATTACK_CAN_BE_LEARNT | ATTACK_CAN_BE_CAUGHT);
        act_aim_rules |= AIM_RULE_NO_OTHERS | AIM_RULE_FALLEN;
        act_aim = AIM_OTHER_SIDE;
        if (attack.flags_3 & ATTACK_BY_STAMINA) {
            misses_shown = false;
            may_miss = true;
        }
    }
    if (!may_miss) {
        attack.flags_3 |= ATTACK_NEVER_MISSES;
    }
    attack.flags_2 |= ATTACK_NOT_REFLECTED;
}

/*
 * @routine C2:3838 BattleDoomedAttackerDies
 * WHAT IT DOES: Makes this attack the last one of an attacker who is to fall apart when he next moves.
 */
void BattleDoomedAttackerDies(u8 attacker)
{
    if (battler_turn_marks[attacker].doomed) {
        battler_turn_marks[attacker].doomed = false;
        attack.flags_2 |= ATTACK_ENDS_ATTACKER;
    }
}

/*
 * @routine C2:3865 BattleKeepOrTakeTargets
 * WHAT IT DOES: Keeps the targets that were chosen for an attack, for whatever follows it; or, when they are not those
 * any more, takes the kept ones back.
 */
void BattleKeepOrTakeTargets(void)
{
    if (targets_as_aimed) {
        targets_kept = act_targets;
        targets_spare |= act_targets;
    } else {
        act_targets = targets_kept;
    }
}
