/* hit_effects.c: what an attack's special effect does to each target it hits. */
#include "battle/battle_commands.h"
#include "battle/battle_flow.h"
#include "battle/battle_rules.h"
#include "battle/kefka_worldfall.h"

bool answers_allowed;
bool empty_act_shown;
u8 members_lost_for_good;
u8 members_swallowed;
BattlerSet battlers_going;

/*
 * @routine C2:3B1B BattleHitMiss
 * WHAT IT DOES: Turns the hit on this target into a miss.
 */
static void BattleHitMiss(u8 target)
{
    target_missed = true;
    targets_missed |= battler_bit(target);
    act_record.at.hit &= (BattlerSet)~battler_bit(target);
}

/*
 * @routine C2:3890 BattleKillOutright
 * WHAT IT DOES: One time in four, and if the target's stamina does not save it, kills the target at once; the undead
 * every time if it is certain for them.
 * HOW: Not those who are safe from it, and not while a jump has further blows to come. The death has a picture of its
 * own, a spell's; an enemy cut in two is gone from the field with it.
 */
static void BattleKillOutright(u8 target, u8 picture, bool certain_for_undead)
{
    enum { CUT_IN_TWO = 0xEE };

    if (fighter_marks[target] & MARK_SAFE_FROM_DEATH) {
        return;
    }
    if (!(certain_for_undead && (fighters[target].nature & NATURE_UNDEAD))) {
        if (BattleRandomByte() >= 0x40 || BattleRollStamina(target)) {
            return;
        }
    }
    if (strikes_left != 0 && act_shown_kind == COMMAND_JUMP) {
        return;
    }
    act_record.at.hit |= battler_bit(target);
    act_record.at.actor_stays = true;
    targets_spare &= (BattlerSet)~battler_bit(target);
    BattleStatusGive(STATE_WOUND, target);
    if (picture == CUT_IN_TWO && target >= MEMBERS) {
        BattleStatusGive(STATE_HIDDEN, target);
    }
    empty_act_shown = false;
    attack.power = 0;
    act_shown_kind = COMMAND_MAGIC;
    act_shown_number = picture;
    BattleShowAttack();
    BattleActRecordAdd();
}

/*
 * @routine C2:388D BattleHitCleave
 * WHAT IT DOES: May kill the target outright by cutting it in two. The undead have no worse a chance.
 */
static void BattleHitCleave(u8 target)
{
    BattleKillOutright(target, 0xEE, false);
}

/*
 * @routine C2:38F2 BattleHitManEater
 * WHAT IT DOES: Doubles the damage to human targets.
 */
static void BattleHitManEater(u8 target)
{
    if (fighters[target].nature & NATURE_HUMAN) {
        strength_steps += 2;
    }
}

/*
 * @routine C2:38FE BattleHitSniper
 * WHAT IT DOES: Half the time the blow is stronger by a half. In a plain Fight against a floating target it is then
 * three halves stronger still, and is shown as the weapon being thrown.
 */
static void BattleHitSniper(u8 target)
{
    if (!BattleTossCoin()) {
        return;
    }
    strength_steps++;
    if (BattleStatusNoneOf(target, STATE_FLOAT) || act_shown_kind != COMMAND_FIGHT) {
        return;
    }
    strength_steps += 3;
    act_shown_kind = COMMAND_THROW;
    act_shown_number = act_shown_detail - 1;
    BattleShowAttackInstead();
}

/*
 * @routine C2:3922 BattleHitSameLevel
 * WHAT IT DOES: Eight times the damage if the attacker and the target have the same level.
 */
static void BattleHitSameLevel(u8 attacker, u8 target)
{
    if (fighters[attacker].level == fighters[target].level) {
        strength_steps += 14;
    }
}

/*
 * @routine C2:3934 BattleHitMakeJump
 * WHAT IT DOES: Makes the target jump at once, with no target chosen: a Jump goes before all the acts of his turns.
 */
static void BattleHitMakeJump(u8 target)
{
    u8 first = turn_queue[target];
    u8 place;

    BattlePutRightLater(REQUEST_JUMP, target);
    place = BattleEntryNew();
    waiting_acts[place] = (WaitingAct){
        .act = { .command = COMMAND_JUMP, .what = 0 }, .next = first != NO_ACT ? first : place
    };
    turn_queue[target] = place;
}

/*
 * @routine C2:396C BattleHitSendAway
 * WHAT IT DOES: Sends the target out of the battle.
 */
static void BattleHitSendAway(u8 target)
{
    battlers_going |= battler_bit(target);
    members_gone |= members_of(battler_bit(target));
    monsters_fallen |= monsters_of(battler_bit(target));
}

/*
 * @routine C2:395E BattleHitSendAwayKept
 * WHAT IT DOES: Swallows the target: it is out of the battle, which ends when all members are.
 */
static void BattleHitSendAwayKept(u8 target)
{
    members_swallowed |= members_of(battler_bit(target));
    BattleHitSendAway(target);
}

/*
 * @routine C2:3966 BattleHitSendAwayForGood
 * WHAT IT DOES: Sends the target out of the battle; a member leaves the party with it.
 */
static void BattleHitSendAwayForGood(u8 target)
{
    members_lost_for_good |= members_of(battler_bit(target));
    BattleHitSendAway(target);
}

/*
 * @routine C2:3978 BattleHitHalveLevel
 * WHAT IT DOES: Halves the target's level, rounding up.
 */
static void BattleHitHalveLevel(u8 target)
{
    fighters[target].level = (u8)((fighters[target].level + 1) / 2);
}

/*
 * @routine C2:3980 BattleHitChangeRow
 * WHAT IT DOES: Sends the target to the other row.
 */
static void BattleHitChangeRow(u8 target)
{
    fighter_marks[target] ^= MARK_BACK_ROW;
}

/*
 * @routine C2:3989 BattleHitNewWeakness
 * WHAT IT DOES: Gives the target one weak element by chance, and one it absorbs. All but the weak one do nothing to it.
 */
static void BattleHitNewWeakness(u8 target)
{
    u8 weak = (u8)BattlePickOneBit(0xFF);
    u8 others = (u8)~weak;

    fighters[target].weak = weak;
    fighters[target].halves &= others;
    fighters[target].immune = others;
    fighters[target].absorbs = (u8)BattlePickOneBit(others);
}

/*
 * @routine C2:3A3C BattleHitTurnIntoItem
 * WHAT IT DOES: Tries to change an enemy into an item for the attacker.
 * HOW: Two coins choose one of the four items of the enemy's group. The item is named, where the attack was to be
 * shown, before it is known whether it comes to that, and the attack is shown after it.
 */
static void BattleHitTurnIntoItem(u8 attacker, u8 target)
{
    enum { MESSAGE_CHANGES = 0x1D };
    const Fighter *enemy = &fighters[target];
    u8 choice, item;

    if (target < MEMBERS) {
        BattleHitMiss(target);
        return;
    }
    choice = BattleTossCoin() ? 2 : 0;
    choice += BattleTossCoin() ? 1 : 0;
    item = change_to_items[enemy->change_group][choice];
    message_values[0] = item;
    BattleRewriteShown((DisplayOrder){ .kind = SHOW_MESSAGE, .what = MESSAGE_CHANGES });
    BattleShowAttack();
    if (BattleRandomByte() >= change_to_item_chances[enemy->change_chance]) {
        BattleHitMiss(target);
        return;
    }
    BattleItemTakeInHand(attacker, item);
    items_to_hand_back |= members_of(battler_bit(attacker));
    BattleStatusGive(STATE_WOUND, target);
}

/*
 * @routine C2:3A8D BattleHitAddWeakness
 * WHAT IT DOES: Makes the target weak to one more element, by chance, and says which. That element is taken out of
 * those it halves, absorbs and is immune to. It misses when none is left that is not switched off.
 */
static void BattleHitAddWeakness(u8 target)
{
    enum { MESSAGES_FOR_ELEMENTS = 0x0B };
    Fighter *fighter = &fighters[target];
    u8 element = (u8)BattlePickOneBit((u8)~(fighter->weak | elements_switched_off));

    if (element == 0) {
        BattleHitMiss(target);
        return;
    }
    act_message = MESSAGES_FOR_ELEMENTS + BattleHighestBit(element);
    fighter->weak |= element;
    fighter->halves &= (u8)~element;
    fighter->absorbs &= (u8)~element;
    fighter->immune &= (u8)~element;
}

/*
 * @routine C2:3AC5 BattleHitControl
 * WHAT IT DOES: Puts an enemy under the attacker's control, if it can be done and the contest of levels allows.
 * HOW: Not members, enemies who are safe from it, those controlled already or in a state that forbids it. The member's
 * menu is filled with the enemy's attacks.
 */
static void BattleHitControl(u8 attacker, u8 target)
{
    enum { MESSAGE_CANNOT = 0x04 };
    const States forbids = STATE_ZOMBIE | STATE_VANISH | STATE_PETRIFY | STATE_WOUND | STATE_BERSERK | STATE_MUDDLE
        | STATE_SLEEP | STATE_RAGE | STATE_MORPH | STATE_HIDDEN;

    if (target < MEMBERS || (fighters[target].traits & TRAIT_NO_CONTROL) || !BattleStatusNoneOf(target, forbids)
        || battler_controlled_by(target) != NOBODY) {
        act_message = MESSAGE_CANNOT;
        BattleHitMiss(target);
        return;
    }
    if (BattleLevelContest(attacker, target, (fighters[attacker].skill_relics & RELIC_CONTROLS_BETTER) != 0)) {
        BattleHitMiss(target);
        return;
    }
    fighters[attacker].ties.controls = target;
    fighters[attacker].ties.controls_ends = false;
    fighters[target].ties.controlled_by = attacker;
    fighters[target].ties.controlled_ends = false;
    battlers_turned_round |= battler_bit(target);
    fighters[attacker].window_as_controller = true;
    fighters[attacker].states |= STATE_CONTROLS;
    fighter_marks[target] |= MARK_ACT_CANCELLED;
    BattleMenuForControlled(attacker, target);
}

/*
 * @routine C2:3B29 BattleHitSketch
 * WHAT IT DOES: Sketches an enemy: one of its two attacks for this follows at once, with that enemy's level and magic.
 * HOW: Not members, nor enemies who are safe from it. The rarer of the two comes up one time in four.
 */
static void BattleHitSketch(u8 attacker, u8 target)
{
    enum { MESSAGE_CANNOT = 0x1F };
    SketchAttacks attacks;

    if (target < MEMBERS) {
        BattleHitMiss(target);
        return;
    }
    if (fighters[target].traits & TRAIT_NO_SKETCH) {
        act_message = MESSAGE_CANNOT;
        BattleHitMiss(target);
        return;
    }
    if (BattleLevelContest(attacker, target, (fighters[attacker].skill_relics & RELIC_SKETCHES_BETTER) != 0)) {
        BattleHitMiss(target);
        return;
    }
    attack_lender = target;
    act_shown_detail = target - MEMBERS;
    BattleShowAttackInstead();
    attacks = sketch_attacks[battlers[target].monster_number];
    attack_waiting = BattleRandomByte() < 0x40 ? attacks.rare : attacks.usual;
}

/*
 * @routine C2:3B6B BattleHitNotFloating
 * WHAT IT DOES: Misses targets that float.
 */
static void BattleHitNotFloating(u8 target)
{
    if (!BattleStatusNoneOf(target, STATE_FLOAT)) {
        BattleHitMiss(target);
    }
}

/*
 * @routine C2:3B71 BattleHitLeap
 * WHAT IT DOES: The attacker leaps after the enemies, which ends the battle for the party.
 * HOW: Only where the battle allows it and with two members or more on their feet.
 */
static void BattleHitLeap(u8 attacker, u8 target)
{
    enum { MESSAGE_CANNOT = 0x05 };

    if (battle_record.no_leaping || members_able_count < 2) {
        act_message = MESSAGE_CANNOT;
        BattleHitMiss(target);
        return;
    }
    BattleStatusGive(STATE_HIDDEN, attacker);
    battle_end_way = END_GAU_LEAPS;
}

/*
 * @routine C2:3B98 BattleHitTakeAlong
 * WHAT IT DOES: The attacker leaves the battle, a member the party too, and takes the target with him: both are hidden
 * and die, and each is noted as the other's attacker.
 */
static void BattleHitTakeAlong(u8 attacker, u8 target)
{
    battlers_going |= battler_bit(attacker);
    members_lost_for_good |= members_of(battler_bit(attacker));
    BattleTakeOutOfFight(attacker, target, false);
    BattleTakeOutOfFight(target, attacker, false);
    BattleRememberAttacker(target, attacker);
}

/*
 * @routine C2:3BD0 BattleGiveOneState
 * WHAT IT DOES: Marks one of the attack's states, by chance, to be set on the target.
 * HOW: The states are in two halves of sixteen; a number below the count of all says which half is drawn from, so that
 * every state is as likely as the others.
 */
static void BattleGiveOneState(u8 target)
{
    u16 low = (u16)attack.states;
    u16 high = (u16)(attack.states >> 16);
    u8 in_low = BattleCountBits(low);
    u8 in_high = BattleCountBits(high);

    if (BattleRandomBelow(in_low + in_high) < in_low) {
        BattleStatusGive(BattlePickOneBit(low), target);
    } else {
        BattleStatusGive((States)BattlePickOneBit(high) << 16, target);
    }
}

/*
 * @routine C2:3BCB BattleHitOneState
 * WHAT IT DOES: Gives the target just one of the attack's states, by chance, in place of them all.
 */
static void BattleHitOneState(u8 target)
{
    BattleForgetMarkedStates(target);
    BattleGiveOneState(target);
}

/*
 * @routine C2:3BB0 BattleHitStatePerDraw
 * WHAT IT DOES: Gives the target one state by chance for each time it was drawn (BattleAttackDrawFour), in place of all
 * the attack's states.
 */
static void BattleHitStatePerDraw(u8 target)
{
    BattleForgetMarkedStates(target);
    for (size_t draw = 0; draw < COUNT(targets_drawn); draw++) {
        if (targets_drawn[draw] & battler_bit(target)) {
            BattleGiveOneState(target);
        }
    }
}

/*
 * @routine C2:3C04 BattleHitExchangeStates
 * WHAT IT DOES: The attacker and the target exchange their states, when the states are next settled. What both have
 * stays, and so does what belongs to one alone: his armour, his Morph, his Control over an enemy, his dog.
 */
static void BattleHitExchangeStates(u8 attacker, u8 target)
{
    const States stay = STATE_MAGITEK | STATE_MORPH | STATE_CONTROLS | STATE_DOG_BLOCK;
    Fighter *one = &fighters[attacker];
    Fighter *other = &fighters[target];
    States ones_alone = one->states & ~other->states & ~stay;
    States others_alone = other->states & ~one->states & ~stay;

    other->states_to_set = ones_alone;
    one->states_to_clear = ones_alone;
    one->states_to_set = others_alone;
    other->states_to_clear = others_alone;
}

/*
 * @routine C2:3C4C BattleHitNotOnSelf
 * WHAT IT DOES: When a member is his own target, takes him out of those the attack is shown on.
 */
static void BattleHitNotOnSelf(u8 attacker, u8 target)
{
    if (attacker == target) {
        act_record.at.hit &= (BattlerSet)~(battler_bit(attacker) & ALL_MEMBERS);
    }
}

/*
 * @routine C2:3C5B BattleHitScan
 * WHAT IT DOES: Shows what there is to know about the target, by a command of its own, unless it is safe from that.
 */
static void BattleHitScan(u8 target)
{
    enum { MESSAGE_CANNOT = 0x2C };

    if (fighters[target].traits & TRAIT_NO_SCAN) {
        act_message = MESSAGE_CANNOT;
    } else {
        BattleActNow(COMMAND_SCAN, target);
    }
}

/*
 * @routine C2:3C6E BattleHitUnlessProtected
 * WHAT IT DOES: Misses targets who are protected.
 */
static void BattleHitUnlessProtected(u8 target)
{
    if (fighters[target].traits & TRAIT_PROTECTED) {
        BattleHitMiss(target);
    }
}

/*
 * @routine C2:3C8C BattleHitClearMark
 * WHAT IT DOES: Has nobody answer this act.
 */
static void BattleHitClearMark(void)
{
    answers_allowed = false;
}

/*
 * @routine C2:3C78 BattleHitDoom
 * WHAT IT DOES: The target will fall apart when it has next acted, unless it is safe from sudden death. Nobody answers
 * this.
 */
static void BattleHitDoom(u8 target)
{
    enum { MESSAGE_DOOM = 0x13 };

    if (fighter_marks[target] & MARK_SAFE_FROM_DEATH) {
        BattleHitMiss(target);
        return;
    }
    act_message = MESSAGE_DOOM;
    battler_turn_marks[target].doomed = true;
    BattleHitClearMark();
}

/*
 * @routine C2:3C91 BattleHitCharm
 * WHAT IT DOES: The attacker charms the target, if he has not charmed anybody else.
 */
static void BattleHitCharm(u8 attacker, u8 target)
{
    if (BattleGoddessCharms()) {
        return;
    }
    if (fighters[attacker].ties.charmed != NOBODY) {
        BattleHitMiss(target);
        return;
    }
    fighters[attacker].ties.charmed = target;
    fighters[target].ties.charmed_by = attacker;
}

/*
 * @routine C2:3CAF BattleHitFillMp
 * WHAT IT DOES: Gives the target all its magic points back.
 */
static void BattleHitFillMp(u8 target)
{
    fighters[target].mp = battlers[target].mp_most;
}

/*
 * @routine C2:3CA2 BattleHitRest
 * WHAT IT DOES: Gives a sleeping target all its points back. Misses those who are awake.
 */
static void BattleHitRest(u8 target)
{
    if (BattleStatusNoneOf(target, STATE_SLEEP)) {
        BattleHitMiss(target);
        return;
    }
    fighters[target].hp = fighters[target].hp_most;
    BattleHitFillMp(target);
}

/*
 * @routine C2:3CB8 BattleHitGiveSelfUp
 * WHAT IT DOES: The attacker gives himself up and leaves the field, and the target has all its magic points back.
 */
static void BattleHitGiveSelfUp(u8 attacker, u8 target)
{
    BattleTakeOutOfFight(attacker, target, false);
    battlers_going |= battler_bit(attacker);
    fighters[attacker].hp = 0;
    fighters[attacker].mp = 0;
    BattleHitFillMp(target);
}

/* The top bit of a monster's own variable tells its script that it holds somebody. */
enum { VARIABLE_HOLDS = 0x80 };

/*
 * @routine C2:3CCE BattleHitSeize
 * WHAT IT DOES: An enemy seizes a member, who can do nothing and cannot be aimed at until he is let go. Misses if the
 * attacker holds somebody already.
 */
static void BattleHitSeize(u8 attacker, u8 target)
{
    if (fighters[attacker].ties.seized != NOBODY || target >= MEMBERS) {
        BattleHitMiss(target);
        return;
    }
    fighters[attacker].ties.seized = target;
    fighters[target].ties.seized_by = attacker;
    fighters[attacker].script_variable |= VARIABLE_HOLDS;
    members_in_reach &= (u8)~members_of(battler_bit(target));
    fighter_marks[target] &= (u16)~MARK_GAUGE_FULL;
    BattlePutRightLater(REQUEST_QUEUE_EMPTIED, target);
}

/*
 * @routine C2:3CFD BattleHitLetGo
 * WHAT IT DOES: The attacker lets go of the member he has seized.
 */
static void BattleHitLetGo(u8 attacker, u8 target)
{
    fighters[attacker].script_variable &= (u8)~VARIABLE_HOLDS;
    fighters[attacker].ties.seized = NOBODY;
    fighters[target].ties.seized_by = NOBODY;
    members_in_reach |= members_of(battler_bit(target));
}

/*
 * @routine C2:3D17 BattleHitFillBoth
 * WHAT IT DOES: Gives the target all its magic points back, beside the hit points that the attack itself gives, and has
 * his spells looked at again.
 */
static void BattleHitFillBoth(u8 target)
{
    BattlePutRightLater(REQUEST_SPELL_LIST, target);
    BattleHitFillMp(target);
}

/*
 * @routine C2:3D1E BattleHitZombieWhenDead
 * WHAT IT DOES: From now on the target becomes a zombie when it would fall.
 */
static void BattleHitZombieWhenDead(u8 target)
{
    fighters[target].rises_as_zombie = true;
}

/*
 * @routine C2:3D27 BattleHitHideInTarget
 * WHAT IT DOES: The attacker, an enemy, goes into the target and is gone from the field.
 */
static void BattleHitHideInTarget(u8 attacker, u8 target)
{
    monster_gone_inside = attacker;
    member_entered = target;
    battlers_going |= battler_bit(attacker) & ALL_MONSTERS;
}

/*
 * @routine C2:3D37 BattleHitBindProtector
 * WHAT IT DOES: Binds the target to the attacker, whom it then protects.
 */
static void BattleHitBindProtector(u8 attacker, u8 target)
{
    fighters[attacker].ties.protected_by = target;
    fighters[target].ties.protects = attacker;
}

/*
 * @routine C2:3D49 BattleHitUndeadTurn
 * WHAT IT DOES: What death does to the undead: a member has his hit points filled and does not fall, an enemy goes off
 * and comes back whole.
 */
static void BattleHitUndeadTurn(u8 target)
{
    enum { WAY_COMES_WHOLE = 0, MANNER_OF_COMING = 0x0A };
    Fighter *fighter = &fighters[target];

    if (!(fighter->nature & NATURE_UNDEAD)) {
        return;
    }
    if (target < MEMBERS) {
        fighter->states_to_set &= ~STATE_WOUND;
        fighter->hp = fighter->hp_most;
        return;
    }
    BattleStatusGive(STATE_HIDDEN, target);
    act_operands[0] = WAY_COMES_WHOLE;
    act_operands[1] = monsters_of(battler_bit(target));
    BattleActNow(COMMAND_MONSTERS_COME_GO, MANNER_OF_COMING);
}

/*
 * @routine C2:3D43 BattleHitDeathBlow
 * WHAT IT DOES: May kill the target outright. The undead are hit every time, and to them it does what death does.
 */
static void BattleHitDeathBlow(u8 target)
{
    BattleKillOutright(target, 0x7E, true);
    BattleHitUndeadTurn(target);
}

/*
 * @routine C2:3D7C BattleHitSetFlagSix
 * WHAT IT DOES: From now on the target always loses hit points as time goes on.
 */
static void BattleHitSetFlagSix(u8 target)
{
    fighters[target].always_loses_hp = true;
}

/*
 * @routine C2:3D85 BattleHitStatesMayFail
 * WHAT IT DOES: The damage is certain but the attack's states are not: they take with a chance of hit_rate in 256.
 */
static void BattleHitStatesMayFail(u8 target)
{
    if (BattleRandomByte() >= attack.hit_rate) {
        fighters[target].states_to_set &= ~attack.states;
    }
}

/*
 * @routine C2:3DA8 BattleHitMarkTarget
 * WHAT IT DOES: The attacker takes the target as his mark for later attacks.
 */
static void BattleHitMarkTarget(u8 attacker, u8 target)
{
    marked_target[attacker] = target;
}

/*
 * @routine C2:3DB0 BattleHitLeaveOneHp
 * WHAT IT DOES: Leaves the target with one hit point.
 */
static void BattleHitLeaveOneHp(u8 target)
{
    fighters[target].hp = 1;
}

/*
 * @routine C2:3DB8 BattleHitRandomDamage
 * WHAT IT DOES: Makes the damage 256 times a number from 1 to 8.
 */
static void BattleHitRandomDamage(void)
{
    attack.strength = ((BattleRandomByte() & 7) + 1) * 256;
}

/* The spell Valor: the target's next blow is three times as hard. */
static void BattleHitValor(u8 target)
{
    valorous |= battler_bit(target);
}

/*
 * @routine C2:387E BattleHitEffect
 * WHAT IT DOES: Carries out on one target what of the attack's special effect comes with the hit. Many have nothing
 * here.
 */
void BattleHitEffect(u8 attacker, u8 target)
{
    switch (attack.effect) {
    case EFFECT_DEATH_BLOW: BattleHitDeathBlow(target); break;
    case EFFECT_MAN_EATER: BattleHitManEater(target); break;
    case EFFECT_SNIPER: BattleHitSniper(target); break;
    case EFFECT_CLEAVE: BattleHitCleave(target); break;
    case EFFECT_SCAN: BattleHitScan(target); break;
    case EFFECT_TURN_INTO_ITEM: BattleHitTurnIntoItem(attacker, target); break;
    case EFFECT_PASS_HELPLESS: BattleHitMakeJump(target); break;
    case EFFECT_REST: BattleHitRest(target); break;
    case EFFECT_SACRIFICE: BattleHitNotOnSelf(attacker, target); break;
    case EFFECT_HALVE_LEVEL: BattleHitHalveLevel(target); break;
    case EFFECT_GIVE_SELF_UP: BattleHitGiveSelfUp(attacker, target); break;
    case EFFECT_EXCHANGE_STATES: BattleHitExchangeStates(attacker, target); break;
    case EFFECT_SAME_LEVEL: BattleHitSameLevel(attacker, target); break;
    case EFFECT_UNANSWERED: BattleHitClearMark(); break;
    case EFFECT_NOT_FLOATING: BattleHitNotFloating(target); break;
    case EFFECT_NEW_WEAKNESS: BattleHitNewWeakness(target); break;
    case EFFECT_SEND_AWAY:
    case EFFECT_SEND_AWAY_TOO:
    case EFFECT_SMOKE: BattleHitSendAway(target); break;
    case EFFECT_STATE_PER_DRAW: BattleHitStatePerDraw(target); break;
    case EFFECT_CHANGE_ROW: BattleHitChangeRow(target); break;
    case EFFECT_BIND_PROTECTOR: BattleHitBindProtector(attacker, target); break;
    case EFFECT_SEIZE: BattleHitSeize(attacker, target); break;
    case EFFECT_MARK_TARGET: BattleHitMarkTarget(attacker, target); break;
    case EFFECT_ONE_NOT_PROTECTED: BattleHitUnlessProtected(target); break;
    case EFFECT_PICK_FALLEN_MEMBER: BattleHitSendAwayForGood(target); break;
    case EFFECT_CHARM: BattleHitCharm(attacker, target); break;
    case EFFECT_UNDEAD_TURN: BattleHitUndeadTurn(target); break;
    case EFFECT_ZOMBIE_WHEN_DEAD: BattleHitZombieWhenDead(target); break;
    case EFFECT_SWALLOW: BattleHitSendAwayKept(target); break;
    case EFFECT_HIDE_IN_TARGET: BattleHitHideInTarget(attacker, target); break;
    case EFFECT_ONE_STATE: BattleHitOneState(target); break;
    case EFFECT_ALWAYS_LOSE_HP: BattleHitSetFlagSix(target); break;
    case EFFECT_STATES_MAY_FAIL: BattleHitStatesMayFail(target); break;
    case EFFECT_LEAVE_ONE_HP: BattleHitLeaveOneHp(target); break;
    case EFFECT_AIM_AT_SEIZED: BattleHitLetGo(attacker, target); break;
    case EFFECT_ONE_TO_FOUR_STROKES: BattleHitRandomDamage(); break;
    case EFFECT_FILL_BOTH: BattleHitFillBoth(target); break;
    case EFFECT_TAKE_ALONG: BattleHitTakeAlong(attacker, target); break;
    case EFFECT_STEAL: BattleEffectSteal(target, attacker); break;
    case EFFECT_CONTROL: BattleHitControl(attacker, target); break;
    case EFFECT_LEAP: BattleHitLeap(attacker, target); break;
    case EFFECT_SKETCH: BattleHitSketch(attacker, target); break;
    case EFFECT_ADD_WEAKNESS: BattleHitAddWeakness(target); break;
    case EFFECT_DOOM: BattleHitDoom(target); break;
    case EFFECT_VALOR: BattleHitValor(target); break;
    default: break;
    }
}
