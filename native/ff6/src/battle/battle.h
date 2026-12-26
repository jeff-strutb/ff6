/*
 * battle.h: the ground the battle stands on, for its rules (battle/), its
 * display (btlgfx/), the menu, the field and the world map: how battlers are
 * numbered, who each of them is, what the windows show, what the display is
 * asked for by name, and the doors from outside.
 *
 * It includes no other header of the battle, and each of them includes it.
 * What else belongs to a battler or an act is in the part that works it out:
 *   battle_rules.h     states, elements, sets, figures (`fighters`), ties, `attack`, how the battle ends
 *   battle_script.h    the battle's record, who is there, marks and turns, waiting acts; act records, orders, numbers
 *   battle_commands.h  commands and lists of the menus, items as the battle has them, the lines, what each hand holds
 *   battle_flow.h      the bag, the clock, the script's variables, gains
 *
 * All state declared here is defined in battle/battle_start.c, also what the
 * display alone writes.
 */
#ifndef FF6_BATTLE_H
#define FF6_BATTLE_H

#include "system/flow.h"
#include "system/game.h"

/* ==== who fights ==== */

/* A battler's number: 0 to 3 the party's members by their place, 4 to 9 the monsters by theirs. A monster's place is
   0 to 5. (The original counts battlers by twos.) */
enum {
    MEMBERS = 4,
    MONSTERS = 6,
    BATTLERS = MEMBERS + MONSTERS,
    NOBODY = 0xFF,                      /* no battler; no character */
    NO_MONSTER = 0xFFFF                 /* no kind of monster */
};

/* A set of battlers: bit n is battler n. (The original has the monsters in a byte of their own.) A set of members alone
   or of monsters alone is a u8 with bit n for the nth of them, and says so. What works on sets is in battle_rules.h. */
typedef u16 BattlerSet;

/* A battler's states: STATE_ bits (battle_rules.h). */
typedef u32 States;

/* Who he is, and what of him the clock and the windows need. The figures he fights with are `fighters`
   (battle_rules.h). What is marked "stays" lasts through a chain of battles; BattleOpen sets the rest anew. */
typedef struct Battler {
    u8 character;                       /* $3ED8: a member's character; NOBODY for an empty place. Stays */
    u8 record;                          /* $3ED9: a member's place in game.characters. Stays */
    u16 monster_number;                 /* $2001: a monster's kind; NO_MONSTER for none */
    u16 name_monster;                   /* $3380: the kind under whose name it is listed; NO_MONSTER: not listed */
    u16 wearer_bit;                     /* $3A20: a member's bit in an item's list of wearers, 0 for a guest, whose
                                           hands cannot be changed in battle. Bit 15: may wear heavy things */
    u8 speed;                           /* $3B19 */
    u16 mp_most;                        /* $3C30 */
    States lasting_states;              /* $3C6C: never wear off, by what he wears or by nature: of the second and third
                                           byte of states, and STATE_FLOAT */
    u8 near_death_relics;               /* $3C59: RELIC_LAST_ and the two behind it */
    u8 esper_aim;                       /* $3345: AIM_ bits of a member's summons; its number is member_esper */
    u8 poison_strength;                 /* $3E24: rises by 2 with each bite, up to 14 */
    u16 gauge;                          /* $3218: full when it passes 65535. While its high byte is 0 it rests */
    u16 act_wait_count;                 /* $3AB4: how much of the wait before his act is over: act_wait
                                           (battle_script.h) is measured against the high byte */
    u8 morph_left;                      /* $3B04: a member's, as his gauge shows it */
    u8 run_progress;                    /* $3D70: a member's; run_speed (battle_script.h) is added to it */
    u16 monster_experience;             /* $3D84 */
} Battler;
extern Battler battlers[BATTLERS];

/* near_death_relics, from worn.effects_near_death. Its bit 7 makes him undead (NATURE_UNDEAD). */
enum {
    RELIC_LAST_SAFE = 0x01, RELIC_LAST_SHELL = 0x02, RELIC_LAST_REFLECT = 0x04,     /* cast on him near death */
    RELIC_EXPERIENCE_TWICE = 0x08, RELIC_MONEY_TWICE = 0x10
};

/* A member's record in the saved game. Not for an empty place. */
static inline Character *member_character(u8 member) { return &game.characters[battlers[member].record]; }

extern u8 monsters_left;                /* $2F2F: a set of monsters: still in the battle. The display sets it with a
                                           formation */

/* How the two sides stand. The ways of BattleRecord have a bit for each. */
typedef enum {
    STAND_FACING,
    STAND_FROM_BEHIND,                  /* the party is taken from behind */
    STAND_PARTY_BETWEEN,                /* monsters on both sides */
    STAND_MONSTERS_BETWEEN
} SidesStand;
extern SidesStand sides_stand;          /* $201F */

/* battle_request.flags (system/game.h). */
enum {
    BATTLE_GAU_MAY_COME = 0x01,
    BATTLE_ON_VELDT = 0x02,             /* a leap is possible; no experience */
    BATTLE_KEEPS_SONG = 0x08
};

/* ==== what the windows show: the rules write it, the display reads it ==== */

typedef struct MemberPanel {
    u16 hp, hp_most, mp, mp_most;       /* $2E78, $2E80, $2E88, $2E90 */
    States states;                      /* $2E98, $2EA0 */
    u8 wait_gauge;                      /* $2022: 255 for full */
    u8 morph_gauge;                     /* $2026: 0 for none */
    u8 countdown;                       /* $202A: the number over his head and one more; 0 for none */
} MemberPanel;
extern MemberPanel member_panels[MEMBERS];
extern u16 monster_hp_shown[MONSTERS];  /* what a monster has left by what has been seen so far: `fighters` is ahead of
                                           the picture while an act is shown */

typedef struct EnemyLine { u16 monster, count; } EnemyLine;     /* NO_MONSTER for an empty line */
enum { ENEMY_LINES = 4 };
extern EnemyLine enemy_lines[ENEMY_LINES];      /* $200D, $2015 */

/* Who the members are, for their pictures and windows ($2EAE, 32 bytes apart; the rest of those is the display's). */
typedef struct MemberLook {
    u8 picture;                         /* +0: set of pictures */
    u8 name[NAME_LETTERS];              /* +1 */
    bool back_row;                      /* +23 */
    u8 character;                       /* +24: NOBODY for an empty place */
} MemberLook;
extern MemberLook member_looks[MEMBERS];

extern bool gauges_on;                  /* $2021: the windows have time gauges, not the most hit points */
extern bool command_menu_short;         /* $2F2E: the short form of the command window, by the settings */
extern bool two_weapons_allowed[MEMBERS];       /* $2E6E */
extern u8 swordtechs_known;             /* $2020: how many (the original has one less) */
enum { NO_RAGE = 0xFFFF };
extern u16 rage_list[256];              /* $257E: monsters; NO_RAGE for an empty place */
extern u8 dance_list[8];                /* $267E: NOTHING for one not known */

/* What a message names: a number, or the number of an item, an attack, a command or a member. */
enum { MESSAGE_VALUES = 4 };
extern u32 message_values[MESSAGE_VALUES];      /* $2F35 */

/* ==== what the display tells the rules ==== */

extern u16 battle_frames;               /* $0E: frames shown while the battle is not paused */
extern bool battle_menu_open;           /* $2F41: a menu that can stop the clock */
extern bool hands_changed[MEMBERS];     /* $2F30: what he holds, by the item menu; then BattleApplyNewEquipment */

/* ==== the display's services: btlgfx writes them ==== */

/* The original numbers them and has one door for all (BattleDisplayCall, BattleGfxRequest); here each is called by its
   name. While one that is a Flow runs, the display calls BattleDoorTimePasses once a frame, unless a scene holds it. */
struct BattleItem;                              /* battle_commands.h */

Flow BattleGfxRequestStart(void);               /* 0: the battle's picture, until its opening is over */
Flow BattleGfxFrameStepFull(void);              /* 1: one frame */
void BattleGfxRequestCommandWindow(u8 member, bool controls_monster);   /* 2: he gets in line for the command window */
void BattleGfxRequestCloseCommandWindow(u8 member);     /* 3 */
Flow BattleGfxRunDisplayScript(void);           /* 4: display_orders (battle_script.h), up to its end */
void BattleGfxRequestQueueItem(const struct BattleItem *change);        /* 5: a change to the bag, which the
                                                   display makes when it can; it keeps a copy */
Flow BattleGfxRequestUpdateEnemyWindow(void);   /* 6: enemy_lines have changed */
Flow BattleGfxRequestAfterWin(void);            /* 8: the members' poses and the tune */
Flow BattleGfxRequestShutDown(void);            /* 9: fades out and ends the picture */
void BattleGfxTakeItemChanges(void);            /* 10: makes the changes of 5 that still wait */
void BattleGfxRequestRedrawMenu(u8 member);     /* 11: his command window, if it is open */
Flow BattleGfxRequestClearScene(void);          /* 12 */

/* ==== doors to the battle ==== */

/* For the field and the world map: the battle that battle_request asks for, from beginning to end. */
Flow BattleDoorFight(void);

/* For the display, once a frame: the clock and the gauges go on. */
void BattleDoorTimePasses(void);

/* For the field and the menu: works out `worn` for a place in game.characters. */
void BattleDoorEquipmentStats(u8 record);

/* What a spell or an item does outside a battle, for the menu, is BattleMenuWorkOutDamage (battle_rules.h). */

#endif
