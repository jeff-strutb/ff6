/*
 * battle_script_tables.h: the monsters, the battles and the monsters' scripts,
 * made by tools/convert/battle_script.py.
 */
#ifndef FF6_BATTLE_SCRIPT_TABLES_H
#define FF6_BATTLE_SCRIPT_TABLES_H

#include "data/data.h"

/* ---- the monsters ---- */

enum { MONSTER_KINDS = 384 };

typedef struct MonsterRecord {
    u32 guards;                         /* states it never gets: STATE_ bits (battle/battle_rules.h) */
    u32 states;                         /* states it begins with */
    u32 lasting_states;                 /* those that are its own and never wear off */
    u16 hp, mp;
    u16 experience, money;
    u8 level;
    u8 speed;
    u8 attack, hit_rate;
    u8 evasion, magic_evasion;
    u8 defence, magic_defence;
    u8 magic_power;
    u8 absorbs, immune, weak;           /* elements */
    u8 weapon;                          /* the weapon its blow looks like */
    u8 special_attack;                  /* bits 0 to 5 what it does, 6 no damage, 7 it cannot be avoided */
    u8 change_group, change_chance;     /* turned into an item: the group it is drawn from, and how likely */
    u8 nature;                          /* NATURE_ bits */
    u8 traits;                          /* TRAIT_ bits */
    u8 act_marks;                       /* ACT_MARK_ bits (battle/battle_commands.h) */
    bool covers;                        /* steps in front of its own kind near death */
} MonsterRecord;
_Static_assert(sizeof(MonsterRecord) == 40, "MonsterRecord");
extern const MonsterRecord *monster_records;    /* MONSTER_KINDS */

/* The items a monster has; NOTHING for none. */
typedef struct MonsterLoot {
    u8 rare_steal, common_steal;
    u8 rare_spoil, common_spoil;        /* left behind when it falls */
} MonsterLoot;
_Static_assert(sizeof(MonsterLoot) == 4, "MonsterLoot");
extern const MonsterLoot *monster_loot;         /* MONSTER_KINDS */

/* Monsters of one name share a line in the list of enemies. A monster has here the first of those it shares its name
   with. */
extern const u16 *monster_name_kinds;           /* MONSTER_KINDS */

/* ---- the battles ---- */

enum { BATTLES = 576 };

typedef struct BattleRecord {
    u8 ways;                            /* a bit for each way the two sides may stand: 0 face to face, 1 the party
                                           taken from behind, 2 the party between its enemies, 3 they between it */
    u8 arrival;                         /* how the monsters come in, 0 to 15 */
    bool quiet_win;                     /* no tune and no scene after a win */
    bool no_reel_luck;                  /* Slot has no luck with symbol 0 */
    bool no_leaping;
    bool own_people;                    /* the battle sets up the party by a record of its own */
    u8 people;                          /* the number of that record */
    bool no_running;                    /* nobody is shown running or in the pose of an ailment */
    bool not_noted;                     /* the formation is not noted as met */
    bool plain_start;                   /* no first blow, and no message at the start */
    bool keeps_song;                    /* the song that plays goes on */
    u8 song;                            /* number in battle_songs */
} BattleRecord;
_Static_assert(sizeof(BattleRecord) == 12, "BattleRecord");
extern const BattleRecord *battle_records;      /* BATTLES */

/* The monsters of a battle's formation. The rest of the formation is the display's. */
enum { MONSTER_PLACES = 6, EMPTY_PLACE = 0x1FF };
typedef struct FormationMonsters {
    u16 monsters[MONSTER_PLACES];       /* by place; EMPTY_PLACE for an empty one */
    u8 present;                         /* a bit for each place whose monster is there from the start */
} FormationMonsters;
_Static_assert(sizeof(FormationMonsters) == 14, "FormationMonsters");
extern const FormationMonsters *formation_records;      /* BATTLES */

/* A battle that another takes the place of once something has happened in the story. */
enum { BATTLE_REPLACEMENTS = 8 };
typedef struct BattleReplacement { u16 battle, instead; } BattleReplacement;
_Static_assert(sizeof(BattleReplacement) == 4, "BattleReplacement");
extern const BattleReplacement *battle_replacements;

/* ---- the scripts ---- */

/* A step of a script: an attack's number, or an order from 0xF0 on with up to three operands. An order that takes fewer
   has in the rest what follows it in the script; some acts look at that. */
typedef struct ScriptStep { u8 order, operand[3]; } ScriptStep;
_Static_assert(sizeof(ScriptStep) == 4, "ScriptStep");
extern const ScriptStep *script_steps;          /* every script, step after step, each ended by 0xFF */

/* A monster's two scripts, as places in script_steps. A guest of the party may go by one as well. */
enum { NO_SCRIPT_STEP = 0xFFFF };
typedef struct MonsterScript {
    u16 turn;                           /* for its turns */
    u16 answer;                         /* for when somebody has acted on it; NO_SCRIPT_STEP for none */
} MonsterScript;
_Static_assert(sizeof(MonsterScript) == 4, "MonsterScript");
extern const MonsterScript *monster_scripts;    /* MONSTER_KINDS */

/* ---- commands ---- */

enum { TIMED_COMMANDS = 30 };
extern const u8 *command_waits;         /* TIMED_COMMANDS, by command: the wait between choosing and doing */

/* Which command an attack belongs to: the last of these that begins at or below its number; below them all Magic. */
enum { ATTACK_COMMANDS = 11 };
typedef struct AttackCommand { u8 first_attack, command; } AttackCommand;
_Static_assert(sizeof(AttackCommand) == 2, "AttackCommand");
extern const AttackCommand *attack_commands;

#endif
