/* The round window: a circle worked out line by line, in several shapes. */
#include "btlgfx/btlgfx_anim_screen.h"
#include "btlgfx/btlgfx_effects.h"

LineEdges window_shape[SHAPE_LINES];
RoundWindow round_window;

/* A line of the shape, `half` wide to both sides of the column `middle`. What is off the screen is cut off, and a
   line that is off it altogether is shut. */
void window_shape_line(int line, int middle, int half)
{
    int left = middle - half;
    int right = middle + half;

    if (line < 0 || line >= SHAPE_LINES) {
        return;
    }
    left = left < WINDOW_LEFTMOST ? WINDOW_LEFTMOST : left;
    right = right > WINDOW_RIGHTMOST ? WINDOW_RIGHTMOST : right;
    window_shape[line] = left > right ? EDGES_SHUT : (LineEdges){ (u8)left, (u8)right };
}

/* The same line above and below the middle, `out` lines from it. */
static void put_line(int out, int middle, int half)
{
    window_shape_line(SHAPE_MIDDLE - 1 - out, middle, half);
    window_shape_line(SHAPE_MIDDLE + out, middle, half);
}

/*
 * The half widths of a circle, by adding alone. The rest loses the next odd
 * number for each line; when it falls below 0 the half width goes down by one and
 * twice that is given back. That is good for an eighth of the circle. The next
 * eighth is the same turned over: there the half width goes down by one from step
 * to step, and a line belongs to each step where the first eighth has a new width.
 */
static CircleLines circle_lines(int size)
{
    CircleLines circle = { 0 };
    int rest = size;
    int half = size;
    int width;

    for (int line = 0; line <= half; line++) {
        circle.half[circle.count++] = (u8)half;
        rest -= 2 * line - 1;
        if (rest < 0) {
            half--;
            rest += 2 * half;
        }
    }
    circle.near = circle.count;

    width = circle.half[circle.near - 1] - 1;
    for (int step = circle.near - 1; step > 0; step--) {
        if (circle.half[step] != circle.half[step - 1]) {
            circle.half[circle.count++] = (u8)width;
        }
        width--;
    }
    return circle;
}

/*
 * @routine C2:D777 BattleGfxRoundPlain
 * @routine C2:D86E BattleGfxRoundSecondEighth
 * WHAT IT DOES: The round window as a plain circle.
 */
static void BattleGfxRoundPlain(const CircleLines *circle)
{
    for (int out = 0; out < circle->count; out++) {
        put_line(out, round_window.middle_x, circle->half[out]);
    }
}

/*
 * @routine C2:D7AD BattleGfxRoundSwaying
 * WHAT IT DOES: The round window with the lines near its middle swaying sideways.
 * HOW: The angle goes on by 2 each time and by 4 more for each line. The lines farther out all keep the last shift.
 */
static void BattleGfxRoundSwaying(const CircleLines *circle)
{
    enum { FRAME_TURN = 2, LINE_TURN = 4 };
    int middle = round_window.middle_x;
    u8 angle;

    round_window.angle += FRAME_TURN;
    angle = round_window.angle;
    for (int out = 0; out < circle->count; out++) {
        if (out < circle->near) {
            angle += LINE_TURN;
            middle = round_window.middle_x + BattleGfxSineTimesByte(angle, round_window.sway);
        }
        put_line(out, middle, circle->half[out]);
    }
}

/*
 * @routine C2:D6CD BattleGfxRoundWithBeam
 * WHAT IT DOES: The round window with a beam as wide as itself going up to the top.
 */
static void BattleGfxRoundWithBeam(const CircleLines *circle)
{
    BattleGfxRoundPlain(circle);
    for (int line = 0; line < SHAPE_MIDDLE; line++) {
        window_shape[line] = window_shape[SHAPE_MIDDLE];
    }
}

/*
 * @routine C2:D627 BattleGfxRoundTall
 * WHAT IT DOES: The round window drawn out to twice its height.
 */
static void BattleGfxRoundTall(const CircleLines *circle)
{
    for (int out = 0; out < circle->count; out++) {
        put_line(2 * out, round_window.middle_x, circle->half[out]);
        put_line(2 * out + 1, round_window.middle_x, circle->half[out]);
    }
}

/*
 * @routine C2:D6ED BattleGfxRoundFlat
 * WHAT IT DOES: The round window pressed to half its height.
 */
static void BattleGfxRoundFlat(const CircleLines *circle)
{
    for (int out = 0; out < circle->count; out += 2) {
        put_line(out / 2, round_window.middle_x, circle->half[out]);
    }
}

/*
 * @routine C2:D553 BattleGfxRoundLowerFlat
 * WHAT IT DOES: The round window with its lower half pressed to half the height.
 */
static void BattleGfxRoundLowerFlat(const CircleLines *circle)
{
    for (int out = 0; out < circle->count; out++) {
        window_shape_line(SHAPE_MIDDLE - 1 - out, round_window.middle_x, circle->half[out]);
        if (out % 2 == 0) {
            window_shape_line(SHAPE_MIDDLE + out / 2, round_window.middle_x, circle->half[out]);
        }
    }
}

/*
 * @routine C2:D539 BattleGfxDrawRoundShape
 * @routine C2:D80C BattleGfxRoundWavesMiddling
 * @routine C2:D812 BattleGfxRoundWavesLarge
 * @routine C2:D818 BattleGfxRoundWavesSmall
 * @routine C2:D9DE BattleGfxWavesMiddling
 * @routine C2:D9F1 BattleGfxWavesSmall
 * @routine C2:DA04 BattleGfxWavesLarge
 * WHAT IT DOES: Makes the round window in the shape asked for.
 */
static void BattleGfxDrawRoundShape(const CircleLines *circle)
{
    static const WindowWaves middling = { .frame_turn = 8, .size = 16, .line_turn = 4 };
    static const WindowWaves small = { .frame_turn = 4, .size = 10, .line_turn = 8 };
    static const WindowWaves large = { .frame_turn = 8, .size = 32, .line_turn = 4 };

    switch (effect_window_shape) {
    case WINDOW_CIRCLE: BattleGfxRoundPlain(circle); break;
    case WINDOW_SWAYING: BattleGfxRoundSwaying(circle); break;
    case WINDOW_WAVES_LARGE: BattleGfxBendWindowLines(circle, large); break;
    case WINDOW_WITH_BEAM: BattleGfxRoundWithBeam(circle); break;
    case WINDOW_TALL: BattleGfxRoundTall(circle); break;
    case WINDOW_WAVES_SMALL: BattleGfxBendWindowLines(circle, small); break;
    case WINDOW_FLAT: BattleGfxRoundFlat(circle); break;
    case WINDOW_LOWER_FLAT: BattleGfxRoundLowerFlat(circle); break;
    case WINDOW_WAVES_MIDDLING: BattleGfxBendWindowLines(circle, middling); break;
    }
}

/*
 * @routine C2:D8B1 BattleGfxShutWindowLines
 * WHAT IT DOES: Shuts the window on all lines of the shape.
 */
void BattleGfxShutWindowLines(void)
{
    for (int line = 0; line < SHAPE_LINES; line++) {
        window_shape[line] = EDGES_SHUT;
    }
}

/*
 * @routine C2:D8E1 BattleGfxRoundWindow
 * WHAT IT DOES: Works out the round window and puts it into the window's lines.
 * HOW: The shapes with waves breathe: the sine of the window's angle times its size is added to the size. Size 0 is
 * a window that is shut. Size 128 leaves the window as it is: one that has grown over the whole screen stays so.
 */
void BattleGfxRoundWindow(void)
{
    enum { STAYS_OPEN = 0x80 };
    int size = round_window.size;
    CircleLines circle;

    if (size >= STAYS_OPEN) {
        return;
    }
    if (size == 0) {
        BattleGfxShutWindowLines();
        BattleGfxPlaceWindowShape();
        return;
    }
    if (effect_window_shape == WINDOW_WAVES_LARGE || effect_window_shape == WINDOW_WAVES_SMALL
        || effect_window_shape == WINDOW_WAVES_MIDDLING) {
        size += BattleGfxSineTimesByte(round_window.angle, (u8)size);
    }
    circle = circle_lines(size);
    BattleGfxShutWindowLines();
    BattleGfxDrawRoundShape(&circle);
    BattleGfxPlaceWindowShape();
}

/*
 * @routine C2:D96F BattleGfxPlaceWindowShape
 * WHAT IT DOES: Puts the shape into the effect's window, with its middle on the line round_window.middle_y. The next
 * frame takes it over.
 */
void BattleGfxPlaceWindowShape(void)
{
    for (int line = 0; line < BATTLE_PICTURE_LINES; line++) {
        window_lines_clean[line].effect = window_shape[line - round_window.middle_y + SHAPE_MIDDLE];
    }
    window_restore_asked = true;
}
