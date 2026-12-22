/* The window in the shape of a triangle, for battle animations. */
#include "ff6.h"

/*
 * A corner is two bytes, across and down, in a square of 256 by 256 whose middle is the
 * place at $6154. The three corners come at $615B, $615D and $615F. They are put in order at
 * $6161: the top one, then of the other two the left one and the right one.
 */

/* Writes the corners in the order top, left, right. */
static void order_corners(u16 top, u16 left, u16 right)
{
    wr16(triangle_top_corner, top);
    wr16(triangle_left_corner, left);
    wr16(triangle_right_corner, right);
}

/* Measures the side from one corner to another and makes ready to follow it. Gives the line
   it starts on, as A. */
static u16 begin_side(u32 from, u32 from_down, u32 to)
{
    u16 left;
    u8 line;

    wr16(line_start, rd16(from));
    wr16(line_end, rd16(to));
    left = BattleGfxMeasureWay();
    wr8(display_scratch_8, rd8(from));
    line = rd8(from_down);
    wr8(display_scratch_9, line);
    return W(HI(left), line);
}

/*
 * @routine C2:DA6D BattleGfxTriangleWindowFar
 * WHAT IT DOES: Door to C2:DA71 for other banks.
 * HOW: A call.
 * WAITS: no.
 * Entry: nothing. Exit: A as that routine leaves it.
 */
u16 BattleGfxTriangleWindowFar(void)
{
    return BattleGfxTriangleWindow();
}

/*
 * @routine C2:DA71 BattleGfxTriangleWindow
 * WHAT IT DOES: Turns three corners into a window of that shape in the window table.
 * HOW: Shuts all lines, puts the corners in order, then follows three sides downwards line
 * by line: from the top corner to the left one for the left edges and to the right one for
 * the right edges, and last the side between those two. That one gives right edges when the
 * right corner is the higher one, left edges when it is not. The shape's middle goes to the
 * line at $6155.
 * WAITS: no.
 * Entry: nothing. Exit: 0.
 */
u16 BattleGfxTriangleWindow(void)
{
    u8 first;
    u8 second;
    u8 third;
    u16 corner_a;
    u16 corner_b;
    u16 corner_c;
    u16 left;
    u8 middle;

    (void)BattleGfxShutWindowLines();
    first = rd8(triangle_corners + 1);
    second = rd8(triangle_corners + 3);
    third = rd8(triangle_corners + 5);
    corner_a = rd16(triangle_corners);
    corner_b = rd16(triangle_corners + 2);
    corner_c = rd16(triangle_corners + 4);
    if (first > second && third > second) {
        wr16(triangle_right_corner, corner_a);
        wr16(triangle_top_corner, corner_b);
        wr16(triangle_left_corner, corner_c);
    } else if (first <= second && first <= third) {
        order_corners(corner_a, corner_b, corner_c);
    } else {
        order_corners(corner_c, corner_a, corner_b);
    }
    first = rd8(triangle_left_corner);
    second = rd8(triangle_right_corner);
    if (first > second) {
        u16 other = rd16(triangle_left_corner);

        wr16(triangle_left_corner, rd16(triangle_right_corner));
        wr16(triangle_right_corner, other);
    }

    (void)BattleGfxTriangleLeftEdges(begin_side(triangle_top_corner, triangle_top_corner + 1, triangle_left_corner));
    (void)BattleGfxTriangleRightEdges(begin_side(triangle_top_corner, triangle_top_corner + 1, triangle_right_corner));
    first = rd8(triangle_left_corner + 1);
    second = rd8(triangle_right_corner + 1);
    if (first > second) {
        left = BattleGfxTriangleRightEdges(begin_side(triangle_right_corner, triangle_right_corner + 1, triangle_left_corner));
    } else {
        left = BattleGfxTriangleLeftEdges(begin_side(triangle_left_corner, triangle_left_corner + 1, triangle_right_corner));
    }
    middle = rd8(anim_mark_down);
    wr8(round_window_down, middle);
    return BattleGfxPlaceWindowShape(W(HI(left), middle));
}

/*
 * Follows a side from line to line. The way across is added to a rest at $24 for each line;
 * as often as the way down goes into the rest the column at $1E moves by one. Columns count
 * from the middle of the square, which stands at column $6154 of the screen, and those off
 * the screen are put on the side where most of the shape is. $25 counts the lines.
 */
static u16 follow_side(u16 a, bool right_edges)
{
    enum { LEFTMOST = 0x08, RIGHTMOST = 0xF7, MIDDLE_OF_SQUARE = 0x80 };
    u8 middle = rd8(anim_mark_across);
    u16 off_screen = middle & 0x80 ? RIGHTMOST : LEFTMOST;
    u16 line = (u16)(W(HI(a), rd8(display_scratch_9)) << 1);
    u16 shift = (u16)(middle - MIDDLE_OF_SQUARE);
    u16 ways;
    u8 across;
    u8 down;
    u8 edge;
    bool to_left;

    wr8(display_scratch_1, middle);
    wr8(display_scratch_3, LO(off_screen));
    wr8(right_edges ? display_scratch_3 + 1 : display_scratch_1 + 1, 0);
    wr8(right_edges ? display_scratch_1 + 1 : display_scratch_3 + 1, 0);
    wr8(display_scratch_8 + 1, 0);
    wr16(display_scratch_1, shift);
    ways = rd16(line_lengths);
    wr16(display_scratch_10, ways);
    wr16(display_scratch_11, ways);
    across = LO(ways);
    down = rd8(display_scratch_10 + 1);
    if (down == 0) {
        return 0;
    }
    to_left = (rd8(line_directions) & 0x80) != 0;
    do {
        u8 rest = rd8(display_scratch_11);
        u16 column;

        while (rest >= down) {
            rest -= down;
            if (to_left) {
                dec8(display_scratch_8);
            } else {
                inc8(display_scratch_8);
            }
        }
        wr8(display_scratch_11, (u8)(rest + across));
        column = (u16)(rd16(display_scratch_8) + shift);
        if (column <= LEFTMOST || column > RIGHTMOST) {
            column = off_screen;
        }
        wr16(display_scratch_2, column);
        edge = LO(column);
        if (right_edges) {
            if (edge == rd8(window_shape_edges + line)) {
                edge--;
            }
            wr8(window_shape_edges + 1 + line, edge);
        } else {
            if (edge == rd8(window_shape_edges + 1 + line)) {
                edge++;
            }
            wr8(window_shape_edges + line, edge);
        }
        line += 2;
    } while (dec8(display_scratch_11 + 1) != 0);
    return edge;
}

/*
 * @routine C2:DB6A BattleGfxTriangleLeftEdges
 * WHAT IT DOES: Follows one side of the triangle and writes its columns as left edges.
 * HOW: See above; a left edge equal to the line's right edge is put one further, so that
 * the line stays shut. The ways across and down are at $6152, the direction across at
 * $6150. Nothing for a side that is level.
 * WAITS: no.
 * Entry: the high byte of A, always 0; $1E and $20, where the side begins. Exit: the last
 * edge, or 0.
 */
u16 BattleGfxTriangleLeftEdges(u16 a)
{
    return follow_side(a, false);
}

/*
 * @routine C2:DC19 BattleGfxTriangleRightEdges
 * WHAT IT DOES: Follows one side of the triangle and writes its columns as right edges.
 * HOW: As C2:DB6A, but a right edge equal to the line's left edge is put one back.
 * WAITS: no.
 * Entry: the high byte of A, always 0; $1E and $20, where the side begins. Exit: the last
 * edge, or 0.
 */
u16 BattleGfxTriangleRightEdges(u16 a)
{
    return follow_side(a, true);
}
