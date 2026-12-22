/* ending_line_tables.c: what changes from line to line in the ending's scenes with a backdrop above the ground. */
#include "menu/ending_scenes.h"

/*
 * @routine C3:D34B EndingSplitTable
 * WHAT IT DOES: Splits the picture: the backdrop, a layer as others, above; the turning ground below.
 */
void EndingSplitTable(void)
{
    s32 *mode = picture_lines(NSHVC_LINE_MODE);

    for (unsigned line = 0; line < SCREEN_LINES; line++) {
        mode[line] = line < GROUND_SPLIT_LINE ? 1 : 7;
    }
}

/*
 * @routine C3:D36F EndingHazeLayersTable
 * WHAT IT DOES: Lets the haze lie on the ground but not on the backdrop. Below the split it is added to layer 1, and
 * where there are sprites their colours in its place.
 */
void EndingHazeLayersTable(void)
{
    s32 *half = picture_lines(NSHVC_LINE_HALF), *fixed = picture_lines(NSHVC_LINE_USE_FIXED);

    for (unsigned line = 0; line < SCREEN_LINES; line++) {
        half[line] = line < GROUND_SPLIT_LINE;
        fixed[line] = line < GROUND_SPLIT_LINE;
    }
    picture.math_subtract = false;
    picture.math_layers = SHOW_1;
}

/*
 * @routine C3:D38C EndingHazeTable
 * WHAT IT DOES: Makes a haze that is thickest at the horizon and thins out towards the front, a step at a time.
 */
void EndingHazeTable(void)
{
    enum { THICKEST = 13, GREY = 1 | 1 << 5 | 1 << 10 };
    /* how many lines are as thick as THICKEST, and as each step below it */
    static const u8 lines[THICKEST + 1] = { 1, 1, 1, 1, 2, 3, 4, 5, 6, 7, 8, 12, 15, 30 };
    s32 *haze = picture_lines(NSHVC_LINE_FIXED);
    unsigned line = 0;

    while (line < GROUND_SPLIT_LINE) {
        haze[line++] = 0;
    }
    for (unsigned step = 0; step <= THICKEST; step++) {
        for (unsigned n = 0; n < lines[step] && line < SCREEN_LINES; n++) {
            haze[line++] = (s32)(THICKEST - step) * GREY;
        }
    }
    while (line < SCREEN_LINES) {
        haze[line++] = 0;
    }
}
