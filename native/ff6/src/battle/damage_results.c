/* damage_results.c: what a blow does to hit points and magic points, who steps in front of whom, and whose back is
   open. */
#include "battle/battle_rules.h"
#include "battle/kefka_worldfall.h"
#include "battle/kefkas_side.h"

BattlerSet struck_in_back;
u8 members_unhurt;
u8 members_facing_bits;
u8 enemies_facing_bits;

/* The one who may take a blow in another's place: the one with the most hit points of those tried. */
typedef struct BestGuard { u8 battler; u16 hp; } BestGuard;

/*
 * @routine C2:12C0 BattleCoverTryGuard
 * WHAT IT DOES: Sees whether a battler can stand in for another, and keeps him if he is the best yet.
 * HOW: He must be there, neither controlled nor held by anybody, and free of the states that stop him. The display is
 * told of everyone who could.
 */
static void BattleCoverTryGuard(BestGuard *best, u8 guard)
{
    const States stops_him = STATE_WOUND | STATE_PETRIFY | STATE_VANISH | STATE_ZOMBIE | STATE_SLEEP | STATE_MUDDLE
        | STATE_STOP | STATE_FREEZE | STATE_CONTROLS | STATE_HIDDEN;
    const Fighter *fighter = &fighters[guard];

    if (!(fighter_marks[guard] & MARK_HERE) || battler_controlled_by(guard) != NOBODY
        || fighter->ties.seized_by != NOBODY || !BattleStatusNoneOf(guard, stops_him)) {
        return;
    }
    act_record.at.bounced |= battler_bit(guard);
    if (fighter->hp >= best->hp) {
        *best = (BestGuard){ .battler = guard, .hp = fighter->hp };
    }
}

/*
 * @routine C2:12A8 BattleCoverStepIn
 * WHAT IT DOES: Puts the guard found, if there is one, in the target's place.
 */
static bool BattleCoverStepIn(const BestGuard *best, u8 target)
{
    if (best->battler == NOBODY) {
        return false;
    }
    act_record.at.covered = target;
    act_targets = battler_bit(best->battler);
    return best->battler != target;
}

/*
 * @routine C2:123B BattleCoverPickGuard
 * WHAT IT DOES: Lets another battler take a blow in place of the one aimed at.
 * HOW: First the one who protects the target by a love token is tried. Then, if the target is near death, not vanished
 * and not held by anyone, all of his side, without him and the attacker, who wear the relic for it. Once one has
 * stepped in no other does.
 */
void BattleCoverPickGuard(u8 attacker)
{
    BestGuard best = { .battler = NOBODY, .hp = 0 };
    bool taken = false;
    BattlerSet side;
    u8 target;

    if (!act_switches.is_blow || act_targets == 0) {
        return;
    }
    target = BattleSlotOfBit(act_targets);
    if (fighters[target].ties.protected_by != NOBODY) {
        BattleCoverTryGuard(&best, fighters[target].ties.protected_by);
        taken = BattleCoverStepIn(&best, target);
    }
    if (BattleStatusNoneOf(target, STATE_NEAR_DEATH) || !BattleStatusNoneOf(target, STATE_VANISH)
        || fighters[target].ties.seized_by != NOBODY) {
        return;
    }
    side = target < MEMBERS ? ALL_MEMBERS : ALL_MONSTERS;
    side &= (BattlerSet)~(battler_bit(target) | battler_bit(attacker));
    for (int guard = BATTLERS - 1; guard >= 0; guard--) {
        if ((side & battler_bit(guard)) && (fighters[guard].fight_relics & RELIC_COVERS)) {
            BattleCoverTryGuard(&best, guard);
        }
    }
    if (!taken && best.hp != 0) {
        BattleCoverStepIn(&best, target);
    }
}

/*
 * @routine C2:13A7 BattleNetChange
 * WHAT IT DOES: Works out a battler's healing less his damage: above 0 he gains.
 * HOW: Damage to one whom a script protects is made nothing, also in the number shown. If the golem or the dog stands
 * before the target, the blow landed on them and no damage counts.
 */
static s32 BattleNetChange(u8 target)
{
    u16 damage = 0;
    u16 healing = healing_waiting[target] != NO_NUMBER ? healing_waiting[target] : 0;

    if (damage_waiting[target] != NO_NUMBER) {
        if (safe_from_damage & battler_bit(target)) {
            damage_waiting[target] = 0;
        }
        damage = damage_waiting[target];
    }
    if (golem_shields != NOBODY || dog_shields != NOBODY) {
        damage = 0;
    }
    return (s32)healing - damage;
}

/*
 * @routine C2:1390 BattleFall
 * WHAT IT DOES: Makes a battler fall: no hit points, and the wound to be set. The weapon's spell does not follow. A
 * zombie is only left without hit points.
 */
static void BattleFall(u8 target)
{
    blow_spell = NOTHING;
    fighters[target].hp = 0;
    if (!(fighters[target].states & STATE_ZOMBIE)) {
        BattleStatusGive(STATE_WOUND, target);
    }
}

/* The trials apply only in the study. Once Poison takes hold the captain can succumb
   between turns, even if Kefka has since used another command. */
static bool holds_out(u8 target)
{
    enum { WITH_RETURNERS = 563, WITH_CAPTAIN, WITH_YETI };
    enum { SPELL_BOLT = 2, SPELL_POISON = 3, SPELL_BIO = 8 };
    const Fighter *fighter = &fighters[target];

    if (target < MEMBERS) {
        return false;
    }
    switch (battle_request.formation) {
    case WITH_RETURNERS:
        return fighter->suffered.attack != SPELL_BOLT;
    case WITH_CAPTAIN:
        return fighter->suffered.attack != SPELL_POISON && !(fighter->states & STATE_POISON);
    case WITH_YETI:
        return fighter->suffered.attack != SPELL_BIO;
    default:
        return false;
    }
}

/*
 * @routine C2:1323 BattleChangeHitPoints
 * @routine C2:133D BattleLoseHitPoints
 * WHAT IT DOES: Changes a battler's hit points by the damage and healing of this act: a gain up to the most he can
 * have, a loss down to nothing, where he falls. True when he lost some.
 */
static bool BattleChangeHitPoints(u8 target)
{
    Fighter *fighter = &fighters[target];
    s32 change = BattleNetChange(target);
    s32 points = fighter->hp + change;

    if (change == 0) {
        return false;
    }
    if (change > 0) {
        fighter->hp = points > fighter->hp_most ? fighter->hp_most : (u16)points;
        return false;
    }
    /* Zero means no protection. Overkill must still apply Wound or the trial's last HP. */
    u16 minimum = BattleLeastPoints(target);
    if (minimum && points < minimum) {
        fighter->hp = minimum;
    } else if (points <= 0 && holds_out(target)) {
        fighter->hp = 1;
    } else if (points <= 0) {
        BattleFall(target);
    } else {
        fighter->hp = (u16)points;
    }
    return true;
}

/*
 * @routine C2:1350 BattleChangeMagicPoints
 * WHAT IT DOES: Changes a battler's magic points by the damage and healing of this act. One who dies without magic
 * points falls when they are gone. True when he lost some.
 */
static bool BattleChangeMagicPoints(u8 target)
{
    Fighter *fighter = &fighters[target];
    s32 change = BattleNetChange(target);
    s32 points = fighter->mp + change;

    if (change == 0) {
        return false;
    }
    if (change > 0) {
        fighter->mp = points > battlers[target].mp_most ? battlers[target].mp_most : (u16)points;
    } else if (points > 0) {
        fighter->mp = (u16)points;
    } else {
        fighter->mp = 0;
        if (fighter->nature & NATURE_DIES_WITHOUT_MP) {
            BattleFall(target);
        }
    }
    BattlePutRightLater(REQUEST_SPELL_LIST, target);
    return change < 0;
}

/*
 * @routine C2:12F5 BattleApplyDamage
 * WHAT IT DOES: Takes the damage a battler was dealt off his hit points or magic points, or adds the healing.
 * HOW: If something was lost, the attacker is noted as the last to act on this one, and as the one who hurt him unless
 * it was himself.
 */
void BattleApplyDamage(u8 attacker, u8 target)
{
    bool lost;

    BattleGoddessBlow(attacker, target);
    lost = attack.flags_2 & ATTACK_ON_MP ? BattleChangeMagicPoints(target) : BattleChangeHitPoints(target);
    if (!lost) {
        return;
    }
    BattleRememberAttackerIfNone(attacker, target, true);
    if (target != attacker) {
        fighters[target].suffered.hurt_by = attacker;
        members_unhurt &= (u8)~members_of(battler_bit(target));
    }
}

/*
 * @routine C2:14AD BattleMarkBacks
 * WHAT IT DOES: Marks whom a physical blow would strike in the back.
 * HOW: Only for physical attacks, and only when one side stands on both sides of the other and the attacker is of the
 * one between. Who looks the same way as the attacker has his back to him.
 */
void BattleMarkBacks(u8 attacker)
{
    BattlerSet facing = battlers_from(members_facing_bits, enemies_facing_bits);
    BattlerSet others = attacker < MEMBERS ? ALL_MONSTERS : ALL_MEMBERS;
    SidesStand stand = attacker < MEMBERS ? STAND_MONSTERS_BETWEEN : STAND_PARTY_BETWEEN;

    if (!(attack.flags_1 & ATTACK_PHYSICAL) || sides_stand != stand) {
        return;
    }
    struck_in_back |= others & (facing & battler_bit(attacker) ? facing : (BattlerSet)~facing);
}
