/* line_effects.c: what changes from line to line in the menus: a layer's scroll by a table, and the window that hides
   what runs over a list's edge. */
#include "data/menu_core_tables.h"
#include "menu/menu_core.h"

void menu_lines(nshvc_line_field field, const LineRun *runs)
{
    s32 *values = picture_lines(field);
    unsigned line = 0;
    s16 value = 0;

    for (; runs->lines != 0; runs++) {
        value = runs->value;
        for (unsigned end = line + runs->lines; line < end && line < SCREEN_LINES; line++) {
            values[line] = value;
        }
    }
    for (; line < SCREEN_LINES; line++) {
        values[line] = value;
    }
}

void menu_lines_go_round(nshvc_line_field field)
{
    enum { MAP_DOTS = 256 };            /* 32 rows */
    s32 *values = picture_lines(field);

    for (s32 line = 0; line < SCREEN_LINES; line++) {
        s32 shown = values[line] + line + 1;            /* the first line shows a layer's second row of dots */

        values[line] = (shown & (MAP_DOTS - 1)) - (line + 1);
    }
}

/*
 * @routine C3:620B MenuStatusLineEffect
 * WHAT IT DOES: Sets up the scrolling of layer 3 on the status screen, by which lines of text stand closer together or
 * further apart than the tiles allow.
 */
void MenuStatusLineEffect(void)
{
    picture_lines_off(NSHVC_LINE_SCROLL_Y + LAYER_1);
    picture_lines_off(NSHVC_LINE_WIN2_LEFT);
    picture_lines_off(NSHVC_LINE_WIN2_RIGHT);
    menu_lines(NSHVC_LINE_SCROLL_Y + LAYER_3, menu_status_lines);
}

/*
 * @routine C3:69DC MenuWindowMaskStart
 * WHAT IT DOES: Sets up the window that masks the screen, line by line.
 */
void MenuWindowMaskStart(void)
{
    s32 *left = picture_lines(NSHVC_LINE_WIN1_LEFT), *right = picture_lines(NSHVC_LINE_WIN1_RIGHT);
    const MaskRun *run = menu_mask_lines;
    unsigned until = run->lines;

    for (unsigned line = 0; line < SCREEN_LINES; line++) {
        while (line >= until && run[1].lines != 0) {
            run++;
            until += run->lines;
        }
        left[line] = run->left;
        right[line] = run->right;
    }
}

/*
 * @routine C3:6A08 MenuWindowMaskStop
 * WHAT IT DOES: Ends the masking line by line and opens the window to the whole width.
 */
void MenuWindowMaskStop(void)
{
    picture_lines_off(NSHVC_LINE_WIN1_LEFT);
    picture_lines_off(NSHVC_LINE_WIN1_RIGHT);
    picture.window[0] = (nshvc_window){ .left = 0, .right = SCREEN_WIDTH - 1 };
}
