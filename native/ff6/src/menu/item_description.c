/* The description of the item under the hand, and the count of different items beside it. */
#include "menu/menu_items.h"

/*
 * @routine C3:837A MenuItemKindsWrite
 * WHAT IT DOES: Writes the count of different items.
 */
static void write_kinds(u8 count)
{
    MenuNumber(MENU_PLACE(LAYER_3, 27, 9), count, 3, LETTERS_WHITE);
}

/*
 * @routine C3:82F1 MenuItemDescribe
 * @routine C3:8356 MenuItemKindsCount
 * WHAT IT DOES: Makes the description of the item under the hand the one that is written, and shows how many different
 * items the bag holds.
 */
void MenuItemDescribe(void)
{
    u8 taken = 0;

    MenuExplain(&item_texts, game.bag_items[menu_hand.number]);
    for (unsigned place = 0; place < BAG_PLACES; place++) {
        taken += game.bag_items[place] != NOTHING;
    }
    write_kinds(taken);
}

/*
 * @routine C3:8339 MenuRareItemDescribe
 * @routine C3:836B MenuRareItemsCount
 * WHAT IT DOES: The same for the rare item under the hand, with how many of them the party has.
 */
void MenuRareItemDescribe(void)
{
    u8 count = 0;

    MenuExplain(&rare_item_texts, MenuChosenEntry());
    while (menu_list_entries[count] != NOTHING) {
        count++;
    }
    write_kinds(count);
}

/*
 * @routine C3:8385 MenuItemKindsBlank
 * WHAT IT DOES: Wipes the count of different items off the screen.
 */
void MenuItemKindsBlank(void)
{
    MenuTextHere(&menu_items_texts, ITEMS_TEXT_KINDS_BLANK, LETTERS_WHITE);
}
