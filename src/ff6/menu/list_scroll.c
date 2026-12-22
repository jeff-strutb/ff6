/* Scrolling a list by one row: the new row is drawn at the edge, a task slides the picture. */
#include "ff6.h"

enum { MAP_ROWS_MASK = 0x1F };

/* The task that slides the list by a row, its group, and the state of it that goes each way. */
enum { TASK_GROUP = 0, SLIDE_BACK = 0, SLIDE_ON = 1 };

/* The multiplier belongs to the picture while a line is drawn. */
static void wait_outside_picture(void)
{
    while ((rd8(HVBJOY) & 0x40) == 0) {
    }
}

/* Notes at $E5 which entry of the list begins a row: the row times the columns. */
static void first_entry_of_row(u8 row)
{
    u8 columns;

    wr8(M7A, row);
    wr8(M7A, 0);
    columns = rd8(menu_list_columns);
    wr8(M7B, columns);
    wr8(M7B, columns);
    wr8(menu_scratch_entry, rd8(MPYL));
}

/*
 * @routine C3:8286 MenuListScrollBack
 * WHAT IT DOES: Scrolls a list back by one row.
 * HOW: The first row at $4A and its line of the tile map, by twos, at $49 go down by one; the row is
 * drawn above the others and a task slides the list.
 * WAITS: for the part of a line outside the picture.
 * Entry: the list's kind at $2A. Exit: nothing.
 */
void MenuListScrollBack(void)
{
    u16 task;

    (void)dec8(menu_list_first_row);
    (void)dec8(menu_list_map_row);
    MenuListFirstRow();
    MenuListDrawRow();
    task = MenuTaskStart(TASK_GROUP, at_MenuListSlideTask).x;
    wr8(menu_task_state + task, SLIDE_BACK);
}

/*
 * @routine C3:829E MenuListScrollOn
 * WHAT IT DOES: Scrolls a list on by one row.
 * HOW: The row that follows the page ($4A plus the rows at $5A) is drawn below the others; then the
 * first row and its line of the tile map move on, and a task slides the list. The tile map has 16
 * rows of two lines each, used round and round.
 * WAITS: for the part of a line outside the picture.
 * Entry: the list's kind at $2A. Exit: nothing.
 */
void MenuListScrollOn(void)
{
    u8 row, map_row;
    u16 task;

    wait_outside_picture();
    row = rd8(menu_list_page_rows);
    row = (u8)(row + rd8(menu_list_first_row));
    first_entry_of_row(row);
    map_row = rd8(menu_list_map_row);
    map_row = (u8)(map_row + rd8(menu_list_page_rows));
    wr8(menu_scratch_row, (u8)(map_row << 1) & MAP_ROWS_MASK);
    (void)inc8(menu_list_first_row);
    (void)inc8(menu_list_map_row);
    MenuListDrawRow();
    task = MenuTaskStart(TASK_GROUP, at_MenuListSlideTask).x;
    wr8(menu_task_state + task, SLIDE_ON);
}

/*
 * @routine C3:82DD MenuListDrawRow
 * WHAT IT DOES: Draws one row of the list being shown.
 * HOW: Jump table by the list's kind at $2A.
 * WAITS: as the drawing does.
 * Entry: the row's first entry at $E5, its line of the tile map at $E6. Exit: nothing.
 */
void MenuListDrawRow(void)
{
    MenuListDrawRowTable((u8)(rd8(menu_list_kind) << 1));
}

/*
 * @routine C3:83F7 MenuListFirstRow
 * WHAT IT DOES: Finds the first row of a list that is on the screen.
 * HOW: Its line of the tile map is twice $49, its first entry the row at $4A times the columns at $5B.
 * WAITS: for the part of a line outside the picture.
 * Entry: nothing. Exit: the entry at $E5, the line at $E6.
 */
void MenuListFirstRow(void)
{
    wr8(menu_scratch_row, (u8)(rd8(menu_list_map_row) << 1) & MAP_ROWS_MASK);
    wait_outside_picture();
    first_entry_of_row(rd8(menu_list_first_row));
}
