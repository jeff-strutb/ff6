/* window_commands.c: the jobs that open and close the battle's menu windows. */
#include "btlgfx/btlgfx_enemies.h"
#include "btlgfx/btlgfx_windows.h"

/* The text layer's lines a dialogue goes over, from LIST_KEPT_AT of the screen on; closing, they come back. */
enum { LIST_KEPT_AT = 155, LIST_LINES_KEPT = 64 };
static LineScroll list_scroll_kept[LIST_LINES_KEPT];    /* $52D5 */

/* Both halves of a window's motion: the scroll of its frame's lines and the outline of its text. */
static void plan_motion(u8 scroll, u8 outline, bool closing, bool layer_1)
{
    BattleGfxPlanScrollMotion(scroll, closing, layer_1);
    BattleGfxPlanOutlineMotion(outline, closing);
}

/*
 * @routine C1:4634 BattleGfxOpenCommandWindow
 * WHAT IT DOES: Opens the command window of the member whose turn it is, at triple speed and with the menu's sound.
 */
void BattleGfxOpenCommandWindow(void)
{
    bool in_short_form = command_menu_short && !menu_controls_enemy[open_menu_member];

    plan_motion(in_short_form ? SCROLL_COMMANDS_OPEN_SHORT : SCROLL_COMMANDS_OPEN, OUTLINE_COMMANDS, false, false);
    BattleGfxDrawCommandWindow();
    BattleGfxStartOpening();
    window_motion_fast = true;
    sound_asks.menu_opens = true;
}

/*
 * @routine C1:4668 BattleGfxCloseCommandWindow
 * WHAT IT DOES: Closes the command window and turns the member's name white again. The outline waits one step.
 */
void BattleGfxCloseCommandWindow(void)
{
    plan_motion(SCROLL_COMMANDS_CLOSE, OUTLINE_COMMANDS, true, false);
    BattleGfxMarkActingName(TEXT_WHITE, BattleGfxFindActingLine());
    window_outline.wait_step = true;
    BattleGfxStartClosing();
}

/*
 * @routine C1:45FB BattleGfxOpenConditionsWindow
 * WHAT IT DOES: Opens the window with the party's conditions, for choosing whom an item or a spell is for. The motion
 * is the same whichever list lies behind.
 */
void BattleGfxOpenConditionsWindow(void)
{
    window_conditions_layout();
    plan_motion(SCROLL_CONDITIONS_OPEN, OUTLINE_CONDITIONS, false, false);
    BattleGfxStartOpening();
}

/*
 * @routine C1:456E BattleGfxCloseConditionsWindow
 * WHAT IT DOES: Closes the window with the party's conditions. What shows behind it is the item list or the magic list,
 * and the scroll goes by that.
 */
void BattleGfxCloseConditionsWindow(void)
{
    plan_motion((u8)(SCROLL_CONDITIONS_CLOSE + target_list_behind), OUTLINE_CONDITIONS, true, false);
    BattleGfxStartClosing();
    BattleGfxResetSideMap();
}

/*
 * @routine C1:4E9C BattleGfxPlanSideWindow
 * WHAT IT DOES: Plans the opening or the closing of the small Row or Def. window.
 * HOW: It stands level with the command the cursor is on, so there are four motions; with the short form of the command
 * window there is one.
 */
static void BattleGfxPlanSideWindow(bool closing)
{
    u8 command = menu_cursors[open_menu_member].command;

    if (command_menu_short) {
        plan_motion(closing ? SCROLL_SIDE_CLOSE_SHORT : SCROLL_SIDE_OPEN_SHORT, OUTLINE_SIDE, closing, true);
    } else {
        plan_motion((u8)((closing ? SCROLL_SIDE_CLOSE : SCROLL_SIDE_OPEN) + command), (u8)(OUTLINE_SIDE + command),
                    closing, true);
    }
}

/*
 * @routine C1:4ED7 BattleGfxOpenTechWindow
 * WHAT IT DOES: Opens the SwdTech window with its rising scale.
 */
void BattleGfxOpenTechWindow(void)
{
    BattleGfxSetMenuColorMath(SHOW_1 | SHOW_2);
    plan_motion(SCROLL_SWORDTECH_OPEN, OUTLINE_SWORDTECH, false, true);
    BattleGfxLayoutTechWindow();
    BattleGfxStartOpening();
}

/*
 * @routine C1:4EEF BattleGfxCloseTechWindow
 * WHAT IT DOES: Closes the SwdTech window.
 */
void BattleGfxCloseTechWindow(void)
{
    plan_motion(SCROLL_SWORDTECH_CLOSE, OUTLINE_SWORDTECH, true, true);
    BattleGfxStartClosing();
    BattleGfxResetSideMap();
}

/*
 * @routine C1:4F04 BattleGfxOpenRowWindow
 * WHAT IT DOES: Opens the small Row window beside the commands.
 */
void BattleGfxOpenRowWindow(void)
{
    BattleGfxSetMenuColorMath(SHOW_1 | SHOW_2);
    BattleGfxPlanSideWindow(false);
    BattleGfxLayoutRowWindow();
    BattleGfxStartOpening();
}

/*
 * @routine C1:4F15 BattleGfxOpenDefendWindow
 * WHAT IT DOES: Opens the small Def. window on the commands' other side: as the Row window, but further to the right.
 */
void BattleGfxOpenDefendWindow(void)
{
    enum { ASIDE = 48, ASIDE_SHORT = 96 };

    BattleGfxSetMenuColorMath(SHOW_1 | SHOW_2);
    BattleGfxPlanSideWindow(false);
    BattleGfxLayoutDefendWindow();
    window_scroll.scroll.x = (s16)(window_scroll.scroll.x - (command_menu_short ? ASIDE_SHORT : ASIDE));
    BattleGfxStartOpening();
}

/*
 * @routine C1:4F43 BattleGfxCloseSideWindow
 * WHAT IT DOES: Closes the small Row or Def. window.
 */
void BattleGfxCloseSideWindow(void)
{
    BattleGfxPlanSideWindow(true);
    BattleGfxStartClosing();
    BattleGfxResetSideMap();
}

/*
 * @routine C1:4F98 BattleGfxOpenCostWindow
 * WHAT IT DOES: Opens the window with an esper's name and cost over the magic list.
 */
void BattleGfxOpenCostWindow(void)
{
    plan_motion(SCROLL_COST_OPEN, OUTLINE_COST, false, false);
    BattleGfxStartOpening();
}

/*
 * @routine C1:4FA5 BattleGfxCloseCostWindow
 * WHAT IT DOES: Closes the esper's window.
 */
void BattleGfxCloseCostWindow(void)
{
    plan_motion(SCROLL_COST_CLOSE, OUTLINE_COST, true, false);
    BattleGfxStartClosing();
}

/*
 * @routine C1:4FB4 BattleGfxOpenHandsWindow
 * WHAT IT DOES: Opens the window with what the member has in his hands.
 */
void BattleGfxOpenHandsWindow(void)
{
    plan_motion(SCROLL_HANDS_OPEN, OUTLINE_HANDS, false, false);
    BattleGfxStartOpening();
}

/*
 * @routine C1:4FC1 BattleGfxCloseHandsWindow
 * WHAT IT DOES: Closes the window with the member's hands.
 */
void BattleGfxCloseHandsWindow(void)
{
    plan_motion(SCROLL_HANDS_CLOSE, OUTLINE_HANDS, true, false);
    BattleGfxStartClosing();
}

/*
 * @routine C1:4FF0 BattleGfxOpenSlotWindow
 * WHAT IT DOES: Opens the window with the three Slot reels.
 * HOW: Layer 1 is scrolled to where the reels are; for the rest it moves as a list's window does.
 */
void BattleGfxOpenSlotWindow(void)
{
    enum { REELS_DOWN = 76 };

    BattleGfxCopyMenuScroll();
    BattleGfxSetMenuScroll(8 * REEL_COLUMNS, REELS_DOWN);
    plan_motion(SCROLL_SLOTS_OPEN, OUTLINE_LIST, false, false);
    BattleGfxStartOpening();
}

/*
 * @routine C1:50AA BattleGfxCloseSlotWindow
 * WHAT IT DOES: Closes the window with the Slot reels.
 */
void BattleGfxCloseSlotWindow(void)
{
    BattleGfxSetMenuScroll(0, 0);
    menu_sub_layers = 0;                /* the reels had set it */
    BattleGfxCloseListWindow();
}

/*
 * @routine C1:503B BattleGfxOpenDialogueWindow
 * WHAT IT DOES: Opens the dialogue window of a battle. The lines it covers are put aside.
 */
void BattleGfxOpenDialogueWindow(void)
{
    for (unsigned line = 0; line < LIST_LINES_KEPT; line++) {
        list_scroll_kept[line] = layer_3_lines[LIST_KEPT_AT + line];
    }
    BattleGfxResetMenuScroll();
    plan_motion(SCROLL_DIALOGUE_OPEN, OUTLINE_LIST, false, false);
    BattleGfxStartOpening();
}

/*
 * @routine C1:505F BattleGfxCloseDialogueWindow
 * WHAT IT DOES: Closes the dialogue window of a battle: the lines put aside come back. The outline waits one step.
 */
void BattleGfxCloseDialogueWindow(void)
{
    for (unsigned line = 0; line < LIST_LINES_KEPT; line++) {
        list_scroll_lines[line] = list_scroll_kept[line];
    }
    plan_motion(SCROLL_DIALOGUE_CLOSE, OUTLINE_LIST, true, false);
    window_outline.wait_step = true;
    BattleGfxStartClosing();
}

/*
 * @routine C1:5085 BattleGfxOpenListWindow
 * WHAT IT DOES: Opens the window of a list, such as the items, the rages, the dances or the tools.
 */
void BattleGfxOpenListWindow(void)
{
    BattleGfxCopyMenuScroll();
    plan_motion(SCROLL_LIST_OPEN, OUTLINE_LIST, false, false);
    BattleGfxStartOpening();
}

/*
 * @routine C1:5095 BattleGfxOpenMagicWindow
 * WHAT IT DOES: Opens the window of the magic or the lore list, which has the cost beside it.
 */
void BattleGfxOpenMagicWindow(void)
{
    BattleGfxSetMenuColorMath(SHOW_2);
    BattleGfxCopyMenuScroll();
    plan_motion(SCROLL_MAGIC_OPEN, OUTLINE_LIST, false, false);
    BattleGfxStartOpening();
}

/*
 * @routine C1:50B3 BattleGfxCloseListWindow
 * WHAT IT DOES: Closes the window of a list. The outline waits one step.
 */
void BattleGfxCloseListWindow(void)
{
    plan_motion(SCROLL_LIST_CLOSE, OUTLINE_LIST, true, false);
    window_outline.wait_step = true;
    BattleGfxStartClosing();
}

/* Nothing is put aside yet. */
void window_commands_start(void)
{
    for (unsigned line = 0; line < LIST_LINES_KEPT; line++) {
        list_scroll_kept[line] = (LineScroll){ 0, 0 };
    }
}
