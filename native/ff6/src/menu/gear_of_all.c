/* gear_of_all.c: the screen that shows what every member of the party wears, all four at once. */
#include "data/btlgfx_targets_tables.h"
#include "data/menu_gear_tables.h"
#include "menu/menu_gear.h"
#include "menu/menu_items.h"

/*
 * @routine C3:8FE1 MenuBuildGearName
 * @routine C3:9479 MenuGearNameWrite
 * WHAT IT DOES: Writes the name of something worn, or blanks. With both hands empty even nothing at all, number 255,
 * gets its name from the table.
 */
void MenuGearNameDraw(MenuPlace place, u16 item, bool both_empty, u8 colour)
{
    const int ITEM_LETTERS = VER(13, 9);
    BuiltText name = { .length = 0 };

    if (item == NOTHING && !both_empty) {
        MenuBuildBlanks(&name, ITEM_LETTERS);
    } else {
        MenuBuildName(&name, item_names[item], ITEM_LETTERS);
    }
    MenuBuiltText(place, name.letters, colour);
}

/*
 * @routine C3:8F8A MenuGearOfMember
 * WHAT IT DOES: Writes the names of the six things a member wears, in two columns. An empty hand is left blank unless
 * both are empty.
 */
static void MenuGearOfMember(u8 first_row)
{
    const Character *member = MenuTakeUpChosenMember();
    bool both_empty = MenuGearHandsEmpty(member);

    for (unsigned slot = 0; slot < GEAR_PLACES; slot++) {
        MenuPlace place = MENU_PLACE(LAYER_1, menu_worn_places[slot].x, (u8)(first_row + menu_worn_places[slot].y));

        MenuGearNameDraw(place, member->gear[slot], both_empty && slot <= GEAR_LEFT_HAND, LETTERS_WHITE);
    }
}

/*
 * @routine C3:8F1C MenuGearOfFirst
 * @routine C3:8F36 MenuGearOfSecond
 * @routine C3:8F52 MenuGearOfThird
 * @routine C3:8F6E MenuGearOfFourth
 * WHAT IT DOES: Writes a member's name and what he wears, if there is one. The Japanese version has labels as well.
 */
static void gear_of(u8 place)
{
    enum { NAME_COLUMN = 2, GEAR_ROW = 4, ROWS_APART = 8, LABELS = 6 };
    const int NAME_ROW = VER(3, 2);
    u8 down = (u8)(place * ROWS_APART);

    if (menu_party[place].character == NULL) {
        return;
    }
    if (JP) {
        MenuTextList(&menu_gear_texts, GEAR_TEXT_ALL_LABELS + place * LABELS, LABELS, LETTERS_1_BLUE);
    }
    MenuNameDraw(MENU_PLACE(LAYER_1, NAME_COLUMN, (u8)(NAME_ROW + down)), menu_party[place].character, LETTERS_WHITE);
    menu_chosen_number = place;
    MenuGearOfMember((u8)(GEAR_ROW + down));
}

/*
 * @routine C3:8EED MenuGearOfAllDraw
 * WHAT IT DOES: Draws the screen with the gear of all members: one window over the whole screen, then the members one
 * by one.
 */
void MenuGearOfAllDraw(void)
{
    MenuClearMap(LAYER_2, SCREEN_FIRST);
    MenuWindow(&menu_gear_boxes[GEAR_BOX_ALL]);
    MenuClearMap(LAYER_1, SCREEN_FIRST);
    MenuClearMap(LAYER_1, SCREEN_BELOW);
    for (u8 place = 0; place < MENU_MEMBERS; place++) {
        gear_of(place);
    }
    MenuClearMap(LAYER_3, SCREEN_FIRST);
}
