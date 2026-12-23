/* menu_hand_tasks.c: the tasks that draw the hands, and the mark beside a list that scrolls. */
#include "data/menu_core_tables.h"
#include "menu/menu_core.h"

/* Gives a task one of menu_core's lists of pictures and lets it go along with layer 1. */
static void set_hand(MenuTask *task, u16 list)
{
    task->pictures = &menu_core_pictures;
    task->list = list;
    task->with_layer = true;
    MenuPicturesBegin(task);
}

enum { BEGINS, GOES_ON };

/*
 * @routine C3:07DC MenuHandTaskDraw
 * WHAT IT DOES: Draws the hand where the choice is.
 */
static bool MenuHandTaskDraw(MenuTask *task)
{
    if (!(menu_hands_shown & HAND_ANY)) {
        return false;
    }
    if (menu_shows.hand) {
        menu_task_place(task, menu_hand.x, menu_hand.y);
        MenuTaskDraw(task);
    }
    return true;
}

/*
 * @routine C3:07B8 MenuHandTask
 * @routine C3:07C0 MenuHandTaskBegin
 * WHAT IT DOES: Task: the hand that shows the player's choice.
 */
static bool MenuHandTask(MenuTask *task)
{
    if (task->state == BEGINS) {
        set_hand(task, PICTURES_HAND);
        task->state = GOES_ON;
    }
    return MenuHandTaskDraw(task);
}

/*
 * @routine C3:07B0 MenuHandTaskStart
 * WHAT IT DOES: Starts the task that draws the hand.
 */
void MenuHandTaskStart(void)
{
    MenuTaskStart(TASKS_HANDS, MenuHandTask);
}

/* If the row the hand was left on is in the part of the list that is shown. */
static bool chosen_row_shown(void)
{
    enum { ROWS_SHOWN = 10 };
    const int COLUMNS = VER(1, 2);     /* the bag's, the only list with such a hand */
    unsigned row = menu_chosen_number / COLUMNS;

    return row >= menu_list.first_row && row < menu_list.first_row + (unsigned)ROWS_SHOWN;
}

/*
 * @routine C3:082B MenuChosenHandScroll
 * @routine C3:0865 MenuChosenHandEnd
 * WHAT IT DOES: Draws the blinking hand on a chosen row and moves it with the list.
 */
static bool MenuChosenHandScroll(MenuTask *task)
{
    if (!(menu_hands_shown & HAND_CHOSEN)) {
        return false;
    }
    task->down -= menu_list_moved * 256;
    if (!(menu_hands_shown & ARROWS) || chosen_row_shown()) {
        MenuTaskDraw(task);
    }
    return true;
}

/*
 * @routine C3:07FF MenuChosenHandTask
 * @routine C3:080B MenuChosenHandBegin
 * WHAT IT DOES: Task: the blinking hand left on a first choice while a second is made.
 */
bool MenuChosenHandTask(MenuTask *task)
{
    if (task->state == BEGINS) {
        menu_hands_shown |= HAND_CHOSEN;
        set_hand(task, PICTURES_HAND_BLINKING);
        task->state = GOES_ON;
    }
    return MenuChosenHandScroll(task);
}

/*
 * @routine C3:089F MenuAllHandsStart
 * WHAT IT DOES: Puts a hand beside every party member, for something used on all of them.
 */
void MenuAllHandsStart(void)
{
    for (unsigned member = 0; member < MENU_MEMBERS; member++) {
        const HandPlace *place = &menu_all_hands[member];

        if (place->x != 0) {
            menu_task_place(MenuTaskStart(TASKS_HANDS, MenuAllHandsTask), place->x, place->y);
        }
    }
}

/*
 * @routine C3:08D1 MenuAllHandsTask
 * @routine C3:08D9 MenuAllHandsBegin
 * @routine C3:08F9 MenuAllHandsDraw
 * WHAT IT DOES: Task: one of the blinking hands beside all members, until HAND_ALL_MEMBERS goes.
 */
bool MenuAllHandsTask(MenuTask *task)
{
    if (task->state == BEGINS) {
        menu_hands_shown |= HAND_ALL_MEMBERS;
        set_hand(task, PICTURES_HAND_BLINKING);
        task->state = GOES_ON;
    }
    if (!(menu_hands_shown & HAND_ALL_MEMBERS)) {
        return false;
    }
    MenuTaskDraw(task);
    return true;
}

/*
 * @routine C3:0908 MenuListArrowDirections
 * WHAT IT DOES: Finds which ways a list can still scroll.
 */
static void MenuListArrowDirections(void)
{
    menu_hands_shown |= ARROWS;
    if (menu_list.first_row == 0) {
        menu_hands_shown &= (u8)~ARROW_UP;
    }
    if (menu_list.first_row == menu_list.last_first_row) {
        menu_hands_shown &= (u8)~ARROW_DOWN;
    }
}

/*
 * @routine C3:096A MenuListArrowDraw
 * WHAT IT DOES: Draws the mark as far down as the list is scrolled, pointing up, down or both ways.
 */
static bool MenuListArrowDraw(MenuTask *task)
{
    if (!(menu_hands_shown & ARROWS)) {
        return false;
    }
    MenuListArrowDirections();
    menu_task_place_y(task, task->own.bar.begin + (u8)(menu_list.first_row * task->own.bar.step >> 8));
    MenuTouchMark(menu_task_x(task), task->own.bar.begin, (u8)(menu_list.last_first_row * task->own.bar.step >> 8));
    task->list = (u16)(PICTURES_ARROWS + ((menu_hands_shown & ARROW_UP) ? 1 : 0)
                       + ((menu_hands_shown & ARROW_DOWN) ? 2 : 0));
    MenuTaskDraw(task);
    return true;
}

/*
 * @routine C3:0947 MenuListArrowTask
 * @routine C3:094F MenuListArrowBegin
 * WHAT IT DOES: Task: the mark beside a list.
 */
static bool MenuListArrowTask(MenuTask *task)
{
    if (task->state == BEGINS) {
        task->pictures = &menu_core_pictures;
        task->list = PICTURES_ARROWS;
        MenuPicturesBegin(task);
        menu_hands_shown |= ARROWS;
        task->state = GOES_ON;
    }
    return MenuListArrowDraw(task);
}

/*
 * @routine C3:091F MenuListArrowStart
 * WHAT IT DOES: Starts the mark at the right edge that shows where in a list one is.
 */
MenuTask *MenuListArrowStart(void)
{
    MenuTask *task = MenuTaskStart(TASKS_BEHIND, MenuListArrowTask);

    menu_task_place_x(task, 0xE8);
    return task;
}

/*
 * @routine C3:0933 MenuListArrowStartMiddle
 * WHAT IT DOES: The same for a list in the left half of the screen.
 */
MenuTask *MenuListArrowStartMiddle(void)
{
    MenuTask *task = MenuTaskStart(TASKS_BEHIND, MenuListArrowTask);

    menu_task_place_x(task, VER(0x78, 0x70));
    return task;
}
