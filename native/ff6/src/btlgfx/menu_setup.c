/* menu_setup.c: this part's state at a battle's start, what is drawn once a battle, the bag's waiting changes and the
   end of a dialogue. */
#include "btlgfx/btlgfx_menus.h"
#include "btlgfx/btlgfx_targets.h"

BattleItem item_change_queue[ITEM_CHANGES];
static u8 item_change_next;             /* $64DB: the place of item_change_queue that is looked at next */
Cell name_line_cells[LABEL_CELLS];
Cell number_line_cells[LABEL_CELLS];
bool dialogue_open;
u8 cost_shown;
LineScroll layer_2_lines[SCREEN_LINES];
MenuPointer battle_menu_hand;
MenuPointer held_mark;
MenuPointer hand_mark;
s16 list_top_line;

/*
 * WHAT IT DOES: Sets all of this part's state as it is when a battle begins: nobody in line, no
 * menu, no step and no job, all cursors at their first places.
 */
void BattleGfxMenusStart(void)
{
    for (u8 member = 0; member < MEMBERS; member++) {
        menu_queue_place[member] = NOT_QUEUED;
        menu_controls_enemy[member] = false;
        menu_cursors[member] = (MenuCursors){ 0 };
    }
    open_menu_member = 0;
    menu_open = false;
    menu_close_asked = false;
    menus_forbidden = false;
    menu_open_forbidden = false;
    menu_left_how = MENU_LEFT_WITH_ORDER;
    menu_arrow_on = false;
    for (u8 i = 0; i < MENU_STEPS_WAITING; i++) {
        menu_steps[i] = MENU_STEP_NOTHING;
    }
    for (u8 i = 0; i < MENU_JOBS_WAITING; i++) {
        menu_jobs[i] = MENU_JOB_NONE;
    }

    chosen_action = 0;
    item_from_hand = false;
    two_targets_wanted = false;
    command_records_filled = 0;
    target_list_behind = BEHIND_NAMES_ITEMS;
    cost_shown = 0;

    battle_menu_hand = (MenuPointer){ 0 };
    list_bar = (ListBar){ 0 };
    held_item = (HeldItem){ 0 };
    held_mark = (MenuPointer){ 0 };
    hand_mark = (MenuPointer){ 0 };
    list_top_line = 0;

    menu_list_rows_start();
    list_ring_row = 0;
    list_scroll_frames = 0;
    for (u8 line = 0; line < LIST_SLIDE_LINES; line++) {
        list_slide[line] = 0;
    }
    window_scroll = (WindowScroll){ 0 };
    window_outline = (WindowOutline){ 0 };
    for (u16 line = 0; line < SCREEN_LINES; line++) {
        layer_2_lines[line] = (LineScroll){ 0, 0 };
    }

    slots_open = false;
    slot_reels_start();
    swordtech_bar_start();

    dialogue_open = false;
    item_change_next = 0;
    for (u8 i = 0; i < ITEM_CHANGES; i++) {
        item_change_queue[i] = (BattleItem){ .item = NOTHING };
    }
}

/*
 * @routine C1:43B6 BattleGfxRestoreSmallFont
 * WHAT IT DOES: Clears the dialogue off the screen and brings the menu's small letters back,
 * whose place the dialogue's drawn ones had taken.
 */
Flow BattleGfxRestoreSmallFont(void)
{
    enum { EMPTIES, LOADS };
    FlowStep *step = FLOW_ENTER_PLAIN();

    switch (step->at) {
    case EMPTIES:
        if (BattleGfxEmptyDialogueMap() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        step->at = LOADS;
        /* fall through */
    case LOADS:
        if (BattleGfxSendLetters(LETTERS_FONT, small_letters, SMALL_LETTERS) == FLOW_WAITS) {
            return FLOW_WAITS;
        }
    }
    return flow_done();
}

/*
 * @routine C1:43C9 BattleGfxCloseDialogue
 * WHAT IT DOES: Closes the dialogue window of a battle, if one is open: the small letters come
 * back, then the menu's steps close the window.
 */
Flow BattleGfxCloseDialogue(void)
{
    enum { BEGINS, RESTORES };
    FlowStep *step = FLOW_ENTER_PLAIN();

    switch (step->at) {
    case BEGINS:
        if (!dialogue_open) {
            return flow_done();
        }
        step->at = RESTORES;
        /* fall through */
    case RESTORES:
        if (BattleGfxRestoreSmallFont() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
    }
    menu_steps[0] = MENU_STEP_NEXT;
    menu_steps[1] = MENU_STEP_CLOSE_DIALOGUE;
    dialogue_open = false;
    return flow_done();
}

/*
 * @routine C1:4442 BattleGfxTakeItemChanges
 * WHAT IT DOES: Puts the items that wait into the battle's bag.
 * HOW: One after the other until an empty place of the ring. An item the bag has adds to its
 * count, 99 at the most; a new one takes the first free place. With no free place the rest goes
 * on waiting.
 */
void BattleGfxTakeItemChanges(void)
{
    enum { MOST = 99 };

    while (item_change_queue[item_change_next].item != NOTHING) {
        BattleItem *change = &item_change_queue[item_change_next];
        BattleItem *place = BattleGfxFindItem(change->item);

        if (place != NULL) {
            u16 count = (u16)(place->count + change->count);

            place->count = count > MOST ? MOST : (u8)count;
        } else {
            place = BattleGfxFindEmptyItemPlace();
            if (place == NULL) {
                return;
            }
            *place = *change;
        }
        change->item = NOTHING;
        item_change_next = (u8)((item_change_next + 1) % ITEM_CHANGES);
    }
}

/* A cell of the sprites' tiles, as the maps of the windows show them. */
static Cell sprite_tile_cell(Cell cell)
{
    cell.tile = (u16)(cell.tile + TILES_SPRITES);
    return cell;
}

/*
 * @routine C1:4968 BattleGfxDrawSlotAndLabels
 * WHAT IT DOES: Draws, at the start of a battle, what never changes: the labels beside the magic
 * list and the headings of the two hands. The reels are drawn while they are seen
 * (menu_slot_reels.c).
 * HOW: Each label is a line of seven cells with an empty one below it. The first two are kept for
 * the name and the number that are written over them; in Japanese the number stands
 * on a blank line instead.
 */
void BattleGfxDrawSlotAndLabels(void)
{
    enum { COLUMN = 0, ROW = WINDOW_ROWS + 21, LABEL_COLUMN = 23, BLANK_TILE = 0xEE };
    const int ROWS = 2 * LABEL_ROWS;
    enum { HEADING_COLUMN = 32, HEADING_ROW = WINDOW_ROWS + 16 };
    const Cell blank = sprite_tile_cell((Cell){ .tile = BLANK_TILE });

    battle_map_fill(&battle_map_1, COLUMN, ROW, SCREEN_COLUMNS, ROWS, blank);
    for (u8 label = 0; label < LABEL_ROWS; label++) {
        Cell cells[LABEL_CELLS];

        for (u8 i = 0; i < LABEL_CELLS; i++) {
            cells[i] = sprite_tile_cell(label_cells[label][i]);
        }
        battle_map_put(&battle_map_1, COLUMN + LABEL_COLUMN, (u8)(ROW + 2 * label), LABEL_CELLS, 1, cells);
    }
    for (u8 i = 0; i < LABEL_CELLS; i++) {
        name_line_cells[i] = sprite_tile_cell(label_cells[0][i]);
        number_line_cells[i] = VER(sprite_tile_cell(label_cells[1][i]), blank);
    }

    BattleGfxClearListRow();
    BattleGfxDrawHandsHeading(&list_row.cells[0][0]);
    battle_map_put(&battle_map_3, HEADING_COLUMN, HEADING_ROW, LIST_ROW_CELLS, LIST_ROW_LETTER_LINES,
                   &list_row.cells[0][0]);
}
