/* battle_loop.c: the battle's doors from the other programs, and the loop that runs a battle from beginning to end. */
#include "battle/battle_flow.h"
#include "battle/battle_rules.h"
#include "battle/battle_script.h"
#include "battle/kefka_worldfall.h"
#include "battle/kefka_judgment.h"
#include "battle/kefkas_pupil.h"

BattleCourse battle_course;
bool last_battle;
u8 stage_change_way;
u8 menus_to_refresh;

/*
 * @routine C2:0000 BattleDoorFight
 * @routine C2:000C BattleStart
 * WHAT IT DOES: The door to a whole battle, for the field and the world map: clears what lasts through a chain of
 * battles, then sets the battle up and plays it.
 */
Flow BattleDoorFight(void)
{
    enum { START, FIGHTING };
    FlowStep *step = FLOW_ENTER_PLAIN();

    switch (step->at) {
    case START:
        BattleClearLastingState();
        step->at = FIGHTING;
        /* fall through */
    case FIGHTING:
        if (BattleSetUpAndRun() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
    }
    return flow_done();
}

/*
 * @routine C2:0003 BattleDoorTimePasses
 * WHAT IT DOES: The door to the step that lets the battle's time pass, for the display.
 */
void BattleDoorTimePasses(void)
{
    BattleClockTick();
}

/*
 * @routine C2:0006 BattleDoorEquipmentStats
 * WHAT IT DOES: The door to the sum of a character's own figures and what he wears, for the menu and the field.
 */
void BattleDoorEquipmentStats(u8 record)
{
    BattleEquipmentSum(record);
}

/*
 * @routine C2:0016 BattleSetUpAndRun
 * WHAT IT DOES: Sets a battle up from its formation and plays it, and after it the next one if it goes on with another
 * stage.
 */
Flow BattleSetUpAndRun(void)
{
    enum { SETTING_UP, FIGHTING };
    FlowStep *step = FLOW_ENTER_PLAIN();

    for (;;) {
        if (step->at == SETTING_UP) {
            if (BattleOpen() == FLOW_WAITS) {
                return FLOW_WAITS;
            }
            step->at = FIGHTING;
        }
        if (BattleLoop() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        if (battle_course != BATTLE_NEXT_STAGE) {
            return flow_done();
        }
        step->at = SETTING_UP;
    }
}

/* Takes the next battler out of a line, passing over those struck out of it. False when nobody is left. */
static bool next_waiting(BattlerLine *line, u8 *battler)
{
    while (line->first != line->end) {
        *battler = line->battlers[line->first++];
        if (*battler != NOBODY) {
            return true;
        }
    }
    return false;
}

/*
 * @routine C2:00CC BattleRefreshMemberMenus
 * WHAT IT DOES: Has the display draw the command window again of each member who is noted for it.
 */
static void refresh_member_menus(void)
{
    for (int member = MEMBERS - 1; member >= 0; member--) {
        if (menus_to_refresh & 1u << member) {
            menus_to_refresh &= (u8)~(1u << member);
            BattleGfxRequestRedrawMenu((u8)member);
        }
    }
}

typedef enum {
    ROUND_BEGINS, FRAME_SHOWN, FORCED_ACT, ANSWER, NAMES_SHOWN, END_CHECKED, GETS_READY, TURN
} LoopStep;

/* Fallen monsters who have given their last answer go, before anybody else answers. True when there were any. */
static bool fallen_go(void)
{
    u8 going = monsters_fallen & monsters_left;

    for (u8 battler = MEMBERS; battler < BATTLERS; battler++) {
        if (counter_queue[battler] != NO_ACT) {
            going &= (u8)~monsters_of(battler_bit(battler));
        }
    }
    monsters_left &= (u8)~going;
    return going != 0;
}

/* The first thing there is to do before the battle's end is looked at; battler: who answers. */
static LoopStep urgent_job(u8 *battler)
{
    if (forced_action != NO_ACT) {
        return FORCED_ACT;
    }
    if (queues_to_be_emptied) {
        queues_to_be_emptied = false;
        BattlePartyQueuesEmpty();
        return ROUND_BEGINS;
    }
    if (fallen_go()) {
        return ROUND_BEGINS;
    }
    *battler = answer_battler;
    if (*battler != NOBODY || next_waiting(&counter_line, battler)) {
        return ANSWER;
    }
    if (monsters_fallen & monsters_left) {
        monsters_left &= (u8)~monsters_fallen;
        return ROUND_BEGINS;
    }
    if (enemy_names_stale) {
        enemy_names_stale = false;
        BattleMonsterListMake();
        return NAMES_SHOWN;
    }
    escape_waits = false;
    return END_CHECKED;
}

/* What there is to do while the battle goes on; battler: who does it. */
static LoopStep next_job(u8 *battler)
{
    answer_scripts_left = ALL_BATTLERS;
    fall_answers_given = ALL_BATTLERS;
    battle_marks.out_of_turn = false;
    BattlePupilRepeats();
    BattleCharmedKefkaActs();
    if (next_waiting(&ready_line, battler)) {
        return GETS_READY;
    }
    *battler = turn_battler;
    if (*battler != NOBODY || next_waiting(&turn_line, battler)) {
        return TURN;
    }
    end_held_off = false;
    return ROUND_BEGINS;
}

/*
 * @routine C2:0019 BattleLoop
 * WHAT IT DOES: The battle's heart. Each round it lets the display show a frame, puts the party's gear in order, and
 * then does the first of these that there is to do: an act that must come at once, an answer to an act, the end of the
 * battle, a battler who has chosen and gets ready, or a battler whose turn has come.
 * HOW: A battler with more acts in the same turn, or more answers to give, goes before the line.
 */
Flow BattleLoop(void)
{
    struct { u8 battler; } *k;
    FlowStep *step = FLOW_ENTER(k);

    for (;;) {
        switch ((LoopStep)step->at) {
        case ROUND_BEGINS:
            battle_random_place++;
            if (quick_turns == 0) {
                quick_turns = -1;
            }
            step->at = FRAME_SHOWN;
            break;
        case FRAME_SHOWN:
            if (BattleGfxFrameStepFull() == FLOW_WAITS) {
                return FLOW_WAITS;
            }
            BattleApplyNewEquipment();
            refresh_member_menus();
            BattleJudgmentRound();
            step->at = urgent_job(&k->battler);
            break;
        case FORCED_ACT:
            if (BattleTakeForcedCommand() == FLOW_WAITS) {
                return FLOW_WAITS;
            }
            step->at = ROUND_BEGINS;
            break;
        case ANSWER:
            if (BattleAnswerTake(k->battler) == FLOW_WAITS) {
                return FLOW_WAITS;
            }
            step->at = ROUND_BEGINS;
            break;
        case NAMES_SHOWN:
            if (BattleGfxRequestUpdateEnemyWindow() == FLOW_WAITS) {
                return FLOW_WAITS;
            }
            escape_waits = false;
            step->at = END_CHECKED;
            break;
        case END_CHECKED:
            if (BattleCheckEnd() == FLOW_WAITS) {
                return FLOW_WAITS;
            }
            if (battle_course == BATTLE_OVER || battle_course == BATTLE_NEXT_STAGE) {
                return flow_done();
            }
            step->at = battle_course == BATTLE_SHOWS_SCENE ? ROUND_BEGINS : next_job(&k->battler);
            break;
        case GETS_READY:
            if (BattleStartWait(k->battler) == FLOW_WAITS) {
                return FLOW_WAITS;
            }
            step->at = ROUND_BEGINS;
            break;
        case TURN:
            if (BattleTurnTake(k->battler) == FLOW_WAITS) {
                return FLOW_WAITS;
            }
            step->at = ROUND_BEGINS;
            break;
        }
    }
}
