/* list_scroll.c: scrolling a list by one row: the new row is drawn at the edge, a task slides the picture. */
#include "menu/menu_core.h"
#include "menu/menu_gear.h"
#include "menu/menu_items.h"

MenuList menu_list;
s16 menu_list_moved;

/* The place of a row of the list: its first entry, and where the map has it. */
static MenuListRow row_of_list(u8 row, u8 map_row)
{
    enum { MAP_ROWS = 32 };

    return (MenuListRow){ .entry = (u8)(row * menu_list.columns), .row = (u8)(map_row * 2 % MAP_ROWS) };
}

/*
 * @routine C3:83F7 MenuListFirstRow
 * WHAT IT DOES: Finds the first row of a list that is on the screen.
 */
MenuListRow MenuListFirstRow(void)
{
    return row_of_list(menu_list.first_row, menu_list.map_row);
}

/*
 * @routine C3:82DD MenuListDrawRow
 * WHAT IT DOES: Draws one row of the list being shown.
 */
static void MenuListDrawRow(MenuListRow row)
{
    static void (*const draw[])(u16 entry, u8 row) = {
        [LIST_ITEMS] = MenuItemRow, [LIST_MAGIC] = MenuMagicLine, [LIST_LORES] = MenuLoreLine,
        [LIST_RAGES] = MenuRageLine, [LIST_ESPERS] = MenuEsperLine, [LIST_GEAR] = MenuWearListRow
    };

    draw[menu_list.kind](row.entry, row.row);
}

/*
 * @routine C3:8286 MenuListScrollBack
 * WHAT IT DOES: Scrolls a list back by one row.
 */
void MenuListScrollBack(void)
{
    menu_list.first_row--;
    menu_list.map_row--;
    MenuListDrawRow(MenuListFirstRow());
    MenuTaskStart(TASKS_FRONT, MenuListSlideTask)->state = SLIDE_BACK;
}

/*
 * @routine C3:829E MenuListScrollOn
 * WHAT IT DOES: Scrolls a list on by one row.
 */
void MenuListScrollOn(void)
{
    MenuListRow behind = row_of_list((u8)(menu_list.first_row + menu_list.page_rows),
                                     (u8)(menu_list.map_row + menu_list.page_rows));

    menu_list.first_row++;
    menu_list.map_row++;
    MenuListDrawRow(behind);
    MenuTaskStart(TASKS_FRONT, MenuListSlideTask)->state = SLIDE_ON;
}
