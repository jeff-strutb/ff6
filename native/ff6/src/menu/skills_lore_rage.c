/* The lists of lores and rages on the skills screen. */
#include "data/btlgfx_menus_tables.h"
#include "data/btlgfx_windows_tables.h"
#include "menu/menu_gear.h"
#include "menu/menu_items.h"
#include <string.h>

enum { MAP_ROWS = 32, LETTER_DOTS = 0xC7 };
#define NAME_IN_LIST VER(10, 8)

/*
 * @routine C3:520F MenuLoreList
 * WHAT IT DOES: Lists the lores the party knows: each place has its own number, or NOTHING.
 */
static void list_lores(void)
{
    memset(menu_list_entries, NOTHING, sizeof menu_list_entries);
    for (u8 lore = 0; lore < 8 * sizeof game.lores; lore++) {
        if (bit_get(game.lores, lore)) {
            menu_list_entries[lore] = lore;
        }
    }
}

/*
 * @routine C3:5275 MenuLoreEntry
 * WHAT IT DOES: Writes one lore with what it costs, or blanks if it is not known.
 */
static void draw_lore(u8 entry, u8 column, u8 row)
{
    const int ENTRY_LETTERS = NAME_IN_LIST + 4;
    BuiltText text = { .length = 0 };
    u8 lore = menu_list_entries[entry];

    if (lore == NOTHING) {
        MenuBuildBlanks(&text, ENTRY_LETTERS);
    } else {
        MenuBuildName(&text, lore_names[lore], NAME_IN_LIST);
        MenuBuildLetter(&text, LETTER_DOTS);
        MenuBuildNumber(&text, MenuAttackCost(FIRST_LORE_ATTACK + lore), 3);
    }
    MenuBuiltText(MENU_PLACE(LAYER_1, column, row + VER(1, 0)), text.letters, LETTERS_WHITE);
}

/*
 * @routine C3:5256 MenuLoreLine
 * WHAT IT DOES: Writes one line of the lore list: one lore, Japanese two.
 */
void MenuLoreLine(u16 entry, u8 row)
{
    draw_lore((u8)entry, 3, row);
    if (JP) {
        draw_lore((u8)(entry + 1), 17, row);
    }
}

/*
 * @routine C3:523C MenuLoreLines
 * WHAT IT DOES: Lists the lores the party knows and writes the lines that are on the screen: eight, Japanese nine.
 */
void MenuLoreLines(void)
{
    MenuListRow at;

    list_lores();
    at = MenuListFirstRow();
    for (unsigned n = 0; n < VER(8, 9); n++) {
        MenuLoreLine(at.entry, at.row);
        at.entry += VER(1, 2);
        at.row = (at.row + 2) % MAP_ROWS;
    }
}

/*
 * @routine C3:51F9 MenuLoreDraw
 * WHAT IT DOES: Draws the list of lores with its heading.
 */
void MenuLoreDraw(void)
{
    MenuClearMap(LAYER_1, SCREEN_FIRST);
    MenuLoreLines();
    MenuTextHere(&menu_items_texts, ITEMS_TEXT_LORES, LETTERS_3_BLUE);
    MenuStatusPortraitStart();
}

/*
 * @routine C3:5418 MenuRageEntry
 * WHAT IT DOES: Writes one rage, which has its monster's name, or blanks if it is not known.
 */
static void draw_rage(u8 rage, u8 column, u8 row)
{
    BuiltText text = { .length = 0 };

    if (bit_get(game.rages, rage)) {
        MenuBuildName(&text, monster_names[rage], NAME_IN_LIST);
    } else {
        MenuBuildBlanks(&text, NAME_IN_LIST);
    }
    MenuBuiltText(MENU_PLACE(LAYER_1, column, row + VER(1, 0)), text.letters, LETTERS_WHITE);
}

/*
 * @routine C3:53EE MenuRageLine
 * WHAT IT DOES: Writes one line of the rage list: two of them, each in the place of its own number.
 */
void MenuRageLine(u16 entry, u8 row)
{
    draw_rage((u8)entry, 5, row);
    draw_rage((u8)(entry + 1), 19, row);
}

/*
 * @routine C3:53A7 MenuRageLines
 * @routine C3:53C1 MenuRageList
 * WHAT IT DOES: Writes the lines of the rage list that are on the screen: eight, Japanese nine.
 * HOW: Whether a rage is known is asked of the saved game itself: as a list of numbers with NOTHING for a gap, the last
 * one, 255, would be a gap.
 */
void MenuRageLines(void)
{
    MenuListRow at = MenuListFirstRow();

    for (unsigned n = 0; n < VER(8, 9); n++) {
        MenuRageLine(at.entry, at.row);
        at.entry += 2;
        at.row = (at.row + 2) % MAP_ROWS;
    }
}

/*
 * @routine C3:5391 MenuRageDraw
 * WHAT IT DOES: Draws the list of rages with its heading.
 */
void MenuRageDraw(void)
{
    MenuClearMap(LAYER_1, SCREEN_FIRST);
    MenuRageLines();
    MenuTextHere(&menu_items_texts, ITEMS_TEXT_RAGES, LETTERS_3_BLUE);
    MenuStatusPortraitStart();
}
