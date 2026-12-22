/* The window commands that open and close the battle's menu windows. */
#include "ff6.h"

enum {
    /* What an opening and a closing leave as the present command, and in A. */
    OPENING = 1,
    CLOSING = 2,

    /* Outlines, as the list at C2:DDDA numbers them. */
    OUTLINE_COMMANDS = 0,
    OUTLINE_LIST = 2,
    OUTLINE_COST = 3,
    OUTLINE_HANDS = 4,
    OUTLINE_SIDE = 5,           /* and the three after it, by the cursor's row */
    OUTLINE_TECH = 9,
    OUTLINE_CONDITIONS = 0x0A,

    NAME_WHITE = 0x21,
    MATH_BOTH_LAYERS = 0x83,
    MATH_SECOND_LAYER = 0x82
};

/* Plans both halves of a window's motion: the scroll and the outline. */
static u16 plan_motion(u16 a, u8 scroll, u8 outline)
{
    a = BattleGfxPlanScrollMotion(W(HI(a), scroll));
    return BattleGfxPlanOutlineMotion(W(HI(a), outline));
}

/*
 * @routine C1:4634 BattleGfxOpenCommandWindow
 * WHAT IT DOES: Window command 3: opens the command window of the member whose turn it is.
 * HOW: Plans the motion, a lower one for the short command setting, draws the window and
 * starts it at double speed. $0093 asks for the menu's sound.
 * WAITS: until the map before it has been sent.
 * Entry: the high byte of A is 0. Exit: 1.
 */
u16 BattleGfxOpenCommandWindow(u16 a)
{
    enum { SCROLL_USUAL = 0x01, SCROLL_SHORT = 0x16 };
    u16 member = rd16(menu_member);
    u8 scroll = SCROLL_USUAL;

    if (rd8(menu_kind + member) == 0 && rd8(command_menu_short) != 0) {
        scroll = SCROLL_SHORT;
    }
    (void)BattleGfxPlanScrollMotion(W(HI(a), scroll));
    a = BattleGfxPlanOutlineMotion(OUTLINE_COMMANDS);
    a = BattleGfxDrawCommandWindow(a);
    BattleGfxStartOpening();
    inc8(window_send_asked);
    wr8(menu_jobs, OPENING);
    wr8(window_motion_fast, 1);
    inc8(window_outline_moving);
    inc8(window_scroll_moving);
    inc8(sound_menu_opens_asked);
    return W(HI(a), OPENING);
}

/*
 * @routine C1:4668 BattleGfxCloseCommandWindow
 * WHAT IT DOES: Window command 5: closes the command window.
 * HOW: Turns the member's name white again and starts the motion; the outline waits one
 * step.
 * WAITS: no.
 * Entry: nothing. Exit: 2.
 */
u16 BattleGfxCloseCommandWindow(void)
{
    struct r_a16_x16 acting;
    u16 a;

    inc8(display_scratch_1);
    (void)BattleGfxPlanScrollMotion(0);
    acting = BattleGfxFindActingLine();
    (void)BattleGfxMarkActingName(NAME_WHITE, acting.x);
    a = BattleGfxPlanOutlineMotion(OUTLINE_COMMANDS);
    inc8(outline_wait_step);
    wr8(menu_jobs, CLOSING);
    wr8(window_motion_fast, 0);
    inc8(window_outline_moving);
    inc8(window_scroll_moving);
    return W(HI(a), CLOSING);
}

/*
 * @routine C1:45FB BattleGfxOpenConditionsWindow
 * WHAT IT DOES: Window command $2B: opens the window with the party's conditions, for
 * choosing whom an item or a spell is for.
 * HOW: Clears the text's place (text $22), draws the conditions, places the frame's
 * blocks, names and hit points and gauges and sends the map to $7A00. The motion is the
 * same whichever window lies behind.
 * WAITS: until the map before it has been sent.
 * Entry: the high byte of A is 0. Exit: 1.
 */
u16 BattleGfxOpenConditionsWindow(u16 a)
{
    enum { TEXT_CLEAR = 0x22, MAP_SIDE = 2 };

    a = BattleGfxLoadText(W(HI(a), TEXT_CLEAR));
    a = BattleGfxDrawWindowText(a);
    a = BattleGfxDrawConditions(a);
    a = BattleGfxPlaceTextBlock(W(HI(a), 0x11));
    a = BattleGfxPlaceTextBlock(W(HI(a), LO(a) + 1));
    a = BattleGfxPlaceTextBlock(W(HI(a), 0x02));
    a = BattleGfxPlaceTextBlock(W(HI(a), LO(a) + 1));
    a = BattleGfxSendWindowMap(W(HI(a), MAP_SIDE), PTR(frame_map) + 0x40);
    wr8(window_motion_fast, 1);
    wr8(display_scratch_1, 0);
    a = plan_motion(a, 0x19, OUTLINE_CONDITIONS);
    BattleGfxStartOpening();
    return W(HI(a), OPENING);
}

/*
 * @routine C1:456E BattleGfxCloseConditionsWindow
 * WHAT IT DOES: Window command $2C: closes the window with the party's conditions.
 * HOW: What shows behind it is the item list or the magic list; $ECBA, 0 or 1, picks the
 * scroll for that.
 * WAITS: no.
 * Entry: the high byte of A is 0. Exit: 0.
 */
u16 BattleGfxCloseConditionsWindow(u16 a)
{
    u8 scroll;

    inc8(display_scratch_1);
    scroll = (u8)(rd8(target_list_behind) + 0x1A);
    (void)plan_motion(a, scroll, OUTLINE_CONDITIONS);
    BattleGfxStartClosing();
    return BattleGfxResetSideMap();
}

/*
 * @routine C1:4E9C BattleGfxPlanSideWindow
 * WHAT IT DOES: Plans the opening of the small Row or Def. window.
 * HOW: It stands level with the command the cursor is on, so there are four motions; with
 * the short command setting there is one.
 * WAITS: no.
 * Entry: the high byte of A is 0. Exit: A as the outline's plan left it.
 */
u16 BattleGfxPlanSideWindow(u16 a)
{
    u8 row;

    if (rd8(command_menu_short) != 0) {
        return plan_motion(a, 0x17, OUTLINE_SIDE);
    }
    row = rd8(command_cursor + rd16(menu_member));
    return plan_motion(a, (u8)(row + 0x0A), (u8)(row + OUTLINE_SIDE));
}

/*
 * @routine C1:4ED7 BattleGfxOpenTechWindow
 * WHAT IT DOES: Window command $25: opens the SwdTech window with its rising scale.
 * HOW: Plans the motion for the first layer ($7BDB), draws the window and starts it.
 * WAITS: until the map before it has been sent.
 * Entry: the high byte of A is 0. Exit: 1.
 */
u16 BattleGfxOpenTechWindow(u16 a)
{
    BattleGfxSetMenuColorMath(MATH_BOTH_LAYERS);
    a = plan_motion(a, 0x12, OUTLINE_TECH);
    inc8(window_scroll_table);
    a = BattleGfxLayoutTechWindow(a);
    BattleGfxStartOpening();
    return W(HI(a), OPENING);
}

/*
 * @routine C1:4EEF BattleGfxCloseTechWindow
 * WHAT IT DOES: Window command $26: closes the SwdTech window.
 * HOW: Plans and starts the motion and makes the side windows' map like the main one.
 * WAITS: no.
 * Entry: the high byte of A is 0. Exit: 0.
 */
u16 BattleGfxCloseTechWindow(u16 a)
{
    inc8(display_scratch_1);
    a = BattleGfxPlanScrollMotion(W(HI(a), 0x13));
    inc8(window_scroll_table);
    (void)BattleGfxPlanOutlineMotion(W(HI(a), OUTLINE_TECH));
    BattleGfxStartClosing();
    return BattleGfxResetSideMap();
}

/*
 * @routine C1:4F04 BattleGfxOpenRowWindow
 * WHAT IT DOES: Window command $17: opens the small Row window beside the commands.
 * HOW: Plans the motion, draws the window and starts it.
 * WAITS: until the map before it has been sent.
 * Entry: the high byte of A is 0. Exit: 1.
 */
u16 BattleGfxOpenRowWindow(u16 a)
{
    BattleGfxSetMenuColorMath(MATH_BOTH_LAYERS);
    a = BattleGfxPlanSideWindow(W(HI(a), MATH_BOTH_LAYERS));
    a = BattleGfxLayoutRowWindow(a);
    inc8(window_scroll_table);
    BattleGfxStartOpening();
    return W(HI(a), OPENING);
}

/*
 * @routine C1:4F15 BattleGfxOpenDefendWindow
 * WHAT IT DOES: Window command $19: opens the small Def. window on the commands' other side.
 * HOW: As the Row window, but the layer is scrolled 48 dots further to the right, or 96
 * with the short command setting.
 * WAITS: until the map before it has been sent.
 * Entry: the high byte of A is 0. Exit: 1.
 */
u16 BattleGfxOpenDefendWindow(u16 a)
{
    enum { ASIDE = 0x30, ASIDE_SHORT = 0x60 };
    u16 across;

    BattleGfxSetMenuColorMath(MATH_BOTH_LAYERS);
    a = BattleGfxPlanSideWindow(W(HI(a), MATH_BOTH_LAYERS));
    BattleGfxLayoutDefendWindow(a);
    wr8(display_scratch_1, rd8(command_menu_short) != 0 ? ASIDE_SHORT : ASIDE);
    wr8(display_scratch_1 + 1, 0);
    across = rd16(window_scroll_x);
    wr16(window_scroll_x, (u16)(across - rd16(display_scratch_1)));
    inc8(window_scroll_table);
    BattleGfxStartOpening();
    return OPENING;
}

/*
 * @routine C1:4F43 BattleGfxCloseSideWindow
 * WHAT IT DOES: Window commands $18 and $1A: closes the small Row or Def. window.
 * HOW: The motion goes by the cursor's row, or is a single one with the short command
 * setting. An outline motion planned first is planned over.
 * WAITS: no.
 * Entry: the high byte of A is 0. Exit: 0.
 */
u16 BattleGfxCloseSideWindow(u16 a)
{
    u8 row;

    inc8(display_scratch_1);
    a = BattleGfxPlanOutlineMotion(W(HI(a), 1));
    if (rd8(command_menu_short) != 0) {
        (void)BattleGfxPlanScrollMotion(W(HI(a), 0x18));
        a = 0;
        row = 0;
    } else {
        row = rd8(command_cursor + rd16(menu_member));
        a = BattleGfxPlanScrollMotion(W(HI(a), row + 0x0E));
    }
    (void)BattleGfxPlanOutlineMotion(W(HI(a), row + OUTLINE_SIDE));
    inc8(window_scroll_table);
    BattleGfxStartClosing();
    return BattleGfxResetSideMap();
}

/*
 * @routine C1:4F98 BattleGfxOpenCostWindow
 * WHAT IT DOES: Window command $0D: opens the window with an esper's name and cost over
 * the magic list.
 * HOW: Plans and starts the motion.
 * WAITS: no.
 * Entry: the high byte of A is 0. Exit: 1.
 */
u16 BattleGfxOpenCostWindow(u16 a)
{
    a = plan_motion(a, 0x08, OUTLINE_COST);
    BattleGfxStartOpeningNow();
    return W(HI(a), OPENING);
}

/*
 * @routine C1:4FA5 BattleGfxCloseCostWindow
 * WHAT IT DOES: Window command $0E: closes the esper's window.
 * HOW: Plans and starts the motion.
 * WAITS: no.
 * Entry: the high byte of A is 0. Exit: 2.
 */
u16 BattleGfxCloseCostWindow(u16 a)
{
    inc8(display_scratch_1);
    a = plan_motion(a, 0x09, OUTLINE_COST);
    BattleGfxStartClosing();
    return W(HI(a), CLOSING);
}

/*
 * @routine C1:4FB4 BattleGfxOpenHandsWindow
 * WHAT IT DOES: Window command 9: opens the window with what the member has in his hands.
 * HOW: Plans and starts the motion.
 * WAITS: no.
 * Entry: the high byte of A is 0. Exit: 1.
 */
u16 BattleGfxOpenHandsWindow(u16 a)
{
    a = plan_motion(a, 0x05, OUTLINE_HANDS);
    BattleGfxStartOpeningNow();
    return W(HI(a), OPENING);
}

/*
 * @routine C1:4FC1 BattleGfxCloseHandsWindow
 * WHAT IT DOES: Window command $0A: closes the window with the member's hands.
 * HOW: Plans and starts the motion.
 * WAITS: no.
 * Entry: the high byte of A is 0. Exit: 2.
 */
u16 BattleGfxCloseHandsWindow(u16 a)
{
    inc8(display_scratch_1);
    a = plan_motion(a, 0x07, OUTLINE_HANDS);
    BattleGfxStartClosing();
    return W(HI(a), CLOSING);
}

/*
 * @routine C1:4FF0 BattleGfxOpenSlotWindow
 * WHAT IT DOES: Window command 4: opens the window with the three Slot reels.
 * HOW: Scrolls the first layer to its second page, 76 dots down, where the reels'
 * background is, and starts the motion of a list window.
 * WAITS: no.
 * Entry: nothing. Exit: 1.
 */
u16 BattleGfxOpenSlotWindow(void)
{
    u16 a;

    (void)BattleGfxCopyMenuScroll();
    a = BattleGfxSetMenuScroll(0x0100, 0x004C);
    a = plan_motion(a, 0x02, OUTLINE_LIST);
    BattleGfxStartOpeningNow();
    return W(HI(a), OPENING);
}

/*
 * @routine C1:503B BattleGfxOpenDialogueWindow
 * WHAT IT DOES: Window command $27: opens the dialogue window of a battle.
 * HOW: Puts the scroll table at $4D61 aside at $52D5, sets the dialogue's scroll and starts
 * the motion of a list window.
 * WAITS: no.
 * Entry: nothing. Exit: 1.
 */
u16 BattleGfxOpenDialogueWindow(void)
{
    u16 a;

    for (u16 i = 0; i != 0x0100; i += 2) {
        wr16(list_scroll_kept + i, rd16(scroll_table_c + 620 + i));
    }
    a = BattleGfxResetMenuScroll();
    a = plan_motion(a, 0x14, OUTLINE_LIST);
    BattleGfxStartOpeningNow();
    return W(HI(a), OPENING);
}

/*
 * @routine C1:505F BattleGfxCloseDialogueWindow
 * WHAT IT DOES: Window command $28: closes the dialogue window of a battle.
 * HOW: Puts the scroll table kept at $52D5 where the closing window takes it from, $51D5,
 * and starts the motion; the outline waits one step.
 * WAITS: no.
 * Entry: the high byte of A is 0. Exit: 2.
 */
u16 BattleGfxCloseDialogueWindow(u16 a)
{
    inc8(display_scratch_1);
    (void)BattleGfxPlanScrollMotion(W(HI(a), 0x15));
    for (u16 i = 0; i != 0x0100; i += 2) {
        wr16(list_scroll_table + i, rd16(list_scroll_kept + i));
    }
    a = BattleGfxPlanOutlineMotion(OUTLINE_LIST);
    inc8(outline_wait_step);
    BattleGfxStartClosing();
    return W(HI(a), CLOSING);
}

/*
 * @routine C1:5085 BattleGfxOpenListWindow
 * WHAT IT DOES: Window commands 7, $13, $15, $1B, $1D and $20: opens the window of a list,
 * such as the items, the rages, the dances or the tools.
 * HOW: Puts the list's scroll at the start and starts the motion.
 * WAITS: no.
 * Entry: nothing. Exit: 1.
 */
u16 BattleGfxOpenListWindow(void)
{
    u16 a = BattleGfxCopyMenuScroll();

    a = plan_motion(a, 0x03, OUTLINE_LIST);
    BattleGfxStartOpeningNow();
    return W(HI(a), OPENING);
}

/*
 * @routine C1:5095 BattleGfxOpenMagicWindow
 * WHAT IT DOES: Window commands $0B and $11: opens the window of the magic or the lore
 * list, which has the cost beside it.
 * HOW: As the other lists, with another scroll and color arithmetic off the first layer.
 * WAITS: no.
 * Entry: nothing. Exit: 1.
 */
u16 BattleGfxOpenMagicWindow(void)
{
    u16 a;

    BattleGfxSetMenuColorMath(MATH_SECOND_LAYER);
    a = BattleGfxCopyMenuScroll();
    a = plan_motion(a, 0x04, OUTLINE_LIST);
    BattleGfxStartOpeningNow();
    return W(HI(a), OPENING);
}

/*
 * @routine C1:50AA BattleGfxCloseSlotWindow
 * WHAT IT DOES: Window command 6: closes the window with the Slot reels.
 * HOW: Scrolls the first layer back, clears $8992, which the reels had set, and goes on as
 * for any list.
 * WAITS: no.
 * Entry: nothing. Exit: 2.
 */
u16 BattleGfxCloseSlotWindow(void)
{
    u16 a = BattleGfxSetMenuScroll(0, 0);

    wr8(menu_sub_layers, 0);
    return BattleGfxCloseListWindow(a);
}

/*
 * @routine C1:50B3 BattleGfxCloseListWindow
 * WHAT IT DOES: Window commands 8, $0C, $12, $14, $16, $1C, $1E and $21: closes the window
 * of a list.
 * HOW: Plans and starts the motion; the outline waits one step.
 * WAITS: no.
 * Entry: the high byte of A is 0. Exit: 2.
 */
u16 BattleGfxCloseListWindow(u16 a)
{
    inc8(display_scratch_1);
    a = plan_motion(a, 0x06, OUTLINE_LIST);
    inc8(outline_wait_step);
    BattleGfxStartClosing();
    return W(HI(a), CLOSING);
}
