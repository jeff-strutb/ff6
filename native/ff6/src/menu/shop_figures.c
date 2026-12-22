/* The shop: the characters' figures under the goods, and the signs beside them. */
#include "menu/menu_party.h"
#include "menu/menu_shops.h"

/* The figures stand in two rows of seven, each sign eight dots before its figure. */
enum { FIGURES_IN_ROW = 7, FIGURE_X = 0x18, FIGURE_Y = 0x9C, FIGURE_STEP_X = 0x20, FIGURE_STEP_Y = 0x1C };
enum { SIGN_X = 0x10, SIGN_Y = 0xAC };

MenuTask *shops_task_start(u8 group, MenuTaskRoutine *run, u16 list, s32 x, s32 y)
{
    MenuTask *task = MenuTaskStart(group, run);

    task->across = x * 256;
    task->down = y * 256;
    task->with_layer = false;
    task->turned = false;
    task->pictures = &shops_pictures;
    task->list = list;
    return task;
}

bool ShopInLine(unsigned record)
{
    return event_flag(FLAG_ROSTER + record) && game.characters[record].number < SHOP_CHARACTERS;
}

/*
 * @routine C3:C109 ShopLineUp
 * WHAT IT DOES: Makes the line of the characters who are to be shown: those of the roster, but no guests.
 */
static void ShopLineUp(void)
{
    unsigned n;

    shop.line_length = 0;
    for (n = 0; n < CHARACTERS && shop.line_length < SHOP_CHARACTERS; n++) {
        if (ShopInLine(n)) {
            shop.line[shop.line_length] = game.characters[n].number;
            shop.line_length++;
        }
    }
}

/*
 * @routine C3:C1F0 ShopFigureMark
 * @routine C3:C1CC ShopListParty
 * WHAT IT DOES: Puts a mark over a figure whose character is in the party.
 */
static void ShopFigureMark(const MenuTask *figure)
{
    enum { ABOVE = 2 };
    unsigned n;

    for (n = 0; n < MENU_MEMBERS; n++) {
        if (menu_party[n].character != NULL && menu_party[n].character->number == figure->who) {
            MenuTask *mark = shops_task_start(TASKS_FRONT, MenuFigureGroupTask, SHOPS_PICTURES_PARTY,
                                              menu_task_x(figure), menu_task_y(figure) - ABOVE);

            mark->state = FIGURE_FIRST_KIND;
            mark->who = NOTHING;
        }
    }
}

/*
 * @routine C3:C141 ShopFigureTask
 * @routine C3:C149 ShopFigureBegin
 * @routine C3:C16A ShopFigureDraw
 * WHAT IT DOES: The task of a character's figure: he moves if he may wear the chosen one of the goods, and stands
 * still if not.
 */
static bool ShopFigureTask(MenuTask *task)
{
    if (task->state == 0) {
        task->state = 1;
        figures_shown |= FIGURES_STAY;
        MenuPicturesBegin(task);
        ShopFigureMark(task);
    }
    if (!(figures_shown & FIGURES_STAY)) {
        return false;
    }
    task->list = (u16)((ShopMayWear(task->who) ? SHOPS_PICTURES_MOVING : SHOPS_PICTURES_FIGURES) + task->who);
    MenuTaskDraw(task);
    return true;
}

/*
 * @routine C3:C09A ShopStartFigures
 * WHAT IT DOES: Puts the figure of every character the party has under the goods.
 */
void ShopStartFigures(void)
{
    unsigned n;

    ShopLineUp();
    for (n = 0; n < shop.line_length; n++) {
        MenuTask *task = shops_task_start(TASKS_FIGURES, ShopFigureTask, SHOPS_PICTURES_FIGURES + shop.line[n],
                                          FIGURE_X + (s32)(n % FIGURES_IN_ROW) * FIGURE_STEP_X,
                                          FIGURE_Y + (s32)(n / FIGURES_IN_ROW) * FIGURE_STEP_Y);

        task->who = shop.line[n];
    }
}

/*
 * @routine C3:C253 ShopSignTask
 * @routine C3:C25B ShopSignBegin
 * @routine C3:C28B ShopSignDraw
 * WHAT IT DOES: The task of the sign beside a character: draws the one that fits the chosen thing, or none.
 */
static bool ShopSignTask(MenuTask *task)
{
    ShopSign sign;

    if (task->state == 0) {
        task->state = 1;
        MenuPicturesBegin(task);
    }
    if (!(figures_shown & FIGURES_STAY)) {
        return false;
    }
    sign = ShopSignFor(task->who);
    if (sign != SIGN_NONE) {
        task->list = (u16)(SHOPS_PICTURES_WEARS_IT + sign - SIGN_WEARS_IT);
        MenuTaskDraw(task);
    }
    return true;
}

/*
 * @routine C3:C23B ShopStartSigns
 * WHAT IT DOES: Starts the signs that tell whether the chosen thing would make a character stronger, one for each
 * place in the line.
 */
void ShopStartSigns(void)
{
    u8 n;

    for (n = 0; n < SHOP_CHARACTERS; n++) {
        MenuTask *task = shops_task_start(TASKS_BEHIND, ShopSignTask, SHOPS_PICTURES_WEARS_IT,
                                          SIGN_X + (n % FIGURES_IN_ROW) * FIGURE_STEP_X,
                                          SIGN_Y + (n / FIGURES_IN_ROW) * FIGURE_STEP_Y);

        task->who = n;
    }
}
