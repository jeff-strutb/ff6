/* battle_commands_tables.c: binds the tables of battle_commands_tables.h, made by tools/convert/battle_commands.py. */
#include "data/battle_commands_tables.h"

const CommandData *command_data;
const NumberedCommand *numbered_commands;
const RelicCommand *relic_commands;
const u8 *commands_at_random;
const u8 *commands_when_berserk;
const u8 *commands_without_targets;
const u8 (*control_attacks)[4];
const u8 (*rage_attacks)[2];
const u8 *monster_attack_looks;
const u8 (*dance_steps)[DANCE_STEPS];
const u8 *dance_step_limits;
const u8 *dance_grounds;
const u8 *ground_dance;
const u8 *slots_attacks;
const u8 (*pick_weights)[4];
const SpellOrderMoves *spell_order_moves;

void data_bind_battle_commands(void)
{
    enum { RAGES = 256 };

    DATA_BIND(command_data, "command_data", COMMANDS_OF_PLAYERS);
    DATA_BIND(numbered_commands, "numbered_commands", NUMBERED_COMMANDS);
    DATA_BIND(relic_commands, "relic_commands", RELIC_COMMANDS);
    DATA_BIND(commands_at_random, "commands_at_random", COMMAND_SET_BYTES);
    DATA_BIND(commands_when_berserk, "commands_when_berserk", COMMAND_SET_BYTES);
    DATA_BIND(commands_without_targets, "commands_without_targets", COMMAND_SET_BYTES);
    DATA_BIND(control_attacks, "control_attacks", MONSTER_KINDS);
    DATA_BIND(rage_attacks, "rage_attacks", RAGES);
    DATA_BIND(monster_attack_looks, "monster_attack_looks", MONSTER_KINDS);
    DATA_BIND(dance_steps, "dance_steps", DANCES);
    DATA_BIND(dance_step_limits, "dance_step_limits", DANCE_STEPS - 1);
    DATA_BIND(dance_grounds, "dance_grounds", DANCES);
    DATA_BIND(ground_dance, "ground_dance", BATTLE_GROUNDS);
    DATA_BIND(slots_attacks, "slots_attacks", SLOTS_RESULTS);
    DATA_BIND(pick_weights, "pick_weights", PICK_ROWS);
    DATA_BIND(spell_order_moves, "spell_order_moves", SPELL_ORDERS);
}
