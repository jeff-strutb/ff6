/*
 * menu_list_rows.c: the lists a battle menu shows: items, spells, lores, rages, dances and the rest. Before a list's
 * window opens its four rows are drawn and sent, one a frame.
 */
#include "btlgfx/btlgfx_menus.h"
#include "btlgfx/btlgfx_enemies.h"
#include "btlgfx/btlgfx_windows.h"

ListRow list_row;
PickedItem picked_items[BAG_PLACES];

enum { LIST_LINES_SEEN = 4 };

/* The list being put together. */
static struct {
    bool begun;                         /* $7BA5: its rows are being drawn */
    u8 rows_done;
    u8 line;                            /* $7BA6: the line of the list that is next */
} opening;

/* The items being picked out of the bag, a part of it in each frame. */
enum { PICK_PARTS = 4, PLACES_IN_PART = BAG_PLACES / PICK_PARTS };
static struct {
    u8 parts_done;                      /* $7B9E */
    u16 count;                          /* $7BA1: picked so far */
} picking;

/* No list is being put together: a battle's start. */
void menu_list_rows_start(void)
{
    opening.begun = false;
    picking.parts_done = 0;
    picking.count = 0;
    list_row.send = false;
    BattleGfxClearListRow();
    for (u16 place = 0; place < BAG_PLACES; place++) {
        picked_items[place] = (PickedItem){ .item = NOTHING };
    }
}

/*
 * @routine C1:5A14 BattleGfxClearListRow
 * WHAT IT DOES: Empties the row of a list that is written next.
 */
void BattleGfxClearListRow(void)
{
    enum { BLANK = LETTERS_FONT + 0xFF };

    for (u8 line = 0; line < LIST_ROW_LETTER_LINES; line++) {
        for (u8 column = 0; column < LIST_ROW_CELLS; column++) {
            list_row.cells[line][column] = (Cell){ .tile = BLANK };
        }
    }
}

/* Asks the frame's work to put list_row into battle_map_3 at this place. */
void list_row_send(u8 column, u8 row)
{
    list_row.column = column;
    list_row.row = row;
    list_row.send = true;
}

/*
 * @routine C1:5D96 BattleGfxSendListRow
 * WHAT IT DOES: Shows the finished row of a list, if one is waiting, and the reels, and then this
 * frame's share of the party window, which is left out while the picture shakes sideways.
 */
void BattleGfxSendListRow(void)
{
    if (list_row.send) {
        battle_map_put(&battle_map_3, list_row.column, list_row.row, LIST_ROW_CELLS, LIST_ROW_LETTER_LINES,
                       &list_row.cells[0][0]);
        list_row.send = false;
    }
    slot_reels_show();
    if (screen_shake != SHAKE_ACROSS) {
        BattleGfxSendPartyWindow();
    }
}

/*
 * @routine C1:5726 BattleGfxListRowDone
 * WHAT IT DOES: Has the row just drawn sent and counts it. True after the fourth.
 */
static bool BattleGfxListRowDone(void)
{
    BattleGfxSendRingRow(opening.rows_done);
    opening.line++;
    opening.rows_done++;
    opening.begun = opening.rows_done < LIST_LINES_SEEN;
    return !opening.begun;
}

/* A row of a list, from the line `top` on, with `step` as the menu's step until all four are done; then the main
   program opens the window, and the list's own steps follow. True then. `draw` is NULL for empty rows. */
static bool open_list(BattleMenuStep step, u8 top, ListDrawer *draw, MenuJob job, StepsThen then)
{
    menu_steps[0] = (u8)step;
    if (!opening.begun) {
        BattleGfxClearListRow();
        opening.begun = true;
        opening.rows_done = 0;
        opening.line = top;
        list_scroll_frames = 0;         /* a slide that was broken off does not go on in this list */
    }
    if (draw != NULL) {
        draw(opening.line);
    }
    if (!BattleGfxListRowDone()) {
        return false;
    }
    menu_job_then(job, then);
    return true;
}

/*
 * @routine C1:5766 BattleGfxListItems
 * WHAT IT DOES: The command Item: draws the rows of the item list and has its window opened.
 */
void BattleGfxListItems(void)
{
    held_item.held = false;
    held_item.shows_pairs = false;
    open_list(MENU_STEP_LIST_ITEMS, menu_cursors[open_menu_member].items.top, BattleGfxDrawItemRow, MENU_JOB_OPEN_ITEMS,
              THEN_ITEMS);
}

/*
 * @routine C1:579D BattleGfxListSpells
 * WHAT IT DOES: The command Magic: draws the rows of the spell list and has its window opened.
 * What the spell under the cursor costs is shown from the first row on.
 */
void BattleGfxListSpells(void)
{
    if (!opening.begun) {
        cost_shown = BattleGfxPlaceOfSpell()->cost;
    }
    open_list(MENU_STEP_LIST_SPELLS, menu_cursors[open_menu_member].spells.top, BattleGfxDrawSpellRow,
              MENU_JOB_OPEN_SPELLS, THEN_SPELLS);
}

/*
 * @routine C1:57EB BattleGfxPickItems
 * @routine C1:5833 BattleGfxPickTools
 * @routine C1:5837 BattleGfxPickThrown
 * @routine C1:5839 BattleGfxPickItemsFirst
 * @routine C1:584D BattleGfxPickItemsSecond
 * @routine C1:5853 BattleGfxPickItemsThird
 * @routine C1:5859 BattleGfxPickItemsLast
 * WHAT IT DOES: Picks the items that can be thrown, or used as tools, out of the bag, a quarter of
 * it in each frame, and marks the rest of the picked out list as empty after the last.
 */
static void BattleGfxPickItems(u8 flag)
{
    u16 first = (u16)(picking.parts_done * PLACES_IN_PART);

    if (picking.parts_done == 0) {
        picking.count = 0;
    }
    for (u16 place = first; place < first + PLACES_IN_PART; place++) {
        const BattleItem *item = &battle_items[place];

        if (item->flags & flag) {
            picked_items[picking.count] = (PickedItem){ .item = item->item, .count = item->count, .aim = item->aim };
            picking.count++;
        }
    }
    picking.parts_done++;
    if (picking.parts_done == PICK_PARTS) {
        for (u16 place = picking.count; place < BAG_PLACES; place++) {
            picked_items[place] = (PickedItem){ .item = NOTHING };
        }
    }
}

/*
 * @routine C1:5872 BattleGfxListThrow
 * @routine C1:587F BattleGfxListThrowRows
 * WHAT IT DOES: The command Throw: gathers what can be thrown, then draws the rows of it and has
 * the window opened. The US version shows one thing and its kind in a row, the Japanese one two.
 */
void BattleGfxListThrow(void)
{
    menu_steps[0] = MENU_STEP_LIST_THROW;
    if (picking.parts_done < PICK_PARTS) {
        BattleGfxPickItems(BATTLE_ITEM_THROWN);
        return;
    }
    if (open_list(MENU_STEP_LIST_THROW, menu_cursors[open_menu_member].throwing.top, BattleGfxDrawThrowRow,
                  MENU_JOB_OPEN_THROW, THEN_THROW)) {
        picking.parts_done = 0;
    }
}

/*
 * @routine C1:58AE BattleGfxListTools
 * @routine C1:58BB BattleGfxListToolsRows
 * WHAT IT DOES: The command Tools: the same with the tools, two to a row.
 */
void BattleGfxListTools(void)
{
    menu_steps[0] = MENU_STEP_LIST_TOOLS;
    if (picking.parts_done < PICK_PARTS) {
        BattleGfxPickItems(BATTLE_ITEM_TOOL);
        return;
    }
    if (open_list(MENU_STEP_LIST_TOOLS, menu_cursors[open_menu_member].tools.top, BattleGfxDrawToolPairRow,
                  MENU_JOB_OPEN_TOOLS, THEN_TOOLS)) {
        picking.parts_done = 0;
    }
}

/*
 * @routine C1:58EA BattleGfxListLore
 * WHAT IT DOES: The command Lore: draws the rows of the list of lores and has its window opened.
 * What the lore under the cursor costs is shown from the first row on.
 */
void BattleGfxListLore(void)
{
    if (!opening.begun) {
        cost_shown = BattleGfxPlaceOfLore()->cost;
    }
    open_list(MENU_STEP_LIST_LORES, menu_cursors[open_menu_member].lores.top, BattleGfxDrawLoreRow, MENU_JOB_OPEN_LORES,
              THEN_LORES);
}

/*
 * @routine C1:5924 BattleGfxListRage
 * WHAT IT DOES: The command Rage: draws the rows of the list of rages and has its window opened.
 */
void BattleGfxListRage(void)
{
    open_list(MENU_STEP_LIST_RAGES, menu_cursors[open_menu_member].rages.top, BattleGfxDrawRageRow, MENU_JOB_OPEN_RAGES,
              THEN_RAGES);
}

/*
 * @routine C1:5955 BattleGfxListDance
 * WHAT IT DOES: The command Dance: draws the four rows of dances and has the window opened.
 */
void BattleGfxListDance(void)
{
    open_list(MENU_STEP_LIST_DANCES, 0, BattleGfxDrawDanceRow, MENU_JOB_OPEN_DANCES, THEN_DANCES);
}

/*
 * @routine C1:5980 BattleGfxListMagitek
 * WHAT IT DOES: The command of a member in Magitek armour: draws the four rows of its attacks and
 * has the window opened.
 */
void BattleGfxListMagitek(void)
{
    open_list(MENU_STEP_LIST_MAGITEK, 0, BattleGfxDrawMagitekRow, MENU_JOB_OPEN_MAGITEK, THEN_MAGITEK);
}

/*
 * WHAT IT DOES: The command Blitz for whoever plays by touch: draws the four rows of the known ones and has the window
 * opened, the one of the Magitek attacks.
 */
void BattleGfxListBlitzes(void)
{
    blitz_cursor = (ListCursor){ 0 };
    if (open_list(MENU_STEP_LIST_BLITZES, 0, BattleGfxDrawBlitzRow, MENU_JOB_OPEN_MAGITEK, THEN_MAGITEK)) {
        menu_steps[0] = MENU_STEP_WAIT_JOBS;
        menu_steps[1] = MENU_STEP_BLITZES;
    }
}

/*
 * @routine C1:59AB BattleGfxListSlots
 * WHAT IT DOES: The command Slot: sends four empty rows and has the slot machine's window opened
 * over them, its colours still black.
 */
void BattleGfxListSlots(void)
{
    BattleGfxBlackGreys();
    open_list(MENU_STEP_LIST_SLOTS, 0, NULL, MENU_JOB_OPEN_SLOTS, THEN_SLOTS);
}
