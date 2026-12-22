/* The list of items as the menu draws it: the whole screen, its rows, names, kinds and counts. */
#include "data/btlgfx_targets_tables.h"
#include "menu/menu_items.h"

enum { MAP_ROWS = 32, NAME_COLUMN = 3, COUNT_COLUMN = VER(17, 13) };

/* Colons and names with their signs. */
enum { ITEM_NAME_LETTERS = VER(13, 9), LETTER_COLON = VER(0xC1, 0xCF) };

/*
 * @routine C3:7DA3 MenuItemScreenDraw
 * WHAT IT DOES: Draws the item screen: the windows, the title and the three words, the list's rows that show and the
 * place for the description.
 */
void MenuItemScreenDraw(void)
{
    for (unsigned n = ITEMS_BOX_BAG; n < ITEMS_BOX_USE; n++) {
        MenuWindow(&menu_items_boxes[n]);
    }
    for (u8 screen = SCREEN_FIRST; screen <= SCREEN_BELOW_RIGHT; screen++) {
        MenuClearMap(LAYER_3, screen);
    }
    MenuTextHere(&menu_items_texts, ITEMS_TEXT_TITLE, LETTERS_3_BLUE);
    MenuTextList(&menu_items_texts, ITEMS_TEXT_CHOICES, 3, LETTERS_WHITE);
    MenuItemDescriptionTiles();
    MenuOwnedLettersSend();
    MenuClearMap(LAYER_1, SCREEN_RIGHT);
    MenuItemRowsAnew();
    MenuItemDescribe();
}

/*
 * @routine C3:7E0D MenuItemRowsAnew
 * WHAT IT DOES: Clears layer 1's first screen and draws the rows of the item list.
 */
void MenuItemRowsAnew(void)
{
    MenuClearMap(LAYER_1, SCREEN_FIRST);
    MenuItemRows();
}

/*
 * @routine C3:7F88 MenuItemRows
 * WHAT IT DOES: Draws the ten rows of the item list that the window shows.
 */
void MenuItemRows(void)
{
    MenuListRow at = MenuListFirstRow();

    for (unsigned n = 0; n < ITEM_ROWS; n++) {
        MenuItemRow(at.entry, at.row);
        at.entry += ITEM_COLUMNS;
        at.row = (at.row + 2) % MAP_ROWS;
    }
}

/*
 * @routine C3:8045 MenuItemColour
 * @routine C3:8056 MenuItemColourByUse
 * @routine C3:8085 MenuTextWhite
 * @routine C3:808A MenuTextGrey
 * @routine C3:808F MenuItemColourSavePoint
 * @routine C3:8096 MenuItemColourWayOut
 * WHAT IT DOES: The colour of what is in a place of the bag: white for what can be used from the menu here, and for an
 * empty place, grey for anything else. In a shop and at the colosseum everything is white.
 * HOW: A tent and a sleeping bag go by where the party is, and so does a warp stone. The Megalixir is always grey.
 */
static u8 item_colour(u8 item)
{
    bool usable;

    if (menu_request.which == MENU_MODE_SHOP || menu_request.which == MENU_MODE_COLOSSEUM) {
        return LETTERS_WHITE;
    }
    switch (item) {
    case ITEM_MEGALIXIR:
        usable = false;
        break;
    case NOTHING:
        usable = true;
        break;
    case ITEM_SLEEPING_BAG:
    case ITEM_TENT:
        usable = menu_request.operand & MENU_MAY_SAVE;
        break;
    case ITEM_WARP_STONE:
        usable = menu_request.operand & MENU_MAY_WARP;
        break;
    default:
        usable = item_records[item].kind == ITEM_FOR_USE && item_records[item].used_in_menu;
        break;
    }
    return usable ? LETTERS_WHITE : LETTERS_1_GREY;
}

#if !JP
/*
 * @routine C3:7FE6 MenuItemKind
 * WHAT IT DOES: Writes an item's kind behind its name, as "DIRK"; the Japanese version has no room for it.
 * HOW: The first letter of a name is the picture of its kind. An item without a picture gets seven blanks.
 */
static void draw_kind(u8 picture, u8 row, u8 colour)
{
    enum { KIND_COLUMN = NAME_COLUMN + 18, KIND_LETTERS = 7 };
    BuiltText text = { .length = 0 };

    if (picture == LETTER_EMPTY) {
        MenuBuildBlanks(&text, KIND_LETTERS);
    } else {
        MenuBuildName(&text, item_kind_names[picture - FIRST_ITEM_PICTURE], KIND_LETTERS);
    }
    MenuBuiltText(MENU_PLACE(LAYER_1, KIND_COLUMN, row), text.letters, colour);
}
#endif

/* One place of the bag: the count first, which the name of an empty place wipes again. */
static void draw_place(u8 place, u8 column, u8 row)
{
    BuiltText text = { .length = 0 };
    u8 colour = item_colour(game.bag_items[place]);

    MenuNumber(MENU_PLACE(LAYER_1, column + COUNT_COLUMN, row + 1), game.bag_counts[place], 2, colour);
    MenuItemName(&text, place);
    MenuBuiltText(MENU_PLACE(LAYER_1, column + NAME_COLUMN, row + VER(1, 0)), text.letters, colour);
#if !JP
    draw_kind(text.letters[0], row + 1, colour);
#endif
}

/*
 * @routine C3:7FA1 MenuItemRow
 * WHAT IT DOES: Draws one row of the item list: name and count, in the US version also the kind of item. The Japanese
 * version has two items side by side.
 */
void MenuItemRow(u16 entry, u8 row)
{
#if JP
    enum { SECOND_COLUMN = 14 };
#endif

    draw_place((u8)entry, 0, row);
#if JP
    draw_place((u8)(entry + 1), SECOND_COLUMN, row);
#endif
}

/*
 * @routine C3:7FD9 MenuBuiltText
 * @routine C3:8847 MenuBuiltTextWrite
 * WHAT IT DOES: Writes a text that was put together: a tile to a letter in the US version, two in the Japanese.
 */
void MenuBuiltText(MenuPlace place, const u8 *letters, u8 colour)
{
#if JP
    MenuTextTall(place, letters, colour);
#else
    MenuText(place, letters, colour);
#endif
}

/*
 * @routine C3:80B9 MenuItemName
 * @routine C3:80F6 MenuItemNameBlank
 * WHAT IT DOES: The name of what is in one place of the bag; for an empty place blanks as long as name, colon and
 * count.
 */
void MenuItemName(BuiltText *text, u8 place)
{
    enum { NAME_AND_COUNT = VER(16, 12) };
    u8 item = game.bag_items[place];

    if (item == NOTHING) {
        MenuBuildBlanks(text, NAME_AND_COUNT);
    } else {
        MenuItemNameLetters(text, item);
    }
}

/*
 * @routine C3:80CE MenuItemNameLetters
 * WHAT IT DOES: Puts an item's name with a colon behind it to a text.
 */
void MenuItemNameLetters(BuiltText *text, u8 item)
{
    MenuBuildName(text, item_names[item], ITEM_NAME_LETTERS);
    MenuBuildLetter(text, LETTER_COLON);
}
