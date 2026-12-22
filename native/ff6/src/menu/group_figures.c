/* The small walking figures on the screen where parties are formed, and the mark on those who may not be moved. */
#include "menu/menu_core.h"
#include "menu/menu_party.h"
#include "menu/menu_shops.h"

u8 figures_shown;

/* MenuFigureGroupTask begins in one of FIGURE_FIRST_KIND to FIGURE_THIRD_KIND and goes on so many states further. */
enum { KIND_GOES_ON = 3 };
/* The states of MenuFigureUpperTask. */
enum { UPPER_BEGINS, UPPER_DRAWS };

/*
 * @routine C3:78EB MenuFigureOfCharacter
 * WHAT IT DOES: Starts the task of a character's figure at a place on the screen.
 */
static void start_figure(MenuTaskRoutine *routine, u8 who, s32 x, s32 y)
{
    MenuTask *task = MenuTaskStart(TASKS_FIGURES, routine);

    task->who = who;
    MenuFigurePictures(task, game.characters[who].sprite);
    task->with_layer = false;
    task->turned = false;
    task->across = x * 256;
    task->down = y * 256;
}

/*
 * @routine C3:7683 MenuFiguresUpper
 * WHAT IT DOES: Starts the figures of the characters in no party.
 */
void MenuFiguresUpper(void)
{
    for (unsigned place = 0; place < POOL_PLACES; place++) {
        if (group_places[place] != NOTHING) {
            start_figure(MenuFigureUpperTask, group_places[place], group_pool_figures[place].x,
                         group_pool_figures[place].y);
        }
    }
}

/*
 * @routine C3:7853 MenuFiguresGroups
 * WHAT IT DOES: Starts the figures of the characters in the parties.
 * HOW: Each party stands 80 dots right of the one before.
 */
void MenuFiguresGroups(void)
{
    enum { GROUP_WIDTH = 80 };

    for (unsigned group = 0; group < group_count(); group++) {
        for (unsigned slot = 0; slot < GROUP_MEMBERS; slot++) {
            u8 who = group_places[POOL_PLACES + group * GROUP_MEMBERS + slot];

            if (who != NOTHING) {
                start_figure(MenuFigureGroupTask, who, group_figures[slot].x + (s32)(GROUP_WIDTH * group),
                             group_figures[slot].y);
            }
        }
    }
}

/*
 * @routine C3:78FA MenuFigurePictures
 * WHAT IT DOES: Gives a task the list of pictures of one figure, by Character.sprite.
 */
void MenuFigurePictures(MenuTask *task, u8 sprite)
{
    task->pictures = &shops_pictures;
    task->list = (u16)(SHOPS_PICTURES_FIGURES + sprite);
}

/*
 * @routine C3:7BAE MenuFigureLockMark
 * WHAT IT DOES: Puts a mark over the figure of a character who may not be moved, on the screen where parties are
 * formed.
 * HOW: The mark is a task of its own, of the same kind as the figure and at its place; it stands for nobody, so that it
 * does not get a mark itself.
 */
static void mark_when_locked(const MenuTask *figure)
{
    MenuTask *mark;

    if (menu_request.which != MENU_MODE_PARTIES || !group_locked(figure->who)) {
        return;
    }
    mark = MenuTaskStart(TASKS_BEHIND, figure->run);
    mark->who = NOTHING;
    mark->across = figure->across;
    mark->down = figure->down;
    mark->with_layer = false;
    mark->turned = false;
    mark->pictures = &shops_pictures;
    mark->list = SHOPS_PICTURES_PARTY;
}

/*
 * @routine C3:7A5F MenuFigureUpperTask
 * @routine C3:7A67 MenuFigureUpperBegin
 * @routine C3:7A78 MenuFigureUpperDraw
 * WHAT IT DOES: Task: the figure of a character in no party. It is there while FIGURES_STAY is set, which it sets
 * itself when it begins. Also used on another screen.
 */
bool MenuFigureUpperTask(MenuTask *task)
{
    if (task->state == UPPER_BEGINS) {
        task->state = UPPER_DRAWS;
        figures_shown |= FIGURES_STAY;
        MenuPicturesBegin(task);
        mark_when_locked(task);
    }
    if (!(figures_shown & FIGURES_STAY)) {
        return false;
    }
    MenuTaskDraw(task);
    return true;
}

/*
 * @routine C3:7B42 MenuFigureGroupTask
 * @routine C3:7B52 MenuFigureGroupBegin
 * @routine C3:7B66 MenuFigureBeginSecond
 * @routine C3:7B72 MenuFigureBeginThird
 * @routine C3:7B7E MenuFigureGroupDraw
 * @routine C3:7B8D MenuFigureUntilBit1
 * @routine C3:7B9A MenuFigureDrawAndStay
 * @routine C3:7BA1 MenuFigureUntilBit2
 * WHAT IT DOES: Task: the figure of a character in a party, and the marks for a character's states, of three kinds. The
 * first is there while FIGURES_STAY is set; the others until their bit is set, and then are drawn once more.
 */
bool MenuFigureGroupTask(MenuTask *task)
{
    if (task->state <= FIGURE_THIRD_KIND) {
        bool figure = task->state == FIGURE_FIRST_KIND;

        task->state += KIND_GOES_ON;
        MenuPicturesBegin(task);
        if (figure) {
            figures_shown |= FIGURES_STAY;
            mark_when_locked(task);
        }
    }
    switch (task->state - KIND_GOES_ON) {
    case FIGURE_FIRST_KIND:
        if (!(figures_shown & FIGURES_STAY)) {
            return false;
        }
        MenuTaskDraw(task);
        return true;
    case FIGURE_SECOND_KIND:
        MenuTaskDraw(task);
        return !(figures_shown & FIGURES_SECOND_GO);
    default:
        MenuTaskDraw(task);
        return !(figures_shown & FIGURES_THIRD_GO);
    }
}
