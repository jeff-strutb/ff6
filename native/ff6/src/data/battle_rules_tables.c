/* battle_rules_tables.c: the tables of battle_rules_tables.h, bound to their sections. */
#include "data/battle_rules_tables.h"

const AttackRecord *attack_records;

const CommandLoad *command_loads;
const ToolAttack *tool_attacks;

const u8 *change_to_item_chances;
const u8 (*change_to_items)[4];
const SketchAttacks *sketch_attacks;

void data_bind_battle_rules(void)
{
    DATA_BIND(attack_records, "attack_records", ATTACKS);

    DATA_BIND(command_loads, "command_loads", COMMAND_LOADS);
    DATA_BIND(tool_attacks, "tool_attacks", TOOL_ATTACKS);

    DATA_BIND(change_to_item_chances, "change_to_item_chances", CHANGE_CHANCES);
    DATA_BIND(change_to_items, "change_to_items", CHANGE_GROUPS);
    DATA_BIND(sketch_attacks, "sketch_attacks", SKETCHES);
}
