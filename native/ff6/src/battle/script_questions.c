/* script_questions.c: the questions a monster's script can ask. Each answers yes (true) or no. */
#include "battle/battle_flow.h"
#include "battle/battle_rules.h"
#include "battle/battle_script.h"

/* A question has a number and two values behind it. */
enum { QUESTION, FIRST_VALUE, SECOND_VALUE };

/* The two values as one number, the first the low half. */
static u16 both_values(const ScriptReading *reading)
{
    return (u16)(reading->step.operand[FIRST_VALUE] | reading->step.operand[SECOND_VALUE] << 8);
}

/*
 * @routine C2:1C55 BattleAnswerYesAimAt
 * WHAT IT DOES: Answers yes for one battler and aims the attacks to come at him; no for nobody.
 */
static bool yes_aim_at(ScriptReading *reading, u8 who)
{
    if (who == NOBODY) {
        return false;
    }
    reading->aim = battler_bit(who);
    return true;
}

/*
 * @routine C2:1D34 BattleAskAnybody
 * WHAT IT DOES: Is anybody of those named there? The questions about battlers begin with it.
 * HOW: The first value names them as the scripts name targets. The attacks to come are aimed at them, and the last of
 * them is the one to look at. A monster that asks about itself aims at itself: with Reflect it throws its own fire back
 * at the party, or it changes its own weakness. A guest who asks about himself aims at nobody, and his targets are
 * found by chance.
 */
static bool ask_anybody(ScriptReading *reading, u8 *who)
{
    enum { ITSELF = 0x36 };
    const u8 whom = reading->step.operand[FIRST_VALUE];
    const bool found = BattleScriptTargets(whom, reading->battler, true);

    if (found) {
        reading->aim = act_targets;
        *who = BattleSlotOfBit(act_targets);
    }
    if (whom == ITSELF) {
        reading->aim &= ALL_MONSTERS;
    }
    return found;
}

/*
 * @routine C2:1BB7 BattleAskHitPointsBelow
 * WHAT IT DOES: Is somebody at or below so many hit points? The second value counts them by 128.
 */
static bool ask_hit_points(ScriptReading *reading)
{
    enum { HP_A_STEP = 128 };
    u8 who;

    return ask_anybody(reading, &who) && fighters[who].hp <= reading->step.operand[SECOND_VALUE] * HP_A_STEP;
}

/*
 * @routine C2:1BC8 BattleAskMagicPointsBelow
 * WHAT IT DOES: Is somebody at or below so many magic points?
 */
static bool ask_magic_points(ScriptReading *reading)
{
    u8 who;

    return ask_anybody(reading, &who) && fighters[who].mp <= reading->step.operand[SECOND_VALUE];
}

/*
 * @routine C2:1BD7 BattleAskHasState
 * @routine C2:1D2D BattleScriptBitOfNumber
 * WHAT IT DOES: Is anybody in a certain state?
 * HOW: The second value is the state's number. For the states from the seventeenth on only those who stand count. The
 * attacks to come aim at one by chance of those who have it, or at nobody.
 */
static bool ask_has_state(ScriptReading *reading)
{
    enum { FIRST_THAT_ONLY_STANDING_HAVE = 16 };
    const u8 state = reading->step.operand[SECOND_VALUE];
    u8 who;

    if (!ask_anybody(reading, &who)) {
        return false;
    }
    if (state >= FIRST_THAT_ONLY_STANDING_HAVE) {
        reading->aim &= battlers_able;
    }
    for (u8 battler = 0; battler < BATTLERS; battler++) {
        if (!(fighters[battler].states >> state & 1)) {
            reading->aim &= (BattlerSet)~battler_bit(battler);
        }
    }
    reading->aim = BattlePickOneBit(reading->aim);
    return reading->aim != 0;
}

/*
 * @routine C2:1C2C BattleAskWeakTo
 * WHAT IT DOES: Is somebody weak to one of certain elements?
 */
static bool ask_weak_to(ScriptReading *reading)
{
    u8 who;

    return ask_anybody(reading, &who) && (fighters[who].weak & reading->step.operand[SECOND_VALUE]) != 0;
}

/*
 * @routine C2:1CBA BattleAskLevelAtLeast
 * WHAT IT DOES: Is somebody's level at least so much?
 */
static bool ask_level(ScriptReading *reading)
{
    u8 who;

    return ask_anybody(reading, &who) && fighters[who].level >= reading->step.operand[SECOND_VALUE];
}

/*
 * @routine C2:1C40 BattleAskHitByCommand
 * @routine C2:1C3F BattleAskHitBySpell
 * @routine C2:1C3B BattleAskHitByItem
 * WHAT IT DOES: Was the monster last struck with a certain command, attack or item? Either of the two values will do.
 * The one who did it becomes the target.
 */
static bool ask_hit_by(ScriptReading *reading, u16 what, u8 who)
{
    if (what != reading->step.operand[FIRST_VALUE] && what != reading->step.operand[SECOND_VALUE]) {
        return false;
    }
    return yes_aim_at(reading, who);
}

/*
 * @routine C2:1C5E BattleAskHitByElement
 * WHAT IT DOES: Was the monster last struck with one of certain elements? The one who did it becomes the target.
 */
static bool ask_hit_by_element(ScriptReading *reading)
{
    const Suffered *suffered = &fighters[reading->battler].suffered;

    return (suffered->element & reading->step.operand[FIRST_VALUE]) && yes_aim_at(reading, suffered->element_by);
}

/*
 * @routine C2:1CEF BattleAllNamedAmong
 * @routine C2:1DEE BattleNameItselfIfNone
 * WHAT IT DOES: Are all the monsters that the first value names among those given? With none named the monster itself
 * is meant.
 */
static bool all_named_among(const ScriptReading *reading, u8 monsters)
{
    u8 named = reading->step.operand[FIRST_VALUE];

    if (named == 0) {
        named = monsters_of(battler_bit(reading->battler));
    }
    return (named & ~monsters) == 0;
}

/* While a script is only looked through, who stands may still change until it is read for good. Such a question counts
   as answered with yes, but the parts behind are looked at too. */
static bool may_be(ScriptReading *reading)
{
    reading->unsure = true;
    return true;
}

/* Whether a question about monsters is about the one who asks and nobody else. */
static bool names_itself(const ScriptReading *reading)
{
    const u8 named = reading->step.operand[FIRST_VALUE];

    return named == 0 || named == monsters_of(battler_bit(reading->battler));
}

/*
 * @routine C2:1CFA BattleAskHowManyStand
 * WHAT IT DOES: Do so many of the party, or so few of its enemies, still stand? The first value says which.
 */
static bool ask_how_many_stand(const ScriptReading *reading)
{
    const u8 count = reading->step.operand[SECOND_VALUE];

    return reading->step.operand[FIRST_VALUE] == 0 ? members_able_count >= count : foes_able_count <= count;
}

/*
 * @routine C2:1C90 BattleAskVariableAtLeast
 * WHAT IT DOES: Is a variable at least so much?
 */
static bool ask_variable(const ScriptReading *reading)
{
    return BattleVariableRead(reading->step.operand[FIRST_VALUE], reading->battler)
        >= reading->step.operand[SECOND_VALUE];
}

/*
 * @routine C2:1CA2 BattleAskVariableBitSet
 * WHAT IT DOES: Is a bit of a variable set?
 */
static bool ask_variable_bit(const ScriptReading *reading)
{
    return (BattleVariableRead(reading->step.operand[FIRST_VALUE], reading->battler)
            & BattleBitOfNumber(reading->step.operand[SECOND_VALUE])) != 0;
}

/*
 * @routine C2:1C70 BattleAskHurt
 * @routine C2:1C26 BattleAskLacksState
 * @routine C2:1C7F BattleAskBattleTimer
 * @routine C2:1C86 BattleAskOwnTimer
 * @routine C2:1C8B BattleTimerReached
 * @routine C2:1C9C BattleAskVariableBelow
 * @routine C2:1CB4 BattleAskVariableBitClear
 * @routine C2:1CC6 BattleAskLevelBelow
 * @routine C2:1CCC BattleAskOneKindLeft
 * @routine C2:1CD2 BattleAskIsOneOf
 * @routine C2:1CDC BattleAskMonstersThere
 * @routine C2:1CE4 BattleAskMonstersGone
 * @routine C2:1D0D BattleAskNobodyJoined
 * @routine C2:1D16 BattleAskFormation
 * @routine C2:1D22 BattleAskAlways
 * @routine C2:1D26 BattleAnswerTurnedRound
 * @routine C2:1D2C BattleAskNothing
 * WHAT IT DOES: Answers a question of a script. Those that ask the opposite of another are that one turned round, so
 * "is his level below" and "is nobody in the state" are also yes where there is nobody to look at.
 * HOW: Timers are compared by half their count. The questions whether monsters are gone, and the one always answered
 * with yes, let the rest of the part be carried out even when the monster may do no more than its last lines.
 */
bool BattleScriptAsk(ScriptReading *reading)
{
    enum {
        ASK_HIT_BY_COMMAND = 0x01, ASK_HIT_BY_ATTACK, ASK_HIT_BY_ITEM, ASK_HIT_BY_ELEMENT, ASK_HURT, ASK_HP_BELOW,
        ASK_MP_BELOW, ASK_HAS_STATE, ASK_LACKS_STATE,
        ASK_OWN_TIMER = 0x0B, ASK_VARIABLE_BELOW, ASK_VARIABLE_AT_LEAST, ASK_LEVEL_BELOW, ASK_LEVEL_AT_LEAST,
        ASK_ONE_KIND_LEFT, ASK_MONSTERS_THERE, ASK_MONSTERS_GONE, ASK_HOW_MANY_STAND, ASK_BIT_SET, ASK_BIT_CLEAR,
        ASK_BATTLE_TIMER, ASK_ANYBODY, ASK_NOBODY_JOINED, ASK_IS_ONE_OF, ASK_WEAK_TO, ASK_BATTLE, ASK_ALWAYS
    };
    const u8 battler = reading->battler;
    const Suffered *suffered = &fighters[battler].suffered;
    u8 who;

    switch (reading->step.operand[QUESTION]) {
    case ASK_HIT_BY_COMMAND:
        return ask_hit_by(reading, suffered_command[battler], attacked_by[battler]);
    case ASK_HIT_BY_ATTACK:
        return ask_hit_by(reading, suffered->attack, suffered->attack_by);
    case ASK_HIT_BY_ITEM:
        return ask_hit_by(reading, suffered->item, suffered->item_by);
    case ASK_HIT_BY_ELEMENT:
        return ask_hit_by_element(reading);
    case ASK_HURT:
        return yes_aim_at(reading, suffered->hurt_by);
    case ASK_HP_BELOW:
        return ask_hit_points(reading);
    case ASK_MP_BELOW:
        return ask_magic_points(reading);
    case ASK_HAS_STATE:
        return ask_has_state(reading);
    case ASK_LACKS_STATE:
        return !ask_has_state(reading);
    case ASK_OWN_TIMER:
        return battler_time[battler] / 2 >= both_values(reading);
    case ASK_VARIABLE_BELOW:
        return !ask_variable(reading);
    case ASK_VARIABLE_AT_LEAST:
        return ask_variable(reading);
    case ASK_LEVEL_BELOW:
        return !ask_level(reading);
    case ASK_LEVEL_AT_LEAST:
        return ask_level(reading);
    case ASK_ONE_KIND_LEFT:
        return reading->only_looks ? may_be(reading) : enemy_name_count <= 1;
    case ASK_MONSTERS_THERE:
        if (reading->only_looks) {
            return !names_itself(reading) && may_be(reading);
        }
        return all_named_among(reading, monsters_of(battlers_able));
    case ASK_MONSTERS_GONE:
        reading->passing = false;
        if (reading->only_looks) {
            return names_itself(reading) || may_be(reading);
        }
        return all_named_among(reading, formation_monsters & (u8)~monsters_of(battlers_able));
    case ASK_HOW_MANY_STAND:
        return reading->only_looks ? may_be(reading) : ask_how_many_stand(reading);
    case ASK_BIT_SET:
        return ask_variable_bit(reading);
    case ASK_BIT_CLEAR:
        return !ask_variable_bit(reading);
    case ASK_BATTLE_TIMER:
        return battle_time / 2 >= both_values(reading);
    case ASK_ANYBODY:
        return ask_anybody(reading, &who);
    case ASK_NOBODY_JOINED:
        return !event_flag(FLAG_ROSTER_LEVEL + CHARACTER_GAU);
    case ASK_IS_ONE_OF:
        return (monsters_of(battler_bit(battler)) & reading->step.operand[FIRST_VALUE]) != 0;
    case ASK_WEAK_TO:
        return ask_weak_to(reading);
    case ASK_BATTLE:
        return battle_request.formation == both_values(reading);
    case ASK_ALWAYS:
        reading->passing = false;
        return true;
    default:                                /* numbers without a question */
        return false;
    }
}
