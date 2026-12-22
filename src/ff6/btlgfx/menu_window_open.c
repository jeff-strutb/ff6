/* Battle menu windows opening from their middle and closing towards it, piece by piece. */
#include "ff6.h"

enum {
    PIECE = 0x10,           /* four lines of a scroll table, four bytes to a line */
    LINES_KEPT = 0x7E55D5   /* what the window will cover, saved while it opens */
};

/* Moves `last` + 1 bytes within bank $7E, as the block move counts them. */
static void copy_lines(u16 to, u16 from, u16 last)
{
    move_up(AT(0x7E, to), AT(0x7E, from), (u32)last + 1);
}

/*
 * @routine C1:5A59 BattleGfxWindowMoveLines
 * WHAT IT DOES: Opens or closes a menu window by 16 bytes of its line table at each end, one
 * step a frame.
 * HOW: Before the first step the lines it will write over are kept at $55D5. Each step
 * copies one piece whose places go down ($7BDE to $7BE0) and one whose places go up ($7BE2
 * to $7BE4). $7BE6 counts the steps; after the last the kept lines go to the place at
 * $7BE7 and the work is over. $7BEE holds the whole thing back for one frame, and nothing
 * is done while a window is on its way to video memory.
 * WAITS: no.
 * Entry: the high byte of A, handed back when there is nothing to do.
 * Exit: 0, or the value that stopped it.
 */
u16 BattleGfxWindowMoveLines(u16 a)
{
    u8 v = rd8(window_outline_moving);
    u16 from, to;

    if (v == 0) {
        return W(HI(a), v);
    }
    v = rd8(window_send_asked);
    if (v != 0) {
        return W(HI(a), v);
    }
    v = rd8(outline_wait_step);
    if (v != 0) {
        wr8(outline_wait_step, 0);
        return W(HI(a), v);
    }

    if (rd8(outline_kept) == 0) {
        inc8(outline_kept);
        from = rd16(outline_kept_from);
        copy_lines(PTR(LINES_KEPT), from, rd16(outline_kept_size));
    }

    from = rd16(outline_up_from);
    wr16(outline_up_from, from - PIECE);
    to = rd16(outline_up_to);
    wr16(outline_up_to, to - PIECE);
    copy_lines(to, from, PIECE - 1);

    from = rd16(outline_down_from);
    to = rd16(outline_down_to);
    copy_lines(to, from, PIECE - 1);
    wr16(outline_down_from, from + PIECE);
    wr16(outline_down_to, to + PIECE);

    if (dec8(outline_steps) == 0) {
        wr8(window_outline_moving, 0);
        to = rd16(outline_kept_to);
        copy_lines(to, PTR(LINES_KEPT), rd16(outline_kept_size));
    }
    wr8(outline_wait_step, 0);
    return 0;
}

/* One byte into the same place of four lines of a scroll table. */
static void set_four_lines(u32 place, u8 v)
{
    for (u16 line = 0; line != 16; line += 4) {
        wr8(place + line, v);
    }
}

/*
 * @routine C1:5ACE BattleGfxWindowSetScroll
 * WHAT IT DOES: Sets the scroll of four lines of a background, so that a window drawn off
 * the screen shows there, or shows no more.
 * HOW: Writes the words $7BD2 and $7BD4, across and down, four times over into one of two
 * scroll tables: at $4775, or at $43F5 when the word $7BDB is not 0. That is with a 16-bit
 * accumulator, as its caller has it. With an 8-bit one it looks at the low byte of $7BDB and sets
 * the low byte of each word alone; nothing comes in that way.
 * WAITS: no.
 * Entry: offset of the four lines in the table. Exit: nothing.
 */
void BattleGfxWindowSetScroll(u16 lines)
{
    if (rd8(window_scroll_table) == 0) {
        set_four_lines(scroll_table_b + lines, rd8(window_scroll_x));
        set_four_lines(scroll_table_b + 2 + lines, rd8(window_scroll_y));
    } else {
        set_four_lines(scroll_table_a + lines, rd8(window_scroll_x));
        set_four_lines(scroll_table_a + 2 + lines, rd8(window_scroll_y));
    }
}

void BattleGfxWindowSetScroll_a16(u16 lines)
{
    u16 v;

    if (rd16(window_scroll_table) == 0) {
        v = rd16(window_scroll_x);
        wr16(scroll_table_b + lines, v);
        wr16(scroll_table_b + 4 + lines, v);
        wr16(scroll_table_b + 8 + lines, v);
        wr16(scroll_table_b + 12 + lines, v);
        v = rd16(window_scroll_y);
        wr16(scroll_table_b + 2 + lines, v);
        wr16(scroll_table_b + 6 + lines, v);
        wr16(scroll_table_b + 10 + lines, v);
        wr16(scroll_table_b + 14 + lines, v);
        return;
    }
    v = rd16(window_scroll_x);
    wr16(scroll_table_a + lines, v);
    wr16(scroll_table_a + 4 + lines, v);
    wr16(scroll_table_a + 8 + lines, v);
    wr16(scroll_table_a + 12 + lines, v);
    v = rd16(window_scroll_y);
    wr16(scroll_table_a + 2 + lines, v);
    wr16(scroll_table_a + 6 + lines, v);
    wr16(scroll_table_a + 10 + lines, v);
    wr16(scroll_table_a + 14 + lines, v);
}

/*
 * @routine C1:5B11 BattleGfxWindowScrollStep
 * WHAT IT DOES: Shows or hides four more lines of a window at each end, one step a frame.
 * HOW: $7BD7 goes up the screen and $7BD9 down it: when a window opens both start at its
 * middle, when it closes they start at the far ends. $7BD6 counts the steps, and $7BD1 is
 * cleared after the last. Nothing is done while a window is on its way to video memory.
 * WAITS: no.
 * Entry: the high byte of A, handed back when there is nothing to do.
 * Exit: 0, or the value that stopped it.
 */
u16 BattleGfxWindowScrollStep(u16 a)
{
    u8 v = rd8(window_scroll_moving);

    if (v == 0) {
        return W(HI(a), v);
    }
    v = rd8(window_send_asked);
    if (v != 0) {
        return W(HI(a), v);
    }
    BattleGfxWindowSetScroll_a16(rd16(window_scroll_up_at));
    BattleGfxWindowSetScroll_a16(rd16(window_scroll_down_at));
    wr16(window_scroll_up_at, rd16(window_scroll_up_at) - PIECE);
    wr16(window_scroll_down_at, rd16(window_scroll_down_at) + PIECE);
    if (dec8(window_scroll_steps) == 0) {
        wr8(window_scroll_moving, 0);
    }
    return 0;
}
