/* battle_flow_tables.c: the tables of battle_flow_tables.h, bound to their sections. */
#include "data/battle_flow_tables.h"

const BattleStage *last_battle_stages;
const u8 *battle_magic_points;
const SpellAtLevel *terra_spell_levels;

void data_bind_battle_flow(void)
{
    DATA_BIND(last_battle_stages, "last_battle_stages", LAST_BATTLE_STAGES);
    DATA_BIND(battle_magic_points, "battle_magic_points", BATTLES_WITH_POINTS);
    DATA_BIND(terra_spell_levels, "terra_spell_levels", SPELLS_BY_LEVEL);
}
