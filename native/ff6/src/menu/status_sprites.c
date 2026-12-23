/* status_sprites.c: what is drawn with sprites on the status screen: the portrait and the signs of what ails someone.
   */
#include "data/menu_gear_tables.h"
#include "menu/menu_gear.h"
#include "menu/menu_items.h"
#include "menu/menu_party.h"

#define PORTRAIT_Y VER(56, 48)

/*
 * @routine C3:61DA MenuStatusPortraitTask
 * WHAT IT DOES: Starts the task of the one portrait on the screen.
 */
static MenuTask *MenuStatusPortraitTask(void)
{
    menu_portrait_tasks[0] = MenuTaskStart(TASKS_BEHIND, MenuPortraitTask);
    return menu_portrait_tasks[0];
}

/*
 * @routine C3:61FB MenuStatusPortraitPicture
 * WHAT IT DOES: Gives a portrait's task a member's picture and its place down.
 */
static void MenuStatusPortraitPicture(MenuTask *task, u8 member)
{
    MenuPortraitPicture(task, member);
    menu_task_place_y(task, PORTRAIT_Y);
    MenuPicturesBegin(task);
}

/*
 * @routine C3:61A2 MenuStatusPortraitChange
 * WHAT IT DOES: Sends the portrait on the status screen away and starts the one of the member now chosen.
 */
void MenuStatusPortraitChange(void)
{
    menu_portrait_tasks[0]->ends = true;
    MenuStatusPortraitStart();
}

/*
 * @routine C3:61AC MenuStatusPortraitStart
 * @routine C3:61E6 MenuStatusPortraitPlace
 * WHAT IT DOES: Starts the portrait of the chosen member, set further right if he fights in the back.
 */
void MenuStatusPortraitStart(void)
{
    MenuTask *task = MenuStatusPortraitTask();

    MenuPortraitRowPlace(task, menu_chosen_number);
    MenuStatusPortraitPicture(task, menu_chosen_number);
}

/*
 * @routine C3:61B2 MenuEquipPortraitStart
 * WHAT IT DOES: Starts the portrait of the chosen member at a fixed place on the right, whatever his row is.
 */
void MenuEquipPortraitStart(void)
{
    enum { ACROSS = 200, DOWN = 48 };
    MenuTask *task = MenuStatusPortraitTask();

    MenuPortraitPicture(task, menu_chosen_number);
    menu_task_place(task, ACROSS, DOWN);
    MenuPicturesBegin(task);
}

/*
 * @routine C3:638E MenuLookPortraitPlace
 * WHAT IT DOES: Starts the portrait of a character who is not in the party, where his row has it. Its picture is the
 * one that was loaded for the party's first place.
 */
void MenuLookPortraitStart(u8 character)
{
    enum { FRONT_X = 14, BACK_X = 26 };
    MenuTask *task = MenuStatusPortraitTask();

    menu_task_place_x(task, game.places[character].back_row ? BACK_X : FRONT_X);
    MenuStatusPortraitPicture(task, 0);
}

/*
 * @routine C3:625B MenuStatusAilments
 * @routine C3:6306 MenuStatusWordBlank
 * WHAT IT DOES: Shows beside a character's name what ails him: a sign for each lasting state, or a word instead if he
 * has fallen. Without the word its place is wiped.
 */
void MenuStatusAilments(void)
{
    enum { SIGNS_X = 0x50 };
    const int SIGNS_Y = VER(0x20, 0x10);
    MenuPlace word = MENU_PLACE(LAYER_1, 10, VER(5, 2));

    if (menu_ailments(SIGNS_X, SIGNS_Y, word, FIGURE_FIRST_KIND) != AILS_FALLEN) {
        BuiltText blanks = { .length = 0 };

        MenuBuildBlanks(&blanks, FALLEN_LETTERS);
        MenuBuiltText(word, blanks.letters, LETTERS_WHITE);
    }
}
