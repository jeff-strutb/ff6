/* list_pages.c: the item list as the player goes through it, and turning the page of any long list. */
#include "menu/menu_core.h"
#include "menu/menu_gear.h"
#include "menu/menu_items.h"

/*
 * @routine C3:1F2E MenuItemChoicesBegin
 * WHAT IT DOES: Puts the hand on the choices above the item list; STEP_BAG_OPTIONS comes next.
 */
void MenuItemChoicesBegin(void)
{
    MenuItemChoicePlace();
    menu_step = STEP_BAG_OPTIONS;
    MenuItemKindsBlank();
}

/*
 * @routine C3:1F3B MenuItemTake
 * WHAT IT DOES: With A, takes hold of the item under the hand; STEP_BAG_SECOND comes next.
 */
static void MenuItemTake(void)
{
    if (!(buttons.pressed & BUTTON_A)) {
        return;
    }
    MenuSoundChosen();
    menu_chosen_number = menu_hand.number;
    menu_step = STEP_BAG_SECOND;
    MenuChosenHandStartAbove();
}

/*
 * @routine C3:1EF7 MenuStepItem
 * @routine C3:1EF6 MenuItemStepEnd
 * WHAT IT DOES: STEP_ITEM: going through the item list. B leads to the choices above it, and the hand's place is kept.
 */
void MenuStepItem(void)
{
    menu_shows.no_description = false;
    menu_list.kind = LIST_ITEMS;
    if (MenuListTurnPage()) {
        return;
    }
    MenuItemListMove();
    MenuItemDescribe();
    if (!(buttons.pressed & BUTTON_B)) {
        MenuItemTake();
        return;
    }
    MenuSoundHandAlways();
    hands_kept.bag = (HandChoice){ menu_hand.list_column, menu_hand.list_row };
    hands_kept.bag_first_row = menu_list.first_row;
    MenuItemChoiceLayout();
    if (game.settings.cursor_memory) {
        menu_hand.column = hands_kept.bag_option.column;
        menu_hand.row = hands_kept.bag_option.row;
    }
    MenuItemChoicesBegin();
}

/*
 * @routine C3:1F50 MenuListToFirst
 * WHAT IT DOES: Puts the hand on the list's first row, for turning back from the first page.
 */
static void MenuListToFirst(void)
{
    menu_hand.list_row = 0;
    menu_hand.row = 0;
}

/*
 * @routine C3:1F56 MenuListToLast
 * WHAT IT DOES: Puts the hand on the list's last row, for turning on from the last page.
 */
static void MenuListToLast(void)
{
    menu_hand.row = (u8)(menu_hand.rows - 1);
    menu_hand.list_row = (u8)(menu_hand.row + menu_list.first_row);
}

/* Draws the list being shown anew, after its page was turned. */
static void draw_page(void)
{
    switch (menu_list.kind) {
    /* @routine C3:1FD0 MenuListDrawItems */
    case LIST_ITEMS:
        MenuItemScrollTable();
        MenuItemRows();
        break;
    /* @routine C3:1FD6 MenuListDrawMagic */
    case LIST_MAGIC:
        MenuListScrollTable();
        MenuMagicLines();
        break;
    /* @routine C3:1FDC MenuListDrawLores */
    case LIST_LORES:
        MenuListScrollTable();
        MenuLoreLines();
        break;
    /* @routine C3:1FE2 MenuListDrawRages */
    case LIST_RAGES:
        MenuListScrollTable();
        MenuRageLines();
        break;
    /* @routine C3:1FE8 MenuListDrawEspers */
    case LIST_ESPERS:
        MenuListScrollTable();
        MenuEsperLines();
        break;
    /* @routine C3:1FEE MenuListDrawGear */
    case LIST_GEAR:
        MenuGearListLines();
        MenuWearListDraw();
        break;
    }
}

/*
 * @routine C3:1F64 MenuListTurnPage
 * @routine C3:1F62 MenuListPageNone
 * WHAT IT DOES: Turns a long list by a page: R on, L back. At the first or last page only the hand goes to the end,
 * without a sound.
 */
bool MenuListTurnPage(void)
{
    MenuTouchInList();
    if (menu_wait_frames != 0) {
        return false;
    }
    if (buttons.repeating & BUTTON_R) {
        u8 left = (u8)(menu_list.last_first_row - menu_list.first_row);
        u8 rows = left < menu_list.page_rows ? left : menu_list.page_rows;

        if (left == 0) {
            MenuListToLast();
            return true;
        }
        menu_list.first_row += rows;
        menu_hand.list_row += rows;
    } else if (buttons.repeating & BUTTON_L) {
        u8 rows = menu_list.first_row < menu_list.page_rows ? menu_list.first_row : menu_list.page_rows;

        if (menu_list.first_row == 0) {
            MenuListToFirst();
            return true;
        }
        menu_list.first_row -= rows;
        menu_hand.list_row -= rows;
    } else {
        return false;
    }
    MenuSoundHand();
    draw_page();
    return true;
}
