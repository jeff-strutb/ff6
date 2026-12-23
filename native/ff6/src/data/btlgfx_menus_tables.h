/*
 * btlgfx_menus_tables.h: names of espers, dances and monsters, the texts of the
 * lists' rows, the reels, the places of the hand, the small letters. Made by
 * tools/convert/btlgfx_menus.py.
 */
#ifndef FF6_BTLGFX_MENUS_TABLES_H
#define FF6_BTLGFX_MENUS_TABLES_H

#include "data/data.h"
#include "system/game.h"
#include "video/picture.h"

/* ---- names: letters as they are stored, 0xFF in the places behind a shorter one; the Japanese ones are
   shorter, and their rows as wide ---- */

enum { ESPER_NAMES = 31, DANCE_NAMES = 8, MONSTER_NAMES = 455 };
enum { ESPER_NAME_LETTERS = 8 };
#define DANCE_NAME_LETTERS VER(12, 8)
#define MONSTER_NAME_LETTERS VER(10, 8)
extern const u8 (*esper_names)[8];              /* ESPER_NAMES */
extern const u8 (*dance_names)[12];     /* DANCE_NAMES */
extern const u8 (*monster_names)[10];   /* MONSTER_NAMES */

/* ---- what a row of each list says ----
 *
 * Letters and codes with the places for numbers and colours still to be filled in, up to a 0 (windows' codes; an
 * operand may be 0). The operand of code 4, colours, is a palette of layer 3.
 */
enum { ROW_CODES = 24 };                        /* room for the longest */
extern const u8 *spell_row_text;                /* two spells, three in Japanese */
extern const u8 *lore_row_text;                 /* one, two in Japanese */
extern const u8 *magitek_row_text;
extern const u8 *dance_row_text;
extern const u8 *rage_row_text;
extern const u8 *item_row_text;                 /* one item, its count and kind; Japanese: two items and their counts */
extern const u8 *item_pair_row_text;            /* two items, without counts in English: hands, tools */
extern const u8 *esper_row_text;

/* ---- the steps of the menus ---- */

enum { MENU_STEP_LISTS = 19 };
extern const u8 (*menu_step_lists)[4];          /* MENU_STEP_LISTS: what menu_steps begins with, by StepsThen */

/* ---- where the hand stands ---- */

typedef struct MenuHandPlace { u8 x, y; } MenuHandPlace;
extern const MenuHandPlace *control_hand_places;    /* 4: on the attacks of a controlled monster */
extern const MenuHandPlace *command_hand_places;    /* 4: on the commands, one below the other */
extern const MenuHandPlace *cross_hand_places;      /* 4: on the commands in a cross */
extern const u8 *spell_hand_columns;            /* 3: across, by the cursor's column; so are the others */
extern const u8 *hand_menu_columns;             /* 2 */
extern const u8 *tools_hand_columns;            /* 2 */
extern const u8 *item_menu_columns;             /* 2 */
extern const u8 *rage_hand_columns;             /* 2 */
extern const u8 *dance_hand_columns;            /* 2 */
extern const u8 *lore_hand_columns;             /* 2 */
extern const u8 *list_hand_rows;                /* 4: down, by the cursor's row */

/* ---- attacks of the Magitek armour ---- */

enum { MAGITEK_ATTACKS = 8 };
extern const u8 *magitek_targeting;             /* how each is aimed */
extern const u8 *magitek_attacks_full;          /* Terra's */
extern const u8 *magitek_attacks_short;         /* everybody else's; NOTHING for none */

/* ---- the reels ---- */

enum { REELS = 3, REEL_SYMBOLS = 16, SLOT_SYMBOLS = 6 };
extern const u8 (*slot_reels)[REEL_SYMBOLS];    /* REELS: the symbols as they follow each other */
extern const Cell *slot_picture_cells;          /* SLOT_SYMBOLS: the upper left of each one's 4 by 2 cells;
                                                   TILES_SPRITES is still to be added */
extern const u8 *slot_luck_masks;               /* SLOT_SYMBOLS: the bits of the luck that must be clear for it */

/* ---- the labels ---- */

#define LABEL_ROWS VER(3, 2)
extern const Cell (*label_cells)[7];            /* LABEL_ROWS: beside the magic list; TILES_SPRITES is not in yet */

/* ---- gauges and figures ---- */

enum { GAUGE_FILLINGS = 32 };
extern const u8 (*gauge_tiles)[4];              /* GAUGE_FILLINGS: letters for the middle of a gauge, by its filling */
enum { TECH_FIGURE_COLOURS = 15 };
extern const u8 *tech_figure_colors;            /* TECH_FIGURE_COLOURS: palettes on layer 3; the figure of technique n,
                                                   of 8, has [7 - (how many are known - 1) + n] */

/* ---- the small letters ---- */

enum { SMALL_LETTERS = 256 };
extern const Tile *small_letters;               /* SMALL_LETTERS, for battle_letters from LETTERS_FONT on */

#endif
