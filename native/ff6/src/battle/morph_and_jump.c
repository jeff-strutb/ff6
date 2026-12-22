/* morph_and_jump.c: Morph, its supply and its end, and the battler who jumps up out of reach. */
#include "battle/battle_commands.h"
#include "battle/battle_flow.h"
#include "battle/battle_rules.h"
#include "battle/battle_script.h"

u8 morphed_battler;
u16 morph_time_step;

/* Morph in his menu becomes Revert, or the other way round. */
static void menu_shows_shape(u8 member, bool morphed)
{
    for (int place = 0; place < MENU_COMMANDS; place++) {
        MemberCommand *entry = &member_commands[member][place];

        if (entry->command == (morphed ? COMMAND_MORPH : COMMAND_REVERT)) {
            entry->command = morphed ? COMMAND_REVERT : COMMAND_MORPH;
        }
    }
}

/* What each step of the clock takes off the time of Morph: the less is saved up, the more. */
static u16 step_by_supply(void)
{
    enum { LARGEST_STEP = 0x0800 };
    u16 step = BattleDivide(0xFFFF, game.morph_time, NULL);

    if (script_variables[VARIABLE_RULES] & RULE_MORPH_TWICE_AS_LONG) {
        step /= 2;
    }
    step /= 8;
    return step < LARGEST_STEP ? step + 1 : LARGEST_STEP;
}

/*
 * @routine C2:0AA8 BattleMorphChange
 * WHAT IT DOES: Follows a Morph, or its end: the menu's Morph becomes Revert or the other way round, and the time that
 * Morph lasts begins or ends.
 * HOW: Unless this is an answer, one whose gauge rests may choose at once. The time runs for one at a time, and not
 * where Morph is to last.
 */
void BattleMorphChange(u8 battler)
{
    bool morphed = (fighters[battler].states & STATE_MORPH) != 0;

    if (!battle_marks.out_of_turn && battlers[battler].gauge >> 8 == 0) {
        fighter_marks[battler] |= MARK_GAUGE_FULL | MARK_WAITS_TO_ACT;
    }
    if (battler < MEMBERS) {
        menu_shows_shape(battler, morphed);
    }
    if (!morphed) {
        BattleMorphSupplyPay();
        morphed_battler = NOBODY;
        battlers[battler].morph_left = 0;
        if (battler < MEMBERS) {
            BattleMenuCommandsJudge(battler);
        }
        battle_morph_time = 0;
        return;
    }
    if (morphed_battler != NOBODY || (script_variables[VARIABLE_RULES] & RULE_MORPH_LASTS)) {
        return;
    }
    morphed_battler = battler;
    battle_morph_time = 0xFFFF;
    morph_time_step = step_by_supply();
}

/*
 * @routine C2:0B36 BattleMorphSupplyPay
 * WHAT IT DOES: Takes the supply of Morph that was used up out of the store: what is left of the time is left of it.
 */
void BattleMorphSupplyPay(void)
{
    if (morphed_battler != NOBODY) {
        game.morph_time = (u8)(game.morph_time * (battle_morph_time >> 8) >> 8);
    }
}

/*
 * @routine C2:0B4A BattleJumpUp
 * WHAT IT DOES: A battler jumps: he is out of reach, and comes down after a wait.
 * HOW: He is struck out of the line of turns, wherever he stands in it.
 */
void BattleJumpUp(u8 battler)
{
    enum { TIME_IN_THE_AIR = 0xE0 };

    battlers_off_ground |= battler_bit(battler);
    fighter_marks[battler] &= (u16)~(MARK_MENU_ASKED | MARK_WAIT_OVER | MARK_HELD);
    fighter_marks[battler] |= MARK_WAITS_TO_ACT;
    for (u8 place = turn_line.first; place != turn_line.end; place++) {         /* round from 255 to 0 */
        if (turn_line.battlers[place] == battler) {
            turn_line.battlers[place] = NOBODY;
        }
    }
    battler_turn_marks[battler].jumping = true;
    battlers[battler].act_wait_count &= 0x00FF;
    act_wait[battler] = TIME_IN_THE_AIR;
}
