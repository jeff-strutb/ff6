/* The window in the shape of a triangle, for battle animations. */
#include "btlgfx/btlgfx_anim_screen.h"
#include "btlgfx/btlgfx_anim_slots.h"

typedef enum { LEFT_EDGES, RIGHT_EDGES } Side;

/*
 * @routine C2:DB6A BattleGfxTriangleLeftEdges
 * @routine C2:DC19 BattleGfxTriangleRightEdges
 * WHAT IT DOES: Follows one side of the triangle downwards and writes its columns as left or right edges.
 * HOW: The way across is added to a rest for each line; as often as the way down goes into the rest the column moves
 * by one. What is off the screen is cut off at its edge. A side that is level has no lines.
 */
static void follow_side(TriangleCorner from, TriangleCorner to, Side side)
{
    LineWay way = BattleGfxMeasureWay(from.x, from.y, to.x, to.y);
    int column = from.x + anim_mark_x - TRIANGLE_MIDDLE;
    int line = from.y - TRIANGLE_MIDDLE + SHAPE_MIDDLE;
    int rest = way.length_x;

    for (int n = 0; n < way.length_y; n++) {
        int edge;

        while (rest >= way.length_y) {
            rest -= way.length_y;
            column += way.way_x;
        }
        rest += way.length_x;
        edge = column < WINDOW_LEFTMOST ? WINDOW_LEFTMOST : column;
        edge = edge > WINDOW_RIGHTMOST ? WINDOW_RIGHTMOST : edge;
        if (side == LEFT_EDGES) {
            window_shape[line + n].left = (u8)edge;
        } else {
            window_shape[line + n].right = (u8)edge;
        }
    }
}

/*
 * @routine C2:DA71 BattleGfxTriangleWindow
 * WHAT IT DOES: Turns three corners into a window of that shape.
 * HOW: Follows the three sides downwards: from the top corner to the left one for the left edges and to the right one
 * for the right edges, and last the side between those two. That one gives right edges when the right corner is the
 * higher one, left edges when it is not. A line with both edges in one column stays shut.
 */
void BattleGfxTriangleWindow(void)
{
    const TriangleCorner *corners = triangle_corners;
    TriangleCorner top, left, right;

    if (corners[0].y > corners[1].y && corners[2].y > corners[1].y) {
        top = corners[1];
        left = corners[2];
        right = corners[0];
    } else if (corners[0].y <= corners[1].y && corners[0].y <= corners[2].y) {
        top = corners[0];
        left = corners[1];
        right = corners[2];
    } else {
        top = corners[2];
        left = corners[0];
        right = corners[1];
    }
    if (left.x > right.x) {
        TriangleCorner other = left;

        left = right;
        right = other;
    }

    BattleGfxShutWindowLines();
    follow_side(top, left, LEFT_EDGES);
    follow_side(top, right, RIGHT_EDGES);
    if (left.y > right.y) {
        follow_side(right, left, RIGHT_EDGES);
    } else {
        follow_side(left, right, LEFT_EDGES);
    }
    for (int line = 0; line < SHAPE_LINES; line++) {
        if (window_shape[line].left >= window_shape[line].right) {
            window_shape[line] = EDGES_SHUT;
        }
    }
    round_window.middle_y = anim_mark_y;
    BattleGfxPlaceWindowShape();
}
