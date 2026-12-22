/*
 * battle_commands_tables.h: the tables of the battle's commands, made by
 * tools/convert/battle_commands.py: what each command is like, what a member
 * out of control does, the attacks of rages, dances and controlled monsters,
 * and how the battle's menus are laid out.
 */
#ifndef FF6_BATTLE_COMMANDS_TABLES_H
#define FF6_BATTLE_COMMANDS_TABLES_H

#include "data/battle_script_tables.h"
#include "data/data.h"

/* ---- the commands ---- */

/* The battle's commands. The first thirty are the players'; the rest come from the battle itself or a monster's
   script. An empty place in a menu, and "no command", is NO_COMMAND. */
typedef enum {
    COMMAND_FIGHT, COMMAND_ITEM, COMMAND_MAGIC, COMMAND_MORPH, COMMAND_REVERT, COMMAND_STEAL, COMMAND_CAPTURE,
    COMMAND_SWORDTECH, COMMAND_THROW, COMMAND_TOOLS, COMMAND_BLITZ, COMMAND_RUNIC, COMMAND_LORE, COMMAND_SKETCH,
    COMMAND_CONTROL, COMMAND_SLOT, COMMAND_RAGE, COMMAND_LEAP, COMMAND_MIMIC, COMMAND_DANCE, COMMAND_ROW,
    COMMAND_DEFEND, COMMAND_JUMP, COMMAND_X_MAGIC, COMMAND_COIN_TOSS, COMMAND_SUMMON, COMMAND_HEALTH, COMMAND_SHOCK,
    COMMAND_POSSESS, COMMAND_MAGITEK,
    COMMANDS_OF_PLAYERS,
    COMMAND_LORE_WITH_REQUEST = COMMANDS_OF_PLAYERS,    /* the lore Roulette, which the display is told of apart */
    COMMAND_SCRIPT,                     /* the battler acts by his script, or at random; never carried out itself */
    COMMAND_NEW_FORMATION,              /* other monsters take the place of those there */
    COMMAND_SHOW_MESSAGE,
    COMMAND_SLOW_DAMAGE,                /* poison and its like, and regeneration */
    COMMAND_SCENE,
    COMMAND_MONSTERS_COME_GO,
    COMMAND_SHOW_DIALOGUE,
    COMMAND_AIMED_SPELL,                /* a spell cast on one battler by the battle itself */
    COMMAND_SCAN,
    COMMAND_UNUSED_28,
    COMMAND_STATUS_RUNS_OUT,
    COMMAND_RUN_AWAY,
    COMMAND_SHOW_ACT_ORDER,
    COMMAND_SHOW_BATTLER,
    COMMAND_DRAIN_HELD,                 /* a monster that holds a member draws hit points from him */
    COMMAND_VARIABLE, COMMAND_VARIABLE_BIT, COMMAND_VARIOUS,
    COMMANDS = 0x34,                    /* the last three do nothing */
    NO_COMMAND = 0xFF
} BattleCommand;

/* What a player's command is like, by its number. */
typedef struct CommandData {
    bool can_be_lent;                   /* a character may be given it in the menu, who has a free place */
    bool can_be_mimicked;
    bool imps_can;                      /* an imp may give it */
    u8 aim;                             /* how it is aimed, as an attack's; AIM_OF_ITS_ATTACK */
} CommandData;
_Static_assert(sizeof(CommandData) == 4, "CommandData");
enum { AIM_OF_ITS_ATTACK = 0xFF };
extern const CommandData *command_data; /* COMMANDS_OF_PLAYERS */

/* Commands whose choice in the menu is a number of their own: it begins with this attack. */
typedef struct NumberedCommand { u8 command, first_attack; } NumberedCommand;
_Static_assert(sizeof(NumberedCommand) == 2, "NumberedCommand");
enum { NUMBERED_COMMANDS = 5 };
extern const NumberedCommand *numbered_commands;

/* Commands that a relic turns into another. */
typedef struct RelicCommand {
    u8 command, becomes;
    u8 relic;                           /* the bit of worn.effects_commands that does it */
} RelicCommand;
_Static_assert(sizeof(RelicCommand) == 3, "RelicCommand");
enum { RELIC_COMMANDS = 5 };
extern const RelicCommand *relic_commands;      /* in the order they are tried: one may lead to the next */

/* Sets of commands, a bit for each (bit_get). */
enum { COMMAND_SET_BYTES = 4 };
extern const u8 *commands_at_random;            /* a member out of control may give it */
extern const u8 *commands_when_berserk;         /* of those, the ones left when he is berserk */
extern const u8 *commands_without_targets;      /* it gets none when it is chosen; they are found when its turn comes */

/* ---- attacks by chance ---- */

extern const u8 (*control_attacks)[4];  /* MONSTER_KINDS: what it does under control, or out of it; NOTHING for none */
extern const u8 (*rage_attacks)[2];     /* 256, by the monster whose rage it is: an even chance each */
/* MONSTER_KINDS: the picture of its own special attack. A rage takes over the same. */
extern const u8 *monster_attack_looks;

enum { DANCES = 8, DANCE_STEPS = 4, BATTLE_GROUNDS = 56 };
extern const u8 (*dance_steps)[DANCE_STEPS];    /* the commonest first */
extern const u8 *dance_step_limits;     /* 3: how many of them a random byte is below is the step */
extern const u8 *dance_grounds;         /* by dance: the battle ground it brings with it */
extern const u8 *ground_dance;          /* by battle ground: the dance it teaches, which goes well on it */

enum { SLOTS_RESULTS = 8 };
extern const u8 *slots_attacks;         /* by what the reels gave: the attack, NOTHING for an esper by chance */

/* Weights of the four choices of BattlePickByWeights. Umaro has a row for each pair of relics: 1 more with the one that
   lets him throw a friend, 2 more with the one for the storm. */
enum { PICK_UMARO = 0, PICK_SIDES = 4, PICK_ROWS };
extern const u8 (*pick_weights)[4];

/* ---- the spell lists ---- */

/* How far the spells of the three schools move in the lists, for an order of them that the player chooses. */
typedef struct SpellOrderMoves { s8 attack, effect, healing; } SpellOrderMoves;
_Static_assert(sizeof(SpellOrderMoves) == 3, "SpellOrderMoves");
enum { SPELL_ORDERS = 6, SPELLS_EFFECT_FIRST = 24, SPELLS_HEALING_FIRST = 45 };
extern const SpellOrderMoves *spell_order_moves;        /* by settings.magic_order */

#endif
