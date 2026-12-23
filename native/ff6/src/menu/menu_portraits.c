/* menu_portraits.c: the tasks that draw the four party members' portraits. */
#include "menu/menu_core.h"
#include "system/state.h"

MenuTask *menu_portrait_tasks[MENU_MEMBERS];
STATE_LINK(menu_portrait_tasks);

enum { FRONT_ROW_X = 14, BACK_ROW_X = 26 };

/*
 * @routine C3:0ACC MenuPortraitPicture
 * WHAT IT DOES: Gives a portrait's task the picture of its party member.
 */
void MenuPortraitPicture(MenuTask *task, u8 member)
{
    task->pictures = &menu_core_pictures;
    task->list = (u16)(PICTURES_PORTRAITS + menu_party[member].slot);
}

/*
 * @routine C3:0AF1 MenuPortraitRowPlace
 * WHAT IT DOES: Puts a portrait where the member's battle row has it: further right for the back row.
 */
void MenuPortraitRowPlace(MenuTask *task, u8 member)
{
    menu_task_place_x(task, menu_shows.one_column || menu_party[member].back_row ? BACK_ROW_X : FRONT_ROW_X);
}

/*
 * @routine C3:0A22 MenuPortraitFirst
 * @routine C3:0A4B MenuPortraitSecond
 * @routine C3:0A76 MenuPortraitThird
 * @routine C3:0AA1 MenuPortraitFourth
 * WHAT IT DOES: Starts a party member's portrait.
 */
MenuTask *MenuPortraitStart(u8 member)
{
    enum { FIRST_DOWN = 0x15, NEXT_DOWN = 0x30 };
    MenuTask *task = MenuTaskStart(TASKS_BEHIND, MenuPortraitTask);

    menu_portrait_tasks[member] = task;
    MenuPortraitRowPlace(task, member);
    MenuPortraitPicture(task, member);
    menu_task_place_y(task, FIRST_DOWN + member * NEXT_DOWN);
    MenuPicturesBegin(task);
    return task;
}

/*
 * @routine C3:0B2A MenuPortraitStand
 * WHAT IT DOES: State PORTRAIT_STANDS: draws the portrait until somebody asks it to go.
 */
static bool MenuPortraitStand(MenuTask *task)
{
    if (task->ends) {
        return false;
    }
    MenuTaskDraw(task);
    return true;
}

/*
 * @routine C3:0B5E MenuPortraitSlide
 * WHAT IT DOES: State PORTRAIT_SLIDES: moves the portrait one step and draws it; after the last step it stands again.
 */
static bool MenuPortraitSlide(MenuTask *task)
{
    if (task->counter != 0) {
        task->counter--;
        menu_task_place_x(task, menu_task_x(task) + task->own.slide.step);
    } else {
        task->state = PORTRAIT_STANDS;
    }
    MenuTaskDraw(task);
    return true;
}

/*
 * @routine C3:0B38 MenuPortraitSlideRight
 * @routine C3:0B4C MenuPortraitSlideLeft
 * WHAT IT DOES: Sets a portrait sliding to the other row's place: a dot in each of the next twelve frames.
 */
static bool begin_slide(MenuTask *task, s16 step)
{
    task->own.slide.step = step;
    task->counter = BACK_ROW_X - FRONT_ROW_X;
    task->state = PORTRAIT_SLIDES;
    return MenuPortraitSlide(task);
}

/*
 * @routine C3:0B12 MenuPortraitTask
 * @routine C3:0B20 MenuPortraitBegin
 * WHAT IT DOES: Task: one party member's portrait.
 */
bool MenuPortraitTask(MenuTask *task)
{
    switch (task->state) {
    case PORTRAIT_BEGINS:
        task->with_layer = true;
        task->state = PORTRAIT_STANDS;
        // fall through
    case PORTRAIT_STANDS:
        return MenuPortraitStand(task);
    case PORTRAIT_GOES_BACK:
        return begin_slide(task, 1);
    case PORTRAIT_GOES_FRONT:
        return begin_slide(task, -1);
    default:
        return MenuPortraitSlide(task);
    }
}
