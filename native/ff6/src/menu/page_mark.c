/* page_mark.c: a small mark at the left edge of the pages that tell about an item. */
#include "menu/menu_core.h"

MenuPageMark menu_page_mark;

/*
 * @routine C3:7A3E MenuPageMarkDraw
 * WHAT IT DOES: Draws the picture for the page that is shown, or ends with the pages.
 */
static bool MenuPageMarkDraw(MenuTask *task)
{
    if (menu_page_mark == PAGE_MARK_GOES) {
        return false;
    }
    task->list = (u16)(PICTURES_PAGE_MARK + menu_page_mark);
    MenuTaskDraw(task);
    return true;
}

/*
 * @routine C3:7A19 MenuPageMarkTask
 * @routine C3:7A21 MenuPageMarkBegin
 * WHAT IT DOES: Task: the mark, eight dots from the left; who starts it says how far down.
 */
bool MenuPageMarkTask(MenuTask *task)
{
    enum { BEGINS, GOES_ON };
    enum { ACROSS = 8 };

    if (task->state == BEGINS) {
        task->pictures = &menu_core_pictures;
        task->list = PICTURES_PAGE_MARK;
        menu_task_place_x(task, ACROSS);
        MenuPicturesBegin(task);
        task->state = GOES_ON;
    }
    return MenuPageMarkDraw(task);
}
