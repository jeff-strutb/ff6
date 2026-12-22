/* Menu steps that build a screen while the picture is off, and then let it fade in. */
#include "ff6.h"

/*
 * $26 is the step the menu is at and $27 the one that follows a fade. Nearly every routine here
 * ends by asking for a fade in, or for the saved games' own one, and then for the screen's step.
 */
enum { STEP_FADE_IN = 0x01, STEP_SAVED_FADE_IN = 0x52 };

enum { CURSOR_REMEMBERED = 0x40 };

/* Leaves the picture to fade in, and the menu to go on to `next`. */
static void fade_in_to(u8 next)
{
    wr8(menu_step, STEP_FADE_IN);
    wr8(menu_step_next, next);
    MenuScreenOn();
}

/* The same, written the other way round. */
static void set_next_and_fade_in(u8 next, u8 fade)
{
    wr8(menu_step_next, next);
    wr8(menu_step, fade);
    MenuScreenOn();
}

/*
 * @routine C3:1A8A MenuStepMainOpen
 * WHAT IT DOES: Menu step $04: opens the main menu.
 * HOW: Turns the screen off, takes the party in, draws the menu, starts the tasks of the menu's
 * cursor and of the pointing hand, sets up two table channels, and asks for a fade in to step $05.
 * WAITS: for a vertical blank, at the end.
 * Entry: nothing. Exit: nothing.
 */
void MenuStepMainOpen(void)
{
    MenuScreenOff();
    MenuPartyReady();
    MenuAskAlsoReset();
    MenuConfigMaskOff();
    set8(menu_table_channels, 0x04);
    MenuAskAlsoReset();
    MenuClearScroll();
    wr8(BG1SC, 0x03);
    wr8(BG3SC, 0x43);
    clear8(menu_table_channels, 0xC0);
    wr8(menu_hands_shown, 0x02);
    MenuMainDraw();
    (void)MenuTaskStart(0, at_MenuMainHandTask);
    (void)MenuHandTaskStart();
    (void)MenuMainWindowEffect();
    wr16(menu_layer1_down, 2);
    MenuMainLineSpacing();
    set_next_and_fade_in(0x05, STEP_FADE_IN);
}

/*
 * @routine C3:1AD6 MenuStepItemOpen
 * WHAT IT DOES: Menu step $07: opens the item screen.
 * HOW: The shared beginning, the cursor where it was left if the player wants that, and the
 * shared end.
 * WAITS: for a vertical blank, at the end.
 * Entry: nothing. Exit: nothing.
 */
void MenuStepItemOpen(void)
{
    MenuItemListReady();
    MenuItemListDraw();
    (void)MenuItemListTasks();
    MenuItemListFinish();
}

/*
 * @routine C3:1AE2 MenuItemListReady
 * WHAT IT DOES: Begins an item list: screen off, scrolling at 0, the list's size known, its cursor data
 * taken in.
 * HOW: $5C is the last row that can stand at the top, $5A how many rows the window shows and $5B how
 * many columns there are: one in the US version, two in the Japanese.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuItemListReady(void)
{
    MenuScreenOff();
    (void)MenuDescriptionReady();
    MenuClearScroll();
    wr8(menu_list_first_row, 0);
    wr8(menu_list_map_row, 0);
    wr8(menu_list_last_first_row, VER(0xF5, 0x76));
    wr8(menu_list_page_rows, 10);
    wr8(menu_list_columns, VER(1, 2));
    MenuItemListLayout();
}

/*
 * @routine C3:1AFE MenuItemListDraw
 * WHAT IT DOES: Puts the cursor on the item list and draws it.
 * HOW: With the cursor setting on "Memory" the place it had last time is taken first.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuItemListDraw(void)
{
    if (rd8(config_display) & CURSOR_REMEMBERED) {
        MenuHandRecallShared();
    }
    MenuItemListPlace();
    MenuItemScreenDraw();
}

/*
 * @routine C3:1B0E MenuItemListTasks
 * WHAT IT DOES: Starts the item list's cursor and scroll bar and asks for a fade in.
 * HOW: The scroll bar's task gets how far it moves for a row, in 256ths of a line, and where it
 * begins on the screen.
 * WAITS: no.
 * Entry: nothing. Exit: carry as the scroll bar's task leaves it.
 */
bool MenuItemListTasks(void)
{
    struct r_x16_c bar;

    (void)MenuItemListEffects();
    (void)MenuHandTaskStart();
    bar = MenuListArrowStart();
    wr16(menu_task_bar_step + bar.x, VER(0x0070, 0x00EA));
    wr16(menu_task_bar_begin + bar.x, 0x0058);
    wr8(menu_step, STEP_FADE_IN);
    return bar.c;
}

/*
 * @routine C3:1B2E MenuItemListFinish
 * WHAT IT DOES: Has the item list's own step, $08, follow the fade in.
 * HOW: Sets $27 and lets the picture come on.
 * WAITS: for a vertical blank.
 * Entry: nothing. Exit: nothing.
 */
void MenuItemListFinish(void)
{
    wr8(menu_step_next, 0x08);
    MenuScreenOn();
}

/*
 * @routine C3:1B35 MenuStepItemReopen
 * WHAT IT DOES: Menu step $77: opens the item screen again with the cursor where it stood before.
 * HOW: Column and row were kept at $8E and $8F and the list's top row at $90; the row on the
 * screen is the one in the list less the top one.
 * WAITS: for a vertical blank, at the end.
 * Entry: nothing. Exit: nothing.
 */
void MenuStepItemReopen(void)
{
    u8 row, top;

    MenuItemListReady();
    wr8(menu_hand_column, rd8(menu_list_place_kept));
    wr16(menu_hand_list_column, rd16(menu_list_place_kept));
    wr8(menu_list_first_row, rd8(menu_list_first_row_kept));
    wr8(menu_scratch_byte_1, rd8(menu_list_first_row));
    row = rd8(menu_hand_list_row);
    top = rd8(menu_scratch_byte_1);
    wr8(menu_hand_row, (u8)(row - top));
    MenuItemListPlace();
    MenuItemScreenDraw();
    (void)MenuItemListTasks();
    MenuItemListFinish();
}

/*
 * @routine C3:1B5B MenuStepSkillsOpen
 * WHAT IT DOES: Menu step $09: opens the skills screen of the chosen member.
 * HOW: Has the member's equipment worked out anew, draws the screen, puts the cursor where it was if the
 * player wants that, and asks for a fade in to step $0A.
 * WAITS: for a vertical blank, at the end.
 * Entry: the member's place in the party at $28. Exit: nothing.
 */
void MenuStepSkillsOpen(void)
{
    u16 place;

    MenuScreenOff();
    place = rd8(menu_chosen_number);
    BattleDoorEquipmentStats(rd8(DP(menu_party_members, place)));
    MenuPartyReady();
    MenuWindowMaskStop();
    wr8(menu_list_first_row, 0);
    wr8(menu_list_map_row, 0);
    MenuSkillsLineTables();
    MenuSkillsDraw();
    MenuSkillsHandLayout();
    if (rd8(config_display) & CURSOR_REMEMBERED) {
        MenuHandRecallMember();
    }
    MenuSkillsHandPlace();
    (void)MenuHandTaskStart();
    (void)MenuDescriptionReady();
    fade_in_to(0x0A);
}

/*
 * @routine C3:1B99 MenuDescriptionReady
 * WHAT IT DOES: Makes ready the line that tells what an item or a spell does.
 * HOW: Clears its picture, sets it up, and starts the task that writes it letter by letter.
 * WAITS: no.
 * Entry: nothing. Exit: carry as the task list leaves it.
 */
bool MenuDescriptionReady(void)
{
    MenuDescriptionWipe();
    MenuLetterStripAsk();
    return MenuTaskStart(0, at_MenuDescriptionTask).c;
}

/*
 * @routine C3:1BA8 MenuPartyReady
 * WHAT IT DOES: Takes the party in and readies its portraits and colours.
 * HOW: Finds the members, loads what belongs to them, and sends all colours at once.
 * WAITS: no; the screen is off.
 * Entry: nothing. Exit: nothing.
 */
void MenuPartyReady(void)
{
    MenuListParty();
    MenuSendPortraits();
    (void)MenuPartyPortraitColours();
    set8(menu_mode_flags, 0x05);
    MenuSendColours();
}

/*
 * @routine C3:1BB8 MenuStepEquipOpen
 * WHAT IT DOES: Menu step $35: opens the equipment screen of the chosen member.
 * HOW: The shared beginning and the shared end.
 * WAITS: for a vertical blank, at the end.
 * Entry: nothing. Exit: nothing.
 */
void MenuStepEquipOpen(void)
{
    MenuEquipReady();
    MenuEquipFinish();
}

/*
 * @routine C3:1BBD MenuEquipReady
 * WHAT IT DOES: Begins an equipment screen: screen off, scrolling set up, the cursor on the row of choices.
 * HOW: Bits 1 and 2 of $46 are set for it; the list's top row is 0.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuEquipReady(void)
{
    MenuScreenOff();
    MenuWindowMaskStop();
    set8(menu_hands_shown, 0x06);
    wr8(menu_list_first_row, 0);
    wr8(menu_list_map_row, 0);
    MenuGearLineSpacing();
    MenuEquipOptionsHandLayout();
    MenuEquipOptionsHandPlace();
    (void)MenuHandTaskStart();
}

/*
 * @routine C3:1BD7 MenuEquipFinish
 * WHAT IT DOES: Draws the equipment screen and lets it fade in, to step $36, where one of its choices is
 * made.
 * HOW: Draws, then sets the two steps.
 * WAITS: for a vertical blank.
 * Entry: nothing. Exit: nothing.
 */
void MenuEquipFinish(void)
{
    (void)MenuEquipScreenDraw();
    fade_in_to(0x36);
}

/*
 * @routine C3:1BE5 MenuStepEquipSlotsOpen
 * WHAT IT DOES: Menu step $7E: opens the equipment screen straight at the member's slots, under the
 * heading "EQUIP".
 * HOW: As the plain opening, but with the cursor on the slots and step $55 to follow.
 * WAITS: for a vertical blank, at the end.
 * Entry: nothing. Exit: nothing.
 */
void MenuStepEquipSlotsOpen(void)
{
    MenuEquipSlotsReady();
    MenuTextEquip();
    (void)MenuEquipSlotsCursor();
    MenuFinishOpening(0x55);
}

/*
 * @routine C3:1BF3 MenuStepRemoveSlotsOpen
 * WHAT IT DOES: Menu step $7F: opens the equipment screen straight at the member's slots, under the
 * heading "REMOVE".
 * HOW: As step $7E, with step $56 to follow.
 * WAITS: for a vertical blank, at the end.
 * Entry: nothing. Exit: nothing.
 */
void MenuStepRemoveSlotsOpen(void)
{
    MenuEquipSlotsReady();
    MenuTextRemove();
    (void)MenuEquipSlotsCursor();
    MenuFinishOpening(0x56);
}

/*
 * @routine C3:1C01 MenuEquipSlotsReady
 * WHAT IT DOES: Draws the equipment screen for choosing a slot: the row of choices is out of sight.
 * HOW: The plain beginning and drawing, then the change that hides the choices.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuEquipSlotsReady(void)
{
    MenuEquipReady();
    (void)MenuEquipScreenDraw();
    MenuGearScreenOther();
}

/*
 * @routine C3:1C0A MenuEquipSlotsCursor
 * WHAT IT DOES: Puts the cursor on the slots and asks for a fade in.
 * HOW: Takes in the slots' cursor data and places the cursor by them.
 * WAITS: no.
 * Entry: nothing. Exit: carry as the cursor routine leaves it.
 */
bool MenuEquipSlotsCursor(void)
{
    bool carry;

    MenuEquipSlotsHandLayout();
    carry = MenuEquipSlotsHandPlace();
    wr8(menu_step, STEP_FADE_IN);
    return carry;
}

/*
 * @routine C3:1C15 MenuFinishOpening
 * WHAT IT DOES: Names the step that follows the fade in and lets the picture come on.
 * HOW: Sets $27.
 * WAITS: for a vertical blank.
 * Entry: the step. Exit: nothing.
 */
void MenuFinishOpening(u8 a)
{
    wr8(menu_step_next, a);
    MenuScreenOn();
}

/*
 * @routine C3:1C1A MenuStepEquipBestOpen
 * WHAT IT DOES: Menu step $6D: gives the member the best equipment there is and opens the
 * equipment screen.
 * HOW: The choice at $25 becomes 2, equipment, as if it had been made in the main menu.
 * WAITS: for a vertical blank, at the end.
 * Entry: nothing. Exit: nothing.
 */
void MenuStepEquipBestOpen(void)
{
    MenuEquipReady();
    MenuEquipBest();
    wr8(menu_main_choice, 2);
    MenuEquipFinish();
}

/*
 * @routine C3:1C26 MenuStepEquipEmptyOpen
 * WHAT IT DOES: Menu step $6E: takes all the member wears off and opens the equipment screen.
 * HOW: As step $6D, but the four slots are emptied into the bag.
 * WAITS: for a vertical blank, at the end.
 * Entry: nothing. Exit: nothing.
 */
void MenuStepEquipEmptyOpen(void)
{
    MenuEquipReady();
    MenuEquipTakeAllOff();
    wr8(menu_main_choice, 2);
    MenuEquipFinish();
}

/*
 * @routine C3:1C32 MenuStepPartyGearOpen
 * WHAT IT DOES: Menu step $38: opens the screen that shows what the whole party wears.
 * HOW: Sets up its row scrolling, draws it, and asks for a fade in to step $39.
 * WAITS: for a vertical blank, at the end.
 * Entry: nothing. Exit: nothing.
 */
void MenuStepPartyGearOpen(void)
{
    MenuScreenOff();
    MenuGearOfAllLineSpacing();
    (void)MenuGearOfAllDraw();
    fade_in_to(0x39);
}

/*
 * @routine C3:1C46 MenuStepStatusOpen
 * WHAT IT DOES: Menu step $0B: opens the status screen of the chosen member.
 * HOW: Sets up its row scrolling, draws it, readies the choice of commands for the one who
 * has it, and asks for a fade in to step $0C.
 * WAITS: for a vertical blank, at the end.
 * Entry: nothing. Exit: nothing.
 */
void MenuStepStatusOpen(void)
{
    MenuScreenOff();
    MenuStatusLineEffect();
    MenuStatusDraw();
    (void)MenuStatusCommandCursor();
    fade_in_to(0x0C);
}

/*
 * @routine C3:1C5D MenuStatusCommandCursor
 * WHAT IT DOES: On the status screen, puts a cursor on the battle commands if the member is Gogo, the
 * only one who may choose them.
 * HOW: Bits 1 and 2 of $46 say if there is a cursor. For anybody else they are cleared.
 * WAITS: no.
 * Entry: the member's place in the party at $28. Exit: for Gogo what the cursor's task leaves;
 * else carry set if his number is above Gogo's.
 */
bool MenuStatusCommandCursor(void)
{
    enum { GOGO = 0x0C, WITH_CURSOR = 0x06 };
    u8 entry = (u8)(rd8(menu_chosen_number) << 1);
    u16 record = rd16(DP(menu_member_records, entry));
    u8 who = rd8(zero_word + record);

    if (who == GOGO) {
        MenuGogoHandLayout();
        MenuGogoHandPlace();
        set8(menu_hands_shown, WITH_CURSOR);
        return MenuHandTaskStart();
    }
    clear8(menu_hands_shown, WITH_CURSOR);
    return who >= GOGO;
}

/*
 * @routine C3:1C7D MenuStepConfigOpen
 * WHAT IT DOES: Menu step $0D: opens the first page of the settings screen.
 * HOW: The cursor goes to the row kept at $5F; a fade in to step $0E is asked for.
 * WAITS: for a vertical blank, at the end.
 * Entry: nothing. Exit: nothing.
 */
void MenuStepConfigOpen(void)
{
    MenuScreenOff();
    wr8(menu_list_first_row, 0);
    MenuConfigMaskOn();
    MenuConfigDraw();
    MenuConfigHandLayout();
    wr8(menu_hand_row, rd8(menu_row_kept));
    MenuConfigHandPlace();
    (void)MenuHandTaskStart();
    fade_in_to(0x0E);
}

/* If at least one of the three places holds a good game. */
static bool any_saved_game(void)
{
    return rd16(menu_saved_first_sum) != 0 || rd16(menu_saved_second_sum) != 0 || rd16(menu_saved_third_sum) != 0;
}

/*
 * @routine C3:1CA0 MenuStepSaveOpen
 * WHAT IT DOES: Menu step $13: opens the screen for saving.
 * HOW: The cursor goes to the place saved to last, if any place holds a good game. $66 names the
 * chosen place, from 1, so that its figures are in colour from the first frame on. Then
 * the saved games' own fade in and step $14.
 * WAITS: for a vertical blank, at the end.
 * Entry: nothing. Exit: nothing.
 */
void MenuStepSaveOpen(void)
{
    MenuScreenOff();
    wr16(menu_layer1_down, 2);
    MenuMainLineSpacing();
    clear8(menu_table_channels, 0xE3);
    MenuSaveScreenDraw();
    MenuLoadFigureColours();
    MenuLoadHandColours();
    MenuSaveCursorData();
    if (any_saved_game()) {
        wr8(menu_hand_row, (u8)(rd8(save_cursor_place) - 1));
    }
    MenuSaveCursorPlace();
    (void)MenuHandTaskStart();
    wr8(menu_saved_place, (u8)(rd8(menu_hand_number) + 1));
    wr8(menu_step, STEP_SAVED_FADE_IN);
    wr8(menu_step_next, 0x14);
    MenuScreenOn();
}

/*
 * @routine C3:1CE3 MenuStepSaveAskOpen
 * WHAT IT DOES: Menu step $15: opens the screen that shows the chosen saved game's party and asks if that
 * place is to be written over.
 * HOW: Takes that game's party in, draws, puts the cursor on the answers, and asks for a fade in to
 * step $16.
 * WAITS: for a vertical blank, at the end.
 * Entry: nothing. Exit: nothing.
 */
void MenuStepSaveAskOpen(void)
{
    MenuScreenOff();
    MenuListParty();
    MenuSaveAskDraw();
    MenuSaveAskCursorData();
    MenuSaveAskCursorPlace();
    (void)MenuHandTaskStart();
    MenuSaveAskScrollRows();
    set_next_and_fade_in(0x16, STEP_FADE_IN);
}

/*
 * @routine C3:1D03 MenuStepLoadOpen
 * WHAT IT DOES: Menu step $20: opens the screen for loading, on which a new game can be begun as well.
 * HOW: The cursor goes to the place that the cartridge RAM names as the last one, if any place holds a
 * good game; choice 0 is the new game. Then the saved games' own fade in and step $21.
 * WAITS: for a vertical blank, at the end.
 * Entry: nothing. Exit: nothing.
 */
void MenuStepLoadOpen(void)
{
    u16 zero;

    MenuScreenOff();
    wr16(menu_layer1_down, 2);
    MenuMainLineSpacing();
    clear8(menu_table_channels, 0xE3);
    zero = rd16(zero_word);
    wr16(menu_layer1_across, zero);
    wr16(menu_layer2_across, zero);
    wr16(menu_layer3_across, zero);
    wr8(menu_hands_shown, 0x02);
    MenuLoadScreenDraw();
    MenuLoadFigureColours();
    MenuLoadHandColours();
    MenuLoadCursorData();
    if (any_saved_game()) {
        wr8(menu_hand_row, rd8(saved_last_place));
    }
    MenuLoadCursorPlace();
    (void)MenuHandTaskStart();
    wr8(menu_saved_place, rd8(menu_hand_number));
    set_next_and_fade_in(0x21, STEP_SAVED_FADE_IN);
}

/*
 * @routine C3:1D51 MenuStepLoadAskOpen
 * WHAT IT DOES: Menu step $22: opens the screen that shows the chosen saved game's party and asks if it
 * is to be loaded.
 * HOW: As step $15, with a text of its own and step $23 to follow.
 * WAITS: for a vertical blank, at the end.
 * Entry: nothing. Exit: nothing.
 */
void MenuStepLoadAskOpen(void)
{
    MenuScreenOff();
    MenuListParty();
    MenuLoadAskDraw();
    MenuSaveAskCursorData();
    MenuSaveAskCursorPlace();
    (void)MenuHandTaskStart();
    MenuSaveAskScrollRows();
    set_next_and_fade_in(0x23, STEP_FADE_IN);
}
