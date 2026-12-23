/* The hand on the item screen, and the way it moves in a list that scrolls. */
#include "menu/menu_core.h"
#include "menu/menu_items.h"

/*
 * @routine C3:7D1C MenuItemListLayout
 * WHAT IT DOES: The hand to the first place of a list of items: ten rows in the window, one column, two in the Japanese
 * version.
 */
void MenuItemListLayout(void)
{
    MenuHandLayout(items_hand_layout(ITEMS_HAND_BAG));
}

/*
 * @routine C3:7D22 MenuItemListMove
 * WHAT IT DOES: Moves the hand in a list of items.
 */
void MenuItemListMove(void)
{
    MenuListCursorMove();
    MenuItemListPlace();
}

/*
 * @routine C3:7D25 MenuItemListPlace
 * WHAT IT DOES: Finds where the hand is drawn in a list of items.
 */
void MenuItemListPlace(void)
{
    MenuHandPlaceInList(items_hand_places(ITEMS_HAND_BAG));
}

/*
 * @routine C3:7D44 MenuRareItemsLayout
 * WHAT IT DOES: The hand to the first of the rare items: ten rows, two columns, three in the Japanese version.
 */
void MenuRareItemsLayout(void)
{
    MenuHandLayout(items_hand_layout(ITEMS_HAND_RARE));
}

/*
 * @routine C3:7D4A MenuRareItemsMove
 * WHAT IT DOES: Moves the hand among the rare items.
 */
void MenuRareItemsMove(void)
{
    MenuHandMove();
    MenuRareItemsPlace();
}

/*
 * @routine C3:7D4D MenuRareItemsPlace
 * WHAT IT DOES: Finds where the hand is drawn among the rare items.
 */
void MenuRareItemsPlace(void)
{
    MenuHandPlaceAcrossFirst(items_hand_places(ITEMS_HAND_RARE));
}

/*
 * @routine C3:7D80 MenuItemChoiceLayout
 * WHAT IT DOES: The hand to the first of the three words above the bag's list.
 */
void MenuItemChoiceLayout(void)
{
    MenuHandLayout(items_hand_layout(ITEMS_HAND_OPTIONS));
}

/*
 * @routine C3:7D86 MenuItemChoicePlace
 * WHAT IT DOES: Finds where the hand is drawn beside Use, Arrange and Rare.
 */
void MenuItemChoicePlace(void)
{
    MenuHandPlaceAcrossFirst(items_hand_places(ITEMS_HAND_OPTIONS));
}

/*
 * @routine C3:7D8C MenuItemChoiceMove
 * WHAT IT DOES: Moves the hand among the three words and keeps its place for the next time.
 */
void MenuItemChoiceMove(void)
{
    MenuHandMove();
    MenuItemChoicePlace();
    hands_kept.bag_option = (HandChoice){ menu_hand.column, menu_hand.row };
}

/* The hand in a column, on the screen and in the list. */
static void set_column(u8 column)
{
    menu_hand.column = column;
    menu_hand.list_column = column;
}

/* A row back or on within the window. */
static void row_back(void)
{
    menu_hand.row--;
    menu_hand.list_row--;
}

static void row_on(void)
{
    menu_hand.row++;
    menu_hand.list_row++;
}

/* The list goes a row on or back with the finger; the hand stays where it is on the screen. */
static void go_with_finger(bool on)
{
    if (menu_list.first_row == (on ? menu_list.last_first_row : 0)) {
        MenuTouchListEnds();
    } else if (on) {
        menu_hand.list_row++;
        MenuListScrollOn();
    } else {
        menu_hand.list_row--;
        MenuListScrollBack();
    }
}

/*
 * @routine C3:81C7 MenuListCursorMove
 * WHAT IT DOES: Moves the hand in a list that scrolls, with its sound. A finger takes the list itself along.
 * HOW: Past the window's edge the list scrolls by a row. Left from the first column goes to the end of the row before,
 * right from the last to the beginning of the next. One direction counts at a time: up before down, left and right.
 */
void MenuListCursorMove(void)
{
    u8 last_row = menu_hand.rows - 1, last_column = menu_hand.columns - 1;
    int way;

    MenuTouchInList();
    if (menu_wait_frames != 0) {
        return;
    }
    way = MenuTouchListRows();
    if (way != 0) {
        go_with_finger(way > 0);
        return;
    }
    MenuTouchHandMoves();
    if (buttons.repeating & BUTTON_UP) {
        if (menu_hand.row != 0) {
            row_back();
        } else if (menu_list.first_row != 0) {
            menu_hand.list_row--;
            MenuListScrollBack();
        } else {
            return;
        }
        MenuSoundHand();
        return;
    }
    if (buttons.repeating & BUTTON_DOWN) {
        if (menu_hand.row == last_row) {
            if (menu_list.first_row != menu_list.last_first_row) {
                menu_hand.list_row++;
                MenuListScrollOn();
                MenuSoundHand();
            }
            return;
        }
        row_on();
        MenuSoundHand();
        return;
    }
    if (buttons.repeating & BUTTON_LEFT) {
        if (menu_hand.column != 0) {
            menu_hand.column--;
            menu_hand.list_column--;
        } else if (menu_hand.row != 0) {
            row_back();
            set_column(last_column);
        } else if (menu_list.first_row != 0) {
            MenuListScrollBack();
            set_column(last_column);
            menu_hand.list_row--;
        } else {
            return;
        }
        MenuSoundHand();
        return;
    }
    if (buttons.repeating & BUTTON_RIGHT) {
        if (menu_hand.column != last_column) {
            menu_hand.column++;
            menu_hand.list_column++;
        } else if (menu_hand.row != last_row) {
            set_column(0);
            row_on();
        } else if (menu_list.first_row != menu_list.last_first_row) {
            MenuListScrollOn();
            set_column(0);
            menu_hand.list_row++;
        } else {
            return;
        }
        MenuSoundHand();
    }
}
