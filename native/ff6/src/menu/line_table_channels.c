/* line_table_channels.c: shaded windows, and the ending's ground: values that change from line to line. */
#include "data/menu_core_tables.h"
#include "menu/menu_core.h"

enum { GREY_STEP = 1 | 1 << 5 | 1 << 10 };      /* a grey of 0 to 31 times this is its colour */

/* What a line has of a table of ShadingRun; the last value goes on to the screen's end. */
static void shading_lines(s32 *values, Bytes table, unsigned times)
{
    const ShadingRun *run = (const ShadingRun *)table.at;
    unsigned until = run->lines;

    for (unsigned line = 0; line < SCREEN_LINES; line++) {
        while (line >= until && run[1].lines != 0) {
            run++;
            until += run->lines;
        }
        values[line] = (s32)(run->value * times);
    }
}

/* The windows of the saved games are shaded each for itself. The pattern round them is not a window: it is shaded once,
   from the picture's top to its bottom, as in the other menus, and not in a band beside each of them. On the
   colosseum's screen it is the arena that goes on round the windows, and that has its own light and no shade. */
static void shading_field(nshvc_line_field field, const BlockSet *tables, WindowShading arrangement, unsigned times)
{
    enum { SAVED_FIRST = 15, SAVED_END = 215 };
    bool arena = arrangement == SHADING_COLOSSEUM;
    int first = arena ? SIDE_GROUND_FIRST : SAVED_FIRST, end = arena ? SIDE_GROUND_END : SAVED_END;
    s32 *middle, *sides;

    picture_lines_off(field);
    middle = picture_lines(field);
    shading_lines(middle, block(tables, arrangement), times);
    if (arrangement == SHADING_WHOLE) {
        return;
    }
    sides = picture_lines_beside(field);
    if (arena) {
        for (int line = LINES_FIRST; line <= LINES_LAST; line++) {
            sides[line] = 0;
        }
    } else {
        shading_lines(sides, block(tables, SHADING_WHOLE), times);
    }
    for (int line = 0; line < SCREEN_LINES; line++) {
        if (line < first || line >= end) {
            middle[line] = sides[line];
        }
    }
}

/*
 * @routine D4:CA1D MenuWindowShading
 * WHAT IT DOES: Gives the menu's windows their shading, light at the top and dark at the bottom: a grey is added to
 * layer 2 or taken from it.
 */
void MenuWindowShading(WindowShading arrangement)
{
    enum { SHOWN = SHOW_1 | SHOW_2 | SHOW_3 | SHOW_SPRITES };

    picture.math_black = REGION_INSIDE;
    picture.math_off = REGION_NEVER;
    picture.math_with_sub = false;
    picture.math_subtract = true;
    picture.math_half = false;
    picture.math_layers = SHOW_2;
    picture.main = SHOWN;
    picture.sub = SHOWN;
    picture.fixed_colour = 0;
    shading_field(NSHVC_LINE_SUBTRACT, &menu_shading_sums, arrangement, 1);
    shading_field(NSHVC_LINE_FIXED, &menu_shading_greys, arrangement, GREY_STEP);
}

/* One line's matrix: a turn by an angle, and a size. */
typedef struct MatrixLines { s32 *a, *b, *c, *d; } MatrixLines;

static MatrixLines matrix_lines(void)
{
    return (MatrixLines){ picture_lines_tall(NSHVC_LINE_M7_A), picture_lines_tall(NSHVC_LINE_M7_B),
                          picture_lines_tall(NSHVC_LINE_M7_C), picture_lines_tall(NSHVC_LINE_M7_D) };
}

static void set_matrix(const MatrixLines *matrix, int line, GroundEntry turn)
{
    matrix->a[line] = turn.cosine;
    matrix->b[line] = turn.sine;
    matrix->c[line] = -turn.sine;
    matrix->d[line] = turn.cosine;
}

/*
 * @routine D4:CB8F EndingGroundWholeChannels
 * WHAT IT DOES: Has the ending's turning ground fill the whole picture.
 */
void EndingGroundWholeChannels(const GroundLines *lines)
{
    MatrixLines matrix = matrix_lines();

    for (int line = LINES_FIRST; line <= LINES_LAST; line++) {
        set_matrix(&matrix, line, ground_entry(lines, line + 1));
    }
}

/* Where a band of the map lies on its lines. */
static void set_band(const GroundBand *band, int from, int to)
{
    s32 *scroll_x = picture_lines_tall(NSHVC_LINE_M7_SCROLL_X), *scroll_y = picture_lines_tall(NSHVC_LINE_M7_SCROLL_Y);
    s32 *centre_x = picture_lines_tall(NSHVC_LINE_M7_CENTRE_X), *centre_y = picture_lines_tall(NSHVC_LINE_M7_CENTRE_Y);

    for (int line = from; line <= to; line++) {
        scroll_x[line] = band->scroll_x;
        scroll_y[line] = band->scroll_y;
        centre_x[line] = band->centre_x;
        centre_y[line] = band->centre_y;
    }
}

/* The haze: so much grey is added to the ground, and below it the ground scenes' own setting, which takes the sprites'
   colours away. */
static void haze_lines(void)
{
    const HazeRun *run = ending_haze_lines;
    s32 *fixed = picture_lines(NSHVC_LINE_USE_FIXED), *subtract = picture_lines(NSHVC_LINE_SUBTRACT);
    s32 *colour = picture_lines(NSHVC_LINE_FIXED);
    unsigned until = run->lines;

    for (unsigned line = 0; line < SCREEN_LINES; line++) {
        while (line >= until && run[1].lines != 0) {
            run++;
            until += run->lines;
        }
        fixed[line] = !run->usual;
        subtract[line] = run->usual;
        colour[line] = run->grey * GREY_STEP;
    }
}

/*
 * @routine D4:CBFC EndingGroundHorizonChannels
 * WHAT IT DOES: Has the ending show one part of the map upright in the upper 124 lines and the ground, turned and
 * slanting away, in the 100 below, with a haze that is brightest just above the line between them.
 */
void EndingGroundHorizonChannels(const GroundBand *above, s16 cosine, s16 sine, const GroundBand *below,
                                 const GroundLines *lines)
{
    MatrixLines matrix = matrix_lines();

    for (int line = LINES_FIRST; line < GROUND_HORIZON_LINE; line++) {
        set_matrix(&matrix, line, (GroundEntry){ cosine, sine });
    }
    for (int line = GROUND_HORIZON_LINE; line <= LINES_LAST; line++) {
        set_matrix(&matrix, line, ground_entry(lines, line - 1));
    }
    set_band(above, LINES_FIRST, GROUND_HORIZON_LINE - 1);
    set_band(below, GROUND_HORIZON_LINE, LINES_LAST);
    haze_lines();
}

/*
 * @routine D4:CE55 EndingGroundAndSpritesOnly
 * WHAT IT DOES: Has the ending scene in which the ground draws away show layer 1 and the sprites, no more.
 */
void EndingGroundAndSpritesOnly(void)
{
    picture_line_sets_off(LINE_SET_MAIN);
    picture.main = SHOW_1 | SHOW_SPRITES;
}
