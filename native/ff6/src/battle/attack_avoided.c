/* attack_avoided.c: whether an attack misses the battler it is aimed at. */
#include "battle/battle_rules.h"
#include "battle/kefkas_side.h"

BattlerSet targets_missed;
u16 golem_hit_points;

/* The attack misses, and is shown as missing if this act shows that. */
static bool plain_miss(u8 target)
{
    act_switches.is_blow = false;
    blow_spell = NOTHING;
    if (misses_shown) {
        targets_missed |= battler_bit(target);
    }
    return true;
}

/* The target gets out of the way. A member who can still move may have a guard shown instead of a miss. The golem and
   the dog take the attack upon them: then it counts as a hit but brings neither its states nor its special effect.
   stepping_in: which of the two. */
static bool avoid(u8 target, u8 stepping_in)
{
    enum { FIRST_WHO_STEPS_IN = 6 };        /* by the guards' numbers */
    const States cannot_guard = STATE_ZOMBIE | STATE_MAGITEK | STATE_VANISH;

    if (target < MEMBERS && BattleStatusNoneOf(target, cannot_guard)
        && BattlePickGuard(target, stepping_in) >= FIRST_WHO_STEPS_IN) {
        attack.states = 0;
        attack.effect = EFFECT_NONE;
        return false;
    }
    return plain_miss(target);
}

/* What becomes of a blow's hit rate: an attacker in the dark and the target's relic halve it. Some states of the target
   raise it by a quarter, 255 at most, and others take a quarter off. */
static u8 blow_hit_rate(u8 attacker, u8 target)
{
    const States easier = STATE_DARK | STATE_ZOMBIE | STATE_MUDDLE | STATE_SLOW | STATE_LIFE_3;
    const States harder = STATE_POISON | STATE_NEAR_DEATH | STATE_SEIZURE | STATE_HASTE;
    int rate = attack.hit_rate;

    if (!BattleStatusNoneOf(attacker, STATE_DARK)) {
        rate /= 2;
    }
    if (fighters[target].fight_relics & RELIC_HARDER_TO_HIT) {
        rate /= 2;
    }
    if (!BattleStatusNoneOf(target, easier)) {
        rate += (rate + 2) / 4;
        rate = rate > 0xFF ? 0xFF : rate;
    }
    if (!BattleStatusNoneOf(target, harder)) {
        rate -= rate / 4;
    }
    return (u8)rate;
}

/* The roll of hit rate against the target's guard. True when the attack misses. */
static bool roll_misses(u8 attacker, u8 target)
{
    Fighter *fighter = &fighters[target];
    u16 chance;

    if (!BattleStatusNoneOf(target, STATE_SLEEP | STATE_PETRIFY | STATE_STOP | STATE_FREEZE)) {
        return false;
    }
    if ((struck_in_back & battler_bit(target)) || attack.hit_rate == HIT_ALWAYS) {
        return false;
    }
    if (attack.flags_1 & ATTACK_PHYSICAL) {
        if (battler_act_marks[target] & ACT_MARK_RETORT) {
            return false;
        }
        if (fighter->states & STATE_IMAGE) {
            if (BattleRandomByte() < 0x40) {
                fighter->states_to_clear |= STATE_IMAGE;
            }
            return plain_miss(target);
        }
    }
    chance = attack.flags_1 & ATTACK_PHYSICAL
        ? BattleScaleBy256th(blow_hit_rate(attacker, target), fighter->blows_let_through)
        : BattleScaleBy256th(attack.hit_rate, fighter->magic_let_through);
    return BattleRandomBelow(100) >= chance && avoid(target, 0);
}

/* Whether the golem or the dog may take the attack: a Fight without a special effect, or a Capture with no other than
   stealing. */
static bool is_plain_blow(void)
{
    return (act_shown_kind == COMMAND_FIGHT && attack.effect == EFFECT_NONE)
        || (act_shown_kind == COMMAND_CAPTURE && (attack.effect == EFFECT_NONE || attack.effect == EFFECT_STEAL));
}

/*
 * @routine C2:220D BattleAttackAvoided
 * WHAT IT DOES: Decides whether an attack misses one battler.
 * HOW: In turn: one who has vanished is missed by blows, and magic needs no roll for him, but an attack that goes by
 * level ends that state and is rolled as ever; Reflect throws back what can be thrown back; instant death fails against
 * the protected, and an attack for the fallen against those who are neither fallen nor undead, or both; a plain Fight
 * or Capture at one single member may be taken by his dog (even chance) or by the golem; attacks that never miss hit;
 * those by level hit when the hit rate divides the level; those by stamina have their own roll; the rest set hit rate
 * times guard against a number up to 99. Blows go by the guard against blows, all else by the one against magic. A blow
 * in the back, or a target asleep, stopped, stone or frozen is always hit. Images take a blow and go in one case of
 * four.
 */
bool BattleAttackAvoided(u8 attacker, u8 target)
{
    Fighter *fighter = &fighters[target];
    bool blow = (attack.flags_1 & ATTACK_PHYSICAL) != 0;
    bool sure_to_hit = (attack.flags_3 & ATTACK_NEVER_MISSES) != 0;

    if (BattleWardsOffAll(target) && attacker != target) {
        act_record.blocks[target] = GUARD_SHOWN_SHIELD;
        return plain_miss(target);
    }
    if ((fighter->states & STATE_VANISH) && !act_switches.finds_the_vanished) {
        if (attack.flags_3 & ATTACK_BY_LEVEL) {
            fighter->states_to_clear |= STATE_VANISH;
        } else if (blow) {
            return avoid(target, 0);
        } else {
            sure_to_hit = true;
        }
    }
    if ((fighter->states & STATE_REFLECT) && !(attack.flags_2 & ATTACK_NOT_REFLECTED)) {
        act_record.at.bounced |= battler_bit(target);
        return true;
    }
    if ((attack.flags_1 & ATTACK_KILLS) && (fighter_marks[target] & MARK_SAFE_FROM_DEATH)) {
        return avoid(target, 0);
    }
    if (attack.flags_1 & ATTACK_ON_FALLEN) {
        bool fallen = (fighter->states & STATE_WOUND) != 0;
        bool undead = (fighter->nature & NATURE_UNDEAD) != 0;

        if (fallen == undead) {
            return avoid(target, 0);
        }
    }
    if (is_plain_blow() && target_count == 1 && target < MEMBERS) {
        if ((fighter->states & STATE_DOG_BLOCK) && BattleTossCoin()) {
            return avoid(target, GUARD_DOG);
        }
        if (golem_hit_points != 0) {
            return avoid(target, GUARD_GOLEM);
        }
    }

    if (sure_to_hit) {
        return false;
    }
    if (attack.flags_3 & ATTACK_BY_LEVEL) {
        u8 left_over;

        BattleDivide(fighter->level, attack.hit_rate, &left_over);
        return left_over != 0 && plain_miss(target);
    }
    if (attack.flags_3 & ATTACK_BY_STAMINA) {
        return BattleRollStaminaGuard(target) && avoid(target, 0);
    }
    return roll_misses(attacker, target);
}
