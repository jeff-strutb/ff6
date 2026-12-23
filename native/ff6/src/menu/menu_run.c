/* menu_run.c: coming into the menu program, the menus it can open, and the loop that runs one. */
#include "menu/ending_scenes.h"
#include "menu/menu_core.h"
#include "menu/menu_gear.h"
#include "menu/menu_items.h"
#include "menu/menu_party.h"
#include "menu/menu_shops.h"
#include "sound/sound.h"
#include "system/state.h"
#include "system/system.h"

/* What the rest of the game calls. */

/*
 * @routine C3:0000 MenuDoorOpen
 * WHAT IT DOES: Opens the menu that menu_request asks for.
 */
Flow MenuDoorOpen(void)
{
    return MenuOpen();
}

/*
 * @routine C3:0003 MenuDoorButtonsMember
 * WHAT IT DOES: Reads the buttons for one party member, who may have the second pad.
 */
void MenuDoorButtonsMember(u8 member)
{
    MenuPadsReadMember(member);
}

/*
 * @routine C3:0006 MenuDoorButtonsSetup
 * WHAT IT DOES: Sets the button reading up: repeat times and the player's button layout.
 */
void MenuDoorButtonsSetup(void)
{
    MenuPadsSetup();
}

/*
 * @routine C3:0009 MenuDoorButtonsRead
 * WHAT IT DOES: Reads the first pad's buttons.
 */
void MenuDoorButtonsRead(void)
{
    MenuPadsReadPlain();
}

/*
 * @routine C3:000C MenuDoorPlayTime
 * WHAT IT DOES: The play time goes on by one frame.
 */
void MenuDoorPlayTime(void)
{
    MenuPlayTimeFrame();
}

/*
 * @routine C3:000F MenuDoorReload
 * WHAT IT DOES: Brings back the last game that was saved or loaded, after a defeat.
 */
void MenuDoorReload(void)
{
    MenuReloadLastSave();
}

/* What the menu for loading does once a game was chosen in it. */
void menu_game_came_back(void)
{
    MenuForgetCursors();
    MenuPadsSetup();
    if (game.settings.mono) {
        MenuSoundStereoOrMono(true);
    }
}

/*
 * @routine C3:0015 MenuDoorEquipMember
 * WHAT IT DOES: Finds one party member and gives him the best equipment there is.
 */
void MenuDoorEquipMember(void)
{
    MenuEquipBestFor();
}

/* The menu was left because an event's timer ran out: that is seen once. */
static bool time_is_up;

/*
 * @routine C3:00F8 MenuSetup
 * WHAT IT DOES: Gets everything ready that all menus share.
 */
static void MenuSetup(void)
{
    picture_reset();
    time_is_up = false;
    MenuClearVariables();
    MenuListParty();
    MenuScreenRegisters();
    menu_ground_at_sides();
    MenuPadsSetup();
    MenuWindowShading(SHADING_WHOLE);
    MenuWindowMaskStart();
    MenuTasksClear();
    MenuLoadForMode();
    MenuWindowDesignSet();
}

/*
 * @routine C3:0138 MenuForgetHandPlace
 * WHAT IT DOES: Forgets where the hand last stood among the parties.
 */
static void MenuForgetHandPlace(void)
{
    group_hand_kept = (HandChoice){ 0, 0 };
}

/*
 * @routine C3:016F MenuModeLoad
 * WHAT IT DOES: The choice of a saved game. When there is none the menu is left at once and a new game begins.
 */
static void MenuModeLoad(void)
{
    enum { SONG_PRELUDE = 0x01, VOLUME = 0x80 };

    if (MenuCheckSaveMemory()) {
        saved_random_start++;
        saved_random_start_keep();
        SoundRequest(SOUND_SONG, SONG_PRELUDE, VOLUME, 0);
        menu_request.answer = 0xFF;
        menu_step = STEP_LOAD_OPEN;
    } else {
        MenuPlayTimeClear();
        save_cursor_place = 1;
        last_saved_place = 0;
        menu_step = STEP_LEAVE;
        menu_request.answer = 0;
    }
}

/*
 * @routine C3:00DD MenuRunMode
 * @routine C3:011A MenuModeMain
 * @routine C3:0121 MenuModeShop
 * @routine C3:012B MenuModeParty
 * @routine C3:0149 MenuModeSix
 * @routine C3:0152 MenuModeColosseum
 * @routine C3:0166 MenuModeLastBattle
 * @routine C3:01B3 MenuModeName
 * WHAT IT DOES: Names the first step of the menu that is asked for, and what that menu needs besides.
 */
static void begin_mode(void)
{
    switch ((MenuMode)menu_request.which) {
    case MENU_MODE_MAIN:
        menu_step = STEP_MAIN_OPEN;
        if (menu_request.saves_only) {
            menu_request.answer = 0;
            menu_hands_shown = HAND_MAIN;       /* the main menu else sees to it */
            menu_step = STEP_SAVE_OPEN;
            menu_step_saved = STEP_SAVE_OPEN;
            menu_step_save_left = STEP_LEAVE;
        }
        break;
    case MENU_MODE_NAME:
        MenuLetterColourSet();
        menu_step = STEP_NAME_OPEN;
        break;
    case MENU_MODE_LOAD:
        MenuModeLoad();
        break;
    case MENU_MODE_SHOP:
        MenuLetterColourSet();
        menu_step = STEP_SHOP_OPEN;
        break;
    case MENU_MODE_PARTIES:
        MenuLetterColourSet();
        MenuForgetHandPlace();
        menu_step = STEP_GROUPS_OPEN;
        break;
    case MENU_MODE_SWORD_NAME:
        MenuLetterColourSet();
        menu_step = STEP_SWORD_NAME_OPEN;
        break;
    case MENU_MODE_COLOSSEUM:
        MenuLetterColourSet();
        menu_request.answer = 0xFF;
        colosseum.bet = NOTHING;
        menu_step = STEP_BET_OPEN;
        break;
    case MENU_MODE_LAST_BATTLE:
        MenuLetterColourSet();
        menu_step = STEP_LAST_ORDER_OPEN;
        break;
    case MENU_MODE_PORTRAIT:            /* nothing in the game asks for these two */
    case MENU_MODE_9:
        menu_step = STEP_LEAVE;
        break;
    }
}

/* Whose work of each frame rests while a menu is open. */
static const FrameWork *callers_work;
STATE_LINK(callers_work);

/*
 * @routine C3:001B MenuOpen
 * WHAT IT DOES: Opens the menu that is asked for, runs it until it is left, and puts the screen out. When the main menu
 * was left with a request for another menu, that one is run and the main menu then opens again.
 */
Flow MenuOpen(void)
{
    enum { COMES_IN, OPENS, RUNS, RUNS_OTHER };
    enum { ANSWER_OTHER_MENU = 0x80 };  /* another menu is asked for; of loading: a game was loaded */
    static const FrameWork work = { .run = MenuVblankInterrupt, .frames_late = 0 };
    struct { u8 operand; } *k;
    FlowStep *step = FLOW_ENTER(k);

    for (;;) {
        switch (step->at) {
        case COMES_IN:
            callers_work = system_frame_work(&work);
            step->at = OPENS;
            // fall through
        case OPENS:
            if (menu_request.which == MENU_MODE_LOAD) {
                MenuStartingValues();
            }
            MenuSetup();
            begin_mode();
            MenuTouchOpen(true);
            step->at = RUNS;
            // fall through
        case RUNS:
            if (MenuLoop() == FLOW_WAITS) {
                return FLOW_WAITS;
            }
            MenuPadsSetup();
            picture.off = true;
            if (menu_request.which == MENU_MODE_LOAD && (menu_request.answer & ANSWER_OTHER_MENU)
                && game.settings.mono) {
                MenuSoundStereoOrMono(true);
            }
            if (menu_request.which != MENU_MODE_MAIN || !(menu_request.answer & ANSWER_OTHER_MENU)) {
                MenuTouchOpen(false);
                system_frame_work(callers_work);
                return flow_done();
            }
            k->operand = menu_request.operand;
            menu_request.which = menu_request.answer == MENU_ANSWER_RENAME ? MENU_MODE_NAME : MENU_MODE_SWORD_NAME;
            menu_request.operand = menu_next_operand;
            step->at = RUNS_OTHER;
            // fall through
        case RUNS_OTHER:
            if (MenuDoorOpen() == FLOW_WAITS) {
                return FLOW_WAITS;
            }
            menu_request.operand = k->operand;
            menu_request.which = MENU_MODE_MAIN;
            step->at = OPENS;
            break;
        }
    }
}

/* A step's routine: one that is over at once, or one that waits in its middle. */
typedef struct StepRoutine {
    void (*run)(void);
    Flow (*waits)(void);
} StepRoutine;

/* By MenuStep. The numbers left out are reached by nothing. */
static const StepRoutine steps[STEP_COUNT] = {
    [STEP_FADE_OUT] = { .run = MenuStepFadeOut },
    [STEP_FADE_IN] = { .run = MenuStepFadeIn },
    [STEP_FADE_WAIT] = { .run = MenuStepFadeWait },
    [STEP_MAIN_AGAIN] = { .run = MenuStepMainAgain },
    [STEP_MAIN_OPEN] = { .run = MenuStepMainOpen },
    [STEP_MAIN] = { .run = MenuStepMain },
    [STEP_MEMBER_CHOOSE] = { .run = MenuStepMemberChoose },
    [STEP_ITEM_OPEN] = { .run = MenuStepItemOpen },
    [STEP_ITEM] = { .run = MenuStepItem },
    [STEP_SKILLS_OPEN] = { .run = MenuStepSkillsOpen },
    [STEP_SKILLS] = { .run = MenuStepSkills },
    [STEP_STATUS_OPEN] = { .run = MenuStepStatusOpen },
    [STEP_STATUS] = { .waits = MenuStepStatus },
    [STEP_CONFIG_OPEN] = { .run = MenuStepConfigOpen },
    [STEP_SETTINGS] = { .run = MenuStepSettings },
    [STEP_ORDER_FIRST] = { .run = MenuStepOrderFirst },
    [STEP_ORDER_SECOND] = { .run = MenuStepOrderSecond },
    [STEP_ORDER_SWAP] = { .waits = MenuStepOrderSwap },
    [STEP_ORDER_ROW] = { .run = MenuStepOrderRow },
    [STEP_SAVE_OPEN] = { .run = MenuStepSaveOpen },
    [STEP_SAVE_CHOOSE] = { .run = MenuStepSaveChoose },
    [STEP_SAVE_ASK_OPEN] = { .run = MenuStepSaveAskOpen },
    [STEP_SAVE_ASK] = { .run = MenuStepSaveAsk },
    [STEP_BAG_OPTIONS] = { .waits = MenuStepBagOptions },
    [STEP_RARE_LIST] = { .run = MenuStepRareList },
    [STEP_BAG_SECOND] = { .run = MenuStepBagSecond },
    [STEP_MAGIC_LIST] = { .run = MenuStepMagicList },
    [STEP_LORE_LIST] = { .run = MenuStepLoreList },
    [STEP_DANCE_LIST] = { .run = MenuStepDanceList },
    [STEP_RAGE_LIST] = { .run = MenuStepRageList },
    [STEP_ESPER_LIST] = { .waits = MenuStepEsperList },
    [STEP_SAVE_ASK_AGAIN] = { .run = MenuStepSaveAsk },
    [STEP_LOAD_OPEN] = { .run = MenuStepLoadOpen },
    [STEP_LOAD_CHOOSE] = { .run = MenuStepLoadChoose },
    [STEP_LOAD_ASK_OPEN] = { .run = MenuStepLoadAskOpen },
    [STEP_LOAD_ASK] = { .run = MenuStepLoadAsk },
    [STEP_SHOP_OPEN] = { .run = MenuStepShopOpen },
    [STEP_SHOP_CHOICE] = { .run = MenuStepShopChoice },
    [STEP_SHOP_BUY_LIST] = { .waits = MenuStepShopBuyList },
    [STEP_SHOP_BUY_AMOUNT] = { .run = MenuStepShopBuyAmount },
    [STEP_SHOP_BOUGHT] = { .run = ShopStepBought },
    [STEP_SHOP_SELL_CHOOSE] = { .waits = ShopStepSellChoose },
    [STEP_SHOP_SELL_NUMBER] = { .run = ShopStepSellNumber },
    [STEP_SHOP_SOLD] = { .run = ShopStepSold },
    [STEP_GROUPS_OPEN] = { .run = MenuStepGroupsOpen },
    [STEP_GROUPS_FIRST] = { .run = MenuStepGroupsFirst },
    [STEP_GROUPS_SECOND] = { .run = MenuStepGroupsSecond },
    [STEP_BLITZ_LIST] = { .run = MenuStepBlitzList },
    [STEP_ESPER_REFUSED] = { .waits = MenuStepEsperRefused },
    [STEP_EQUIP_OPEN] = { .run = MenuStepEquipOpen },
    [STEP_EQUIP_OPTIONS] = { .run = MenuStepEquipOptions },
    [STEP_MEMBERS_ALL] = { .run = MenuStepMembersAll },
    [STEP_PARTY_GEAR_OPEN] = { .run = MenuStepPartyGearOpen },
    [STEP_PARTY_GEAR] = { .run = MenuStepGearOfAllLeave },
    [STEP_MAGIC_ON_MEMBER] = { .run = MenuStepMagicOnMember },
    [STEP_SPELL_ON_ONE] = { .run = MenuStepSpellOnOne },
    [STEP_MAGIC_BACK] = { .waits = MenuStepMagicBack },
    [STEP_SPELL_ON_ALL] = { .run = MenuStepSpellOnAll },
    [STEP_SWORDTECH_LIST] = { .waits = MenuStepSwdTechList },
#if JP
    [STEP_SWORD_NAME_OPEN] = { .run = MenuStepSwordNameOpen },
    [STEP_SWORD_NAME_PLACE] = { .run = MenuStepSwordNamePlace },
    [STEP_SWORD_NAME_LETTER] = { .run = MenuStepSwordNameLetter },
#endif
    [STEP_LOOK_OPEN] = { .run = MenuStepLookOpen },
    [STEP_LOOK] = { .run = MenuStepLook },
    [STEP_ARRANGE_OPEN] = { .run = MenuStepArrangeOpen },
    [STEP_ARRANGE_MEMBER] = { .run = MenuStepArrangeMember },
    [STEP_PADS_OPEN] = { .run = MenuStepPadsOpen },
#if JP
    [STEP_BUTTONS] = { .run = MenuStepButtons },
    [STEP_PADS_OPEN_OWN] = { .run = MenuStepPadsOpenOwn },
#else
    [STEP_PADS_OPEN_OWN] = { .run = MenuStepPadsOpen },
#endif
    [STEP_PADS] = { .run = MenuStepPads },
    [STEP_ESPER_PAGE] = { .waits = MenuStepEsperPage },
#if JP
    [STEP_SWORD_NAME_SCROLL_DOWN] = { .run = MenuStepSwordNameScrollDown },
    [STEP_SWORD_NAME_SCROLL_UP] = { .run = MenuStepSwordNameScrollUp },
#endif
    [STEP_CONFIG_SCROLL_DOWN] = { .run = MenuStepConfigScrollDown },
    [STEP_CONFIG_SCROLL_UP] = { .run = MenuStepConfigScrollUp },
    [STEP_SAVED_FADE_IN] = { .run = MenuStepSavedFadeIn },
    [STEP_SAVED_FADE_OUT] = { .run = MenuStepSavedFadeOut },
    [STEP_SAVED_FADE_WAIT] = { .run = MenuStepSavedFadeWait },
    [STEP_EQUIP_SLOT] = { .waits = MenuStepEquipSlot },
    [STEP_REMOVE_SLOT] = { .run = MenuStepRemoveSlot },
    [STEP_EQUIP_ITEM] = { .run = MenuStepEquipItem },
    [STEP_RELIC_OPEN] = { .run = MenuStepRelicOpen },
    [STEP_RELIC_CHOICES] = { .run = MenuStepRelicChoices },
    [STEP_RELIC_SLOT] = { .waits = MenuStepRelicSlot },
    [STEP_RELIC_ITEM] = { .run = MenuStepRelicItem },
    [STEP_RELIC_REMOVE_SLOT] = { .run = MenuStepRelicRemoveSlot },
    [STEP_NAME_OPEN] = { .run = MenuStepNameOpen },
    [STEP_ITEM_DETAILS] = { .run = MenuStepItemDetails },
    [STEP_NAME] = { .run = MenuStepName },
#if JP
    [STEP_NAME_PAGE_DOWN] = { .run = MenuStepNamePageDown },
    [STEP_NAME_PAGE_UP] = { .run = MenuStepNamePageUp },
#endif
    [STEP_ARRANGE_FIRST] = { .run = MenuStepArrangeFirst },
    [STEP_ARRANGE_SECOND] = { .run = MenuStepArrangeSecond },
    [STEP_ITEM_USERS] = { .waits = MenuStepItemUsers },
    [STEP_SLIDE_ACROSS] = { .run = MenuStepSlideAcross },
    [STEP_GROUPS_FADE_IN] = { .run = MenuStepGroupsFadeIn },
    [STEP_GROUPS_FADE_OUT] = { .run = MenuStepGroupsFadeOut },
    [STEP_GROUPS_FADE_WAIT] = { .run = MenuStepGroupsFadeWait },
    [STEP_GROUPS_MESSAGE] = { .run = MenuStepGroupsMessage },
    [STEP_COMMAND_CHOICE] = { .run = MenuStepCommandChoice },
    [STEP_BACK_ONLY] = { .run = MenuStepBackOnly },
    [STEP_RELIC_NOTICE] = { .run = MenuStepRelicNotice },
    [STEP_EQUIP_BEST_OPEN] = { .run = MenuStepEquipBestOpen },
    [STEP_EQUIP_EMPTY_OPEN] = { .run = MenuStepEquipEmptyOpen },
    [STEP_ITEM_USE_OPEN] = { .run = MenuStepItemUseOpen },
    [STEP_ITEM_USE] = { .run = MenuStepItemUse },
    [STEP_BET_OPEN] = { .waits = MenuStepBetOpen },
    [STEP_BET] = { .run = MenuStepBet },
    [STEP_LAST_ORDER_OPEN] = { .run = MenuStepLastOrderOpen },
    [STEP_LAST_ORDER] = { .run = MenuStepLastOrder },
    [STEP_FIGHTER_OPEN] = { .run = MenuStepFighterOpen },
    [STEP_FIGHTER] = { .run = MenuStepFighter },
    [STEP_ITEM_REOPEN] = { .run = MenuStepItemReopen },
    [STEP_RELIC_SLOTS_OPEN] = { .run = MenuStepRelicSlotsOpen },
    [STEP_RELIC_REMOVE_OPEN] = { .run = MenuStepRelicRemoveOpen },
    [STEP_GROUPS_REOPEN] = { .run = MenuStepGroupsReopen },
    [STEP_EQUIP_SLOTS_OPEN] = { .run = MenuStepEquipSlotsOpen },
    [STEP_REMOVE_SLOTS_OPEN] = { .run = MenuStepRemoveSlotsOpen }
};

/*
 * @routine C3:02DB MenuLeaveWhenTimeIsUp
 * WHAT IT DOES: Leaves the menu when an event's timer that may do so has run out.
 * HOW: Not while a saved game is chosen: its timer is that game's, and the answer says which game was taken.
 */
static void MenuLeaveWhenTimeIsUp(void)
{
    const EventTimer *timer = &game.timers[0];

    if (menu_request.which == MENU_MODE_LOAD || time_is_up) {
        return;
    }
    if ((timer->flags & TIMER_ENDS_BATTLE) && timer->frames == 0) {
        menu_step_next = STEP_LEAVE;
        menu_step = STEP_FADE_OUT;
        menu_request.answer = MENU_ANSWER_TIME_UP;
        time_is_up = true;
    }
}

/*
 * @routine C3:01BA MenuLoop
 * WHAT IT DOES: The menu program's loop: once a frame the present step, all tasks (hands, portraits, arrows), the
 * picture, and then the buttons and the timer.
 * HOW: A step that waits may name the next one before it is over; until then it is the one that goes on. When a screen
 * has just been opened, one frame shows it before its tasks run.
 */
Flow MenuLoop(void)
{
    enum { NEXT, STEP, DRAWS, SHOWN };
    struct { MenuStep running; } *k;
    FlowStep *step = FLOW_ENTER(k);

    for (;;) {
        switch (step->at) {
        case NEXT:
            if (menu_step == STEP_LEAVE) {
                picture_lines_off_all();
                return flow_done();
            }
            k->running = menu_step;
            menu_show_first = false;
            step->at = STEP;
            // fall through
        case STEP:
            if (steps[k->running].waits != NULL) {
                if (steps[k->running].waits() == FLOW_WAITS) {
                    return FLOW_WAITS;
                }
            } else {
                steps[k->running].run();
            }
            step->at = DRAWS;
            if (menu_show_first) {
                menu_show_first = false;
                return flow_wait();
            }
            // fall through
        case DRAWS:
            MenuTasksRun();
            step->at = SHOWN;
            return flow_wait();
        case SHOWN:
            MenuFrameEnd();
            MenuLeaveWhenTimeIsUp();
            step->at = NEXT;
            break;
        }
    }
}
