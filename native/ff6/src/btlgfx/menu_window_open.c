/* menu_window_open.c: the windows of the battle's menus opening from their middle and closing towards it, four lines at
   each end a step. Nothing moves while a window is still on its way to the screen. */
#include "btlgfx/btlgfx_menus.h"
#include "btlgfx/btlgfx_party.h"
#include "system/state.h"

WindowScroll window_scroll;
WindowOutline window_outline;
STATE_LINK(window_outline.from);
STATE_LINK(window_outline.to);
static LineScroll lines_kept[SCREEN_LINES];     /* $55D5: what the window covers, put aside while it moves */

/*
 * @routine C1:5A59 BattleGfxWindowMoveLines
 * WHAT IT DOES: Gives the text layer the lines of a window that opens or closes, one step a frame.
 * HOW: Before the first step the lines that will be covered are put aside, and after the last they
 * go where the window's came from: so the same motion, planned the other way, closes it again.
 */
void BattleGfxWindowMoveLines(void)
{
    WindowOutline *outline = &window_outline;
    u8 end = (u8)(outline->lines - WINDOW_STEP_LINES);

    if (!outline->moving || window_send.rows_left != 0) {
        return;
    }
    if (outline->wait_step) {
        outline->wait_step = false;
        return;
    }
    if (!outline->kept) {
        outline->kept = true;
        for (u8 line = WINDOW_STEP_LINES; line < end; line++) {
            lines_kept[line] = outline->to[line];
        }
    }

    for (u8 i = 0; i < WINDOW_STEP_LINES; i++) {
        outline->to[outline->up_line + i] = outline->from[outline->up_line + i];
    }
    for (u8 i = 0; i < WINDOW_STEP_LINES; i++) {
        outline->to[outline->down_line + i] = outline->from[outline->down_line + i];
    }
    outline->up_line -= WINDOW_STEP_LINES;
    outline->down_line += WINDOW_STEP_LINES;

    outline->steps_left--;
    if (outline->steps_left == 0) {
        outline->moving = false;
        for (u8 line = WINDOW_STEP_LINES; line < end; line++) {
            outline->from[line] = lines_kept[line];
        }
    }
}

/*
 * @routine C1:5ACE BattleGfxWindowSetScroll
 * WHAT IT DOES: Sets the scroll of four lines of a layer, so that a window that lies elsewhere in
 * the map shows there, or shows no more.
 */
static void BattleGfxWindowSetScroll(s16 first_line)
{
    LineScroll *lines = window_scroll.layer_1 ? layer_1_lines : layer_2_lines;

    for (u8 i = 0; i < WINDOW_STEP_LINES; i++) {
        lines[first_line + i] = window_scroll.scroll;
    }
}

/*
 * @routine C1:5B11 BattleGfxWindowScrollStep
 * WHAT IT DOES: Shows or hides four more lines of a window at each end, one step a frame.
 */
void BattleGfxWindowScrollStep(void)
{
    if (!window_scroll.moving || window_send.rows_left != 0) {
        return;
    }
    BattleGfxWindowSetScroll(window_scroll.up_line);
    BattleGfxWindowSetScroll(window_scroll.down_line);
    window_scroll.up_line -= WINDOW_STEP_LINES;
    window_scroll.down_line += WINDOW_STEP_LINES;
    window_scroll.steps_left--;
    if (window_scroll.steps_left == 0) {
        window_scroll.moving = false;
    }
}
