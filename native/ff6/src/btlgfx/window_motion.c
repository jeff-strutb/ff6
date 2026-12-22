/* window_motion.c: how the battle's windows open and close: what the lines of the layers get, planned before menus
   takes the steps, one a frame. */
#include "btlgfx/btlgfx_enemies.h"
#include "btlgfx/btlgfx_windows.h"

bool window_motion_fast;

enum { NEXT_RING_ROW = LIST_RING_ROWS - 1 };    /* a new list begins at the ring's first row */

/* The lists' lines in list_scroll_lines: they begin behind the window's upper edge. */
enum { LIST_LINES_AT = 8 };

/*
 * @routine C1:46A2 BattleGfxCopyMenuScroll
 * WHAT IT DOES: Puts the scroll of a list's lines at its starting values, both where the slide of the lists changes it
 * and where the opening window takes it from.
 */
void BattleGfxCopyMenuScroll(void)
{
    enum { LINES = LIST_ROW_LINES * LIST_RING_ROWS };

    list_ring_row = NEXT_RING_ROW;
    for (unsigned line = 0; line < LINES; line++) {
        list_slide[line] = list_scroll_start[line].y;
    }
    for (unsigned line = 0; line < LIST_LINES_SHOWN; line++) {
        list_scroll_lines[LIST_LINES_AT + line].y = list_scroll_start[line].y;
    }
}

/*
 * @routine C1:4FD0 BattleGfxSetMenuScroll
 * WHAT IT DOES: Scrolls layer 1 to one place in the lines of the list windows.
 */
void BattleGfxSetMenuScroll(s16 x, s16 y)
{
    for (unsigned line = 0; line < LIST_LINES_SHOWN; line++) {
        layer_1_lines[LIST_FIRST_LINE + line] = (LineScroll){ x, y };
    }
}

/*
 * @routine C1:5009 BattleGfxResetMenuScroll
 * WHAT IT DOES: Starts the scroll of the dialogue window: the same for all lines.
 */
void BattleGfxResetMenuScroll(void)
{
    enum { DIALOGUE_DOWN = 0x60 };

    list_ring_row = NEXT_RING_ROW;
    for (unsigned line = 0; line < LIST_SLIDE_LINES; line++) {
        list_slide[line] = DIALOGUE_DOWN;
    }
    for (unsigned line = 0; line < LIST_LINES_SHOWN; line++) {
        list_scroll_lines[LIST_LINES_AT + line].y = DIALOGUE_DOWN;
    }
}

/* The planned motion starts; until it is over the job at hand is one that waits for that. */
static void start_motion(MenuJob then)
{
    menu_jobs[0] = (u8)then;
    window_motion_fast = false;
    window_outline.moving = true;
    window_scroll.moving = true;
}

/*
 * @routine C1:4F77 BattleGfxStartOpeningNow
 * @routine C1:4F74 BattleGfxStartOpening
 * WHAT IT DOES: Sets a window opening; when it stands open the party window goes on.
 * HOW: A map that is still on its way (window_send) holds the motion back until it is there.
 */
void BattleGfxStartOpening(void)
{
    start_motion(MENU_JOB_WAIT_THEN_FREE);
}

/*
 * @routine C1:4F89 BattleGfxStartClosing
 * WHAT IT DOES: Sets a window closing.
 */
void BattleGfxStartClosing(void)
{
    start_motion(MENU_JOB_WAIT);
}

/*
 * @routine C1:50F8 BattleGfxPlanScrollMotion
 * WHAT IT DOES: Plans how the scroll of a window's lines changes, piece by piece, while it opens or closes.
 * HOW: A step is four lines at each of two places: opening they start in the middle and move apart, closing they start
 * at both ends and meet.
 */
void BattleGfxPlanScrollMotion(u8 motion, bool closing, bool layer_1)
{
    const ScrollMotion *plan = &scroll_motions[motion];

    window_scroll.layer_1 = layer_1;
    window_scroll.scroll = (LineScroll){ plan->x, plan->y };
    window_scroll.steps_left = plan->steps;
    if (closing) {
        window_scroll.up_line = (s16)(plan->first_line + (2 * plan->steps - 1) * WINDOW_STEP_LINES);
        window_scroll.down_line = plan->first_line;
    } else {
        window_scroll.up_line = (s16)(plan->first_line + (plan->steps - 1) * WINDOW_STEP_LINES);
        window_scroll.down_line = (s16)(window_scroll.up_line + WINDOW_STEP_LINES);
    }
}

/* The outline of a window: the prepared lines, the line of the screen the first goes to, and its height in steps. */
typedef struct OutlinePlan { LineScroll *lines; u8 screen_line, steps; } OutlinePlan;

static OutlinePlan outline_plan(u8 motion)
{
    /* The side windows are level with the command they belong to. */
    static const u8 side_lines[MENU_COMMANDS] = { 0, 8, 20, 32 };

    switch (motion) {
    case OUTLINE_COMMANDS:
        return (OutlinePlan){ command_scroll_lines, 151, 8 };
    case OUTLINE_LIST:
        return (OutlinePlan){ list_scroll_lines, 155, 8 };
    case OUTLINE_COST:
        return (OutlinePlan){ cost_scroll_lines, 155, 5 };
    case OUTLINE_HANDS:
        return (OutlinePlan){ hands_scroll_lines, 155, 6 };
    case OUTLINE_SWORDTECH:
        return (OutlinePlan){ side_scroll_lines, 151, 6 };
    case OUTLINE_CONDITIONS:
        return (OutlinePlan){ conditions_scroll_lines, 159, 8 };
    default: {
        u8 line = side_lines[(motion - OUTLINE_SIDE) % MENU_COMMANDS];

        return (OutlinePlan){ side_scroll_lines + line, (u8)(151 + line), 5 };
    }
    }
}

/*
 * @routine C1:5162 BattleGfxPlanOutlineMotion
 * WHAT IT DOES: Plans how the text layer's lines get those of the window, piece by piece, while it opens or closes.
 * HOW: Four lines at two places a step: opening from the middle outward, closing from the ends inward. The window's
 * first and last four lines have nothing on the text layer and are left alone, so there is a step less than the window
 * has.
 */
void BattleGfxPlanOutlineMotion(u8 motion, bool closing)
{
    OutlinePlan plan = outline_plan(motion);

    window_outline.wait_step = false;
    window_outline.kept = false;
    window_outline.from = plan.lines;
    window_outline.to = &layer_3_lines[plan.screen_line];
    window_outline.lines = (u8)(2 * WINDOW_STEP_LINES * plan.steps);
    window_outline.steps_left = (u8)(plan.steps - 1);
    if (closing) {
        window_outline.up_line = (s16)(window_outline.lines - 2 * WINDOW_STEP_LINES);
        window_outline.down_line = WINDOW_STEP_LINES;
    } else {
        window_outline.up_line = (s16)((plan.steps - 1) * WINDOW_STEP_LINES);
        window_outline.down_line = (s16)(window_outline.up_line + WINDOW_STEP_LINES);
    }
}

/* No window moves; what is planned is planned anew each time (menus has the rest). */
void window_motion_start(void)
{
    window_motion_fast = false;
}
