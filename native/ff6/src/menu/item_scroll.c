/* A list's window, made by scrolling layer 1 line by line, and how a row slides into it. */
#include "menu/menu_items.h"

enum { ROWS_MOST = 10, LIST_RUNS = LIST_HEAD_RUNS + ROWS_MOST * LIST_ROW_RUNS + 1 };
/* The lines of the list on view: scrolled to its row, and moved on while it slides. 0 lines end them. */
static LineRun list_runs[LIST_RUNS + 1];
static u8 list_rows;

enum { ACROSS_RUNS = 4, ACROSS_LIST_PART = 2 };
static LineRun across_runs[ACROSS_RUNS + 1];

/* The map goes round at 32 rows: the list's rows are written into them one behind the other. */
static void show_list_runs(void)
{
    menu_lines(NSHVC_LINE_SCROLL_Y + LAYER_1, list_runs);
    menu_lines_go_round(NSHVC_LINE_SCROLL_Y + LAYER_1);
}

/*
 * WHAT IT DOES: Gives layer 1 the lines of a list, scrolled to the map's row on which the list begins. This is what
 * MenuItemScrollTable, MenuListScrollTable and menu_gear's MenuGearListLines have in common.
 * HOW: Sixteen dots for each row; a list's row is two rows of the map.
 */
void MenuListLines(const LineRun *runs, u8 rows)
{
    enum { ROW_DOTS = 16, MAP_LINES = 16 };
    unsigned rows_end = LIST_HEAD_RUNS + rows * LIST_ROW_RUNS;
    s16 down = menu_list.map_row % MAP_LINES * ROW_DOTS;

    list_rows = rows;
    for (unsigned n = 0; n <= rows_end; n++) {
        list_runs[n] = runs[n];
        if (n >= LIST_HEAD_RUNS && n < rows_end) {
            list_runs[n].value += down;
        }
    }
    list_runs[rows_end + 1].lines = 0;
    show_list_runs();
}

/* Gives layer 1 the lines of its scroll across: a bag's or a skills' screen. */
void MenuListAcross(const LineRun *runs)
{
    for (unsigned n = 0; n <= ACROSS_RUNS; n++) {
        across_runs[n] = runs[n];
    }
    menu_lines(NSHVC_LINE_SCROLL_X + LAYER_1, across_runs);
}

/* Shows the list, or what lies beside it in the map, in the window under the lines that stay. */
void MenuListPartAcross(ListPart part)
{
    across_runs[ACROSS_LIST_PART].value = part;
    menu_lines(NSHVC_LINE_SCROLL_X + LAYER_1, across_runs);
}

/*
 * @routine C3:7E2B MenuItemListEffects
 * WHAT IT DOES: Sets what changes from line to line on the item screen: layer 3's letters stand twelve lines apart, and
 * layer 1 has the list in a window.
 */
void MenuItemListEffects(void)
{
    menu_lines(NSHVC_LINE_SCROLL_Y + LAYER_3, item_letter_lines);
    MenuItemScrollTable();
    MenuListAcross(item_across_lines);
}

/*
 * @routine C3:7E95 MenuItemScrollTable
 * WHAT IT DOES: Scrolls the item list's lines to the row it stands at.
 */
void MenuItemScrollTable(void)
{
    MenuListLines(item_list_lines, ITEM_ROWS);
}

/*
 * @routine C3:8105 MenuListSlide
 * WHAT IT DOES: One frame of a list sliding by a row.
 * HOW: Each row has three runs of lines, and each of these moves by its own amount in a frame, so that the letters are
 * squeezed at the edges. menu_wait_frames has just counted down: it goes 2, 1, 0.
 */
void MenuListSlide(void)
{
    unsigned step = menu_wait_frames + (menu_list_moved < 0 ? SLIDE_FRAMES : 0);

    for (unsigned n = 0; n < (unsigned)list_rows * LIST_ROW_RUNS; n++) {
        list_runs[LIST_HEAD_RUNS + n].value += list_slides[n % LIST_ROW_RUNS][step];
    }
    show_list_runs();
}

/*
 * @routine C3:8183 MenuListSlideTask
 * @routine C3:818F MenuListSlideBack
 * @routine C3:819C MenuListSlideOn
 * @routine C3:81A7 MenuListSlideStart
 * @routine C3:81B0 MenuListSlideWait
 * WHAT IT DOES: Task: lets a list slide by a row when it is scrolled, for three frames.
 * HOW: Whoever scrolls the list sets the state, SLIDE_BACK or SLIDE_ON. The sliding itself is MenuListSlide, at the end
 * of each frame while LIST_SLIDES is set. menu_list_moved is there for what goes along with the list.
 */
bool MenuListSlideTask(MenuTask *task)
{
    enum { SLIDES = SLIDE_ON + 1, DOTS_A_FRAME = 4 };

    if (task->state != SLIDES) {
        menu_list_moved = task->state == SLIDE_BACK ? -DOTS_A_FRAME : DOTS_A_FRAME;
        menu_wait_frames = SLIDE_FRAMES;
        task->state = SLIDES;
    }
    if (menu_wait_frames != 0) {
        menu_hands_shown |= LIST_SLIDES;
        return true;
    }
    menu_list_moved = 0;
    menu_hands_shown &= ~LIST_SLIDES;
    return false;
}
