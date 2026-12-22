/* The window with the things a member can put on: its rows, its cursor, its scroll bar. */
#include "ff6.h"

enum { ROWS_SHOWN = 9, EMPTY = 0xFF };

/*
 * @routine C3:9AD3 MenuWearListCursor
 * WHAT IT DOES: Moves the hand in the list of things to wear.
 * HOW: Up to nine things stand still. A longer list scrolls: list kind 5 at $2A is the one for
 * turning its pages, and if no page was turned the hand moves a row.
 * WAITS: for the part of a line outside the picture, if a page is turned.
 * Entry: the list's length at $9D89. Exit: nothing.
 */
void MenuWearListCursor(void)
{
    enum { LIST_THINGS_TO_WEAR = 5 };

    if (rd8(menu_list_entries) < ROWS_SHOWN + 1) {
        MenuGearListShortHandMove();
        return;
    }
    wr8(menu_list_kind, LIST_THINGS_TO_WEAR);
    if (!MenuListTurnPage()) {
        MenuGearListLongHandMove();
    }
}

/*
 * @routine C3:9AEB MenuWearListOpen
 * WHAT IT DOES: Puts the hand on the list of things to wear, and leaves a second hand on the slot.
 * HOW: With up to nine things the hand's rows are as many as the things. With more, a scroll bar
 * is started as well. Nothing is done for an empty list.
 * WAITS: no.
 * Entry: the list's length at $9D89. Exit: nothing.
 */
void MenuWearListOpen(void)
{
    u8 count = rd8(menu_list_entries);

    if (count == 0) {
        return;
    }
    MenuSlotHandStart();
    if (count >= ROWS_SHOWN + 1) {
        MenuWearListOpenLong();
        return;
    }
    wr8(menu_list_first_row, 0);
    MenuGearListShortHandLayout();
    wr8(menu_hand_rows, rd8(menu_list_entries));
    MenuGearListShortHandPlace();
}

/*
 * @routine C3:9B0D MenuWearListOpenLong
 * WHAT IT DOES: Sets up the list of things to wear when it is longer than its window: the scroll
 * bar, the hand, and how far it can go.
 * HOW: The bar begins at line $60, and moves $6000 divided by the rows that are out of sight, in
 * 256ths of a line, for each row.
 * WAITS: no; the divider has the time it needs.
 * Entry: the list's length at $9D89, 10 or more. Exit: nothing.
 */
void MenuWearListOpenLong(void)
{
    u16 bar, step;
    u8 count;

    wr8(menu_list_first_row, 0);
    bar = MenuListArrowStartMiddle();
    wr16(menu_task_bar_begin + bar, 0x0060);
    wr16(WRDIVL, 0x6000);
    count = rd8(menu_list_entries);
    wr8(WRDIVB, (u8)(count - ROWS_SHOWN));
    step = rd16(RDDIVL);
    wr16(menu_task_bar_step + bar, step);
    wr16(menu_hand_list_column, rd16(zero_word));
    MenuGearListLongHandLayout();
    MenuGearListLongHandPlace();
    count = rd8(menu_list_entries);
    wr8(menu_list_last_first_row, (u8)(count - ROWS_SHOWN));
    wr8(menu_list_page_rows, ROWS_SHOWN);
    wr8(menu_list_columns, 1);
}

/*
 * @routine C3:9C87 MenuNewFiguresWipe
 * WHAT IT DOES: Wipes the column with the figures the item under the hand would give.
 * HOW: Three tiles in each of nine lines, two lines apart, from $7CBF. The first line gets tile 0;
 * the others get their own offset in the map, $80, $100 and so on, since the original's loop goes
 * back past the clearing of A. Those words name other tiles than 0.
 * WAITS: no.
 * Entry: nothing. Exit: false.
 */
bool MenuNewFiguresWipe(void)
{
    enum { TWO_LINES = 0x80, LINES = 9 };
    u16 line;

    for (line = 0; line != LINES * TWO_LINES; line = (u16)(line + TWO_LINES)) {
        wr16(menu_new_figures_map + line, line);
        wr16(menu_new_figures_map + line + 2, line);
        wr16(menu_new_figures_map + line + 4, line);
    }
    return false;
}

/*
 * @routine C3:9CAC MenuWearListDraw
 * WHAT IT DOES: Draws the window's nine rows of the list of things to wear.
 * HOW: The first thing shown and the map line it goes to come from the list's top row; the lines
 * go round at 32. The word at $9BD0 in the scroll table is cleared to bring the list into view.
 * If the list is empty nothing is drawn and the step at $27, the one the hand came from, is next.
 * WAITS: for the part of a line outside the picture, where the multiplier may be used.
 * Entry: the list's length at $9D89. Exit: nothing.
 */
void MenuWearListDraw(void)
{
    u8 rows;

    if (rd8(menu_list_entries) == 0) {
        wr8(menu_step, rd8(menu_step_next));
        return;
    }
    MenuListFirstRow();
    rows = rd8(menu_list_entries);
    if (rows >= ROWS_SHOWN) {
        rows = ROWS_SHOWN;
    }
    do {
        MenuWearListRow();
        (void)inc8(menu_scratch_entry);
        wr8(menu_scratch_row, (rd8(menu_scratch_row) + 2) & 0x1F);
        rows--;
    } while (rows != 0);
    wr16(menu_line_scroll_table + 7, 0);
}

/*
 * @routine C3:9CE2 MenuWearListRow
 * WHAT IT DOES: Draws one row of the list of things to wear.
 * HOW: The name is plain ($20) if the item may go in the chosen slot, else in the colour $28. It is
 * built at $9E89 with its place in front, and written. The Japanese version also writes how many
 * of it the bag has.
 * WAITS: for the part of a line outside the picture, where the multiplier may be used.
 * Entry: the item's number in the list at $E5, the map line at $E6. Exit: nothing.
 */
void MenuWearListRow(void)
{
    u16 slot = MenuEquipSlotPlace();
    bool may = MenuEquipMayTake(rd8(menu_scratch_entry), slot);
    u16 place;

    wr8(menu_text_attribute, may ? 0x20 : 0x28);
#if JP
    {
        u16 number = rd8(menu_scratch_entry);
        u16 bag_place = rd8(menu_counted_list + number);

        MenuNumberByte(rd8(bag_counts + bag_place));
        place = MenuMapPlace((u8)(rd8(menu_scratch_row) + 1), 0x000C);
        MenuDigitsLastTwoOfThree(place);
        place = MenuMapPlace(rd8(menu_scratch_row), 0x0002);
    }
#else
    place = MenuMapPlace((u8)(rd8(menu_scratch_row) + 1), 0x0002);
#endif
    wr16(menu_built_text, place);
    (void)MenuBuiltText(MenuWearListName(rd8(menu_scratch_entry)));
}

/*
 * @routine C3:9D11 MenuWearListName
 * WHAT IT DOES: Copies the name of an item of the list to the text that is built at $9E8B.
 * HOW: Names have 13 letters in the US version and 9 in the Japanese, where the sign $CF follows;
 * a 0 ends the text. For no item there are 13 or 12 blanks. The screen's multiplier finds the name.
 * WAITS: for the part of a line outside the picture, where the multiplier may be used.
 * Entry: Y is the item's number in the list. Exit: true if there was no item.
 */
bool MenuWearListName(u16 y)
{
    enum { NAME_LETTERS = VER(13, 9), BLANKS = VER(13, 12), OUTSIDE_PICTURE = 0x40 };
    u16 place, letter, left;
    u8 item;

    wr16(WMADDL, PTR(menu_built_text + 2));
    while (!(rd8(HVBJOY) & OUTSIDE_PICTURE)) {
    }
    place = rd8(menu_counted_list + y);
    item = rd8(bag_items + place);
    if (item == EMPTY) {
        for (left = BLANKS; left != 0; left--) {
            wr8(WMDATA, 0xFF);
        }
        wr8(WMDATA, 0);
        return true;
    }
    wr8(M7A, item);
    wr8(M7A, 0);
    wr8(M7B, NAME_LETTERS);
    wr8(M7B, NAME_LETTERS);
    letter = rd16(MPYL);
    for (left = NAME_LETTERS; left != 0; left--) {
        wr8(WMDATA, rd8(item_names + letter));
        letter++;
    }
#if JP
    wr8(WMDATA, 0xCF);
#endif
    wr8(WMDATA, 0);
    return false;
}

/*
 * @routine C3:9DC4 MenuSlotHandStart
 * WHAT IT DOES: Starts the task that leaves a hand on the chosen slot while the list has the other.
 * HOW: A task of group 2, placed where the hand now stands.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuSlotHandStart(void)
{
    u16 task = MenuTaskStart(2, at_MenuSlotHandTask).x;

    wr16(menu_task_across + task, rd16(menu_hand_place_x));
    wr16(menu_task_down + task, rd16(menu_hand_place_y));
}

/*
 * @routine C3:9DDD MenuSlotHandTask
 * WHAT IT DOES: Task: the hand left on the chosen slot.
 * HOW: Jump table of two states.
 * WAITS: no.
 * Entry: A is twice the state. Exit: false ends the task.
 */
bool MenuSlotHandTask(u16 a)
{
    return MenuSlotHandStateTable(a);
}

/*
 * @routine C3:9DE5 MenuSlotHandBegin
 * WHAT IT DOES: First state of the hand on the slot: sets its pictures and draws it.
 * HOW: Bit 0 of $46 is set to say it is wanted; the task's state goes on by one.
 * WAITS: no.
 * Entry: the task at $2D. Exit: as the second state.
 */
bool MenuSlotHandBegin(void)
{
    u16 task = rd16(menu_task_slot);

    set8(menu_hands_shown, 0x01);
    wr16(menu_task_animation + task, VER(0x088D, 0x0912));
    wr8(menu_task_animation_bank + task, 0xC3);
    MenuPicturesBegin(task);
    (void)inc8(menu_task_state + task);
    return MenuSlotHandDraw();
}

/*
 * @routine C3:9E00 MenuSlotHandDraw
 * WHAT IT DOES: Second state of the hand on the slot: draws it as long as it is wanted.
 * HOW: Bit 0 of $46; once it is clear the task ends.
 * WAITS: no.
 * Entry: the task at $2D. Exit: false ends the task, true keeps it.
 */
bool MenuSlotHandDraw(void)
{
    if (!(rd8(menu_hands_shown) & 0x01)) {
        return false;
    }
    (void)rd16(menu_task_slot);
    MenuTaskDraw();
    return true;
}
