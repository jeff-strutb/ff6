/* battle_script_tables.c: the sections of battle_script_tables.h. */
#include "data/battle_script_tables.h"

const MonsterRecord *monster_records;
const MonsterLoot *monster_loot;
const u16 *monster_name_kinds;
const BattleRecord *battle_records;
const FormationMonsters *formation_records;
const BattleReplacement *battle_replacements;
const ScriptStep *script_steps;
const MonsterScript *monster_scripts;
const u8 *command_waits;
const AttackCommand *attack_commands;

void data_bind_battle_script(void)
{
    DATA_BIND(monster_records, "monster_records", MONSTER_KINDS);
    DATA_BIND(monster_loot, "monster_loot", MONSTER_KINDS);
    DATA_BIND(monster_name_kinds, "monster_name_kinds", MONSTER_KINDS);
    DATA_BIND(battle_records, "battle_records", BATTLES);
    DATA_BIND(formation_records, "formation_records", BATTLES);
    DATA_BIND(battle_replacements, "battle_replacements", BATTLE_REPLACEMENTS);
    DATA_BIND(script_steps, "script_steps", 0);
    DATA_BIND(monster_scripts, "monster_scripts", MONSTER_KINDS + 2);
    DATA_BIND(command_waits, "command_waits", TIMED_COMMANDS);
    DATA_BIND(attack_commands, "attack_commands", ATTACK_COMMANDS);
}
