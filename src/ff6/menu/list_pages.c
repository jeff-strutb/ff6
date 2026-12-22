/* The item list as the player goes through it, and turning the page of any long list. */
#include "ff6.h"

/* New button presses at $08 and $09, presses that repeat while held at $0A. */
enum { BUTTON_A = 0x80, BUTTON_B = 0x80, BUTTON_L = 0x20, BUTTON_R = 0x10 };

enum { CURSOR_REMEMBERED = 0x40 };

/*
 * A list's place: $4A the row at the top of the window, $4E the cursor's row in the window, $50 its row
 * in the whole list. $5C is the last row that can stand at the top, $5A how many rows a page
 * has, $54 how many rows the cursor can stand in.
 */

/*
 * @routine C3:1EF6 MenuItemStepEnd
 * WHAT IT DOES: The way out of the item step after a page was turned.
 * HOW: A bare return.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuItemStepEnd(void)
{
}

/*
 * @routine C3:1EF7 MenuStepItem
 * WHAT IT DOES: Menu step $08: going through the item list.
 * HOW: L and R turn pages, which ends the step for this frame; else the cursor is moved and the item
 * under it described. B goes up to the choices use, arrange and rare: the place in the
 * list is kept at $022F to $0231, and with the cursor setting on "Memory" the choice made last time
 * is taken from $0234.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuStepItem(void)
{
    clear8(menu_mode_flags, 0x10);
    wr8(menu_list_kind, 0);
    MenuAskLayer1();
    if (MenuListTurnPage()) {
        MenuItemStepEnd();
        return;
    }
    MenuItemListMove();
    (void)MenuItemDescribe();
    if (!(rd8(menu_buttons_new + 1) & BUTTON_B)) {
        MenuItemTake();
        return;
    }
    MenuSoundHandAlways();
    wr16(item_cursor_kept, rd16(menu_hand_list_column));
    wr8(item_top_kept, rd8(menu_list_first_row));
    MenuItemChoiceLayout();
    if (rd8(config_display) & CURSOR_REMEMBERED) {
        wr16(menu_hand_column, rd16(menu_bag_option_place));
    }
    MenuItemChoicesBegin();
}

/*
 * @routine C3:1F2E MenuItemChoicesBegin
 * WHAT IT DOES: Puts the cursor on the choices above the item list; step $17 comes next.
 * HOW: Places the cursor, wipes a short piece of text, and has the tile map it was in sent in the next
 * vertical blank.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuItemChoicesBegin(void)
{
    (void)MenuItemChoicePlace();
    wr8(menu_step, 0x17);
    MenuItemKindsBlank();
    MenuAskLayer3();
}

/*
 * @routine C3:1F3B MenuItemTake
 * WHAT IT DOES: With A, takes hold of the item under the cursor; step $19 comes next.
 * HOW: Its place in the list goes to $28, and a second hand stays there.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuItemTake(void)
{
    if (!(rd8(menu_buttons_new) & BUTTON_A)) {
        return;
    }
    MenuSoundChosen();
    wr8(menu_chosen_number, rd8(menu_hand_number));
    wr8(menu_step, 0x19);
    (void)MenuChosenHandStartAbove();
}

/*
 * @routine C3:1F50 MenuListToFirst
 * WHAT IT DOES: Puts the cursor on the list's first row, for turning back from the first page.
 * HOW: The page itself stays, so nothing is drawn.
 * WAITS: no.
 * Entry: nothing. Exit: true, something was done.
 */
bool MenuListToFirst(void)
{
    wr8(menu_hand_list_row, 0);
    wr8(menu_hand_row, 0);
    return true;
}

/*
 * @routine C3:1F56 MenuListToLast
 * WHAT IT DOES: Puts the cursor on the list's last row, for turning on from the last page.
 * HOW: The last row in the window, and the same counted in the list.
 * WAITS: no.
 * Entry: nothing. Exit: true, something was done.
 */
bool MenuListToLast(void)
{
    u8 row = (u8)(rd8(menu_hand_rows) - 1);

    wr8(menu_hand_row, row);
    wr8(menu_hand_list_row, (u8)(row + rd8(menu_list_first_row)));
    return true;
}

/*
 * @routine C3:1F62 MenuListPageNone
 * WHAT IT DOES: The answer that no page was turned.
 * HOW: Clears the carry.
 * WAITS: no.
 * Entry: nothing. Exit: false.
 */
bool MenuListPageNone(void)
{
    return false;
}

/* Moves one of a list's places on or back by the rows at $E0. */
static void move_on(u32 place)
{
    u8 row = rd8(place);

    wr8(place, (u8)(row + rd8(menu_scratch_byte_1)));
}

static void move_back(u32 place)
{
    u8 row = rd8(place);

    wr8(place, (u8)(row - rd8(menu_scratch_byte_1)));
}

/*
 * @routine C3:1F64 MenuListTurnPage
 * WHAT IT DOES: Turns a long list by a page: R on, L back.
 * HOW: The step is a page or what is left up to the end. The cursor keeps its row in the window. On
 * the outermost page it goes to the outermost row instead. $2A says which list it is and so
 * how it is drawn, by the table of routines. Nothing happens while a wait at $20 runs.
 * WAITS: no.
 * Entry: nothing. Exit: true if anything was done.
 */
bool MenuListTurnPage(void)
{
    u8 list;

    if (rd8(menu_wait_frames) != 0) {
        return MenuListPageNone();
    }
    if (rd8(menu_buttons_repeating) & BUTTON_R) {
        u8 last, step, page;
        u8 top = rd8(menu_list_first_row);

        if (top == rd8(menu_list_last_first_row)) {
            return MenuListToLast();
        }
        last = rd8(menu_list_last_first_row);
        step = (u8)(last - rd8(menu_list_first_row));
        page = rd8(menu_list_page_rows);
        if (step >= page) {
            step = rd8(menu_list_page_rows);
        }
        wr8(menu_scratch_byte_1, step);
        move_on(menu_list_first_row);
        move_on(menu_hand_list_row);
    } else {
        u8 step;

        if (!(rd8(menu_buttons_repeating) & BUTTON_L)) {
            return MenuListPageNone();
        }
        step = rd8(menu_list_first_row);
        if (step == 0) {
            return MenuListToFirst();
        }
        if (step >= rd8(menu_list_page_rows)) {
            step = rd8(menu_list_page_rows);
        } else {
            step = rd8(menu_list_first_row);
        }
        wr8(menu_scratch_byte_1, step);
        move_back(menu_list_first_row);
        move_back(menu_hand_list_row);
    }
    MenuSoundHand();
    list = rd8(menu_list_kind);
    MenuListDrawPageTable((u8)(list << 1));
    return true;
}

/*
 * @routine C3:1FD0 MenuListDrawItems
 * WHAT IT DOES: Draws the item list anew after its page was turned.
 * HOW: Finds the first tile map row, then writes all rows.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuListDrawItems(void)
{
    MenuItemScrollTable();
    MenuItemRows();
}

/*
 * @routine C3:1FD6 MenuListDrawMagic
 * WHAT IT DOES: Draws the list of spells anew after its page was turned.
 * HOW: Finds the first tile map row, then writes all rows.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuListDrawMagic(void)
{
    (void)MenuListScrollTable();
    MenuMagicLines();
}

/*
 * @routine C3:1FDC MenuListDrawLores
 * WHAT IT DOES: Draws the list of lores anew after its page was turned.
 * HOW: Finds the first tile map row, then writes all rows.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuListDrawLores(void)
{
    MenuLoreLines(MenuListScrollTable());
}

/*
 * @routine C3:1FE2 MenuListDrawRages
 * WHAT IT DOES: Draws the list of rages anew after its page was turned.
 * HOW: Finds the first tile map row, then writes all rows.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuListDrawRages(void)
{
    MenuRageLines(MenuListScrollTable());
}

/*
 * @routine C3:1FE8 MenuListDrawEspers
 * WHAT IT DOES: Draws the list of espers anew after its page was turned.
 * HOW: Finds the first tile map row, then writes all rows.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuListDrawEspers(void)
{
    (void)MenuEsperLines(MenuListScrollTable());
}

/*
 * @routine C3:1FEE MenuListDrawGear
 * WHAT IT DOES: Draws the list of what a member can put on anew after its page was turned.
 * HOW: Finds the first tile map row, then writes all rows.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuListDrawGear(void)
{
    MenuGearListLines();
    MenuWearListDraw();
}
