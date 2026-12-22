/* The list of rare items, those kept as flags and not in the bag; and texts that are put together. */
#include "menu/menu_items.h"
#include <string.h>

/* One name of the list, or nothing behind its end. */
static void draw_name(u8 entry, u8 column, u8 row)
{
    BuiltText text = { .length = 0 };
    u8 item = menu_list_entries[entry];

    if (item != NOTHING) {
        MenuBuildName(&text, rare_item_names[item], RARE_NAME_LETTERS);
        MenuBuiltText(MENU_PLACE(LAYER_1, column, row + VER(1, 0)), text.letters, LETTERS_WHITE);
    }
}

/*
 * @routine C3:838B MenuRareListShow
 * @routine C3:8394 MenuRareListMake
 * @routine C3:83DE MenuRareListDraw
 * @routine C3:841B MenuRareListRow
 * @routine C3:8436 MenuRareNamesTable
 * @routine C3:8445 MenuRareNameDraw
 * WHAT IT DOES: Lists the rare items the party has and draws them: ten rows of two names, in the Japanese version
 * three.
 * HOW: The list does not scroll, but it begins on the map's row on which the bag's list stood.
 */
void MenuRareListShow(void)
{
    enum { ROWS = 10, MAP_ROWS = 32 };
    static const u8 COLUMNS[] = { 3, VER(17, 12), VER(NOTHING, 21) };
    unsigned found = 0;
    u8 row = MenuListFirstRow().row;

    MenuClearMap(LAYER_1, SCREEN_FIRST);
    memset(menu_list_entries, NOTHING, sizeof menu_list_entries);
    for (unsigned item = 0; item < RARE_ITEMS; item++) {
        if (event_flag(FLAG_RARE_ITEMS + item)) {
            menu_list_entries[found++] = (u8)item;
        }
    }
    for (unsigned n = 0; n < ROWS; n++) {
        for (unsigned column = 0; column < VER(2, 3); column++) {
            draw_name((u8)(n * VER(2, 3) + column), COLUMNS[column], row);
        }
        row = (row + 2) % MAP_ROWS;
    }
}

/* One letter more. */
void MenuBuildLetter(BuiltText *text, u8 letter)
{
    if (text->length < BUILT_LETTERS) {
        text->letters[text->length++] = letter;
    }
}

void MenuBuildWords(BuiltText *text, const u8 *letters)
{
    while (*letters != 0) {
        MenuBuildLetter(text, *letters++);
    }
}

/*
 * @routine C3:8467 MenuBuildName
 * WHAT IT DOES: Puts a name behind a text that is being put together.
 */
void MenuBuildName(BuiltText *text, const u8 *name, u8 letters)
{
    for (unsigned n = 0; n < letters; n++) {
        MenuBuildLetter(text, name[n]);
    }
}

void MenuBuildBlanks(BuiltText *text, u8 letters)
{
    for (unsigned n = 0; n < letters; n++) {
        MenuBuildLetter(text, LETTER_EMPTY);
    }
}

void MenuBuildNumber(BuiltText *text, u32 value, u8 digits)
{
    enum { DIGITS_MOST = 8 };
    u8 letters[DIGITS_MOST + 1];

    MenuNumberLetters(letters, value, digits, false);
    MenuBuildName(text, letters, digits);
}
