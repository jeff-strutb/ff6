/* The battle's menu windows opening and closing: scroll tables and the steps of the motion. */
#include "ff6.h"

enum {
    LINE_BYTES = 4,         /* a line of a scroll table: across, then down */
    WINDOW_AREA_FROM = 0x028C,
    WINDOW_AREA_END = 0x034C,
    LIST_LINES_END = 0xC0,
    COMMAND_WAIT_THEN_FREE = 1,
    COMMAND_WAIT = 2
};

/*
 * @routine C1:46A2 BattleGfxCopyMenuScroll
 * WHAT IT DOES: Puts the scroll of the list windows' lines at its starting values.
 * HOW: Takes one word of every line from the prepared table at $4307 and puts it into the
 * working copy at $0102, which the scrolling of the lists changes, and into the table at
 * $51F7, 48 lines. The working copy gets 12 lines more. $7AFD, which row of the ring of
 * list rows comes next, becomes 4.
 * WAITS: no.
 * Entry: nothing. Exit: 0.
 */
u16 BattleGfxCopyMenuScroll(void)
{
    enum { COPY_END = 0xF0 };
    u16 at;

    wr8(list_ring_row, 4);
    for (at = 0; at != LIST_LINES_END; at += LINE_BYTES) {
        u16 down = rd16(list_scroll_start + 2 + at);

        wr16(DP(list_slide_table, at), down);
        wr16(list_scroll_table + 34 + at, down);
    }
    for (; at != COPY_END; at += LINE_BYTES) {
        wr16(DP(list_slide_table, at), rd16(list_scroll_start + 2 + at));
    }
    return 0;
}

/*
 * @routine C1:4FD0 BattleGfxSetMenuScroll
 * WHAT IT DOES: Scrolls the whole menu area of the first layer to one place.
 * HOW: Writes across and down into the last 48 lines of the first layer's table at $43F5.
 * WAITS: no.
 * Entry: X across, Y down. Exit: 0.
 */
u16 BattleGfxSetMenuScroll(u16 x, u16 y)
{
    wr16(display_scratch_10, x);
    wr16(display_scratch_11, y);
    for (u16 at = WINDOW_AREA_FROM; at != WINDOW_AREA_END; at += LINE_BYTES) {
        wr16(scroll_table_a + at, rd16(display_scratch_10));
        wr16(scroll_table_a + 2 + at, rd16(display_scratch_11));
    }
    return 0;
}

/*
 * @routine C1:5009 BattleGfxResetMenuScroll
 * WHAT IT DOES: Starts the scroll tables of the dialogue window at one place.
 * HOW: As C1:46A2, with $60 for every line instead of what is there, and the working copy
 * filled for 64 lines.
 * WAITS: no.
 * Entry: nothing. Exit: 0.
 */
u16 BattleGfxResetMenuScroll(void)
{
    enum { DIALOGUE_DOWN = 0x0060, COPY_END = 0x100 };
    u16 at;

    wr8(list_ring_row, 4);
    for (at = 0; at != LIST_LINES_END; at += LINE_BYTES) {
        wr16(DP(list_slide_table, at), DIALOGUE_DOWN);
        wr16(list_scroll_table + 34 + at, DIALOGUE_DOWN);
    }
    for (; at != COPY_END; at += LINE_BYTES) {
        wr16(DP(list_slide_table, at), DIALOGUE_DOWN);
    }
    return 0;
}

/*
 * @routine C1:4F74 BattleGfxStartOpening
 * WHAT IT DOES: Sets a window opening once its drawn map has been sent.
 * HOW: Asks for the map's transfer, which holds the motion back until it is over.
 * WAITS: no.
 * Entry: nothing. Exit: nothing; the low byte of A is left 1.
 */
void BattleGfxStartOpening(void)
{
    inc8(window_send_asked);
    BattleGfxStartOpeningNow();
}

/*
 * @routine C1:4F77 BattleGfxStartOpeningNow
 * WHAT IT DOES: Sets a window opening.
 * HOW: Makes the present window command the one that waits for the motion's end and then
 * lets the party window go on; motion at single speed; starts scroll and outline.
 * WAITS: no.
 * Entry: nothing. Exit: nothing; the low byte of A is left 1.
 */
void BattleGfxStartOpeningNow(void)
{
    wr8(menu_jobs, COMMAND_WAIT_THEN_FREE);
    wr8(window_motion_fast, 0);
    inc8(window_outline_moving);
    inc8(window_scroll_moving);
}

/*
 * @routine C1:4F89 BattleGfxStartClosing
 * WHAT IT DOES: Sets a window closing.
 * HOW: As C1:4F77, but the command after it only waits for the motion's end.
 * WAITS: no.
 * Entry: nothing. Exit: nothing; the low byte of A is left 2.
 */
void BattleGfxStartClosing(void)
{
    wr8(menu_jobs, COMMAND_WAIT);
    wr8(window_motion_fast, 0);
    inc8(window_outline_moving);
    inc8(window_scroll_moving);
}

/*
 * @routine C1:50F8 BattleGfxPlanScrollMotion
 * WHAT IT DOES: Plans how the scroll table changes, line by line, while a window opens or
 * closes.
 * HOW: C2:DE32 gives the window's first line in the table and its height in steps, C2:DEA2
 * the scroll it gets. A step is four lines at each of two places: opening they start in
 * the middle and move apart, closing they start at both ends and meet.
 * WAITS: no.
 * Entry: A the motion's number, its high byte 0; $0010 not 0 for closing.
 * Exit: 0; $7BD2 to $7BDC filled.
 */
u16 BattleGfxPlanScrollMotion(u16 a)
{
    enum { STEP_BYTES = 0x10 };
    u16 entry = W(HI(a), a << 2);
    bool closing = rd8(display_scratch_1) != 0;
    u16 steps;

    wr16(window_scroll_x, rd16(scroll_motion_values + entry));
    wr16(window_scroll_y, rd16(scroll_motion_values + 2 + entry));
    steps = rd16(scroll_motion_lines + 2 + entry);
    wr16(window_scroll_steps, steps);
    if (closing) {
        u16 bottom = (u16)(steps << 5);

        bottom += rd16(scroll_motion_lines + entry);
        wr16(window_scroll_up_at, (u16)(bottom - STEP_BYTES));
        wr16(window_scroll_down_at, rd16(scroll_motion_lines + entry));
    } else {
        u16 middle = (u16)((u16)(steps - 1) << 4);

        middle += rd16(scroll_motion_lines + entry);
        wr16(window_scroll_up_at, middle);
        wr16(window_scroll_down_at, (u16)(middle + STEP_BYTES));
    }
    wr16(window_scroll_table, 0);
    return 0;
}

/*
 * @routine C1:5162 BattleGfxPlanOutlineMotion
 * WHAT IT DOES: Plans how the window's outline is copied into the live table, piece by
 * piece, while a window opens or closes.
 * HOW: C2:DDDA gives where the outline comes from, where it goes and its height in steps
 * of 32 bytes. Each step moves 16 bytes at two places: opening from the middle outward,
 * closing from the ends inward. The last step is left out of the count, because the whole
 * outline is copied at the end; $7BE7, $7BE9 and $7BEC are for that and for keeping what
 * was there.
 * WAITS: no.
 * Entry: A the outline's number, its high byte 0; $0010 not 0 for closing.
 * Exit: the number of steps; $7BDE to $7BEE filled.
 */
u16 BattleGfxPlanOutlineMotion(u16 a)
{
    enum { PIECE = 0x10, STEP_BYTES = 0x20 };
    u16 entry = W(HI(a), a << 3);
    bool closing;
    u16 v;
    u8 steps;

    wr8(outline_kept, 0);
    closing = rd8(display_scratch_1) != 0;
    if (closing) {
        u16 height;

        wr16(outline_down_from, (u16)(rd16(outline_motions + entry) + PIECE));
        wr16(outline_down_to, (u16)(rd16(outline_motions + 2 + entry) + PIECE));
        height = (u16)(rd16(outline_motions + 4 + entry) << 5);
        wr16(outline_up_from, (u16)(height + rd16(outline_motions + entry) - STEP_BYTES));
        wr16(outline_up_to, (u16)(height + rd16(outline_motions + 2 + entry) - STEP_BYTES));
    } else {
        u16 half = (u16)((u16)(rd16(outline_motions + 4 + entry) - 1) << 4);

        v = (u16)(half + rd16(outline_motions + entry));
        wr16(outline_up_from, v);
        wr16(outline_down_from, (u16)(v + PIECE));
        v = (u16)(half + rd16(outline_motions + 2 + entry));
        wr16(outline_up_to, v);
        wr16(outline_down_to, (u16)(v + PIECE));
    }
    wr16(outline_kept_to, (u16)(rd16(outline_motions + entry) + PIECE));
    wr16(outline_kept_from, (u16)(rd16(outline_motions + 2 + entry) + PIECE));
    v = (u16)(rd16(outline_motions + 4 + entry) - 1);
    wr16(outline_kept_size, (u16)((u16)(v << 5) - 1));
    steps = (u8)(rd8(outline_motions + 4 + entry) - 1);
    wr8(outline_steps, steps);
    wr8(outline_wait_step, 0);
    return steps;
}
