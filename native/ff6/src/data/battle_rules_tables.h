/*
 * battle_rules_tables.h: the attacks and how a command comes to one, made by
 * tools/convert/battle_rules.py; also what enemies turn into and what is
 * sketched of them.
 */
#ifndef FF6_BATTLE_RULES_TABLES_H
#define FF6_BATTLE_RULES_TABLES_H

#include "data/data.h"

/* ---- the attacks ---- */

/* An attack: a spell, an esper's, a lore, an enemy's own, or the bare blow. The one being carried out, which can also
   be a weapon's or an item's, is `attack` (battle/battle_rules.h). */
typedef struct AttackRecord {
    u8 aim;                             /* AIM_ bits */
    u8 element;                         /* ELEMENT_ bits */
    u8 flags_1, flags_2, flags_3;       /* ATTACK_ bits */
    u8 mp_cost;
    u8 power;                           /* with ATTACK_BY_FRACTION sixteenths of the most points */
    u8 flags_4;
    u8 hit_rate;                        /* HIT_ALWAYS; with ATTACK_BY_LEVEL what a level must divide by */
    u8 effect;                          /* AttackEffect */
    u32 states;                         /* STATE_ bits that it sets, takes away or turns over */
} AttackRecord;
_Static_assert(sizeof(AttackRecord) == 16, "AttackRecord");
enum { ATTACKS = 267, HIT_ALWAYS = 0xFF };
extern const AttackRecord *attack_records;      /* ATTACKS */

/* flags_1 */
enum {
    ATTACK_PHYSICAL = 0x01,             /* strength against defence, else magic power against magic defence */
    ATTACK_KILLS = 0x02,                /* at a stroke: those safe from sudden death are missed */
    ATTACK_ON_FALLEN = 0x04,            /* may be aimed at them, and misses who is neither fallen nor undead, or both;
                                           its fractions are of the most points, not of those left */
    ATTACK_TURNED_BY_UNDEAD = 0x08,     /* on them it does the opposite */
    ATTACK_AIMS_AFRESH = 0x10,          /* takes a side by chance, whatever was chosen */
    ATTACK_IGNORES_DEFENCE = 0x20,
    ATTACK_NOT_SHARED = 0x40,           /* as strong on each of several targets as on one */
    ATTACK_NOT_AT_PARTY = 0x80
};
/* flags_2 */
enum {
    ATTACK_IN_MENU = 0x01,              /* can be cast outside battle too */
    ATTACK_NOT_REFLECTED = 0x02,
    ATTACK_CAN_BE_LEARNT = 0x04,        /* a lore, by one who sees it */
    ATTACK_CAN_BE_CAUGHT = 0x08,        /* by Runic */
    /* 0x10 is set in two of the attacks and never read */
    ATTACK_FINDS_OTHERS = 0x20,         /* takes new targets when none of those chosen is left */
    ATTACK_ENDS_ATTACKER = 0x40,        /* who falls by it */
    ATTACK_ON_MP = 0x80                 /* works on magic points, not on hit points */
};
/* flags_3 */
enum {
    ATTACK_HEALS = 0x01,
    ATTACK_DRAINS = 0x02,
    ATTACK_CLEARS_STATES = 0x04,        /* with neither of these two it sets them */
    ATTACK_TURNS_STATES = 0x08,
    ATTACK_BY_STAMINA = 0x10,           /* the target's stamina may ward it off */
    ATTACK_NEVER_MISSES = 0x20,
    ATTACK_BY_LEVEL = 0x40,             /* hits who has a level that hit_rate divides */
    ATTACK_BY_FRACTION = 0x80
};
/* flags_4 */
enum {
    ATTACK_NEEDS_STATES = 0x01,         /* misses one who can take none of its states */
    ATTACK_HAS_MESSAGE = 0x02           /* shown after it when an enemy uses it, by the attack's number */
};

/* Aiming bytes, of attacks, commands and items. AIM_SELF counts only when it stands alone. */
enum {
    AIM_SELF = 0x02,                    /* the user; with others: stays on one side */
    AIM_ALL = 0x04,                     /* everybody on both sides */
    AIM_SIDE = 0x08,                    /* everybody of a side; with AIM_ALL too */
    AIM_ONE_OR_SIDE = 0x20,             /* as chosen; when nobody chooses, by chance */
    AIM_OTHER_SIDE = 0x40               /* begins on the enemies' side */
};

/* ---- from a command to its attack ---- */

typedef enum { LOAD_PLAIN, LOAD_ITEM, LOAD_ATTACK, LOAD_TOOL } CommandLoader;

typedef struct CommandLoad {
    u8 rules;                           /* AIM_RULE_ bits it begins with (battle/battle_rules.h) */
    u8 loader;                          /* CommandLoader: what the number given with the command is */
} CommandLoad;
_Static_assert(sizeof(CommandLoad) == 2, "CommandLoad");
enum { COMMAND_LOADS = 30 };
extern const CommandLoad *command_loads;        /* by the players' commands; all others are LOAD_PLAIN without rules */

/* Tools that are attacks; the others work as items. */
typedef struct ToolAttack { u8 item, attack; } ToolAttack;
_Static_assert(sizeof(ToolAttack) == 2, "ToolAttack");
enum { TOOL_ATTACKS = 5 };
extern const ToolAttack *tool_attacks;

/* ---- enemies ---- */

/* Changing an enemy into an item: the chance in 256 and the group of items are in its record. */
enum { CHANGE_CHANCES = 8, CHANGE_GROUPS = 32 };
extern const u8 *change_to_item_chances;
extern const u8 (*change_to_items)[4];  /* an even chance each */

enum { SKETCHES = 423 };
/* By monster: the attack that comes three times in four, and the other. */
typedef struct SketchAttacks { u8 rare, usual; } SketchAttacks;
_Static_assert(sizeof(SketchAttacks) == 2, "SketchAttacks");
extern const SketchAttacks *sketch_attacks;

#endif
