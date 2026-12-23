/* menu_screens_open.c: the steps that build a screen while the picture is off, and then let it fade in. */
#include "battle/battle.h"
#include "menu/ending_scenes.h"
#include "menu/menu_core.h"
#include "menu/menu_gear.h"
#include "menu/menu_items.h"
#include "menu/menu_party.h"
#include "menu/menu_shops.h"

/* Lets the picture come on by a fade, the plain one or that of the saved games, and names the step behind it. */
static void fade_in_to(MenuStep next, MenuStep fade)
{
    menu_step_next = next;
    menu_step = fade;
    MenuScreenOn();
}

/* Layer 1 is not moved from line to line any more. */
static void layer_1_lines_off(void)
{
    picture_lines_off(NSHVC_LINE_SCROLL_X + LAYER_1);
    picture_lines_off(NSHVC_LINE_SCROLL_Y + LAYER_1);
}

/* Nothing is but the windows' shading and mask. */
static void screen_lines_off(void)
{
    layer_1_lines_off();
    picture_lines_off(NSHVC_LINE_SCROLL_Y + LAYER_3);
    picture_lines_off(NSHVC_LINE_WIN2_LEFT);
    picture_lines_off(NSHVC_LINE_WIN2_RIGHT);
    picture_line_sets_off(LINE_SET_MAIN);
}

/*
 * @routine C3:1A8A MenuStepMainOpen
 * WHAT IT DOES: STEP_MAIN_OPEN: opens the main menu.
 */
void MenuStepMainOpen(void)
{
    MenuScreenOff();
    MenuPartyReady();
    MenuConfigMaskOff();
    MenuWindowMaskStart();
    MenuClearScroll();
    layer_1_lines_off();
    menu_hands_shown = HAND_MAIN;
    MenuMainDraw();
    MenuTaskStart(TASKS_FRONT, MenuMainHandTask);
    MenuHandTaskStart();
    MenuMainWindowEffect();
    picture.layer[LAYER_1].scroll_y = 2;
    MenuMainLineSpacing();
    fade_in_to(STEP_MAIN, STEP_FADE_IN);
}

/*
 * @routine C3:1AFE MenuItemListDraw
 * WHAT IT DOES: Puts the hand on the bag's list and draws it.
 */
static void MenuItemListDraw(void)
{
    if (game.settings.cursor_memory) {
        MenuHandRecallShared();
    }
    MenuItemListPlace();
    MenuItemScreenDraw();
}

/*
 * @routine C3:1B2E MenuItemListFinish
 * WHAT IT DOES: Has the bag's own step follow the fade in.
 */
static void MenuItemListFinish(void)
{
    menu_step_next = STEP_ITEM;
    MenuScreenOn();
}

/*
 * @routine C3:1AD6 MenuStepItemOpen
 * WHAT IT DOES: STEP_ITEM_OPEN: opens the item screen.
 */
void MenuStepItemOpen(void)
{
    MenuItemListReady();
    MenuItemListDraw();
    MenuItemListTasks();
    MenuItemListFinish();
}

/*
 * @routine C3:1AE2 MenuItemListReady
 * WHAT IT DOES: Begins an item list: screen off, scrolls at 0, the list's size known, the hand laid out.
 */
void MenuItemListReady(void)
{
    MenuScreenOff();
    MenuDescriptionReady();
    MenuClearScroll();
    menu_list.first_row = 0;
    menu_list.map_row = 0;
    menu_list.last_first_row = BAG_PLACES / ITEM_COLUMNS - ITEM_ROWS;
    menu_list.page_rows = ITEM_ROWS;
    menu_list.columns = ITEM_COLUMNS;
    MenuItemListLayout();
}

/*
 * @routine C3:1B0E MenuItemListTasks
 * WHAT IT DOES: Starts the item list's hand and the mark beside it, and asks for a fade in.
 */
void MenuItemListTasks(void)
{
    enum { MARK_BEGIN = 0x58 };
    const int MARK_STEP = VER(0x70, 0xEA);
    MenuTask *mark;

    MenuItemListEffects();
    MenuHandTaskStart();
    mark = MenuListArrowStart();
    mark->own.bar.step = MARK_STEP;
    mark->own.bar.begin = MARK_BEGIN;
    menu_step = STEP_FADE_IN;
}

/*
 * @routine C3:1B35 MenuStepItemReopen
 * WHAT IT DOES: STEP_ITEM_REOPEN: opens the item screen again with the hand where it stood before.
 */
void MenuStepItemReopen(void)
{
    MenuItemListReady();
    menu_hand.column = menu_list_kept.hand.column;
    menu_hand.list_column = menu_list_kept.hand.column;
    menu_hand.list_row = menu_list_kept.hand.row;
    menu_list.first_row = menu_list_kept.first_row;
    menu_hand.row = (u8)(menu_hand.list_row - menu_list.first_row);
    MenuItemListPlace();
    MenuItemScreenDraw();
    MenuItemListTasks();
    MenuItemListFinish();
}

/*
 * @routine C3:1B5B MenuStepSkillsOpen
 * WHAT IT DOES: STEP_SKILLS_OPEN: opens the skills screen of the chosen member.
 */
void MenuStepSkillsOpen(void)
{
    MenuScreenOff();
    BattleDoorEquipmentStats(menu_party[menu_chosen_number].number);
    MenuPartyReady();
    MenuWindowMaskStop();
    menu_list.first_row = 0;
    menu_list.map_row = 0;
    MenuSkillsLineTables();
    MenuSkillsDraw();
    MenuSkillsHandLayout();
    if (game.settings.cursor_memory) {
        MenuHandRecallMember();
    }
    MenuSkillsHandPlace();
    MenuHandTaskStart();
    MenuDescriptionReady();
    fade_in_to(STEP_SKILLS, STEP_FADE_IN);
}

/*
 * @routine C3:1B99 MenuDescriptionReady
 * WHAT IT DOES: Makes ready the line that tells what an item or a spell does.
 */
void MenuDescriptionReady(void)
{
    MenuDescriptionWipe();
    MenuTaskStart(TASKS_FRONT, MenuDescriptionTask);
}

/*
 * @routine C3:1BA8 MenuPartyReady
 * WHAT IT DOES: Takes the party in and readies its portraits and colours.
 */
void MenuPartyReady(void)
{
    MenuListParty();
    MenuSendPortraits();
    MenuPartyPortraitColours();
    menu_shows.hand = true;
}

/*
 * @routine C3:1BBD MenuEquipReady
 * WHAT IT DOES: Begins an equipment screen: screen off, its lines set up, the hand on the row of choices.
 */
static void MenuEquipReady(void)
{
    MenuScreenOff();
    MenuWindowMaskStop();
    menu_hands_shown |= HAND_ANY;
    menu_list.first_row = 0;
    menu_list.map_row = 0;
    MenuGearLineSpacing();
    MenuEquipOptionsHandLayout();
    MenuEquipOptionsHandPlace();
    MenuHandTaskStart();
}

/*
 * @routine C3:1BD7 MenuEquipFinish
 * WHAT IT DOES: Draws the equipment screen and lets it fade in, to the step where one of its choices is made.
 */
static void MenuEquipFinish(void)
{
    MenuEquipScreenDraw();
    fade_in_to(STEP_EQUIP_OPTIONS, STEP_FADE_IN);
}

/*
 * @routine C3:1BB8 MenuStepEquipOpen
 * WHAT IT DOES: STEP_EQUIP_OPEN: opens the equipment screen of the chosen member.
 */
void MenuStepEquipOpen(void)
{
    MenuEquipReady();
    MenuEquipFinish();
}

/*
 * @routine C3:1C01 MenuEquipSlotsReady
 * WHAT IT DOES: Draws the equipment screen for choosing a slot: a heading stands in place of the row of choices.
 */
static void MenuEquipSlotsReady(void)
{
    MenuEquipReady();
    MenuEquipScreenDraw();
    MenuGearScreenOther();
}

/*
 * @routine C3:1C0A MenuEquipSlotsCursor
 * @routine C3:1C15 MenuFinishOpening
 * WHAT IT DOES: Puts the hand on the slots, names the step that follows the fade in and lets the picture come on.
 */
static void MenuEquipSlotsCursor(MenuStep next)
{
    MenuEquipSlotsHandLayout();
    MenuEquipSlotsHandPlace();
    fade_in_to(next, STEP_FADE_IN);
}

/*
 * @routine C3:1BE5 MenuStepEquipSlotsOpen
 * WHAT IT DOES: STEP_EQUIP_SLOTS_OPEN: opens the equipment screen straight at the member's slots, to put something on.
 */
void MenuStepEquipSlotsOpen(void)
{
    MenuEquipSlotsReady();
    MenuTextEquip();
    MenuEquipSlotsCursor(STEP_EQUIP_SLOT);
}

/*
 * @routine C3:1BF3 MenuStepRemoveSlotsOpen
 * WHAT IT DOES: STEP_REMOVE_SLOTS_OPEN: the same, to take something off.
 */
void MenuStepRemoveSlotsOpen(void)
{
    MenuEquipSlotsReady();
    MenuTextRemove();
    MenuEquipSlotsCursor(STEP_REMOVE_SLOT);
}

enum { CHOICE_EQUIPMENT = 2 };          /* the main menu's line */

/*
 * @routine C3:1C1A MenuStepEquipBestOpen
 * WHAT IT DOES: STEP_EQUIP_BEST_OPEN: gives the member the best equipment there is and opens the equipment screen.
 */
void MenuStepEquipBestOpen(void)
{
    MenuEquipReady();
    MenuEquipBest();
    menu_main_choice = CHOICE_EQUIPMENT;
    MenuEquipFinish();
}

/*
 * @routine C3:1C26 MenuStepEquipEmptyOpen
 * WHAT IT DOES: STEP_EQUIP_EMPTY_OPEN: takes all the member wears off and opens the equipment screen.
 */
void MenuStepEquipEmptyOpen(void)
{
    MenuEquipReady();
    MenuEquipTakeAllOff();
    menu_main_choice = CHOICE_EQUIPMENT;
    MenuEquipFinish();
}

/*
 * @routine C3:1C32 MenuStepPartyGearOpen
 * WHAT IT DOES: STEP_PARTY_GEAR_OPEN: opens the screen that shows what the whole party wears.
 */
void MenuStepPartyGearOpen(void)
{
    MenuScreenOff();
    MenuGearOfAllLineSpacing();
    MenuGearOfAllDraw();
    fade_in_to(STEP_PARTY_GEAR, STEP_FADE_IN);
}

/*
 * @routine C3:1C46 MenuStepStatusOpen
 * WHAT IT DOES: STEP_STATUS_OPEN: opens the status screen of the chosen member.
 */
void MenuStepStatusOpen(void)
{
    MenuScreenOff();
    MenuStatusLineEffect();
    MenuStatusDraw();
    MenuStatusCommandCursor();
    fade_in_to(STEP_STATUS, STEP_FADE_IN);
}

/*
 * @routine C3:1C5D MenuStatusCommandCursor
 * WHAT IT DOES: On the status screen, puts a hand on the battle commands if the member is Gogo, the only one who may
 * choose them.
 */
void MenuStatusCommandCursor(void)
{
    enum { GOGO = 12 };

    if (menu_party[menu_chosen_number].character->number == GOGO) {
        MenuGogoHandLayout();
        MenuGogoHandPlace();
        menu_hands_shown |= HAND_ANY;
        MenuHandTaskStart();
    } else {
        menu_hands_shown &= (u8)~HAND_ANY;
    }
}

/*
 * @routine C3:1C7D MenuStepConfigOpen
 * WHAT IT DOES: STEP_CONFIG_OPEN: opens the first page of the settings screen.
 */
void MenuStepConfigOpen(void)
{
    MenuScreenOff();
    menu_list.first_row = 0;
    MenuConfigMaskOn();
    MenuConfigDraw();
    MenuConfigHandLayout();
    menu_hand.row = menu_row_kept;
    MenuConfigHandPlace();
    MenuHandTaskStart();
    fade_in_to(STEP_SETTINGS, STEP_FADE_IN);
}

/* If at least one of the three places holds a good game. */
static bool any_saved_game(void)
{
    for (u8 place = 1; place <= SAVED_GAMES; place++) {
        if (saved_game(place) != NULL) {
            return true;
        }
    }
    return false;
}

/*
 * @routine C3:1CA0 MenuStepSaveOpen
 * WHAT IT DOES: STEP_SAVE_OPEN: opens the screen for saving.
 */
void MenuStepSaveOpen(void)
{
    MenuScreenOff();
    picture.layer[LAYER_1].scroll_y = 2;
    screen_lines_off();
    MenuSaveScreenDraw();
    MenuLoadFigureColours();
    MenuLoadHandColours();
    MenuSaveCursorData();
    if (any_saved_game()) {
        menu_hand.row = (u8)(save_cursor_place - 1);
    }
    MenuSaveCursorPlace();
    MenuHandTaskStart();
    menu_saved_place = (u8)(menu_hand.number + 1);
    fade_in_to(STEP_SAVE_CHOOSE, STEP_SAVED_FADE_IN);
}

/* What the two questions about a saved game have alike, behind their pictures. */
static void ask_with_hand(MenuStep next)
{
    MenuSaveAskCursorData();
    MenuSaveAskCursorPlace();
    MenuHandTaskStart();
    MenuSaveAskScrollRows();
    fade_in_to(next, STEP_FADE_IN);
}

/*
 * @routine C3:1CE3 MenuStepSaveAskOpen
 * WHAT IT DOES: STEP_SAVE_ASK_OPEN: opens the screen that shows the chosen saved game's party and asks if that place is
 * to be written over.
 */
void MenuStepSaveAskOpen(void)
{
    MenuScreenOff();
    MenuListParty();
    MenuSaveAskDraw();
    ask_with_hand(STEP_SAVE_ASK);
}

/*
 * @routine C3:1D03 MenuStepLoadOpen
 * WHAT IT DOES: STEP_LOAD_OPEN: opens the screen for loading, on which a new game can be begun as well.
 */
void MenuStepLoadOpen(void)
{
    MenuScreenOff();
    screen_lines_off();
    picture.layer[LAYER_1].scroll_x = 0;
    picture.layer[LAYER_1].scroll_y = 2;
    picture.layer[LAYER_2].scroll_x = 0;
    picture.layer[LAYER_3].scroll_x = 0;
    menu_hands_shown = HAND_MAIN;
    MenuLoadScreenDraw();
    MenuLoadFigureColours();
    MenuLoadHandColours();
    MenuLoadCursorData();
    if (any_saved_game()) {
        menu_hand.row = saved_last_place;
    }
    MenuLoadCursorPlace();
    MenuHandTaskStart();
    menu_saved_place = menu_hand.number;
    fade_in_to(STEP_LOAD_CHOOSE, STEP_SAVED_FADE_IN);
}

/*
 * @routine C3:1D51 MenuStepLoadAskOpen
 * WHAT IT DOES: STEP_LOAD_ASK_OPEN: opens the screen that shows the chosen saved game's party and asks if it is to be
 * loaded.
 */
void MenuStepLoadAskOpen(void)
{
    MenuScreenOff();
    MenuListParty();
    MenuLoadAskDraw();
    ask_with_hand(STEP_LOAD_ASK);
}
