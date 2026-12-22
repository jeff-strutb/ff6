/* script_variables.c: what a monster's script keeps and changes: its variables, their bits, and various small acts. */
#include "battle/battle_flow.h"
#include "battle/battle_rules.h"
#include "battle/battle_script.h"

u16 battle_time;
u16 battler_time[BATTLERS];
BattlerSet safe_from_damage;
u8 monsters_in_reach;

/*
 * @routine C2:1E45 BattleVariableRead
 * WHAT IT DOES: Reads a variable of the scripts.
 */
u8 BattleVariableRead(u8 variable, u8 battler)
{
    return variable < SCRIPT_VARIABLES ? script_variables[variable] : fighters[battler].script_variable;
}

/*
 * @routine C2:1E38 BattleVariableWrite
 * WHAT IT DOES: Writes a variable of the scripts.
 */
static void write_variable(u8 variable, u8 battler, u8 value)
{
    if (variable < SCRIPT_VARIABLES) {
        script_variables[variable] = value;
    } else {
        fighters[battler].script_variable = value;
    }
}

/*
 * @routine C2:1DFA BattleVariableChange
 * WHAT IT DOES: Sets, raises or lowers a variable, as the top two bits of the value say. It goes round at 256.
 */
void BattleVariableChange(u8 battler)
{
    enum { AMOUNT = 0x3F, TAKES_AWAY = 0x40, KEEPS_OLD = 0x80 };
    const u8 variable = act_shown_number;
    const u8 how = act_operands[0];
    u8 value = how & AMOUNT;

    if (how & KEEPS_OLD) {
        const u8 old = BattleVariableRead(variable, battler);

        value = (u8)(how & TAKES_AWAY ? old - value : old + value);
    }
    write_variable(variable, battler, value);
}

/*
 * @routine C2:1E1A BattleVariableBitChange
 * WHAT IT DOES: Turns over, sets or clears one bit of a variable.
 */
void BattleVariableBitChange(u8 battler)
{
    enum { TURN_OVER, SET };                /* any other clears it */
    const u8 variable = act_operands[0];
    const u8 bit = BattleBitOfNumber(act_operands[1]);
    u8 value = BattleVariableRead(variable, battler);

    if (act_shown_number == TURN_OVER) {
        value ^= bit;
    } else if (act_shown_number == SET) {
        value |= bit;
    } else {
        value &= (u8)~bit;
    }
    write_variable(variable, battler, value);
}

/*
 * @routine C2:1E57 BattleBitOfNumber
 * WHAT IT DOES: The value that has one bit set, bit 0 for number 0 and bit 7 for number 7.
 */
u8 BattleBitOfNumber(u8 number)
{
    return (u8)(1u << number % 8);
}

/*
 * @routine C2:1EDA BattleActLoseState
 * @routine C2:1EE5 BattleActGainState
 * @routine C2:1EEB BattleActSetOutState
 * WHAT IT DOES: Gives the monster itself a state, or takes one from it. Nothing of it is shown.
 */
static void change_own_state(u8 battler, u8 state, bool loses)
{
    BattleLoadBareCommand(state);
    attack.states |= (States)1 << state;
    act_shown_kind = SHOWN_NOTHING;
    if (loses) {
        attack.flags_3 |= ATTACK_CLEARS_STATES;
    }
    BattleStrikeSelf(battler);
}

/*
 * @routine C2:1EA9 BattleActJoinParty
 * WHAT IT DOES: Makes the one who acts a member of the player's party for good, in the place he fights in. It can
 * happen once: Gau is then known.
 */
static void join_party(u8 member)
{
    CharacterPlace *place = &game.places[battlers[member].record];

    event_flag_set(FLAG_ROSTER_LEVEL + CHARACTER_GAU, true);
    place->present = true;
    place->party = game.party;
    place->slot = member;
}

/*
 * @routine C2:1E5E BattleActVarious
 * @routine C2:1E67 BattleActResetTimer
 * @routine C2:1E6F BattleActEndKindTen
 * @routine C2:1E73 BattleActEndKindEight
 * @routine C2:1E75 BattleNoteEnd
 * @routine C2:1E79 BattleActProtect
 * @routine C2:1E87 BattleActProtectNoMore
 * @routine C2:1E95 BattleActLetAimAt
 * @routine C2:1E9F BattleActNoLongerAimAt
 * @routine C2:1EC7 BattleActResetBattleTimer
 * @routine C2:1ECE BattleActFastGauge
 * @routine C2:1F00 BattleActHide
 * @routine C2:1F08 BattleActNothing
 * WHAT IT DOES: Does one of the various small acts of a script.
 * HOW: Whom some of them are for is named as the scripts name targets.
 */
void BattleActVarious(u8 battler)
{
    enum {
        RESET_TIMER, PROTECT, END_PLAINLY, JOIN_PARTY, RESET_BATTLE_TIMER, PROTECT_NO_MORE, LET_AIM_AT,
        NO_LONGER_AIM_AT, FAST_GAUGE, END_WITH_RAGES, NOTHING_AT_ALL, GAIN_STATE, LOSE_STATE, HIDE
    };
    const u8 detail = act_operands[0];

    switch (act_shown_number) {
    case RESET_TIMER:
        battler_time[battler] = 0;
        break;
    case PROTECT:
        BattleScriptTargets(detail, battler, true);
        safe_from_damage |= act_targets;
        break;
    case END_PLAINLY:
        battle_end_way = END_PLAIN;
        break;
    case JOIN_PARTY:
        join_party(battler);
        break;
    case RESET_BATTLE_TIMER:
        battle_time = 0;
        break;
    case PROTECT_NO_MORE:
        BattleScriptTargets(detail, battler, true);
        safe_from_damage &= (BattlerSet)~act_targets;
        break;
    case LET_AIM_AT:
        BattleScriptTargets(detail, battler, true);
        monsters_in_reach |= monsters_of(act_targets);
        break;
    case NO_LONGER_AIM_AT:
        BattleScriptTargets(detail, battler, true);
        monsters_in_reach &= (u8)~monsters_of(act_targets);
        break;
    case FAST_GAUGE:
        /* Nearly the whole gauge in one step, until his speed is worked out anew. */
        if (BattleScriptTargets(detail, battler, true)) {
            gauge_step[battler] |= 0xFF00;
        }
        break;
    case END_WITH_RAGES:
        battle_end_way = END_RAGES_LEARNT;
        break;
    case NOTHING_AT_ALL:
        break;
    case GAIN_STATE:
        change_own_state(battler, detail, false);
        break;
    case LOSE_STATE:
        change_own_state(battler, detail, true);
        break;
    case HIDE:
        fighters[battler].states |= STATE_HIDDEN;
        break;
    }
}
