/* strike_loop.c: an attack from its aim to its last strike: who is hit, what it costs, what it does. */
#include "battle/battle_commands.h"
#include "battle/battle_flow.h"
#include "battle/battle_rules.h"
#include "battle/battle_script.h"

u8 battler_requests[BATTLERS];
u8 strength_steps;
s8 strikes_left;
u8 dog_answers_for;
u8 target_count;
bool target_missed;
BattlerSet mimic_jump_targets;
u8 monsters_seen_to_fall;

/* Loads a blow with the weapon when no other attack is waiting: each strike that is left takes the other hand. False
   when that hand does not strike. */
static bool load_blow(u8 attacker)
{
    if (attack_waiting != NOTHING || blow_command == NO_COMMAND) {
        return true;
    }
    act_shown_kind = blow_command;
    act_switches.is_blow = true;
    act_switches.after_blow = false;
    BattleLoadCommand(blow_command, 0);
    BattleLoadWeapon(attacker, strikes_left % 2 == 0);
    if (attack.power == 0) {
        return false;
    }
    if (blow_command == COMMAND_CAPTURE) {
        attack.effect = EFFECT_STEAL;           /* in place of the weapon's own */
    }
    return true;
}

/* Settles how the strike picks its targets, before the attack is announced. */
static void settle_aim(void)
{
    if (act_switches.aimed_before || !(attack.flags_2 & ATTACK_FINDS_OTHERS)) {
        act_aim_rules |= AIM_RULE_NO_OTHERS;
    }
    act_switches.aimed_before = true;
    if (act_targets == 0 && !act_switches.may_have_no_target) {
        act_aim_rules &= (u8)~AIM_RULE_NO_OTHERS;
    }
    if (!targets_as_aimed) {
        act_aim_rules |= AIM_RULE_AFRESH;
    }
    if (act_switches.hits_nobody) {
        act_aim_rules |= AIM_RULE_NO_OTHERS;
        act_targets = 0;
    }
}

/* Magic that costs points does not come from the mute, nor from an imp, but for the imp spell itself. */
static bool cannot_cast(u8 caster)
{
    enum { ATTACK_IMP = 0x23 };

    if (attack.mp_cost == 0) {
        return false;
    }
    return (fighters[caster].states & STATE_MUTE)
        || ((fighters[caster].states & STATE_IMP) && attack_used != ATTACK_IMP);
}

/* A monster's special attack: a state, more strength, a drain, or taking a state off. */
static void add_special_attack(u8 monster)
{
    enum { MORE_STRENGTH = 0x20, DRAINS_HP = 0x30, DRAINS_MP = 0x31, KIND_BITS = 0x3F };
    u8 kind = special_attack[monster] & KIND_BITS;

    act_switches.is_blow = false;
    act_record.at.special_attack = true;
    act_shown_detail = special_attack_picture[monster];
    if (special_attack[monster] & SPECIAL_NO_DAMAGE) {
        attack.power = 0;
        attack.flags_4 |= ATTACK_NEEDS_STATES;
    }
    if (special_attack[monster] & SPECIAL_SURE) {
        attack.flags_3 |= ATTACK_NEVER_MISSES;
    }
    if (kind < MORE_STRENGTH) {
        attack.states |= (States)1 << kind;
    } else if (kind < DRAINS_HP) {
        strength_steps += kind - MORE_STRENGTH + 1;
    } else if (kind == DRAINS_HP) {
        attack.flags_3 |= ATTACK_DRAINS;
    } else if (kind == DRAINS_MP) {
        attack.flags_3 |= ATTACK_DRAINS;
        attack.flags_2 |= ATTACK_ON_MP;
    } else {
        attack.flags_3 |= ATTACK_CLEARS_STATES;
        attack.states |= STATE_REFLECT;
    }
}

/* Whether the strike is one of the hard ones, worth two steps more: always for a monster that is strong as an imp, else
   one in 32 of the blows that go over to the other side. */
static bool hits_hard(u8 attacker)
{
    if ((fighters[attacker].nature & NATURE_STRONG_AS_IMP) && (fighters[attacker].states & STATE_IMP)) {
        return true;
    }
    if (act_switches.hits_hard) {
        return true;
    }
    if (!act_switches.is_blow || !(act_aim_rules & AIM_RULE_CROSSES)) {
        return false;
    }
    return BattleRandomByte() < 8 && target_count != 0;
}

/* What makes the strike stronger, by steps of half its strength, and what halves it. */
static void weigh_strength(u8 attacker)
{
    if (fighters[attacker].states & STATE_MORPH) {
        strength_steps += 2;
    }
    if ((attack.flags_1 & ATTACK_PHYSICAL) && (fighters[attacker].states & STATE_BERSERK)) {
        strength_steps++;
    }
    if (!(attack.flags_1 & ATTACK_NOT_SHARED) && target_count >= 2) {
        attack.strength /= 2;
    }
    if (act_switches.back_row_weakens && (fighter_marks[attacker] & MARK_BACK_ROW)) {
        attack.strength /= 2;
    }
}

/* Whether the attacker's magic points reach for the act. */
static bool can_pay(u8 attacker)
{
    return fighters[attacker].mp >= act_mp_cost;
}

/* Takes the act's cost from the attacker's magic points. If they do not reach, that is shown, a monster does not even
   move, and the strike comes to nothing. */
static bool pay_cost(u8 attacker)
{
    enum { MESSAGE_NOT_ENOUGH_MP = 0x28 };
    u16 cost = act_mp_cost;
    bool reaches = can_pay(attacker);

    if (cost == 0) {
        return true;
    }
    act_mp_cost = 0;
    if (reaches) {
        fighters[attacker].mp -= cost;
        battler_requests[attacker] |= REQUEST_SPELL_LIST;
        BattlePointsNote();
        return true;
    }
    act_switches.not_cast = true;
    if (attacker >= MEMBERS) {
        act_shown_kind = SHOWN_NOTHING;
    }
    BattleShowAttack();
    act_record.at.aimed = 0;
    act_record.at.hit = 0;
    attack.flags_4 &= (u8)~ATTACK_HAS_MESSAGE;
    BattleOrderAdd((DisplayOrder){ .kind = SHOW_MESSAGE, .what = MESSAGE_NOT_ENOUGH_MP });
    BattleActRecordAdd();
    return false;
}

/* Works the strike out on one target it reaches. Who is not touched after all counts as missed. The steps of strength
   that are counted here are this target's alone. */
static void strike_target(u8 attacker, u8 target)
{
    act_record.at.hit &= (BattlerSet)~battler_bit(target);
    strength_steps = 0;
    if (struck_in_back & battler_bit(target)) {
        strength_steps++;
    }
    BattleRememberAttack(attacker, target);
    if (target == monster_gone_inside) {
        return;
    }
    target_missed = false;
    BattleMarkStatesOfAttack(target);
    BattleHitEffect(attacker, target);
    if (!target_missed) {
        act_record.at.hit |= battler_bit(target);
        BattleDamageToTarget(attacker, target);
    }
}

/* Whoever controls him has the list of his attacks made anew: he may have fewer magic points now. */
static void controller_list_anew(u8 attacker)
{
    u8 controller = battler_controlled_by(attacker);

    if (controller != NOBODY) {
        BattleMenuForControlled(controller, attacker);
    }
}

/* The monsters whom an earlier strike of this act has felled for good and who have nothing left to do. */
static u8 felled_before(void)
{
    u8 felled = 0;

    for (u8 battler = MEMBERS; battler < BATTLERS; battler++) {
        const u8 monster = monsters_of(battler_bit(battler));

        if ((fighter_marks[battler] & MARK_HERE) && !(battlers_off_ground & battler_bit(battler))
            && !((monsters_fallen | monsters_seen_to_fall) & monster)
            && !BattleStatusNoneOf(battler, STATE_WOUND | STATE_PETRIFY | STATE_ZOMBIE)
            && ((battler_act_marks[battler] & ACT_MARK_GOES_AT_ONCE) || !BattleHasLastAct(battler))) {
            felled |= monster;
        }
    }
    return felled;
}

/*
 * WHAT IT DOES: Before a strike at somebody else, has the monsters that the strikes before it have felled be seen to
 * fall. Else they would stand there unharmed while the attacker turns to another.
 * HOW: One whom this strike is aimed at once more, as a weapon's spell is, falls after it. A jump with nobody left to
 * land on does not go for those who have been seen to fall, if there are others.
 */
static void show_felled(void)
{
    u8 felled;
    BattlerSet others;

    if (act_record.at.aimed == 0) {
        return;
    }
    felled = felled_before() & (u8)~monsters_of(act_record.at.aimed);
    if (felled == 0) {
        return;
    }
    BattleOrderAdd((DisplayOrder){ .kind = SHOW_FALL, .what = felled });
    monsters_seen_to_fall |= felled;
    others = targets_spare & (BattlerSet)~battlers_from(0, felled);
    if (others != 0) {
        targets_spare = others;
    }
}

/*
 * @routine C2:3292 BattleStrikeTargets
 * WHAT IT DOES: One strike at all its targets: the cost, who is missed, how hard it is, and what it does to each.
 * HOW: An effect may turn the attack into several strokes: then nothing more is done here, and BattleBounceAttack
 * carries them out.
 */
static void BattleStrikeTargets(u8 attacker)
{
    enum { SHOWN_CAUGHT = 0x25 };

    targets_missed = 0;
    struck_in_back = 0;
    BattleActRecordClear();
    BattleTargetsSettle(attacker);
    target_count = BattleCountBits(act_targets);
    BattleCoverPickGuard(attacker);
    BattleActRecordFill(attacker);
    BattleKeepOrTakeTargets();
    show_felled();
    if (!pay_cost(attacker)) {
        return;
    }
    if (announce_kind == ANNOUNCE_SPECIAL_ATTACK && !act_switches.after_blow) {
        add_special_attack(attacker);
    }
    if (act_switches.start_shown_anew) {
        act_switches.start_shown_anew = false;
        BattleOrderAdd((DisplayOrder){ .kind = SHOW_ACT, .what = SHOWN_CAUGHT });
        BattleActRecordAdd();
        act_record.at.actor_stays = false;
    }
    weigh_strength(attacker);
    BattleMarkBacks(attacker);
    BattleAttackEffect(attacker);
    if (strokes_left >= 0) {
        return;
    }

    for (int target = BATTLERS - 1; target >= 0; target--) {
        if ((act_record.at.hit & battler_bit((u8)target)) && BattleAttackAvoided(attacker, (u8)target)) {
            act_record.at.hit &= (BattlerSet)~battler_bit((u8)target);
        }
    }
    if ((!misses_shown && act_record.at.hit == 0) || (!empty_act_shown && act_record.at.aimed == 0)) {
        act_shown_kind = SHOWN_NOTHING;
    }
    if (hits_hard(attacker)) {
        strength_steps += 2;
        act_record.at.hard_blow = true;
    }
    BattleShowAttack();
    attack.strength = BattleRaiseDamage(attack.strength);
    if (attack.flags_2 & ATTACK_ENDS_ATTACKER) {
        BattleMarkDead(attacker, attacker, (attack.flags_2 & ATTACK_ON_MP) != 0);
    }
    controller_list_anew(attacker);

    for (int target = BATTLERS - 1; target >= 0; target--) {
        if (act_record.at.hit & battler_bit((u8)target)) {
            strike_target(attacker, (u8)target);
        }
    }
    BattleDamageTakeAndShow(attacker);
    BattleStragoSeesLore();
    if (act_record.at.hit == 0) {
        attack.flags_4 &= (u8)~ATTACK_HAS_MESSAGE;
    }
    BattleActRecordAdd();
}

/* The messages that belong to a strike: the act's own, and the one of a monster's attack. */
static void show_messages(u8 attacker)
{
    if (act_message != NOTHING) {
        BattleOrderAdd((DisplayOrder){ .kind = SHOW_MESSAGE, .what = act_message });
        act_message = NOTHING;
    }
    if ((attack.flags_4 & ATTACK_HAS_MESSAGE) && attacker >= MEMBERS) {
        BattleOrderAdd((DisplayOrder){ .kind = SHOW_MESSAGE, .what = act_shown_number });
    }
}

/* One strike, all but its loading and its tidying up. */
static void strike(u8 attacker)
{
    BattleTakeFollowingSpell(attacker);
    settle_aim();
    BattleShowAttackName(attacker);
    if (attack_lender != NOBODY) {
        attacker = attack_lender;
    }
    if (command_given.command == COMMAND_LORE_WITH_REQUEST) {
        act_targets = 0;
        act_aim_rules = AIM_RULE_NO_OTHERS;
    }
    if (cannot_cast(attacker)) {
        act_switches.not_cast = true;
        BattleOrderAdd((DisplayOrder){ .kind = SHOW_POSE_ENDS, .what = attacker });
        return;
    }
    if (can_pay(attacker)) {
        BattleRunicCatchesSpell(attacker);
    }
    BattleDoomedAttackerDies(attacker);
    BattlePowerOfAttack(attacker);
    BattleDamageRelics(attacker);
    BattleStrikeTargets(attacker);
    if (strokes_left >= 0 || (!(attack.flags_1 & ATTACK_PHYSICAL) && act_record.at.bounced != 0)) {
        BattleBounceAttack(act_record.at.bounced, attacker);
    }
    act_targets = targets_kept;
    BattleSettleStates();
    BattleWeaponSpellMayFollow();
    show_messages(attacker);
}

/*
 * @routine C2:317B BattleCarryOutAttack
 * WHAT IT DOES: Carries out the loaded attack, and goes on for every strike that is still to come: with the other
 * hand, or with a spell that waits.
 * HOW: Magic that costs points fails for the mute and for imps. An attack can have the figures of another battler. If
 * it was thrown back at some, it is played a second time against who threw it.
 */
void BattleCarryOutAttack(u8 attacker)
{
    do {
        strength_steps = strength_steps_of_act;
        golem_shields = NOBODY;
        dog_shields = NOBODY;
        if (load_blow(attacker)) {
            strike(attacker);
        }
        damage_varies = true;
        targets_as_aimed = true;
        misses_shown = true;
        if (dog_shields != NOBODY) {
            dog_answers_for = dog_shields;
        }
        strikes_left--;
    } while (strikes_left >= 0);
}

/* The targets are struck wherever they are and in whatever state. */
static void strike_whoever(u8 battler, BattlerSet targets)
{
    act_switches.finds_the_vanished = true;
    act_aim_rules |= AIM_RULE_NO_OTHERS | AIM_RULE_FALLEN;
    leave_out_off_ground = false;
    act_targets = targets;
    BattleCarryOutAttack(battler);
}

/*
 * @routine C2:3167 BattleStrikeSelf
 * WHAT IT DOES: Has a battler carry out the loaded attack on himself, wherever he is and in whatever state.
 */
void BattleStrikeSelf(u8 battler)
{
    strike_whoever(battler, battler_bit(battler));
}

void BattleStrikeParty(u8 battler)
{
    BattlerSet here = 0;

    for (u8 member = 0; member < MEMBERS; member++) {
        if (fighter_marks[member] & MARK_HERE) {
            here |= battler_bit(member);
        }
    }
    act_aim |= AIM_SIDE;
    strike_whoever(battler, here);
}
