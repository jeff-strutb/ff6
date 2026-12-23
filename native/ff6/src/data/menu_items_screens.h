/*
 * menu_items_screens.h: what the bag's and the skills' screens show: orders of
 * lists, names, texts, windows, the hand's places and the lines; made by
 * tools/convert/menu_items.py and bound in data/menu_items_tables.c.
 */
#ifndef FF6_MENU_ITEMS_SCREENS_H
#define FF6_MENU_ITEMS_SCREENS_H

#include "data/menu_items_tables.h"
#include "menu/menu_core.h"

/* ---- lists and names ---- */

/* The kinds of things in the order of a bag that is arranged, by the sign before their names. */
enum { ARRANGE_KINDS = 17 };
extern const u8 *arrange_kinds;

#define RARE_NAME_LETTERS VER(13, 8)
extern const u8 (*rare_item_names)[13];      /* RARE_ITEMS */

/* The battle command that goes with each kind of skill, by SkillKind (menu/menu_items.h); the espers have magic's. */
extern const u8 *skill_kind_commands;   /* 7 */

/* The spells' three kinds in the orders of the settings: the first spell of each, then NOTHING. */
enum { MAGIC_ORDERS = 6 };
extern const u8 (*magic_orders)[4];

extern const u8 *esper_list_order;      /* ESPERS: each one's place in the list */

#define BONUS_NAME_LETTERS VER(9, 8)
extern const u8 (*esper_bonus_names)[9];   /* ESPER_BONUSES */

/* The buttons of each blitz as cells of layer 1; tile 0 behind the last. */
enum { BLITZ_SIGNS = 10 };
extern const Cell (*blitz_signs)[BLITZ_SIGNS];  /* 8 */

/* ---- texts ---- */

/* Placed texts, for MenuTextHere(&menu_items_texts, ITEMS_TEXT_..., colour). */
typedef enum ItemsText {
    ITEMS_TEXT_TITLE,
    ITEMS_TEXT_CHOICES,                 /* 3: use, arrange, rare */
    ITEMS_TEXT_KINDS_BLANK = ITEMS_TEXT_CHOICES + 3,
    ITEMS_TEXT_DETAILS,                 /* 14, and 4 more */
    ITEMS_TEXT_DETAILS_MORE = ITEMS_TEXT_DETAILS + 14,
    ITEMS_TEXT_ELEMENTS = ITEMS_TEXT_DETAILS_MORE + 4,          /* 4: halved, absorbed, without effect, weak */
    ITEMS_TEXT_ATTACK = ITEMS_TEXT_ELEMENTS + 4,                /* a weapon's elements */
    ITEMS_TEXT_RUNIC, ITEMS_TEXT_TWO_HANDS, ITEMS_TEXT_SWORDTECH,       /* what a weapon can be used with */
    ITEMS_TEXT_POWER_SECRET,
    ITEMS_TEXT_OWNED,
    ITEMS_TEXT_MP_NEEDED                /* VER(2, 1) */
} ItemsText;
/* From here on the numbers are not the same in the two languages. */
#define ITEMS_TEXT_WORN_BLANK (ITEMS_TEXT_MP_NEEDED + VER(2, 1))        /* over the message that an esper is taken */
#define ITEMS_TEXT_SKILLS (ITEMS_TEXT_WORN_BLANK + 1)           /* 7, by SkillKind */
#define ITEMS_TEXT_MEMBER (ITEMS_TEXT_SKILLS + 7)               /* 3: level, hit points, magic points */
#define ITEMS_TEXT_STROKES (ITEMS_TEXT_MEMBER + 3)              /* 2 */
#define ITEMS_TEXT_MAGIC (ITEMS_TEXT_STROKES + 2)               /* VER(1, 2): the lists' headings */
#define ITEMS_TEXT_SWORDTECHS (ITEMS_TEXT_MAGIC + VER(1, 2))
#define ITEMS_TEXT_BLITZES (ITEMS_TEXT_SWORDTECHS + 1)
#define ITEMS_TEXT_DANCES (ITEMS_TEXT_SWORDTECHS + 2)
#define ITEMS_TEXT_ESPERS (ITEMS_TEXT_SWORDTECHS + 3)
#define ITEMS_TEXT_LORES (ITEMS_TEXT_SWORDTECHS + 4)
#define ITEMS_TEXT_RAGES (ITEMS_TEXT_SWORDTECHS + 5)
#define ITEMS_TEXT_ESPER_PAGE (ITEMS_TEXT_SWORDTECHS + 6)       /* 2: how fast, how far */
#define ITEMS_TEXTS (ITEMS_TEXT_ESPER_PAGE + 2)
extern MenuTexts menu_items_texts;

/* Words that go into texts put together; a 0 ends each. */
extern const u8 *item_users_words;      /* behind an item's name: who can use it */
extern const u8 *esper_worn_words;      /* behind the name of who wears an esper */
extern const u8 *esper_bonus_words;     /* in front of an esper's bonus */

/* ---- the hand, windows, places ---- */

typedef enum ItemsHand {
    ITEMS_HAND_BAG, ITEMS_HAND_RARE, ITEMS_HAND_OPTIONS,
    ITEMS_HAND_SKILLS, ITEMS_HAND_MAGIC, ITEMS_HAND_EIGHT, ITEMS_HAND_LORES, ITEMS_HAND_ESPERS, ITEMS_HAND_RAGES,
    ITEMS_HAND_ESPER_PAGE,
    ITEMS_HANDS
} ItemsHand;
typedef struct ItemsHandRecord { HandLayout layout; u16 places; } ItemsHandRecord;      /* the first of its places */
_Static_assert(sizeof(ItemsHandRecord) == 8, "ItemsHandRecord");
extern const ItemsHandRecord *menu_items_hands;
extern const HandPlace *menu_items_hand_places;
static inline const HandLayout *items_hand_layout(ItemsHand hand) { return &menu_items_hands[hand].layout; }
static inline const HandPlace *items_hand_places(ItemsHand hand)
{
    return menu_items_hand_places + menu_items_hands[hand].places;
}

typedef enum ItemsBox {
    ITEMS_BOX_BAG = 0, ITEMS_BOX_USE = 6, ITEMS_BOX_CAST = 9, ITEMS_BOX_SKILLS = 12, ITEMS_BOXES = 21
} ItemsBox;                             /* the first of a screen's windows */
extern const MenuBox *menu_items_boxes;

enum { ITEM_USERS = 14 };
extern const MenuPlace *item_user_places;       /* for the names of those who can use an item */
extern const VitalsPlaces *skills_vitals;       /* 1 */

/* ---- from line to line; 0 lines end each ---- */

/* The bag's screen and the skills': layer 1's scroll across and down, layer 3's down. What becomes of a list's lines is
   with MenuListLines (menu/menu_items.h). */
extern const LineRun *item_across_lines, *item_list_lines, *item_letter_lines;
extern const LineRun *skill_across_lines, *skill_list_lines, *skill_letter_lines;

/* How far each of a row's three runs of lines goes in a frame while the list slides: the three frames of the way on,
   the last one first, then those of the way back. */
enum { SLIDE_FRAMES = 3 };
extern const s16 (*list_slides)[2 * SLIDE_FRAMES];      /* 3 */

#endif
