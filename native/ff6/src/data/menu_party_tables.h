/*
 * menu_party_tables.h: texts, windows and places of the main menu, the
 * settings, the screen where parties are formed and the last battle's order;
 * made by tools/convert/menu_party.py.
 */
#ifndef FF6_MENU_PARTY_TABLES_H
#define FF6_MENU_PARTY_TABLES_H

#include "data/data.h"
#include "data/menu_core_tables.h"
#include "menu/menu.h"
#include "menu/menu_core.h"

/* ---- the texts, each at its place ---- */

typedef enum PartyText {
    /* the main menu */
    PARTY_TEXT_TIME, PARTY_TEXT_STEPS, PARTY_TEXT_ORDER, PARTY_TEXT_GP, PARTY_TEXT_COLON,
    PARTY_TEXT_ITEM, PARTY_TEXT_SKILLS, PARTY_TEXT_RELIC, PARTY_TEXT_STATUS,
    PARTY_TEXT_EQUIP, PARTY_TEXT_CONFIG, PARTY_TEXT_SAVE,
    PARTY_TEXT_THIS_DATA,               /* 4 */
    PARTY_TEXT_ERASING_DATA = PARTY_TEXT_THIS_DATA + 4,         /* 5 */

    /* the settings' first page: headings and names, and the choices that are always white */
    PARTY_TEXT_CONFIG_TITLE = PARTY_TEXT_ERASING_DATA + 5,
    PARTY_TEXT_CONFIG_NAMES,            /* 9 */
    PARTY_TEXT_FAST = PARTY_TEXT_CONFIG_NAMES + 9, PARTY_TEXT_SLOW,
    /* the choices, the first and the second */
    PARTY_TEXT_ACTIVE, PARTY_TEXT_WAIT,
    PARTY_TEXT_BATTLE_SPEEDS, PARTY_TEXT_MESSAGE_SPEEDS,
    PARTY_TEXT_COMMANDS_WINDOW, PARTY_TEXT_COMMANDS_SHORT,
    PARTY_TEXT_GAUGE_ON, PARTY_TEXT_GAUGE_OFF,
    PARTY_TEXT_STEREO, PARTY_TEXT_MONO,
    PARTY_TEXT_CURSOR_RESET, PARTY_TEXT_CURSOR_MEMORY,
    PARTY_TEXT_REEQUIP_OPTIMUM, PARTY_TEXT_REEQUIP_EMPTY,
    PARTY_TEXT_PADS_SINGLE, PARTY_TEXT_PADS_MULTIPLE,
    /* the second page */
    PARTY_TEXT_CONFIG_TWO_NAMES,        /* 3 */
    PARTY_TEXT_COLOUR_BARS = PARTY_TEXT_CONFIG_TWO_NAMES + 3,   /* 3: empty */
    PARTY_TEXT_COLOUR_LETTERS = PARTY_TEXT_COLOUR_BARS + 3,     /* 3 of the bars, 3 marks of the kinds of magic */
    PARTY_TEXT_MAGIC_ORDERS = PARTY_TEXT_COLOUR_LETTERS + 6, PARTY_TEXT_DESIGNS,
    PARTY_TEXT_WINDOW_COLOURS, PARTY_TEXT_NO_ARROWS,
    PARTY_TEXT_COLOUR_FONT, PARTY_TEXT_COLOUR_WINDOW,
    /* whose pad */
    PARTY_TEXT_PADS_HEADING,
    PARTY_TEXT_PADS,                    /* for each member the first pad and the second */

    /* the parties */
    PARTY_TEXT_LINEUP = PARTY_TEXT_PADS + 2 * MENU_MEMBERS,
    PARTY_TEXT_FORM_GROUPS, PARTY_TEXT_GROUPS_NEEDED, PARTY_TEXT_NO_ONE_THERE,
    PARTY_TEXT_VITALS,                  /* 5: level, hit and magic points; the strokes are the last two */
    PARTY_TEXT_VITALS_STROKES = PARTY_TEXT_VITALS + 3,

    PARTY_TEXT_LAST_ORDER = PARTY_TEXT_VITALS_STROKES + 2,      /* 3 */

    PARTY_TEXTS_BOTH = PARTY_TEXT_LAST_ORDER + 3,
#if JP
    /* what the buttons do */
    PARTY_TEXT_BUTTONS_USUAL = PARTY_TEXTS_BOTH, PARTY_TEXT_BUTTONS_OWN,
    PARTY_TEXT_BUTTONS_HEADINGS,        /* 8 */
    PARTY_TEXT_BUTTONS_NAMES = PARTY_TEXT_BUTTONS_HEADINGS + 8,         /* 7 */
    PARTY_TEXT_BUTTONS_JOBS = PARTY_TEXT_BUTTONS_NAMES + 7,     /* for each of the seven buttons the six jobs */
    PARTY_TEXTS = PARTY_TEXT_BUTTONS_JOBS + 7 * 6
#else
    PARTY_TEXTS = PARTY_TEXTS_BOTH
#endif
} PartyText;

typedef enum PartyPictures { PARTY_PICTURES_PAGE_DOWN, PARTY_PICTURES_PAGE_UP, PARTY_PICTURES } PartyPictures;

/* ---- windows ---- */

typedef enum PartyBox {
    PARTY_BOX_LIST, PARTY_BOX_TIME, PARTY_BOX_STEPS, PARTY_BOX_MEMBERS, PARTY_BOX_QUESTION, PARTY_BOX_ORDER,
    PARTY_BOX_ORDER_EDGE,
    PARTY_BOX_CONFIG,                   /* 2 */
    PARTY_BOX_PADS = PARTY_BOX_CONFIG + 2,
    PARTY_BOX_GROUPS_BACK, PARTY_BOX_GROUPS_HEADING, PARTY_BOX_GROUPS_TITLE, PARTY_BOX_GROUPS_VITALS,
    PARTY_BOX_GROUPS_POOL,
    PARTY_BOX_GROUPS_FIRST,             /* 3 */
    PARTY_BOX_LAST_ORDER = PARTY_BOX_GROUPS_FIRST + 3,
    PARTY_BOX_BUTTONS,                  /* 2, Japanese version */
    PARTY_BOXES = PARTY_BOX_BUTTONS + VER(0, 2)
} PartyBox;
extern const MenuBox *party_boxes;

/* ---- the hand: layouts, and where in the places each one's begin ---- */

enum {
    PARTY_HANDS_POOL, PARTY_HANDS_ONE_GROUP, PARTY_HANDS_TWO_GROUPS, PARTY_HANDS_THREE_GROUPS, PARTY_HANDS_LAST_ORDER,
    PARTY_HANDS
};
enum {
    PARTY_PLACES_POOL = 0,
    PARTY_PLACES_ONE_GROUP = PARTY_PLACES_POOL + 16,
    PARTY_PLACES_TWO_GROUPS = PARTY_PLACES_ONE_GROUP + 4,
    PARTY_PLACES_THREE_GROUPS = PARTY_PLACES_TWO_GROUPS + 8,
    PARTY_PLACES_LAST_ORDER = PARTY_PLACES_THREE_GROUPS + 12,
    PARTY_HAND_PLACES = PARTY_PLACES_LAST_ORDER + 14
};
extern const HandLayout *party_hand_layouts;
extern const HandPlace *party_hand_places;

/* ---- from line to line; 0 lines end each ---- */

extern const LineRun *main_menu_lines;          /* layer 3's scroll down */
extern const LineRun *group_vitals_lines;       /* layer 1's */
extern const MaskRun *config_mask_lines;        /* window 2's edges */
extern const MaskRun *pads_mask_lines;
#if JP
extern const LineRun *buttons_lines;            /* layer 3's scroll down */
#endif

/* ---- the settings ---- */

extern const u16 *config_bar_colours;           /* 16, from COLOURS_WINDOWS on while the settings are shown */
extern const u16 (*window_first_colours)[7];    /* 8: each window design's colours as the game comes with them */
enum { MAGIC_KINDS = 3, CONFIG_MAGIC_ORDERS = 6, MAGIC_KIND_LETTERS = VER(10, 4) };
extern const u8 (*magic_kind_names)[MAGIC_KIND_LETTERS + 1];    /* healing, attack, effect; a 0 ends each */
extern const u8 (*config_magic_orders)[MAGIC_KINDS];            /* by the setting: the kinds from the top */

/* ---- the parties ---- */

extern const u8 *group_columns_down;            /* 8: the column among three parties below a column of those in none */
extern const u8 *group_columns_up;              /* 6: and back */
extern const HandPlace *group_pool_figures;     /* 16: where the figures of those in no party stand */
extern const HandPlace *group_figures;          /* 4: where a party's stand in the first one's window */
extern const VitalsPlaces *group_vitals_places;

#endif
