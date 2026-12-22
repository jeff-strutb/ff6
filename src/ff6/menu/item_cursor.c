/* The cursor on the item screen: its layouts and the way it moves in a list that scrolls. */
#include "ff6.h"

enum { PAD_RIGHT = 0x01, PAD_LEFT = 0x02, PAD_DOWN = 0x04, PAD_UP = 0x08 };

/*
 * @routine C3:7D1C MenuItemListLayout
 * WHAT IT DOES: Loads the cursor's layout for a list of items: ten rows in the window, one
 * column, two in the Japanese version.
 * HOW: Layout in this bank. Three entries of the table of menu steps hold this address too.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuItemListLayout(void)
{
    MenuHandLayoutHere(VER(0x7D2B, 0x84B2));
}

/*
 * @routine C3:7D22 MenuItemListMove
 * WHAT IT DOES: Moves the cursor in a list of items.
 * HOW: Moves, then finds the place.
 * WAITS: for the part of a line outside the picture.
 * Entry: buttons at $0B. Exit: nothing.
 */
void MenuItemListMove(void)
{
    MenuListCursorMove();
    MenuItemListPlace();
}

/*
 * @routine C3:7D25 MenuItemListPlace
 * WHAT IT DOES: Finds where the cursor is drawn in a list of items.
 * HOW: The list of places is in this bank.
 * WAITS: for the part of a line outside the picture.
 * Entry: nothing. Exit: nothing.
 */
void MenuItemListPlace(void)
{
    (void)MenuHandPlaceInList(VER(0x7D30, 0x84B7));
}

/*
 * @routine C3:7D44 MenuRareItemsLayout
 * WHAT IT DOES: Loads the cursor's layout for the rare items: two columns, ten rows.
 * HOW: Layout in this bank.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuRareItemsLayout(void)
{
    MenuHandLayoutHere(VER(0x7D53, 0x84EE));
}

/*
 * @routine C3:7D4A MenuRareItemsMove
 * WHAT IT DOES: Moves the cursor among the rare items.
 * HOW: Moves, then finds the place.
 * WAITS: for the part of a line outside the picture.
 * Entry: buttons at $0B. Exit: nothing.
 */
void MenuRareItemsMove(void)
{
    MenuHandMove();
    (void)MenuRareItemsPlace();
}

/*
 * @routine C3:7D4D MenuRareItemsPlace
 * WHAT IT DOES: Finds where the cursor is drawn among the rare items.
 * HOW: The places are counted along the rows.
 * WAITS: for the part of a line outside the picture.
 * Entry: nothing. Exit: carry as the cursor's routine leaves it.
 */
bool MenuRareItemsPlace(void)
{
    return MenuHandPlaceAcrossFirst(VER(0x7D58, 0x84F3)).c;
}

/*
 * @routine C3:7D80 MenuItemChoiceLayout
 * WHAT IT DOES: Loads the cursor's layout for the three words at the top of the item screen.
 * HOW: Layout in this bank.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuItemChoiceLayout(void)
{
    MenuHandLayoutHere(VER(0x7D98, 0x8547));
}

/*
 * @routine C3:7D86 MenuItemChoicePlace
 * WHAT IT DOES: Finds where the cursor is drawn beside "USE", "ARRANGE" and "RARE".
 * HOW: The list of places is in this bank.
 * WAITS: for the part of a line outside the picture.
 * Entry: nothing. Exit: carry as the cursor's routine leaves it.
 */
bool MenuItemChoicePlace(void)
{
    return MenuHandPlaceAcrossFirst(VER(0x7D9D, 0x854C)).c;
}

/*
 * @routine C3:7D8C MenuItemChoiceMove
 * WHAT IT DOES: Moves the cursor among the three words and keeps its place for the next time.
 * HOW: Column and row go to $0234.
 * WAITS: for the part of a line outside the picture.
 * Entry: buttons at $0B. Exit: nothing.
 */
void MenuItemChoiceMove(void)
{
    MenuHandMove();
    (void)MenuItemChoicePlace();
    wr16(menu_bag_option_place, rd16(menu_hand_column));
}

/*
 * @routine C3:81C6 MenuListCursorStays
 * WHAT IT DOES: Nothing.
 * HOW: The return that the next routine branches back to.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuListCursorStays(void)
{
}

/* Puts the cursor in a column, both on the screen and in the list. */
static void set_column(u8 column)
{
    wr8(menu_hand_column, column);
    wr8(menu_hand_list_column, column);
}

/*
 * @routine C3:81C7 MenuListCursorMove
 * WHAT IT DOES: Moves the cursor in a list that scrolls, with its sound.
 * HOW: Up, down, left and right are looked at in this order. $4D and $4E are column and row in
 * the window, $4F and $50 in the whole list, $4A is the first row shown and $5C the last that
 * can be. Past the window's edge the list scrolls by a row. Left from the first column goes to
 * the end of the row before, right from the last to the beginning of the next. A step down
 * inside the window does not end the routine, so left or right held with it count too.
 * WAITS: for the part of a line outside the picture, when the list scrolls down.
 * Entry: buttons at $0B; nothing moves while $20 counts down. Exit: nothing.
 */
void MenuListCursorMove(void)
{
    if (rd8(menu_wait_frames) != 0) {
        MenuListCursorStays();
        return;
    }
    if (rd8(menu_buttons_repeating + 1) & PAD_UP) {
        if (rd8(menu_hand_row) != 0) {
            (void)dec8(menu_hand_list_row);
            (void)dec8(menu_hand_row);
            MenuSoundHand();
            return;
        }
        if (rd8(menu_list_first_row) == 0) {
            MenuListCursorStays();
            return;
        }
        (void)dec8(menu_hand_list_row);
        MenuListScrollBack();
        MenuSoundHand();
        return;
    }
    if (rd8(menu_buttons_repeating + 1) & PAD_DOWN) {
        u8 last_row = (u8)(rd8(menu_hand_rows) - 1);

        if (last_row == rd8(menu_hand_row)) {
            u8 top = rd8(menu_list_first_row);

            if (top == rd8(menu_list_last_first_row)) {
                return;
            }
            (void)inc8(menu_hand_list_row);
            MenuListScrollOn();
            MenuSoundHand();
            return;
        }
        (void)inc8(menu_hand_list_row);
        (void)inc8(menu_hand_row);
        MenuSoundHand();
    }
    if (rd8(menu_buttons_repeating + 1) & PAD_LEFT) {
        if (rd8(menu_hand_column) != 0) {
            (void)dec8(menu_hand_column);
            (void)dec8(menu_hand_list_column);
        } else if (rd8(menu_hand_row) != 0) {
            (void)dec8(menu_hand_row);
            (void)dec8(menu_hand_list_row);
            set_column((u8)(rd8(menu_hand_columns) - 1));
        } else {
            if (rd8(menu_list_first_row) == 0) {
                MenuListCursorStays();
                return;
            }
            MenuListScrollBack();
            set_column((u8)(rd8(menu_hand_columns) - 1));
            (void)dec8(menu_hand_list_row);
        }
        MenuSoundHand();
        return;
    }
    if (rd8(menu_buttons_repeating + 1) & PAD_RIGHT) {
        u8 last_column = (u8)(rd8(menu_hand_columns) - 1);
        u8 last_row, top;

        if (last_column != rd8(menu_hand_column)) {
            (void)inc8(menu_hand_column);
            (void)inc8(menu_hand_list_column);
            MenuSoundHand();
            return;
        }
        last_row = (u8)(rd8(menu_hand_rows) - 1);
        if (last_row != rd8(menu_hand_row)) {
            set_column(0);
            (void)inc8(menu_hand_row);
            (void)inc8(menu_hand_list_row);
            MenuSoundHand();
            return;
        }
        top = rd8(menu_list_first_row);
        if (top != rd8(menu_list_last_first_row)) {
            MenuListScrollOn();
            set_column(0);
            (void)inc8(menu_hand_list_row);
            MenuSoundHand();
            return;
        }
    }
}
