/* The field screen's rows of window shape: the spotlight's outline, line by line. */
#include "ff6.h"

/*
 * Two copies of the outline take turns, one for each new drawing.
 * Each has 26 sets of 8 lines, two bytes a line: the left edge and the right one.
 */
enum { SET_BYTES = 16, SHAPE_ROWS = 26, SHAPE_BYTES = SHAPE_ROWS * SET_BYTES };

/*
 * @routine C0:3B9B FieldShapeShowCopy
 * WHAT IT DOES: Shows the copy of the window outline that was drawn last. It
 * runs every vertical blank.
 * HOW: The drawing code counts $0566 up and draws into the copy its bit 0
 * picks, $8CB3 or $8E53; the same bit is read here. Rows 1 to 26 get
 * pointers to its sets one after the other, but a row that points at $8CA3,
 * full width, is under the dialogue window and is left alone. Row 0 gets the
 * empty shape at $8FF3.
 * WAITS: no.
 * Entry: nothing. Exit: 0.
 */
u16 FieldShapeShowCopy(void)
{
    enum {
        FIRST_COPY = 0x8CB3,
        SECOND_COPY = 0x8E53,
        FULL_WIDTH = 0x8CA3,
        EMPTY = 0x8FF3,
    };

    u16 set = (rd8(light_table_turn) & 1) != 0 ? SECOND_COPY : FIRST_COPY;
    for (u16 entry = rd16(zero_word); entry != SHAPE_ROWS * 3; entry += 3) {
        if (rd16(window_shape_table + 4 + entry) != FULL_WIDTH) {
            wr16(window_shape_table + 4 + entry, set);
        }
        set += SET_BYTES;
    }
    wr16(window_shape_table + 1, EMPTY);
    return 0;
}

/*
 * @routine C0:3BFF FieldShapeSetsInit
 * WHAT IT DOES: Makes the window outlines ready: the empty one, the full width
 * one, and both copies of the drawn one at full width.
 * HOW: A left edge of 255 with a right edge of 0 has nothing between them, 0
 * and 255 have the whole line.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FieldShapeSetsInit(void)
{
    enum { NOTHING = 0x00FF, WHOLE_LINE = 0xFF00 };

    for (u16 line = rd16(zero_word); line != SET_BYTES; line += 2) {
        wr16(shape_set_empty + line, NOTHING);
        wr16(shape_set_full + line, WHOLE_LINE);
    }
    for (u16 line = rd16(zero_word); line != SHAPE_BYTES; line += 2) {
        wr16(shape_copy_even + line, WHOLE_LINE);
        wr16(shape_copy_odd + line, WHOLE_LINE);
    }
}
