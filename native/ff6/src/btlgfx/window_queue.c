/* window_queue.c: the list of window jobs: one is at work each frame until it passes the turn on. */
#include "btlgfx/btlgfx_party.h"
#include "btlgfx/btlgfx_windows.h"

/*
 * @routine C1:50E6 BattleGfxNextWindowCommand
 * WHAT IT DOES: Goes on to the next window job.
 */
static void BattleGfxNextWindowCommand(void)
{
    for (unsigned i = 0; i + 1 < MENU_JOBS_WAITING; i++) {
        menu_jobs[i] = menu_jobs[i + 1];
    }
    menu_jobs[MENU_JOBS_WAITING - 1] = MENU_JOB_NONE;
}

static bool window_moving(void)
{
    return window_scroll.moving || window_outline.moving;
}

/*
 * @routine C1:50CB BattleGfxWaitWindowThenParty
 * WHAT IT DOES: Waits until the window stands open, then lets the party window be kept up to date again.
 */
static void BattleGfxWaitWindowThenParty(void)
{
    if (!window_moving()) {
        party_window_held = false;
        BattleGfxNextWindowCommand();
    }
}

/*
 * @routine C1:50DA BattleGfxWaitWindow
 * WHAT IT DOES: Waits until the window has stopped moving.
 */
static void BattleGfxWaitWindow(void)
{
    if (!window_moving()) {
        BattleGfxNextWindowCommand();
    }
}

/*
 * @routine C1:50C5 BattleGfxWindowCommandResetMap
 * WHAT IT DOES: Makes the side windows' map like the main one again.
 */
static void BattleGfxWindowCommandResetMap(void)
{
    BattleGfxResetSideMap();
    BattleGfxNextWindowCommand();
}

/*
 * @routine C1:521D BattleGfxShowCommandFrame
 * @routine C1:523A BattleGfxShowOtherFrame
 * WHAT IT DOES: Has the frame shown that the member's command window needs: that for a monster he controls, the short
 * form's or the usual one.
 */
static void BattleGfxShowCommandFrame(void)
{
    if (menu_controls_enemy[open_menu_member]) {
        window_ready_map_ask(READY_MAP_CONTROL);
    } else {
        window_ready_map_ask(command_menu_short ? READY_MAP_SHORT : READY_MAP_USUAL);
    }
    BattleGfxNextWindowCommand();
}

/*
 * @routine C1:5232 BattleGfxShowUsualFrame
 * WHAT IT DOES: Has the usual command window's frame shown.
 */
static void BattleGfxShowUsualFrame(void)
{
    window_ready_map_ask(READY_MAP_USUAL);
    BattleGfxNextWindowCommand();
}

/* Turns back to the member before: everybody in the line goes one place back and the last of them, the answer, is to
   come to the front. */
static u8 last_member_first(void)
{
    u8 last = 0, last_place = 0;

    for (u8 member = 0; member < MEMBERS; member++) {
        if (menu_queue_place[member] != NOT_QUEUED) {
            menu_queue_place[member]++;
            if (menu_queue_place[member] >= last_place) {
                last_place = menu_queue_place[member];
                last = member;
            }
        }
    }
    return last;
}

/*
 * @routine C1:43DF BattleGfxFinishCommandMenu
 * WHAT IT DOES: The command menu is closed: settles whose turn at the menu is next, and has the enemies' names brought
 * up to date.
 * HOW: With his order given the member leaves the line. Going back, the last in line comes to the front. Going on, he
 * goes to the end. Closed for the other language, he keeps his place.
 */
static Flow BattleGfxFinishCommandMenu(void)
{
    enum { START, UPDATE };
    enum { PLACE_FIRST = 0, PLACE_LAST = 4 };
    FlowStep *step = FLOW_ENTER_PLAIN();

    switch (step->at) {
    case START: {
        u8 member = open_menu_member;
        u8 place = NOT_QUEUED;

        if (menu_left_how == MENU_LEFT_FOR_BEFORE) {
            member = last_member_first();
            place = PLACE_FIRST;
        } else if (menu_left_how == MENU_LEFT_FOR_NEXT) {
            place = PLACE_LAST;
        } else if (menu_left_how == MENU_LEFT_FOR_LANGUAGE) {
            place = menu_queue_place[member];
        }
        if (menu_queue_place[member] != NOT_QUEUED) {
            menu_queue_place[member] = place;
        }
        battle_menu_open = false;
        menu_open = false;
        menu_left_how = MENU_LEFT_WITH_ORDER;
        BattleGfxNextWindowCommand();
        step->at = UPDATE;
    }   /* fall through */
    case UPDATE:
        if (BattleGfxRequestUpdateEnemyWindow() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
    }
    return flow_done();
}

/*
 * @routine C1:4501 BattleGfxWindowCommandStep
 * @routine C1:4513 BattleGfxWindowCommandNone
 * WHAT IT DOES: Runs the present window job, once a frame.
 * HOW: Nothing happens while a drawn window is on its way to the text layer. A job goes on until it writes another over
 * itself or drops itself.
 */
Flow BattleGfxWindowCommandStep(void)
{
    enum { START, FINISH };
    FlowStep *step = FLOW_ENTER_PLAIN();

    if (step->at == START && window_send.rows_left == 0) {
        switch ((MenuJob)menu_jobs[0]) {
        case MENU_JOB_WAIT_THEN_FREE:
            BattleGfxWaitWindowThenParty();
            break;
        case MENU_JOB_WAIT:
            BattleGfxWaitWindow();
            break;
        case MENU_JOB_OPEN_COMMANDS:
            BattleGfxOpenCommandWindow();
            break;
        case MENU_JOB_OPEN_SLOTS:
            BattleGfxOpenSlotWindow();
            break;
        case MENU_JOB_CLOSE_COMMANDS:
            BattleGfxCloseCommandWindow();
            break;
        case MENU_JOB_CLOSE_SLOTS:
            BattleGfxCloseSlotWindow();
            break;
        case MENU_JOB_OPEN_ITEMS:
        case MENU_JOB_OPEN_RAGES:
        case MENU_JOB_OPEN_DANCES:
        case MENU_JOB_OPEN_MAGITEK:
        case MENU_JOB_OPEN_THROW:
        case MENU_JOB_OPEN_TOOLS:
            BattleGfxOpenListWindow();
            break;
        case MENU_JOB_CLOSE_ITEMS:
        case MENU_JOB_CLOSE_SPELLS:
        case MENU_JOB_CLOSE_LORES:
        case MENU_JOB_CLOSE_RAGES:
        case MENU_JOB_CLOSE_DANCES:
        case MENU_JOB_CLOSE_MAGITEK:
        case MENU_JOB_CLOSE_THROW:
        case MENU_JOB_CLOSE_TOOLS:
            BattleGfxCloseListWindow();
            break;
        case MENU_JOB_OPEN_HANDS:
            BattleGfxOpenHandsWindow();
            break;
        case MENU_JOB_CLOSE_HANDS:
            BattleGfxCloseHandsWindow();
            break;
        case MENU_JOB_OPEN_SPELLS:
        case MENU_JOB_OPEN_LORES:
            BattleGfxOpenMagicWindow();
            break;
        case MENU_JOB_OPEN_ESPER:
            BattleGfxOpenCostWindow();
            break;
        case MENU_JOB_CLOSE_ESPER:
            BattleGfxCloseCostWindow();
            break;
        case MENU_JOB_NEXT:
            BattleGfxNextWindowCommand();
            break;
        case MENU_JOB_OPEN_ROW:
            BattleGfxOpenRowWindow();
            break;
        case MENU_JOB_OPEN_DEFEND:
            BattleGfxOpenDefendWindow();
            break;
        case MENU_JOB_CLOSE_ROW:
        case MENU_JOB_CLOSE_DEFEND:
            BattleGfxCloseSideWindow();
            break;
        case MENU_JOB_RESET_SIDE_MAP:
            BattleGfxWindowCommandResetMap();
            break;
        case MENU_JOB_MENU_DONE:
            step->at = FINISH;
            break;
        case MENU_JOB_OPEN_SWORDTECH:
            BattleGfxOpenTechWindow();
            break;
        case MENU_JOB_CLOSE_SWORDTECH:
            BattleGfxCloseTechWindow();
            break;
        case MENU_JOB_OPEN_DIALOGUE:
            BattleGfxOpenDialogueWindow();
            break;
        case MENU_JOB_CLOSE_DIALOGUE:
            BattleGfxCloseDialogueWindow();
            break;
        case MENU_JOB_COMMAND_FRAME:
            BattleGfxShowCommandFrame();
            break;
        case MENU_JOB_USUAL_FRAME:
            BattleGfxShowUsualFrame();
            break;
        case MENU_JOB_OPEN_NAMES:
            BattleGfxOpenConditionsWindow();
            break;
        case MENU_JOB_CLOSE_NAMES:
            BattleGfxCloseConditionsWindow();
            break;
        default:
            break;                      /* MENU_JOB_NONE, and numbers without use */
        }
    }
    if (step->at == FINISH && BattleGfxFinishCommandMenu() == FLOW_WAITS) {
        return FLOW_WAITS;
    }
    return flow_done();
}
