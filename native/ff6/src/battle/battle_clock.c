/* battle_clock.c: the battle's clock: how long everyone still waits, the gauges, and the time Morph lasts. */
#include "battle/battle_flow.h"
#include "battle/battle_rules.h"
#include "battle/battle_script.h"
#include "battle/kefka_statues.h"
#include "battle/kefka_judgment.h"
#include "battle/kefkas_pupil.h"
#include "battle/kefkas_side.h"

u16 clock_steps;
u8 clock_frame;
bool clock_stops_for_menu;
u16 battle_morph_time;

/* While the party runs, its members' waits stand still, but for a zombie, one in the air and one on the other side. */
static bool wait_goes_on(u8 battler)
{
    return !party_running || battler >= MEMBERS || (fighters[battler].states & STATE_ZOMBIE)
        || (battlers_off_ground & battler_bit(battler)) || !BattleMemberRuns(battler);
}

/*
 * @routine C2:1193 BattleClockCountWait
 * WHAT IT DOES: Counts the wait between choosing an act and carrying it out. When it is over the battler goes into the
 * line of those whose turn has come.
 */
static void count_wait(u8 battler)
{
    enum { MOST = 0xFFFF };
    u32 count = battlers[battler].act_wait_count + gauge_step[battler] / 2u;

    battlers[battler].act_wait_count = (u16)count;
    if (count <= MOST && count / 256 < act_wait[battler]) {
        return;
    }
    act_wait[battler] = ACT_WAIT_NONE;
    BattleQueueTurn(battler);
    fighter_marks[battler] |= MARK_WAIT_OVER;
}

/*
 * @routine C2:11EF BattleClockOpenWindow
 * WHAT IT DOES: Asks the display for the command window of a member whose gauge is full. A monster goes instead into
 * the line of those who choose by themselves, and so does a hero where Kefka is the player's.
 * HOW: No window opens for one who is up in a jump, nor while a monster has the first strike.
 */
void BattleClockOpenWindow(u8 battler)
{
    bool controls_monster;

    if (battler >= MEMBERS && BattleMenuOf(battler) != NOBODY) {
        fighter_marks[battler] |= MARK_MENU_ASKED;
        BattleMenuMakeReady(battler);
        BattleGfxRequestCommandWindow(BattleMenuOf(battler), true);
        return;
    }
    if (battler >= MEMBERS || BattleIsJudgment()) {
        BattleQueueGetReady(battler);
        return;
    }
    if (battler_turn_marks[battler].jumping || battle_marks.monster_strikes_first) {
        return;
    }
    fighter_marks[battler] |= MARK_MENU_ASKED;
    controls_monster = fighters[battler].window_as_controller;
    BattleGfxRequestCommandWindow(battler, controls_monster);
}

/*
 * @routine C2:11BB BattleClockFillGauge
 * @routine C2:11B4 BattleClockSetFlags
 * @routine C2:120E BattleClockQueueChooser
 * WHAT IT DOES: Fills a battler's time gauge by one step. When it is full he gets his command window, or chooses by
 * himself; a member who has run far enough gets away.
 */
static void fill_gauge(u8 battler)
{
    enum { FULL = 0x10000 };
    Battler *who = &battlers[battler];
    u32 gauge = (u32)who->gauge + gauge_step[battler];
    bool waited;

    if (BattleEmperorSpeaks(battler)) {
        return;
    }
    if (BattleGaugeAtOnce(battler)) {
        gauge = FULL;
    }
    if (gauge >= FULL && BattlePupilWaits(battler)) {
        BattlePupilGaugeFull();
        return;
    }
    who->gauge = (u16)gauge;
    if (gauge < FULL) {
        return;
    }
    if (battler < MEMBERS) {
        BattleRunIfReady();
    }
    /* Both rest at less than one point. */
    who->gauge %= 256;
    who->act_wait_count %= 256;
    act_wait[battler] = ACT_WAIT_NONE;

    waited = (fighter_marks[battler] & MARK_WAITS_TO_ACT) != 0;
    fighter_marks[battler] |= MARK_WAITS_TO_ACT;
    if (!waited && !(fighter_marks[battler] & MARK_CHOOSES)) {
        BattleQueueGetReady(battler);
        return;
    }
    fighter_marks[battler] |= MARK_GAUGE_FULL;
    BattleClockOpenWindow(battler);
}

/*
 * @routine C2:1211 BattleMorphRunDown
 * WHAT IT DOES: Runs down the time Terra can stay in her other form, and has her change back at its end.
 */
static void run_down_morph(u8 battler)
{
    if (battle_morph_time >= morph_time_step) {
        battle_morph_time -= morph_time_step;
    } else {
        battle_morph_time = 0;
        BattleMorphSupplyPay();
        morphed_battler = NOBODY;
        action_to_queue = (CommandChoice){ COMMAND_REVERT, 0 };
        BattleActAnswer(battler);
    }
    battlers[battler].morph_left = (u8)(battle_morph_time / 256);
}

/* One step of everybody's time. */
static void step_battlers(void)
{
    enum { TIME_RESTS = MARK_MENU_ASKED | MARK_STOPPED | MARK_WAIT_OVER | MARK_HELD };

    for (int n = BATTLERS - 1; n >= 0; n--) {
        u8 battler = (u8)n;
        u16 marks;

        if (battler == morphed_battler) {
            run_down_morph(battler);
        }
        marks = fighter_marks[battler];
        if (!(marks & MARK_HERE) || battler == monster_gone_inside || (marks & TIME_RESTS)) {
            continue;
        }
        if ((marks & MARK_WAITS_TO_ACT) && wait_goes_on(battler)) {
            count_wait(battler);
        }
        if (battlers[battler].gauge >= 256) {
            fill_gauge(battler);
        }
    }
}

/*
 * @routine C2:111B BattleClockTick
 * WHAT IT DOES: Moves the battle's time on by one step: everyone's waits and gauges, and what comes with time.
 * HOW: The commands chosen in the menus are taken in first. Time stands still while a menu is open, if the settings say
 * so. A step takes two frames at least.
 */
void BattleClockTick(void)
{
    BattleCommandsFromMenus();
    if (!(battle_menu_open && clock_stops_for_menu)) {
        /* The clock goes by the low byte of the frame count. */
        u8 passed = (u8)(battle_frames - clock_frame);

        if (passed < 2) {
            return;
        }
        clock_steps++;
        BattleClockServeOne();
        step_battlers();
        BattlePanelGauges();
    }
    clock_frame = (u8)battle_frames;
}
