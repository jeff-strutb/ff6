/* gear_line_tables.c: what is moved from line to line on the screens for equipment and relics: rows of letters set
   further apart, and the list of things to put on. */
#include "data/menu_gear_tables.h"
#include "menu/menu_gear.h"
#include "menu/menu_items.h"

/* Only one of the layers' rows and window 2's edges is moved from line to line at a time (menu.h). */
static void window_edges_off(void)
{
    picture_lines_off(NSHVC_LINE_WIN2_LEFT);
    picture_lines_off(NSHVC_LINE_WIN2_RIGHT);
}

/*
 * @routine C3:9497 MenuGearOfAllLineSpacing
 * WHAT IT DOES: Spaces the rows of letters twelve lines apart on the screen with everyone's gear.
 * HOW: Layer 1 scrolls down by four more lines after every twelve.
 */
void MenuGearOfAllLineSpacing(void)
{
    picture_lines_off(NSHVC_LINE_SCROLL_Y + LAYER_3);
    window_edges_off();
    menu_lines(NSHVC_LINE_SCROLL_Y + LAYER_1, menu_gear_spacing_lines);
}

/*
 * @routine C3:94B6 MenuGearLineSpacing
 * WHAT IT DOES: Spaces the rows of letters twelve lines apart on the screens for equipment and relics, and lets the
 * list of things to put on scroll below the lines that stay.
 * HOW: Layer 3 has the words, layer 1 only the list, which the rest of its lines keep out of sight.
 */
void MenuGearLineSpacing(void)
{
    window_edges_off();
    menu_lines(NSHVC_LINE_SCROLL_Y + LAYER_3, menu_gear_spacing_lines);
    MenuGearListLines();
    MenuGearListShow(true);
}

/*
 * @routine C3:9520 MenuGearListLines
 * WHAT IT DOES: Spaces and scrolls the list's rows, for the row it has moved on to.
 */
void MenuGearListLines(void)
{
    MenuListLines(menu_gear_list_lines, GEAR_ROWS);
}

/* Brings the list into view, or shows the empty right half of layer 1 in its place. */
void MenuGearListShow(bool shown)
{
    enum { LIST_RUN = 2, OUT_OF_SIGHT = 0x100 };
    LineRun runs[GEAR_ACROSS_RUNS + 1];

    for (unsigned n = 0; n < COUNT(runs); n++) {
        runs[n] = menu_gear_across_lines[n];
    }
    runs[LIST_RUN].value = shown ? 0 : OUT_OF_SIGHT;
    menu_lines(NSHVC_LINE_SCROLL_X + LAYER_1, runs);
}
