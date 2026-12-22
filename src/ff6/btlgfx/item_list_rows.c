/* The lists of the battle menus: scrolling them, redrawing them, and the bar beside them. */
#include "ff6.h"

/* A list window keeps five rows in video memory, one more than it shows, and uses them
   round and round. $7AFD is the row that the next line goes to. */
enum {
    LAST_ROW = 4,
    SCROLL_STEPS = 3
};

/* What the menus do next, as $7BC2 and $7BC3 take it. */
enum {
    MENU_WAIT_ROW = 0x02,
    MENU_ITEMS = 0x0A,
    MENU_LIST_DOWN = 0x17,
    MENU_LIST_UP = 0x18,
    MENU_SHORT_LIST = 0x30,
    MENU_REDRAW_LIST = 0x31
};

/*
 * @routine C1:8839 BattleGfxShortListDown
 * WHAT IT DOES: Scrolls the list of entries of three bytes at $4005 down by a line.
 * HOW: Writes the line that comes in, asks for its row to be sent, and moves on to the
 * next of the five rows, round and round.
 * WAITS: no.
 * Entry: a is the line now at the top. Exit: $30; carry set if the row used was the last.
 */
struct r_a16_c BattleGfxShortListDown(u16 a)
{
    u8 row;
    bool was_last;

    a = BattleGfxDrawToolPairRow(W(HI(a), LO(a) + 3));
    wr8(menu_steps, MENU_LIST_DOWN);
    (void)BattleGfxSendRingRow(W(HI(a), MENU_LIST_DOWN));
    row = rd8(list_ring_row);
    was_last = row >= LAST_ROW;
    if (row == LAST_ROW) {
        a = 0;
        row = 0;
    } else {
        row++;
    }
    wr8(list_ring_row, row);
    BattleGfxShortListScrollThen();
    return (struct r_a16_c){ W(HI(a), MENU_SHORT_LIST), was_last };
}

/*
 * @routine C1:8857 BattleGfxShortListUp
 * WHAT IT DOES: Scrolls the list of entries of three bytes at $4005 up by a line.
 * HOW: As for down, but the line written is the new top one and the rows go backwards.
 * WAITS: no.
 * Entry: a is the line now at the top. Exit: $30; carry as the row's request left it.
 */
struct r_a16_c BattleGfxShortListUp(u16 a)
{
    u8 row;
    bool c;

    a = BattleGfxDrawToolPairRow(a);
    wr8(menu_steps, MENU_LIST_UP);
    c = BattleGfxSendRingRow(W(HI(a), MENU_LIST_UP));
    row = rd8(list_ring_row);
    row = row == 0 ? LAST_ROW : (u8)(row - 1);
    wr8(list_ring_row, row);
    BattleGfxShortListScrollThen();
    return (struct r_a16_c){ W(HI(a), MENU_SHORT_LIST), c };
}

/*
 * @routine C1:886F BattleGfxShortListScrollThen
 * WHAT IT DOES: Sets how long the scroll takes and that the short list goes on after it.
 * HOW: Three steps at $7BA8, and the list's own step of the menus as the one to follow.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxShortListScrollThen(void)
{
    wr8(list_scroll_frames, SCROLL_STEPS);
    wr8(menu_steps + 1, MENU_SHORT_LIST);
}

/*
 * @routine C1:898C BattleGfxPlaceListBar
 * WHAT IT DOES: Works out where the mark beside a list stands, and which mark it is.
 * HOW: The line number times $002E is a height in 256ths of a pixel; $A1 is the top of
 * the bar. The mark is 1 at the head of the list, 2 at its end and 0 between.
 * WAITS: no.
 * Entry: a is the line at the top of the window, z true if it is 0; $0036 the last line it
 * can be; $002E the height of a line.
 * Exit: $F0; carry set if the sum passed 255, which it does not in these lists.
 */
struct r_a16_c BattleGfxPlaceListBar(u8 a, bool z)
{
    enum { BAR_X = 0xF0, BAR_TOP = 0xA1 };
    u8 mark = 0;
    u16 height;

    wr8(battle_nmi_scratch_1, a);
    if (z) {
        mark = 1;
    } else if (a == rd8(battle_nmi_scratch_6)) {
        mark = 2;
    }
    wr8(list_bar_kind, mark);
    wr8(battle_nmi_scratch_1 + 1, 0);
    BattleGfxMultiplyWordByByte();
    height = (u16)(rd8(battle_nmi_scratch_3 + 1) + BAR_TOP);
    wr8(list_bar_y, LO(height));
    wr8(list_bar_x, BAR_X);
    inc8(scroll_mark_shown);
    return (struct r_a16_c){ BAR_X, height > 0xFF };
}

/*
 * @routine C1:8CE6 BattleGfxItemListDown
 * WHAT IT DOES: Scrolls the battle inventory down by a line.
 * HOW: Writes the line that comes in, moves the hand that marks a held item up by 4 dots,
 * asks for the row to be sent and goes on to the next of the five rows.
 * WAITS: no.
 * Entry: a is the new top line. Exit: $0A.
 */
u16 BattleGfxItemListDown(u16 a)
{
    u8 row;

    a = BattleGfxDrawItemRow(W(HI(a), LO(a) + 3));
    wr16(held_mark_y, (u16)(rd16(held_mark_y) - 4));
    wr8(menu_steps, MENU_LIST_DOWN);
    (void)BattleGfxSendRingRow(W(HI(a), MENU_LIST_DOWN));
    row = rd8(list_ring_row);
    if (row == LAST_ROW) {
        a = 0;
        row = 0;
    } else {
        row++;
    }
    wr8(list_ring_row, row);
    BattleGfxItemListScrollThen();
    return W(HI(a), MENU_ITEMS);
}

/*
 * @routine C1:8D0E BattleGfxItemListUp
 * WHAT IT DOES: Scrolls the battle inventory up by a line.
 * HOW: As for down, with the new top line, the hand that marks a held item going down by
 * 4 dots and the rows used backwards.
 * WAITS: no.
 * Entry: a is the new top line. Exit: $0A.
 */
u16 BattleGfxItemListUp(u16 a)
{
    u8 row;

    a = BattleGfxDrawItemRow(a);
    wr16(held_mark_y, (u16)(rd16(held_mark_y) + 4));
    wr8(menu_steps, MENU_LIST_UP);
    (void)BattleGfxSendRingRow(W(HI(a), MENU_LIST_UP));
    row = rd8(list_ring_row);
    row = row == 0 ? LAST_ROW : (u8)(row - 1);
    wr8(list_ring_row, row);
    BattleGfxItemListScrollThen();
    return W(HI(a), MENU_ITEMS);
}

/*
 * @routine C1:8D30 BattleGfxItemListScrollThen
 * WHAT IT DOES: Sets how long the scroll takes and that the item menu goes on after it.
 * HOW: Three steps at $7BA8, and the item menu as the step to follow.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxItemListScrollThen(void)
{
    wr8(list_scroll_frames, SCROLL_STEPS);
    wr8(menu_steps + 1, MENU_ITEMS);
}

/*
 * @routine C1:8D3B BattleGfxItemListRedrawLine
 * WHAT IT DOES: One step of redrawing the item list where it stands: writes one line and
 * asks for it to be sent.
 * HOW: $7BA7 is the line, $7BA6 the row it goes to, $7BA5 how many are left. A table has
 * each row's place in video memory. After the last line the menus wait for the row and
 * then take the step that was put down as the next.
 * WAITS: no; one line at each call.
 * Entry: a's high byte goes on. Exit: the next row, or 2 after the last line; carry set if
 * the row used was the last of the five.
 */
struct r_a16_c BattleGfxItemListRedrawLine(u16 a)
{
    u16 place;
    u8 row;
    bool was_last;

    a = BattleGfxDrawItemRow(W(HI(a), rd8(redraw_line)));
    place = W(HI(a), rd8(list_next_row) << 1);
    wr8(list_row_vram, rd8(list_ring_vram + place));
    wr8(list_row_vram + 1, rd8(list_ring_vram + 1 + place));
    inc8(list_row_send);
    inc8(redraw_line);
    row = rd8(list_next_row);
    was_last = row >= LAST_ROW;
    if (row == LAST_ROW) {
        a = 0;
        row = 0;
    } else {
        row++;
    }
    wr8(list_next_row, row);
    if (dec8(list_rows_count) == 0) {
        row = MENU_WAIT_ROW;
        wr8(menu_steps, MENU_WAIT_ROW);
    }
    return (struct r_a16_c){ W(HI(a), row), was_last };
}

/*
 * @routine C1:8D73 BattleGfxItemListRedraw
 * WHAT IT DOES: Starts redrawing the four lines of the item list that can be seen.
 * HOW: The first goes to the row after the one the next scroll would use; the step itself
 * does a line at each call.
 * WAITS: no.
 * Entry: a's high byte goes on. Exit: $31, the member whose menu it is, and carry set if the next
 * scroll's row is the last of the five.
 */
struct r_a16_y16_c BattleGfxItemListRedraw(u16 a)
{
    u16 member = rd16(menu_member);
    u8 row = rd8(list_ring_row);
    bool is_last = row >= LAST_ROW;

    if (row == LAST_ROW) {
        a = 0;
        row = 0;
    } else {
        row++;
    }
    wr8(list_next_row, row);
    wr8(redraw_line, rd8(item_menu_top + member));
    wr8(list_rows_count, 4);
    wr8(menu_steps, MENU_REDRAW_LIST);
    return (struct r_a16_y16_c){ W(HI(a), MENU_REDRAW_LIST), member, is_last };
}
