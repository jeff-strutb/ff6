/* equip_list_window.c: the window with the things a member can put on: its rows, its hand, the mark beside it. */
#include "data/btlgfx_targets_tables.h"
#include "data/menu_gear_tables.h"
#include "menu/menu_gear.h"
#include "menu/menu_items.h"

/*
 * @routine C3:9AD3 MenuWearListCursor
 * WHAT IT DOES: Moves the hand in the list of things to wear. Up to nine things stand still; a longer list scrolls, and
 * its pages can be turned.
 */
void MenuWearListCursor(void)
{
    if (menu_gear_list.count <= GEAR_ROWS) {
        MenuGearListShortHandMove();
        return;
    }
    menu_list.kind = LIST_GEAR;
    if (!MenuListTurnPage()) {
        MenuGearListLongHandMove();
    }
}

/*
 * @routine C3:9E00 MenuSlotHandDraw
 * WHAT IT DOES: Draws the hand on the slot as long as it is wanted.
 */
static bool MenuSlotHandDraw(MenuTask *task)
{
    if (!(menu_hands_shown & HAND_CHOSEN)) {
        return false;
    }
    MenuTaskDraw(task);
    return true;
}

/*
 * @routine C3:9DDD MenuSlotHandTask
 * @routine C3:9DE5 MenuSlotHandBegin
 * WHAT IT DOES: Task: the hand left on the chosen slot.
 */
static bool MenuSlotHandTask(MenuTask *task)
{
    if (task->state == 0) {
        menu_hands_shown |= HAND_CHOSEN;
        task->pictures = &menu_core_pictures;
        task->list = PICTURES_HAND;
        task->with_layer = false;
        task->turned = false;
        MenuPicturesBegin(task);
        task->state++;
    }
    return MenuSlotHandDraw(task);
}

/*
 * @routine C3:9DC4 MenuSlotHandStart
 * WHAT IT DOES: Leaves a hand on the chosen slot while the list has the other.
 */
static void MenuSlotHandStart(void)
{
    MenuTask *task = MenuTaskStart(TASKS_FIGURES, MenuSlotHandTask);

    menu_task_place(task, menu_hand.x, menu_hand.y);
}

/*
 * @routine C3:9B0D MenuWearListOpenLong
 * WHAT IT DOES: Sets up the list of things to wear when it is longer than its window: the mark beside it, the hand, and
 * how far it can go.
 */
static void MenuWearListOpenLong(void)
{
    enum { MARK_FROM = 0x60, MARK_WAY = 0x6000 };       /* from line 0x60 on, 0x60 lines down, in 256ths */
    MenuTask *mark = MenuListArrowStartMiddle();
    u8 out_of_sight = (u8)(menu_gear_list.count - GEAR_ROWS);

    menu_list.first_row = 0;
    mark->own.bar.begin = MARK_FROM;
    mark->own.bar.step = (u16)(MARK_WAY / out_of_sight);
    menu_hand.list_column = 0;
    menu_hand.list_row = 0;
    MenuGearListHandLayout();
    MenuGearListLongHandPlace();
    menu_list.last_first_row = out_of_sight;
    menu_list.page_rows = GEAR_ROWS;
    menu_list.columns = 1;
}

/*
 * @routine C3:9AEB MenuWearListOpen
 * WHAT IT DOES: Puts the hand on the list of things to wear, and leaves a second hand on the slot. Nothing is done for
 * an empty list.
 */
void MenuWearListOpen(void)
{
    if (menu_gear_list.count == 0) {
        return;
    }
    MenuSlotHandStart();
    if (menu_gear_list.count > GEAR_ROWS) {
        MenuWearListOpenLong();
        return;
    }
    menu_list.first_row = 0;
    MenuGearListHandLayout();
    menu_hand.rows = (u8)menu_gear_list.count;
    MenuGearListShortHandPlace();
}

/*
 * @routine C3:9C87 MenuNewFiguresWipe
 * WHAT IT DOES: Wipes the column with the figures the item under the hand would give.
 */
void MenuNewFiguresWipe(void)
{
    enum { COLUMN = 27, ROW = 17, LINES = 9, CELLS = 3 };

    for (unsigned line = 0; line < LINES; line++) {
        map_fill(&menu_maps[LAYER_3], COLUMN, ROW + 2 * line, CELLS, 1, (Cell){ .tile = 0 });
    }
}

/*
 * @routine C3:9D11 MenuWearListName
 * WHAT IT DOES: Puts the name of an item of the list together; the Japanese version has a colon behind it.
 */
static void MenuWearListName(BuiltText *text, u16 item)
{
    enum { COLON = 0xCF };
    const int ITEM_LETTERS = VER(13, 9);

    text->length = 0;
    MenuBuildName(text, item_names[item], ITEM_LETTERS);
    if (JP) {
        MenuBuildLetter(text, COLON);
    }
}

/*
 * @routine C3:9CE2 MenuWearListRow
 * WHAT IT DOES: Draws one row of the list of things to wear, grey if the item may not go in the chosen slot. The
 * Japanese version also writes how many of it the bag has.
 */
void MenuWearListRow(u16 entry, u8 row)
{
    enum { NAME_COLUMN = 2, COUNT_COLUMN = 12, COUNT_DIGITS = 2 };
    u8 colour = MenuEquipMayTake(entry, menu_row_kept) ? LETTERS_WHITE : LETTERS_1_GREY;
    BuiltText name;

    if (JP) {
        MenuNumber(MENU_PLACE(LAYER_1, COUNT_COLUMN, (u8)(row + 1)), game.bag_counts[menu_gear_list.places[entry]],
                   COUNT_DIGITS, colour);
    }
    MenuWearListName(&name, menu_gear_list_item(entry));
    MenuBuiltText(MENU_PLACE(LAYER_1, NAME_COLUMN, VER((u8)(row + 1), row)), name.letters, colour);
}

/*
 * @routine C3:9CAC MenuWearListDraw
 * WHAT IT DOES: Draws the window's nine rows of the list of things to wear and brings it into view. If the list is
 * empty nothing is drawn and the step the hand came from is next.
 */
void MenuWearListDraw(void)
{
    enum { MAP_ROWS = 32 };
    MenuListRow at;
    u16 rows = menu_gear_list.count;

    if (rows == 0) {
        menu_step = menu_step_next;
        return;
    }
    if (rows > GEAR_ROWS) {
        rows = GEAR_ROWS;
    }
    at = MenuListFirstRow();
    for (; rows != 0; rows--) {
        MenuWearListRow(at.entry, at.row);
        at.entry++;
        at.row = (u8)((at.row + 2) % MAP_ROWS);
    }
    MenuGearListShow(true);
}
