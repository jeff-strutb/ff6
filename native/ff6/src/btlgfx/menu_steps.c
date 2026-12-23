/*
 * menu_steps.c: the steps the battle menus go through, and the ones that open and close windows. The frame's work runs
 * one step a frame.
 */
#include "btlgfx/btlgfx_menus.h"
#include "btlgfx/btlgfx_effects.h"
#include "btlgfx/btlgfx_party.h"
#include "btlgfx/btlgfx_targets.h"
#include "btlgfx/btlgfx_windows.h"

u8 menu_steps[MENU_STEPS_WAITING];
u8 menu_jobs[MENU_JOBS_WAITING];
u16 chosen_action;
bool item_from_hand;
bool two_targets_wanted;
u8 command_records_filled;
ListBehind target_list_behind;
bool menu_arrow_on;
bool slots_open;

/*
 * @routine C1:5A29 BattleGfxMenuSetSteps
 * WHAT IT DOES: Sets the menu's next four steps.
 */
void BattleGfxMenuSetSteps(StepsThen list)
{
    for (u8 i = 0; i < 4; i++) {
        menu_steps[i] = menu_step_lists[list][i];
    }
}

/* A window opened or closed, and what follows when that is done. */
void menu_job_then(MenuJob job, StepsThen list)
{
    menu_jobs[0] = job;
    BattleGfxMenuSetSteps(list);
}

/*
 * @routine C1:55AD BattleGfxStepOpenTargetNames
 * WHAT IT DOES: Opens the window with the party's conditions for the choice of a target.
 */
void BattleGfxStepOpenTargetNames(void)
{
    menu_job_then(MENU_JOB_OPEN_NAMES, THEN_TARGET);
}

/*
 * @routine C1:55B7 BattleGfxStepCloseTargetNames
 * WHAT IT DOES: Closes that window and goes back to the list it was opened from.
 */
static void BattleGfxStepCloseTargetNames(void)
{
    menu_job_then(MENU_JOB_CLOSE_NAMES, target_list_behind == BEHIND_NAMES_SPELLS ? THEN_SPELLS : THEN_ITEMS);
}

/*
 * @routine C1:55C6 BattleGfxStepSetUpSlots
 * WHAT IT DOES: Gets the display ready for the slot machine: the windows' rows show the reels,
 * which turn from their first places, and their colours are still to be brought up.
 */
static void BattleGfxStepSetUpSlots(void)
{
    slot_reels_start();
    slots_open = true;
    menu_sub_layers = SHOW_1;
    colour_fade_taken = FADE_NOT_BEGUN;
    BattleGfxStepNext();
}

/*
 * @routine C1:5618 BattleGfxStepOpenSwdTech
 * WHAT IT DOES: The command SwdTech: opens the gauge that counts up through the eight
 * techniques.
 */
void BattleGfxStepOpenSwdTech(void)
{
    swordtech_bar_start();
    menu_job_then(MENU_JOB_OPEN_SWORDTECH, THEN_SWORDTECH);
}

/*
 * @routine C1:562E BattleGfxStepOpenRow
 * WHAT IT DOES: The command to change rows: opens its small window.
 */
void BattleGfxStepOpenRow(void)
{
    menu_job_then(MENU_JOB_OPEN_ROW, THEN_ROW);
}

/*
 * @routine C1:5638 BattleGfxStepOpenDefend
 * WHAT IT DOES: The command to defend: opens its small window.
 */
void BattleGfxStepOpenDefend(void)
{
    menu_job_then(MENU_JOB_OPEN_DEFEND, THEN_DEFEND);
}

/*
 * @routine C1:5642 BattleGfxStepOpenHands
 * WHAT IT DOES: Opens the window with what the member holds in both hands, over the list of
 * items.
 */
void BattleGfxStepOpenHands(void)
{
    BattleGfxDrawHandsRow();
    list_row_send(HANDS_ROW_COLUMN, HANDS_ROW);
    menu_job_then(MENU_JOB_OPEN_HANDS, THEN_HANDS);
}

/*
 * @routine C1:59FE BattleGfxOpenEsper
 * WHAT IT DOES: Opens the window of the member's esper, above the list of spells.
 */
void BattleGfxOpenEsper(void)
{
    enum { COLUMN = 0, ROW = WINDOW_ROWS + 28 };

    BattleGfxDrawEsperRow();
    list_row_send(COLUMN, ROW);
    menu_job_then(MENU_JOB_OPEN_ESPER, THEN_ESPER);
}

/*
 * @routine C1:59D3 BattleGfxStepOpenCommands
 * WHAT IT DOES: Opens the command menu for the member whose turn it is. Unless the player's
 * settings ask to keep them, all cursors of all members go back to their first places.
 */
static void BattleGfxStepOpenCommands(void)
{
    if (!game.settings.cursor_memory) {
        for (u8 member = 0; member < MEMBERS; member++) {
            menu_cursors[member] = (MenuCursors){ 0 };
        }
    }
    menu_arrow_on = true;
    menu_jobs[0] = MENU_JOB_COMMAND_FRAME;
    menu_jobs[1] = MENU_JOB_OPEN_COMMANDS;
    menu_jobs[2] = MENU_JOB_RESET_SIDE_MAP;
    BattleGfxMenuSetSteps(THEN_COMMANDS);
}

/*
 * @routine C1:5682 BattleGfxStepCloseCommands
 * WHAT IT DOES: Closes the command menu itself, and has the usual frame made ready again.
 */
static void BattleGfxStepCloseCommands(void)
{
    menu_arrow_on = false;
    menu_jobs[0] = MENU_JOB_CLOSE_COMMANDS;
    menu_jobs[1] = MENU_JOB_USUAL_FRAME;
    BattleGfxMenuSetSteps(THEN_MENU_DONE);
}

/*
 * @routine C1:5658 BattleGfxStepMenuDone
 * WHAT IT DOES: The command menu has closed: the last job settles who is next in line.
 */
static void BattleGfxStepMenuDone(void)
{
    menu_close_asked = false;
    menu_jobs[0] = MENU_JOB_MENU_DONE;
    menu_steps[0] = MENU_STEP_WAIT_JOBS;
}

/*
 * @routine C1:569D BattleGfxStepShutSlots
 * WHAT IT DOES: Starts putting the slot machine away: its colours fade out, then it is cleared.
 */
static void BattleGfxStepShutSlots(void)
{
    colour_fade_taken = FADE_NOT_BEGUN;
    menu_steps[0] = MENU_STEP_FADE_OUT;
    menu_steps[1] = MENU_STEP_WAIT_JOBS;
    menu_steps[2] = MENU_STEP_CLEAR_SLOTS;
}

/*
 * @routine C1:56B2 BattleGfxStepClearSlots
 * WHAT IT DOES: Takes the slot machine off the display, before its window closes.
 */
static void BattleGfxStepClearSlots(void)
{
    BattleGfxLoadTextColours();
    BattleGfxBlackGreys();
    menu_steps[0] = MENU_STEP_CLOSE_SLOTS;
    slots_open = false;
}

/*
 * @routine C1:5625 BattleGfxStepCloseSwdTech
 * @routine C1:5666 BattleGfxStepCloseHands
 * @routine C1:5670 BattleGfxStepCloseDefend
 * @routine C1:5679 BattleGfxStepCloseRow
 * @routine C1:5694 BattleGfxStepCloseTools
 * @routine C1:56D4 BattleGfxStepCloseSlots
 * @routine C1:56DD BattleGfxStepCloseThrow
 * @routine C1:56E6 BattleGfxStepCloseSpells
 * @routine C1:56EF BattleGfxStepCloseItems
 * @routine C1:56F8 BattleGfxStepCloseLore
 * @routine C1:5701 BattleGfxStepCloseRage
 * @routine C1:570A BattleGfxStepCloseDance
 * @routine C1:5713 BattleGfxStepCloseMagitek
 * @routine C1:571C BattleGfxStepCloseEsper
 * @routine C1:5752 BattleGfxStepRunJob27
 * @routine C1:575C BattleGfxStepRunJob28
 * WHAT IT DOES: Opens or closes the window that the present step is for and sets the steps after
 * it: from a list back to the commands, from the two hands to the items, from the esper to the
 * spells. The window of a dialogue, opened and closed by a scene, has none after it.
 */
static void menu_step_window(void)
{
    static const struct { u8 job, then; } windows[MENU_STEPS] = {
        [MENU_STEP_CLOSE_SWORDTECH] = { MENU_JOB_CLOSE_SWORDTECH, THEN_COMMANDS },
        [MENU_STEP_CLOSE_HANDS] = { MENU_JOB_CLOSE_HANDS, THEN_ITEMS_AGAIN },
        [MENU_STEP_CLOSE_DEFEND] = { MENU_JOB_CLOSE_DEFEND, THEN_COMMANDS },
        [MENU_STEP_CLOSE_ROW] = { MENU_JOB_CLOSE_ROW, THEN_COMMANDS },
        [MENU_STEP_CLOSE_TOOLS] = { MENU_JOB_CLOSE_TOOLS, THEN_COMMANDS },
        [MENU_STEP_CLOSE_SLOTS] = { MENU_JOB_CLOSE_SLOTS, THEN_COMMANDS },
        [MENU_STEP_CLOSE_THROW] = { MENU_JOB_CLOSE_THROW, THEN_COMMANDS },
        [MENU_STEP_CLOSE_SPELLS] = { MENU_JOB_CLOSE_SPELLS, THEN_COMMANDS },
        [MENU_STEP_CLOSE_ITEMS] = { MENU_JOB_CLOSE_ITEMS, THEN_COMMANDS },
        [MENU_STEP_CLOSE_LORES] = { MENU_JOB_CLOSE_LORES, THEN_COMMANDS },
        [MENU_STEP_CLOSE_RAGES] = { MENU_JOB_CLOSE_RAGES, THEN_COMMANDS },
        [MENU_STEP_CLOSE_DANCES] = { MENU_JOB_CLOSE_DANCES, THEN_COMMANDS },
        [MENU_STEP_CLOSE_MAGITEK] = { MENU_JOB_CLOSE_MAGITEK, THEN_COMMANDS },
        [MENU_STEP_CLOSE_ESPER] = { MENU_JOB_CLOSE_ESPER, THEN_SPELLS },
        [MENU_STEP_CLOSE_BLITZES] = { MENU_JOB_CLOSE_MAGITEK, THEN_COMMANDS },
        [MENU_STEP_OPEN_DIALOGUE] = { MENU_JOB_OPEN_DIALOGUE, THEN_NOTHING },
        [MENU_STEP_CLOSE_DIALOGUE] = { MENU_JOB_CLOSE_DIALOGUE, THEN_NOTHING },
    };
    u8 step = menu_steps[0];

    menu_job_then((MenuJob)windows[step].job, (StepsThen)windows[step].then);
}

/*
 * @routine C1:5A3D BattleGfxStepNothing
 * WHAT IT DOES: No menu is open.
 */
static void BattleGfxStepNothing(void)
{
}

/*
 * @routine C1:5A3E BattleGfxStepWaitJobs
 * WHAT IT DOES: Stays until the main program has done its jobs, then goes on to the next step.
 */
static void BattleGfxStepWaitJobs(void)
{
    if (menu_jobs[0] == MENU_JOB_NONE) {
        BattleGfxStepNext();
    }
}

/*
 * @routine C1:5A47 BattleGfxStepNext
 * WHAT IT DOES: Drops the present step, so that the next one runs from the coming frame on.
 */
void BattleGfxStepNext(void)
{
    for (u8 i = 0; i < MENU_STEPS_WAITING - 1; i++) {
        menu_steps[i] = menu_steps[i + 1];
    }
    menu_steps[MENU_STEPS_WAITING - 1] = MENU_STEP_NOTHING;
}

/*
 * @routine C1:9119 BattleGfxMenuStep41
 * WHAT IT DOES: The window of conditions is open: starts the choice of targets, after which that
 * window is closed.
 */
static void menu_step_targets_by_name(void)
{
    menu_steps[0] = MENU_STEP_CLOSE_TARGET_NAMES;
    BattleGfxOpenTargets();
}

/*
 * @routine C1:5521 BattleGfxMenuRunStep
 * WHAT IT DOES: Runs the battle menu's present step, once a frame.
 */
void BattleGfxMenuRunStep(void)
{
    static void (*const steps[MENU_STEPS])(void) = {
        [MENU_STEP_NOTHING] = BattleGfxStepNothing,
        [MENU_STEP_WAIT_JOBS] = BattleGfxStepWaitJobs,
        [MENU_STEP_NEXT] = BattleGfxStepNext,
        [MENU_STEP_NOTHING_3] = BattleGfxStepNothing,
        [MENU_STEP_OPEN_COMMANDS] = BattleGfxStepOpenCommands,
        [MENU_STEP_COMMANDS] = BattleGfxCommandMenu,
        [MENU_STEP_LIST_SLOTS] = BattleGfxListSlots,
        [MENU_STEP_SHUT_SLOTS] = BattleGfxStepShutSlots,
        [MENU_STEP_SLOTS] = BattleGfxSlotReels,
        [MENU_STEP_LIST_ITEMS] = BattleGfxListItems,
        [MENU_STEP_ITEMS] = BattleGfxItemMenu,
        [MENU_STEP_OPEN_HANDS] = BattleGfxStepOpenHands,
        [MENU_STEP_HANDS] = BattleGfxHandMenu,
        [MENU_STEP_LIST_SPELLS] = BattleGfxListSpells,
        [MENU_STEP_SPELLS] = BattleGfxSpellList,
        [MENU_STEP_CLOSE_COMMANDS] = BattleGfxStepCloseCommands,
        [MENU_STEP_MENU_DONE] = BattleGfxStepMenuDone,
        [MENU_STEP_NOTHING_11] = BattleGfxStepNothing,
        [MENU_STEP_CLOSE_ITEMS] = menu_step_window,
        [MENU_STEP_CLOSE_HANDS] = menu_step_window,
        [MENU_STEP_CLOSE_SPELLS] = menu_step_window,
        [MENU_STEP_CLOSE_ESPER] = menu_step_window,
        [MENU_STEP_ESPER] = BattleGfxEsperWindow,
        [MENU_STEP_SLIDE_DOWN] = BattleGfxSlideListDown,
        [MENU_STEP_SLIDE_UP] = BattleGfxSlideListUp,
        [MENU_STEP_LIST_LORES] = BattleGfxListLore,
        [MENU_STEP_CLOSE_LORES] = menu_step_window,
        [MENU_STEP_LORES] = BattleGfxLoreList,
        [MENU_STEP_LIST_RAGES] = BattleGfxListRage,
        [MENU_STEP_CLOSE_RAGES] = menu_step_window,
        [MENU_STEP_RAGES] = BattleGfxRageList,
        [MENU_STEP_LIST_DANCES] = BattleGfxListDance,
        [MENU_STEP_CLOSE_DANCES] = menu_step_window,
        [MENU_STEP_DANCES] = BattleGfxDanceList,
        [MENU_STEP_OPEN_ROW] = BattleGfxStepOpenRow,
        [MENU_STEP_CLOSE_ROW] = menu_step_window,
        [MENU_STEP_ROW] = BattleGfxRowWindow,
        [MENU_STEP_OPEN_DEFEND] = BattleGfxStepOpenDefend,
        [MENU_STEP_CLOSE_DEFEND] = menu_step_window,
        [MENU_STEP_DEFEND] = BattleGfxDefendWindow,
        [MENU_STEP_LIST_MAGITEK] = BattleGfxListMagitek,
        [MENU_STEP_CLOSE_MAGITEK] = menu_step_window,
        [MENU_STEP_MAGITEK] = BattleGfxMagitekList,
        [MENU_STEP_LIST_THROW] = BattleGfxListThrow,
        [MENU_STEP_CLOSE_THROW] = menu_step_window,
        [MENU_STEP_THROW] = BattleGfxThrowList,
        [MENU_STEP_LIST_TOOLS] = BattleGfxListTools,
        [MENU_STEP_CLOSE_TOOLS] = menu_step_window,
        [MENU_STEP_TOOLS] = BattleGfxToolList,
        [MENU_STEP_REDRAW_ITEMS] = BattleGfxItemListRedrawLine,
        [MENU_STEP_SET_UP_SLOTS] = BattleGfxStepSetUpSlots,
        [MENU_STEP_CLOSE_SLOTS] = menu_step_window,
        [MENU_STEP_CLEAR_SLOTS] = BattleGfxStepClearSlots,
        [MENU_STEP_OPEN_SWORDTECH] = BattleGfxStepOpenSwdTech,
        [MENU_STEP_CLOSE_SWORDTECH] = menu_step_window,
        [MENU_STEP_SWORDTECH] = BattleGfxSwordTechBar,
        [MENU_STEP_CHOOSE_TARGET] = BattleGfxStepChooseTarget,
        [MENU_STEP_FADE_IN] = BattleGfxFadeInColours,
        [MENU_STEP_FADE_OUT] = BattleGfxFadeOutColours,
        [MENU_STEP_OPEN_DIALOGUE] = menu_step_window,
        [MENU_STEP_CLOSE_DIALOGUE] = menu_step_window,
        [MENU_STEP_ENTER_BLITZ] = BattleGfxStepEnterBlitz,
        [MENU_STEP_SLIDE_TEXT] = BattleGfxSlideText,
        [MENU_STEP_OPEN_TARGET_NAMES] = BattleGfxStepOpenTargetNames,
        [MENU_STEP_CLOSE_TARGET_NAMES] = BattleGfxStepCloseTargetNames,
        [MENU_STEP_TARGETS_BY_NAME] = menu_step_targets_by_name,
        [MENU_STEP_LIST_BLITZES] = BattleGfxListBlitzes,
        [MENU_STEP_CLOSE_BLITZES] = menu_step_window,
        [MENU_STEP_BLITZES] = BattleGfxBlitzList,
    };

    steps[menu_steps[0]]();
}

/* This step in place of the present one, and in this same frame. */
void menu_step_now(BattleMenuStep step)
{
    menu_steps[0] = (u8)step;
    BattleGfxMenuRunStep();
}
