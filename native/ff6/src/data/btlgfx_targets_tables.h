/*
 * btlgfx_targets_tables.h: names of items, spells, attacks, commands and states,
 * the words of the battle's windows, and the looks of a list's mark. Made by
 * tools/convert/btlgfx_targets.py.
 */
#ifndef FF6_BTLGFX_TARGETS_TABLES_H
#define FF6_BTLGFX_TARGETS_TABLES_H

#include "data/battle_rules_tables.h"
#include "data/data.h"
#include "data/menu_items_tables.h"
#include "system/game.h"

/* ---- names ----
 *
 * Letters as they are stored, 0xFF in the places behind a shorter name. The rows are as wide as the English names; of a
 * Japanese one there are fewer letters. Other name tables: esper_names, dance_names and
 * monster_names (btlgfx_menus), lore_names (btlgfx_windows).
 */
extern const u8 (*item_names)[13];      /* ITEMS: the little picture of its kind, then the letters */
extern const u8 (*spell_names)[7];      /* SPELLS: the same */

/* An attack's number: the spells, then the espers, then all others, with the new ones last (data/bonus_tables.h). */
enum { FIRST_ESPER_ATTACK = 54, FIRST_OTHER_ATTACK = 0x51, OTHER_ATTACKS = ATTACKS - FIRST_OTHER_ATTACK };
extern const u8 (*attack_names)[10];    /* OTHER_ATTACKS, from FIRST_OTHER_ATTACK on */

enum { COMMAND_NAMES = 36, STATE_NAMES = 32 };
extern const u8 (*command_names)[7];    /* COMMAND_NAMES: by the command's number */
/* By these numbers, which no command has, what Fight is called when it is Kefka's, and what he alone can do
   (tools/convert/kefka_trials.py). */
enum { NAME_KEFKAS_FIGHT = 31, NAME_LAUGH, NAME_STATUES, NAME_DRAW };
extern const u8 (*state_names)[10];     /* STATE_NAMES: in the order the battle's window looks for them */
extern const u8 (*summon_act_names)[10];        /* ESPERS: what each esper does */
#define ITEM_NAME_LETTERS VER(13, 9)
#define SPELL_NAME_LETTERS VER(7, 5)
#define ATTACK_NAME_LETTERS VER(10, 8)          /* the lores', the Magitek's and the monsters' own too */
#define COMMAND_NAME_LETTERS VER(7, 6)
#define STATE_NAME_LETTERS VER(10, 7)
#define SUMMON_ACT_LETTERS VER(10, 9)
/* The word for an item's kind, in English only. A kind's number is its little picture, less FIRST_ITEM_PICTURE. */
enum { FIRST_ITEM_PICTURE = 0xD8, ITEM_KIND_NAMES = 32 };
extern const u8 (*item_kind_names)[7];  /* ITEM_KIND_NAMES */
enum { SWORDTECH_ACTS = 8 };
extern const u8 (*swordtech_act_names)[12];     /* SWORDTECH_ACTS: in English only; the Japanese player names them */

/* ---- words of the windows, in the small letters ---- */

enum { WINDOW_WORD_LETTERS = 7 };
#define HANDS_HEADING_LETTERS VER(31, 22)
extern const u8 *word_row, *word_defend;        /* WINDOW_WORD_LETTERS */
extern const u8 *hands_heading;         /* HANDS_HEADING_LETTERS: over what the two hands hold, in the item menu */

/* ---- the mark beside a list that scrolls ---- */

enum { LIST_MARK_KINDS = 3 };           /* by ListBarKind (btlgfx_menus.h) */
typedef struct MarkLook { u16 tile; bool hflip, vflip; } MarkLook;      /* tile: as Sprite.tile */
_Static_assert(sizeof(MarkLook) == 4, "MarkLook");
extern const MarkLook (*list_mark_looks)[2];    /* LIST_MARK_KINDS: two that take turns */

#endif
