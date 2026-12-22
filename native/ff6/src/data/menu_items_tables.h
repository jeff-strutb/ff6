/*
 * menu_items_tables.h: the items, for the menu, the shops, the battle and what
 * a character is worth with what he wears; the espers; and the texts that
 * explain things. Made by tools/convert/menu_items.py. What the menu's screens
 * show of them is in data/menu_items_screens.h.
 */
#ifndef FF6_MENU_ITEMS_TABLES_H
#define FF6_MENU_ITEMS_TABLES_H

#include "data/data.h"

typedef enum {
    ITEM_TOOL, ITEM_WEAPON, ITEM_BODY_ARMOUR, ITEM_SHIELD, ITEM_HELMET, ITEM_RELIC, ITEM_FOR_USE, ITEM_NO_KIND
} ItemKind;

/* What one field means only for some kinds says so. */
typedef struct ItemRecord {
    u8 kind;                            /* ItemKind */
    bool thrown;                        /* can be thrown */
    bool used_in_battle, used_in_menu;
    u16 wearers;                        /* a bit for each of the first 14 characters, and WEARERS_ bits */
    u8 learn_rate, learn_spell;         /* the spell it teaches its wearer, and how fast; 0 for none */

    /* worn: joined into `worn` (system/game.h) */
    u16 states_barred;                  /* STATE_ bits of the first two bytes */
    u8 party_effects;
    u8 states_given;                    /* the third byte of the states */
    u8 effects_figures, effects_commands, effects_magic, effects_equipment, effects_near_death;

    u8 aim;                             /* AIM_ bits: used or thrown */
    u8 element;                         /* ELEMENT_ bits: of the attack; of armour and relics those it halves */
    u8 power;                           /* attack, defence, or how much it gives */
    s8 vigor, speed, stamina, magic_power;      /* what it adds */
    s8 evasion, magic_evasion;          /* in points, by tens */

    u8 spell;                           /* that it casts: a weapon by chance after a blow, or an item used */
    bool spell_by_chance;
    bool used_up_by_spell;              /* it breaks when it is used for its spell */

    u8 weapon_flags;                    /* weapons: WEAPON_ bits (battle/battle_commands.h) */
    u8 use_flags;                       /* items for use: ITEM_USE_ bits */
    u8 hit_rate;                        /* weapons and tools */
    u8 magic_defence;                   /* armour and relics; the elements too */
    u8 absorbs, immune, weak;           /* ELEMENT_ bits */
    u8 states_kept;                     /* the second byte of the states: the wearer has them for good */
    u8 block;                           /* worn or held: how it wards off an attack */
    u8 effect;                          /* items for use: the special effect, from 0; NO_ITEM_EFFECT for none */
    u32 states_used;                    /* items for use: STATE_ bits that it lays on or takes away */
    u16 price;
} ItemRecord;
_Static_assert(sizeof(ItemRecord) == 48, "ItemRecord");
enum { ITEMS = 256, NO_ITEM_EFFECT = 0xFF };
extern const ItemRecord *item_records;  /* ITEMS */

enum {
    WEARERS_CHARACTERS = 0x3FFF,
    WEARERS_IMPS = 0x4000,              /* made for imps: anyone else has a power of 1 from it, and an imp from the rest
    */
    WEARERS_HEAVY = 0x8000              /* also for who may wear heavy things by a relic */
};

enum {
    ITEM_USE_ON_UNDEAD = 0x02,          /* does the opposite to them */
    ITEM_USE_HP = 0x08,                 /* gives hit points */
    ITEM_USE_MP = 0x10,                 /* gives magic points */
    ITEM_USE_CURES = 0x20,              /* takes states_used away */
    ITEM_USE_SHARES = 0x80              /* power is sixteenths of the most he can have */
};

/* What an esper teaches its wearer, and what it adds when he reaches a new level. */
enum { ESPERS = 27, ESPER_LESSONS = 5 };
typedef struct EsperRecord {
    struct { u8 rate, spell; } lessons[ESPER_LESSONS];      /* spell NOTHING for none */
    u8 bonus;                           /* NOTHING for none */
} EsperRecord;
_Static_assert(sizeof(EsperRecord) == 11, "EsperRecord");
extern const EsperRecord *esper_records;    /* ESPERS */

/* ---- what explains a thing ---- */

/* A text by the thing's number: letters, 1 a new line, 0 the end (MenuExplain, menu/menu_items.h). In the Japanese
   version the marks 0x1C to 0x1F have a letter of a further set behind them. */
enum { RARE_ITEMS = VER(20, 30), ESPER_BONUSES = 17 };
extern BlockSet item_texts;             /* ITEMS */
extern BlockSet rare_item_texts;        /* RARE_ITEMS */
extern BlockSet spell_texts;            /* 54 */
extern BlockSet lore_texts;             /* 24 */
extern BlockSet swordtech_texts;        /* 8 */
extern BlockSet blitz_texts;            /* 8 */
extern BlockSet esper_texts;            /* ESPERS */
extern BlockSet esper_bonus_texts;      /* ESPER_BONUSES */

#endif
