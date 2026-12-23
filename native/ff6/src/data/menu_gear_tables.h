/*
 * menu_gear_tables.h: words, windows, places of the hand and lines of the
 * screens for equipment, relics and the status, and what the best equipment and
 * the next level are worked out from; made by tools/convert/menu_gear.py.
 */
#ifndef FF6_MENU_GEAR_TABLES_H
#define FF6_MENU_GEAR_TABLES_H

#include "data/data.h"
#include "menu/menu_core.h"

/* ---- rules ---- */

enum { LEVELS_TO_GAIN = 98 };
extern const u16 *level_experience;     /* by level less 1: what the next one takes, in eighths */

enum { ITEMS_NOT_CHOSEN = 10 };
extern const u8 *items_not_chosen;      /* items the choice of the best equipment passes over */

/* Commands that relics change, in the order in which they are looked at. */
typedef struct CommandChange { u8 effect, from, to; } CommandChange;    /* effect: in WornStats.effects_commands */
_Static_assert(sizeof(CommandChange) == 3, "CommandChange");
enum { COMMAND_CHANGES = 5 };
extern const CommandChange *relic_command_changes;

/* ---- the hand: layouts, and where in the places each one's begin ---- */

enum {
    GEAR_HANDS_MAIN_MENU, GEAR_HANDS_MEMBERS, GEAR_HANDS_EQUIP_OPTIONS, GEAR_HANDS_EQUIP_SLOTS, GEAR_HANDS_LIST,
    GEAR_HANDS_RELIC_OPTIONS, GEAR_HANDS_RELIC_SLOTS, GEAR_HANDS_COMMANDS,
    GEAR_HANDS_SWORD_NAME, GEAR_HANDS_SWORD_LETTERS     /* Japanese */
};
#define GEAR_HANDS (GEAR_HANDS_SWORD_NAME + VER(0, 2))
enum {
    GEAR_PLACES_MAIN_MENU = 0,
    GEAR_PLACES_MEMBERS = GEAR_PLACES_MAIN_MENU + 7,
    GEAR_PLACES_EQUIP_OPTIONS = GEAR_PLACES_MEMBERS + 4,
    GEAR_PLACES_EQUIP_SLOTS = GEAR_PLACES_EQUIP_OPTIONS + 4,
    GEAR_PLACES_LIST = GEAR_PLACES_EQUIP_SLOTS + 4,
    GEAR_PLACES_RELIC_OPTIONS = GEAR_PLACES_LIST + 9,
    GEAR_PLACES_RELIC_SLOTS = GEAR_PLACES_RELIC_OPTIONS + 2,
    GEAR_PLACES_COMMANDS = GEAR_PLACES_RELIC_SLOTS + 2,
    GEAR_PLACES_SWORD_NAME = GEAR_PLACES_COMMANDS + 16,
    GEAR_PLACES_SWORD_LETTERS = GEAR_PLACES_SWORD_NAME + 6
};
#define GEAR_HAND_PLACES VER(GEAR_PLACES_SWORD_NAME, GEAR_PLACES_SWORD_LETTERS + 56)
extern const HandLayout *menu_gear_hand_layouts;
extern const HandPlace *menu_gear_hand_places;

/* ---- windows ---- */

enum {
    GEAR_BOXES_SCREEN,                  /* 6: equipment and relics */
    GEAR_BOX_ALL = GEAR_BOXES_SCREEN + 6,       /* what everybody wears */
    GEAR_BOXES_STATUS,                  /* 3 */
    GEAR_BOXES_COMMANDS = GEAR_BOXES_STATUS + 3,        /* 2: the commands Gogo may take; the height is filled in */
    GEAR_BOXES_SWORD = GEAR_BOXES_COMMANDS + 2  /* 3: Japanese */
};
#define GEAR_BOXES (GEAR_BOXES_SWORD + VER(0, 3))
extern const MenuBox *menu_gear_boxes;

/* ---- texts ---- */

enum {
    GEAR_TEXT_FIRST_HAND, GEAR_TEXT_SECOND_HAND,
    GEAR_TEXT_EQUIP, GEAR_TEXT_REMOVE, GEAR_TEXT_BLANK,         /* over the choices */
    GEAR_TEXT_CHANGED,                  /* the notice about the equipment, and what is done; two places */
    GEAR_TEXT_EMPTY_HIGH, GEAR_TEXT_BEST_HIGH, GEAR_TEXT_EMPTY, GEAR_TEXT_BEST,
    GEAR_TEXT_EQUIP_OPTIONS,            /* 4 */
    GEAR_TEXT_HEAD_BODY = GEAR_TEXT_EQUIP_OPTIONS + 4,          /* 2 */
    GEAR_TEXT_RELIC_OPTIONS = GEAR_TEXT_HEAD_BODY + 2,          /* 2 */
    GEAR_TEXT_RELICS = GEAR_TEXT_RELIC_OPTIONS + 2,             /* 2 */
    GEAR_TEXT_FIGURES = GEAR_TEXT_RELICS + 2,                   /* 14 */
    GEAR_TEXT_FIGURES_MORE = GEAR_TEXT_FIGURES + 14,            /* 4 */
    GEAR_TEXT_STATUS_PLAIN = GEAR_TEXT_FIGURES_MORE + 4,        /* 4 */
    GEAR_TEXT_STATUS_GREY = GEAR_TEXT_STATUS_PLAIN + 4,         /* 3 */
    GEAR_TEXT_STATUS_TITLES = GEAR_TEXT_STATUS_GREY + 3         /* GEAR_STATUS_TITLES */
};
/* From here on the numbers are not the same in the two languages. */
#define GEAR_STATUS_TITLES VER(15, 12)
#define GEAR_TEXT_STATUS_TITLES_MORE (GEAR_TEXT_STATUS_TITLES + GEAR_STATUS_TITLES)     /* 6 */
#define GEAR_TEXT_PANEL_LABELS (GEAR_TEXT_STATUS_TITLES_MORE + 6)       /* 3 for each member */
#define GEAR_TEXT_PANEL_STROKES (GEAR_TEXT_PANEL_LABELS + 12)   /* 2 for each */
/* Japanese */
#define GEAR_TEXT_ABILITIES (GEAR_TEXT_PANEL_STROKES + 8)       /* 5 */
#define GEAR_TEXT_ALL_LABELS (GEAR_TEXT_ABILITIES + 5)          /* 6 for each member */
#define GEAR_TEXT_SWORD_HEADING (GEAR_TEXT_ALL_LABELS + 24)
#define GEAR_TEXT_SWORD_GAUGE (GEAR_TEXT_SWORD_HEADING + 1)
#define GEAR_TEXTS VER(GEAR_TEXT_ABILITIES, GEAR_TEXT_SWORD_GAUGE + 1)
extern MenuTexts menu_gear_texts;

enum { FALLEN_LETTERS = 8 };
extern const u8 *text_fallen;           /* the word for a fallen member; a 0 ends it */

/* ---- places ---- */

enum { VITALS_PANELS, VITALS_STATUS = VITALS_PANELS + 4, GEAR_VITALS };
extern const VitalsPlaces *menu_gear_vitals;    /* one for each member's panel, and the status screen's */

/* What everybody wears, by GearPlace: column, and row under the member's name. */
typedef struct WornPlace { u8 x, y; } WornPlace;
_Static_assert(sizeof(WornPlace) == 2, "WornPlace");
extern const WornPlace *menu_worn_places;

/* ---- from line to line; 0 lines end each ---- */

extern const LineRun *menu_gear_spacing_lines;  /* rows of letters twelve lines apart */
extern const LineRun *menu_gear_across_lines;   /* layer 1: out of sight but for the list, the third run */
extern const LineRun *menu_gear_list_lines;     /* layer 1: six runs, three for each of the list's nine rows, one */
enum { GEAR_ACROSS_RUNS = 4 };

/* ---- the signs of ailments ---- */

enum {
    GEAR_PICTURES_AILMENTS,             /* 7: float, stone, imp, vanish, poison, zombie, darkness */
    GEAR_PICTURES_SWORD_PLACE = GEAR_PICTURES_AILMENTS + 7,     /* Japanese: the hand left on the name */
    GEAR_PICTURES_SWORD_HALVES          /* 2: the mark for each half of the letters */
};
#define GEAR_PICTURES VER(GEAR_PICTURES_SWORD_PLACE, GEAR_PICTURES_SWORD_HALVES + 2)
extern MenuPictures menu_gear_pictures;

/* ---- in Japanese: the characters' titles, and the letters of a sword technique's name ---- */

enum { CHARACTER_TITLES = 45, TITLE_LETTERS = 7 };
extern const u8 (*character_titles)[TITLE_LETTERS];     /* by Character.number */

enum { SWORD_LETTER_ROWS = 16 };
typedef struct SwordLetterRow { u16 first_tile; u8 x, y, palette; } SwordLetterRow;
_Static_assert(sizeof(SwordLetterRow) == 6, "SwordLetterRow");
extern const SwordLetterRow *sword_letter_rows;

enum { SWORD_GAUGE_PIECES = 7 };
extern const u8 *sword_gauge_pieces;
extern const LineRun *sword_letters_down_lines;         /* layer 3; the second and third runs move with the letters */
extern const LineRun *sword_letters_across_lines;       /* layer 3 */

#endif
