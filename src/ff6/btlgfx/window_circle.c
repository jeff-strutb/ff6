/* The round window: a circle worked out line by line, in several shapes. */
#include "ff6.h"

/*
 * The table at $961F has 256 lines of two bytes, the window's left and right edge, with the
 * middle of the shape between lines 127 and 128. Half widths are worked out for one eighth
 * of the circle at $9E1F, the widest first. The other eighth is the same turned over: there
 * the width goes down by one from step to step, and a line is written where the next half
 * width differs. The lower half is written upwards in memory through the work RAM port, the
 * upper half downwards from the middle with an index that wraps at 256.
 *
 * $16 and $18 are the middle, across, for the left and the right edge; $12 is first the
 * number of half widths, then the half width of the line at work.
 */

enum { LEFTMOST = 0x08, RIGHTMOST = 0xF7, LINES = 0x100, SHUT = 0x00FF };

/* The left edge for the half width at `half_at`, kept on the screen. */
static u8 left_edge(u32 half_at)
{
    u8 middle = rd8(display_scratch_4);
    u8 half = rd8(half_at);
    u8 left = (u8)(middle - half);

    return middle < half || left < LEFTMOST ? LEFTMOST : left;
}

/* The right edge for the half width at `half_at`, kept on the screen. */
static u8 right_edge(u32 half_at)
{
    u8 half = rd8(half_at);
    u16 right = (u16)(half + rd8(display_scratch_5));

    return right >= RIGHTMOST ? RIGHTMOST : (u8)right;
}

/* Writes a line of the upper half, and of the lower one if it has it too. The half width at
   `half_at` is read again for the second edge. Gives A. */
static u8 put_line(u8 *at, u32 half_at, bool below)
{
    u8 edge = left_edge(half_at);

    if (below) {
        wr8(WMDATA, edge);
    }
    wr8(window_shape_edges + *at, edge);
    edge = right_edge(half_at);
    if (below) {
        wr8(WMDATA, edge);
    }
    wr8(window_shape_edges + 1 + *at, edge);
    *at -= 2;
    return edge;
}

/* The same twice over in both halves. */
static u8 put_line_twice(u8 *at, u32 half_at)
{
    u8 left = left_edge(half_at);
    u8 right;

    wr8(WMDATA, left);
    wr8(display_scratch_10, left);
    wr8(window_shape_edges + *at, left);
    wr8(window_shape_edges + 2 + *at, left);
    right = right_edge(half_at);
    wr8(WMDATA, right);
    wr8(display_scratch_10 + 1, right);
    wr8(window_shape_edges + 1 + *at, right);
    wr8(window_shape_edges + 3 + *at, right);
    wr8(WMDATA, rd8(display_scratch_10));
    right = rd8(display_scratch_10 + 1);
    wr8(WMDATA, right);
    *at -= 4;
    return right;
}

/* Between the two eighths: ends the list of half widths, goes back to its last entry and
   sets the first half width of the second eighth. */
static u8 turn_back(u8 step)
{
    wr8(circle_half_widths + step, 0);
    step--;
    wr8(display_scratch_2, (u8)(rd8(circle_half_widths + step) - 1));
    return step;
}

/*
 * @routine C2:D539 BattleGfxDrawRoundShape
 * WHAT IT DOES: Writes the round window in the shape asked for.
 * HOW: $961B is the number of one of nine routines.
 * WAITS: no.
 * Entry: y, the first half width, 0. Exit: A as the routine leaves it.
 */
u16 BattleGfxDrawRoundShape(u8 y)
{
    return BattleGfxRoundShapeTable((u8)(rd8(effect_window_shape) << 1), y);
}

/*
 * @routine C2:D553 BattleGfxRoundLowerFlat
 * WHAT IT DOES: The round window with its lower half pressed to half the height.
 * HOW: Every line goes to the upper half, every second one to the lower half too.
 * WAITS: no.
 * Entry: y, the first half width. Exit: the last edge or half width looked at.
 */
u16 BattleGfxRoundLowerFlat(u8 y)
{
    u8 at = 0xFE;
    u8 step = y;
    u8 left;

    wr8(display_scratch_10, 0);
    wr8(display_scratch_12, 0);
    do {
        bool below = (rd8(display_scratch_12) & 1) == 0;

        (void)put_line(&at, circle_half_widths + step, below);
        inc8(display_scratch_12);
        step++;
    } while (step != rd8(display_scratch_2));

    step = turn_back(step);
    do {
        left = rd8(circle_half_widths + step);
        if (left != rd8(window_table_clean + 1023 + step)) {
            bool below = (rd8(display_scratch_12) & 1) == 0;

            left = put_line(&at, display_scratch_2, below);
            inc8(display_scratch_12);
        }
        dec8(display_scratch_2);
        step--;
    } while (step != 0);
    return left;
}

/*
 * @routine C2:D627 BattleGfxRoundTall
 * WHAT IT DOES: The round window drawn out to twice its height.
 * HOW: Writes every line twice in both halves.
 * WAITS: no.
 * Entry: y, the first half width. Exit: the last edge or half width looked at.
 */
u16 BattleGfxRoundTall(u8 y)
{
    u8 at = 0xFC;
    u8 step = y;
    u8 left;

    do {
        (void)put_line_twice(&at, circle_half_widths + step);
        step++;
    } while (step != rd8(display_scratch_2));

    step = turn_back(step);
    do {
        left = rd8(circle_half_widths + step);
        if (left != rd8(window_table_clean + 1023 + step)) {
            left = put_line_twice(&at, display_scratch_2);
        }
        dec8(display_scratch_2);
        step--;
    } while (step != 0);
    return left;
}

/*
 * @routine C2:D6CD BattleGfxRoundWithBeam
 * WHAT IT DOES: The round window with a beam as wide as itself going up to the top.
 * HOW: Draws the circle, then gives all lines of the upper half the edges of the first line
 * of the lower one.
 * WAITS: no.
 * Entry: y, the first half width. Exit: 0.
 */
u16 BattleGfxRoundWithBeam(u8 y)
{
    u16 edges;
    u16 i;

    (void)BattleGfxRoundPlain(y);
    edges = rd16(window_shape_edges + 256);
    for (i = 0; i != 0x40; i += 2) {
        wr16(window_shape_edges + i, edges);
        wr16(window_shape_edges + 64 + i, edges);
        wr16(window_shape_edges + 128 + i, edges);
        wr16(window_shape_edges + 192 + i, edges);
    }
    return 0;
}

/*
 * @routine C2:D6ED BattleGfxRoundFlat
 * WHAT IT DOES: The round window pressed to half its height.
 * HOW: Leaves every second line out in both halves.
 * WAITS: no.
 * Entry: y, the first half width. Exit: the last edge or half width looked at, or 1 when
 * the last line was one of those left out.
 */
u16 BattleGfxRoundFlat(u8 y)
{
    u8 at = 0xFE;
    u8 step = y;
    u8 left;

    wr8(display_scratch_10, 0);
    wr8(display_scratch_12, 0);
    do {
        if ((rd8(display_scratch_12) & 1) == 0) {
            (void)put_line(&at, circle_half_widths + step, true);
        }
        inc8(display_scratch_12);
        step++;
    } while (step != rd8(display_scratch_2));

    step = turn_back(step);
    do {
        left = rd8(circle_half_widths + step);
        if (left != rd8(window_table_clean + 1023 + step)) {
            left = rd8(display_scratch_12) & 1;
            if (left == 0) {
                left = put_line(&at, display_scratch_2, true);
            }
            inc8(display_scratch_12);
        }
        dec8(display_scratch_2);
        step--;
    } while (step != 0);
    return left;
}

/*
 * @routine C2:D777 BattleGfxRoundPlain
 * WHAT IT DOES: The round window as a plain circle.
 * HOW: Writes the first eighth in both halves and leaves the second to C2:D86E.
 * WAITS: no.
 * Entry: y, the first half width. Exit: A as that routine leaves it.
 */
u16 BattleGfxRoundPlain(u8 y)
{
    u8 at = 0xFE;
    u8 step = y;

    do {
        (void)put_line(&at, circle_half_widths + step, true);
        step++;
    } while (step != rd8(display_scratch_2));
    return BattleGfxRoundSecondEighth(at, step);
}

/*
 * @routine C2:D7AD BattleGfxRoundSwaying
 * WHAT IT DOES: The round window with the lines near its middle swaying sideways.
 * HOW: The angle at $961A goes on by 2 each time and by 4 more for each line; its sine
 * times the size at $24 moves both edges. The lines farther out all keep the last shift.
 * WAITS: no.
 * Entry: y, the first half width. Exit: A as C2:D86E leaves it.
 */
u16 BattleGfxRoundSwaying(u8 y)
{
    u8 at = 0xFE;
    u8 step = y;
    u8 angle = (u8)(rd8(round_window_angle) + 2);

    wr8(display_scratch_12, angle);
    wr8(round_window_angle, angle);
    do {
        u8 way;
        u8 middle;

        angle = (u8)(rd8(display_scratch_12) + 4);
        wr8(display_scratch_12, angle);
        way = BattleGfxScaledSine(angle);
        wr8(display_scratch_5, way);
        wr8(display_scratch_4, way);
        middle = (u8)(rd8(display_scratch_6) + way);
        wr8(display_scratch_5, middle);
        wr8(display_scratch_4, middle);
        (void)put_line(&at, circle_half_widths + step, true);
        step++;
    } while (step != rd8(display_scratch_2));
    return BattleGfxRoundSecondEighth(at, step);
}

/*
 * @routine C2:D86E BattleGfxRoundSecondEighth
 * WHAT IT DOES: Writes the lines of the round window that are farther from its middle.
 * HOW: Goes back through the half widths of the first eighth. The width at $12 goes down by
 * one each time; a line is written where a half width differs from the one before it.
 * WAITS: no.
 * Entry: x, where in the upper half's table; y, how many half widths there are. Exit: the
 * last edge or half width looked at.
 */
u16 BattleGfxRoundSecondEighth(u8 x, u8 y)
{
    u8 at = x;
    u8 step = turn_back(y);
    u8 left;

    do {
        left = rd8(circle_half_widths + step);
        if (left != rd8(window_table_clean + 1023 + step)) {
            left = put_line(&at, display_scratch_2, true);
        }
        dec8(display_scratch_2);
        step--;
    } while (step != 0);
    return left;
}

/*
 * @routine C2:D8B1 BattleGfxShutWindowLines
 * WHAT IT DOES: Shuts the window on all 256 lines of the shape at $961F.
 * HOW: Left edge $FF, right edge 0; eight words at a time.
 * WAITS: no.
 * Entry: nothing. Exit: $FF.
 */
u16 BattleGfxShutWindowLines(void)
{
    u16 i;

    for (i = 0; i != 0x40; i += 2) {
        wr16(window_shape_edges + i, SHUT);
        wr16(window_shape_edges + 64 + i, SHUT);
        wr16(window_shape_edges + 128 + i, SHUT);
        wr16(window_shape_edges + 192 + i, SHUT);
        wr16(window_shape_edges + 256 + i, SHUT);
        wr16(window_shape_edges + 320 + i, SHUT);
        wr16(window_shape_edges + 384 + i, SHUT);
        wr16(window_shape_edges + 448 + i, SHUT);
    }
    return SHUT;
}

/*
 * @routine C2:D8DD BattleGfxRoundWindowFar
 * WHAT IT DOES: Door to C2:D8E1 for other banks.
 * HOW: A call.
 * WAITS: no.
 * Entry: nothing. Exit: A as that routine leaves it.
 */
u16 BattleGfxRoundWindowFar(void)
{
    return BattleGfxRoundWindow();
}

/*
 * @routine C2:D8E1 BattleGfxRoundWindow
 * WHAT IT DOES: Works out the round window and puts it into the window table.
 * HOW: Size at $9613 without bit 7, middle at $9614, shape at $961B, strength of the sway at
 * $9619. In the shapes 2, 5 and 8 the size breathes: the sine of the angle at $961A times
 * the size is added to it. The half widths come from the usual circle by adding: the rest
 * at $14 loses the next odd number for each line, and when it falls below 0 the half width
 * at $1E goes down by one and twice that is given back. The lower half's lines go in
 * through the work RAM port from $971F on.
 * WAITS: no.
 * Entry: nothing. Exit: 0; with size 0 the shape stays shut and the window table is not
 * touched.
 */
u16 BattleGfxRoundWindow(void)
{
    u8 size;
    u8 shape;
    u8 rest;
    u8 step;
    u8 middle;

    (void)BattleGfxShutWindowLines();
    size = rd8(round_window_size) & 0x7F;
    if (size == 0) {
        return 0;
    }
    wr8(display_scratch_3, size);
    wr8(display_scratch_8, size);
    wr8(display_scratch_6, rd8(round_window_across));
    wr8(display_scratch_9, 0);
    wr8(display_scratch_11, rd8(round_window_second_size));
    shape = rd8(effect_window_shape);
    if (shape == 8 || shape == 5 || shape == 2) {
        u8 more;

        wr8(display_scratch_11, size);
        more = BattleGfxScaledSine(rd8(round_window_angle));
        wr8(display_scratch_11, more);
        size = (u8)(rd8(display_scratch_3) + more);
        wr8(display_scratch_3, size);
        wr8(display_scratch_8, size);
    }

    step = 0;
    rest = 0xFF;
    for (;;) {
        u8 before = rest;
        u8 half = rd8(display_scratch_8);
        u8 line = rd8(display_scratch_9);
        u8 odd;

        wr8(display_scratch_2, before);
        if (half < line) {
            break;
        }
        wr8(circle_half_widths + step, half);
        odd = (u8)((line << 1) - 1);
        wr8(display_scratch_1, odd);
        step++;
        inc8(display_scratch_9);
        rest = (u8)(rd8(display_scratch_3) - odd);
        wr8(display_scratch_3, rest);
        if (rest >= before) {
            half = dec8(display_scratch_8);
            rest = (u8)((half << 1) + rd8(display_scratch_3));
            wr8(display_scratch_3, rest);
        }
    }
    wr8(display_scratch_2, step);

    wr8(WMADDL, LO(window_shape_edges + 256));
    wr8(WMADDM, HI(window_shape_edges + 256));
    wr8(WMADDH, 0x7E);
    middle = rd8(display_scratch_6);
    wr8(display_scratch_4, middle);
    wr8(display_scratch_5, middle);
    return BattleGfxPlaceWindowShape(BattleGfxDrawRoundShape(0));
}

/*
 * @routine C2:D96F BattleGfxPlaceWindowShape
 * WHAT IT DOES: Puts the shape at $961F into the clean window table, with its middle on the
 * line at $9615.
 * HOW: The table has four bytes for a line and starts 128 lines above the screen, so the
 * shape's first line goes to entry number $9615. With a middle below line 128 the screen's
 * first lines are above the shape: they are shut, or with shape 3 get the beam's edges.
 * Lines below the shape are shut, and so is the shape's own last one. $6197 asks for the
 * table to be taken over.
 * WAITS: no.
 * Entry: the high byte of A, always 0. Exit: 0.
 */
u16 BattleGfxPlaceWindowShape(u16 a)
{
    enum { MIDDLE_OF_SHAPE = 0x80, WITH_BEAM = 3, TABLE_END = 0x45C, SHAPE_BYTES = LINES * 2 };
    u8 middle = rd8(round_window_down);
    u16 to;
    u16 from;

    if (middle > MIDDLE_OF_SHAPE) {
        u16 above = (u16)(W(HI(a), middle - MIDDLE_OF_SHAPE) << 2);
        u16 edges = SHUT;

        wr16(display_scratch_10, above);
        if (LO(rd16(effect_window_shape)) == WITH_BEAM) {
            edges = rd16(window_shape_edges);
        }
        to = 0;
        do {
            wr16(effect_window_lines + to, edges);
            to += 4;
        } while (to != above);
    }

    to = (u16)(rd8(round_window_down) << 2);
    from = 0;
    for (;;) {
        wr16(window_lines_above_screen + to, rd16(window_shape_edges + from));
        from += 2;
        if (from == SHAPE_BYTES) {
            do {
                wr16(window_lines_above_screen + to, SHUT);
                to += 4;
            } while (to != TABLE_END);
            break;
        }
        to += 4;
        if (to == TABLE_END) {
            break;
        }
    }
    inc8(window_restore_asked);
    return 0;
}
