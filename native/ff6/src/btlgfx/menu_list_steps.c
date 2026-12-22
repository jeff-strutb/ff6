/*
 * menu_list_steps.c: the cursor in the battle menu's lists, and the lists' scrolling by a line.
 *
 * To scroll, the line that comes into view is drawn into the ring's free row, and for three frames the window slides by
 * four dots in a step of its own, after which the list's own step is back.
 */
#include "btlgfx/btlgfx_menus.h"
#include "input/pads.h"

enum { LIST_LINES = 4, SCROLL_FRAMES = 3 };

u8 list_ring_row;
u8 list_scroll_frames;

/*
 * @routine C1:80D8 BattleGfxMoveListCursor
 * WHAT IT DOES: Moves the cursor of a list by the pad, and says when the list must scroll.
 * HOW: Four rows, and columns up to `last_column`. Left from the first column goes to the last
 * one of the row above, right from the last to the first one of the row below. Only one
 * direction at a time counts.
 */
ListScroll BattleGfxMoveListCursor(ListCursor *cursor, u8 last_column)
{
    enum { LAST_ROW = LIST_LINES - 1 };

    switch (buttons.repeating & BUTTONS_DIRECTIONS) {
    case BUTTON_UP:
        if (cursor->row == 0) {
            return SCROLL_UP;
        }
        cursor->row--;
        break;
    case BUTTON_DOWN:
        if (cursor->row == LAST_ROW) {
            return SCROLL_DOWN;
        }
        cursor->row++;
        break;
    case BUTTON_LEFT:
        if (cursor->column != 0) {
            cursor->column--;
            break;
        }
        cursor->column = last_column;
        if (cursor->row == 0) {
            return SCROLL_UP_BY_LEFT;
        }
        cursor->row--;
        break;
    case BUTTON_RIGHT:
        if (cursor->column != last_column) {
            cursor->column++;
            break;
        }
        cursor->column = 0;
        if (cursor->row == LAST_ROW) {
            return SCROLL_DOWN;
        }
        cursor->row++;
        break;
    default:
        return SCROLL_NOT;
    }
    sound_asks.hand_moves = true;
    return SCROLL_NOT;
}

/*
 * @routine C1:8266 BattleGfxSendRingRow
 * WHAT IT DOES: Asks the frame's work to put the drawn row into its place in the window's ring.
 */
void BattleGfxSendRingRow(u8 ring_row)
{
    enum { RING_COLUMN = 32, RING_ROW = WINDOW_ROWS };

    list_row_send(RING_COLUMN, (u8)(RING_ROW + LIST_ROW_LETTER_LINES * ring_row));
}

/* The slide begins, and after it the list's own step goes on. */
static void slide_then(BattleMenuStep slide, BattleMenuStep then)
{
    BattleGfxSendRingRow(list_ring_row);
    list_scroll_frames = SCROLL_FRAMES;
    menu_steps[0] = (u8)slide;
    menu_steps[1] = (u8)then;
}

/*
 * @routine C1:8225 BattleGfxScrollSpellsDown
 * @routine C1:83B3 BattleGfxScrollLoresDown
 * @routine C1:8570 BattleGfxScrollRagesDown
 * @routine C1:8759 BattleGfxScrollThrowDown
 * @routine C1:825B BattleGfxScrollThenSpells
 * @routine C1:83E9 BattleGfxScrollThenLores
 * @routine C1:85A6 BattleGfxScrollThenRages
 * @routine C1:878F BattleGfxScrollThenThrow
 * WHAT IT DOES: Scrolls a list down by a line: draws the one below those that are seen. `top` is
 * the list's new first line, `then` its own step.
 */
void list_scroll_down(ListDrawer *draw, u8 top, BattleMenuStep then)
{
    draw((u8)(top + LIST_LINES - 1));
    slide_then(MENU_STEP_SLIDE_DOWN, then);
    list_ring_row = (u8)((list_ring_row + 1) % LIST_RING_ROWS);
}

/*
 * @routine C1:8243 BattleGfxScrollSpellsUp
 * @routine C1:83D1 BattleGfxScrollLoresUp
 * @routine C1:858E BattleGfxScrollRagesUp
 * @routine C1:8777 BattleGfxScrollThrowUp
 * WHAT IT DOES: The same up: the line drawn is the new first one, and the ring goes backwards.
 */
void list_scroll_up(ListDrawer *draw, u8 top, BattleMenuStep then)
{
    draw(top);
    slide_then(MENU_STEP_SLIDE_UP, then);
    list_ring_row = (u8)((list_ring_row + LIST_RING_ROWS - 1) % LIST_RING_ROWS);
}
