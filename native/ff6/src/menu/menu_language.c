/* menu_language.c: a menu's screen opened anew in the other language (system/language.h). */
#include "menu/ending_scenes.h"
#include "menu/menu_core.h"
#include "menu/menu_gear.h"
#include "menu/menu_items.h"
#include "menu/menu_party.h"
#include "menu/menu_shops.h"
#include "system/language.h"

/* The step that opens the screen of each step that may be left at any time. What was chosen first on a screen is chosen
   again. The other steps are 0, STEP_FADE_OUT: they fade, slide or tell something for a while, and end by themselves,
   but for the naming of a sword technique, which is there in one language alone and is finished in it. */
static const u8 opened_by[STEP_COUNT] = {
    [STEP_MAIN] = STEP_MAIN_OPEN, [STEP_MEMBER_CHOOSE] = STEP_MAIN_OPEN, [STEP_MEMBERS_ALL] = STEP_MAIN_OPEN,
    [STEP_ORDER_FIRST] = STEP_MAIN_OPEN, [STEP_ORDER_SECOND] = STEP_MAIN_OPEN, [STEP_BACK_ONLY] = STEP_MAIN_OPEN,

    [STEP_ITEM] = STEP_ITEM_OPEN, [STEP_BAG_OPTIONS] = STEP_ITEM_OPEN, [STEP_BAG_SECOND] = STEP_ITEM_OPEN,
    [STEP_RARE_LIST] = STEP_ITEM_OPEN, [STEP_ITEM_DETAILS] = STEP_ITEM_OPEN, [STEP_ITEM_USERS] = STEP_ITEM_OPEN,
    [STEP_ITEM_USE] = STEP_ITEM_USE_OPEN,

    [STEP_SKILLS] = STEP_SKILLS_OPEN, [STEP_MAGIC_LIST] = STEP_SKILLS_OPEN, [STEP_LORE_LIST] = STEP_SKILLS_OPEN,
    [STEP_DANCE_LIST] = STEP_SKILLS_OPEN, [STEP_RAGE_LIST] = STEP_SKILLS_OPEN, [STEP_BLITZ_LIST] = STEP_SKILLS_OPEN,
    [STEP_SWORDTECH_LIST] = STEP_SKILLS_OPEN, [STEP_ESPER_LIST] = STEP_SKILLS_OPEN,
    [STEP_ESPER_PAGE] = STEP_SKILLS_OPEN, [STEP_SPELL_ON_ONE] = STEP_SKILLS_OPEN,
    [STEP_SPELL_ON_ALL] = STEP_SKILLS_OPEN,

    [STEP_STATUS] = STEP_STATUS_OPEN, [STEP_COMMAND_CHOICE] = STEP_STATUS_OPEN, [STEP_LOOK] = STEP_LOOK_OPEN,

    [STEP_SETTINGS] = STEP_CONFIG_OPEN, [STEP_PADS] = STEP_PADS_OPEN_OWN, [STEP_BUTTONS] = STEP_CONFIG_OPEN,
    [STEP_ARRANGE_MEMBER] = STEP_ARRANGE_OPEN, [STEP_ARRANGE_FIRST] = STEP_ARRANGE_OPEN,
    [STEP_ARRANGE_SECOND] = STEP_ARRANGE_OPEN,

    [STEP_EQUIP_OPTIONS] = STEP_EQUIP_OPEN, [STEP_EQUIP_SLOT] = STEP_EQUIP_SLOTS_OPEN,
    [STEP_EQUIP_ITEM] = STEP_EQUIP_SLOTS_OPEN, [STEP_REMOVE_SLOT] = STEP_REMOVE_SLOTS_OPEN,
    [STEP_RELIC_CHOICES] = STEP_RELIC_OPEN, [STEP_RELIC_SLOT] = STEP_RELIC_SLOTS_OPEN,
    [STEP_RELIC_ITEM] = STEP_RELIC_SLOTS_OPEN, [STEP_RELIC_REMOVE_SLOT] = STEP_RELIC_REMOVE_OPEN,
    [STEP_PARTY_GEAR] = STEP_PARTY_GEAR_OPEN,

    [STEP_GROUPS_FIRST] = STEP_GROUPS_REOPEN, [STEP_GROUPS_SECOND] = STEP_GROUPS_REOPEN,
    [STEP_LAST_ORDER] = STEP_LAST_ORDER_REOPEN,

    [STEP_SAVE_CHOOSE] = STEP_SAVE_OPEN, [STEP_SAVE_ASK] = STEP_SAVE_ASK_OPEN,
    [STEP_SAVE_ASK_AGAIN] = STEP_SAVE_ASK_OPEN, [STEP_LOAD_CHOOSE] = STEP_LOAD_OPEN,
    [STEP_LOAD_ASK] = STEP_LOAD_ASK_OPEN,

    [STEP_SHOP_CHOICE] = STEP_SHOP_OPEN, [STEP_SHOP_BUY_LIST] = STEP_SHOP_OPEN,
    [STEP_SHOP_BUY_AMOUNT] = STEP_SHOP_OPEN, [STEP_SHOP_SELL_CHOOSE] = STEP_SHOP_OPEN,
    [STEP_SHOP_SELL_NUMBER] = STEP_SHOP_OPEN,
    [STEP_BET] = STEP_BET_OPEN, [STEP_FIGHTER] = STEP_FIGHTER_OPEN, [STEP_NAME] = STEP_NAME_OPEN
};

/* What the opening steps take as given, which the one before them on the usual way has set. */
static void prepare_for(MenuStep from)
{
    switch (from) {
    case STEP_SETTINGS:
    case STEP_BUTTONS:
    case STEP_PADS:
    case STEP_ARRANGE_MEMBER:
    case STEP_ARRANGE_FIRST:
    case STEP_ARRANGE_SECOND:
        menu_row_kept = 0;              /* the settings are not in the same rows */
        break;
    case STEP_ITEM_USE:                 /* the bag has not as many columns, and opens at its top after this */
        menu_list_kept = (ListPlaceKept){ 0 };
        break;
    case STEP_LOOK:
        MenuLookLeave();
        break;
    case STEP_GROUPS_FIRST:
    case STEP_GROUPS_SECOND:
        group_hand_kept = (HandChoice){ menu_hand.column, menu_hand.row };
        break;
    case STEP_SAVE_CHOOSE:
        save_cursor_place = menu_saved_place;
        break;
    case STEP_BET:                      /* the opening step puts what was bet back into the bag, and this one has */
        colosseum.bet = NOTHING;
        break;
    default:
        break;
    }
}

/* The pictures and letters as MenuSetup loads them, and nothing on the screen but the hand. */
static void clear_screen(void)
{
    enum { OF_LAST_SCREEN = HAND_CHOSEN | HAND_SECOND | HAND_ALL_MEMBERS | HAND_MEMBER_MOVES | LIST_SLIDES | ARROWS };

    MenuScreenOff();
    picture_lines_off_all();
    MenuWindowShading(SHADING_WHOLE);
    MenuWindowMaskStart();
    MenuTasksClear();
    MenuLoadForMode();
    MenuWindowDesignSet();
    MenuLetterColourSet();
    menu_shows = (MenuShows){ .hand = true };
    menu_hands_shown = (u8)((menu_hands_shown & ~OF_LAST_SCREEN) | HAND_MAIN);
}

void MenuFollowLanguage(void)
{
    MenuStep from = menu_step;

    if (!language_may_change() || opened_by[from] == STEP_FADE_OUT) {
        return;
    }
    prepare_for(from);
    language_change();
    clear_screen();
    menu_step = (MenuStep)opened_by[from];
}
