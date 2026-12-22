/* item_list_rows.c: scrolling and redrawing the item list of a battle, and the bar beside the lists. */
#include "btlgfx/btlgfx_menus.h"

ListBar list_bar;

/* The item list being redrawn, a line a frame. BattleGfxItemListRedraw sets all of it. */
static struct {
    u8 line;                            /* $7BA7: the line of the list that is next */
    u8 ring_row;                        /* $7BA6: the row it goes to */
    u8 lines_left;                      /* $7BA5 */
} redraw;

enum { HELD_MARK_STEP = 4 };

/*
 * @routine C1:898C BattleGfxPlaceListBar
 * WHAT IT DOES: Works out where the mark beside a list stands, and which mark it is: one for the
 * head of the list, one for its end and one between.
 */
void BattleGfxPlaceListBar(u8 top, u8 last_top, u16 line_height)
{
    enum { BAR_X = 0xF0, BAR_TOP = 0xA1 };

    list_bar.kind = top == 0 ? BAR_AT_HEAD : top == last_top ? BAR_AT_END : BAR_BETWEEN;
    list_bar.x = BAR_X;
    list_bar.y = (u8)(BAR_TOP + (top * line_height >> 8));
    list_bar.shown = true;
}

/*
 * @routine C1:8CE6 BattleGfxItemListDown
 * @routine C1:8D30 BattleGfxItemListScrollThen
 * WHAT IT DOES: Scrolls the item list down by a line; the hand that marks a held item begins to go
 * up with it.
 */
void BattleGfxItemListDown(u8 top)
{
    held_mark.y -= HELD_MARK_STEP;
    list_scroll_down(BattleGfxDrawItemRow, top, MENU_STEP_ITEMS);
}

/*
 * @routine C1:8D0E BattleGfxItemListUp
 * WHAT IT DOES: The same up.
 */
void BattleGfxItemListUp(u8 top)
{
    held_mark.y += HELD_MARK_STEP;
    list_scroll_up(BattleGfxDrawItemRow, top, MENU_STEP_ITEMS);
}

/*
 * @routine C1:8D3B BattleGfxItemListRedrawLine
 * WHAT IT DOES: One step of redrawing the item list where it stands: draws one line and has it
 * sent. After the last one the step that was put down as the next follows.
 */
void BattleGfxItemListRedrawLine(void)
{
    BattleGfxDrawItemRow(redraw.line);
    BattleGfxSendRingRow(redraw.ring_row);
    redraw.line++;
    redraw.ring_row = (u8)((redraw.ring_row + 1) % LIST_RING_ROWS);
    redraw.lines_left--;
    if (redraw.lines_left == 0) {
        menu_steps[0] = MENU_STEP_NEXT;
    }
}

/*
 * @routine C1:8D73 BattleGfxItemListRedraw
 * WHAT IT DOES: Starts redrawing the four lines of the item list that can be seen; then the step
 * `then` follows.
 * HOW: The first is in the row after the one the next scroll would use.
 */
void BattleGfxItemListRedraw(BattleMenuStep then)
{
    enum { LINES_SEEN = 4 };

    redraw.line = menu_cursors[open_menu_member].items.top;
    redraw.ring_row = (u8)((list_ring_row + 1) % LIST_RING_ROWS);
    redraw.lines_left = LINES_SEEN;
    menu_steps[0] = MENU_STEP_REDRAW_ITEMS;
    menu_steps[1] = (u8)then;
}
