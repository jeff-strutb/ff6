/* bonus_tables.c: binds the tables of bonus_tables.h to their sections. */
#include "data/bonus_tables.h"

const u32 *bonus_places;
BlockSet summon_tiles;
const u16 (*summon_colours)[16];

void data_bind_bonus(void)
{
    DATA_BIND(bonus_places, "bonus_places", BONUS_PLACES);
    summon_tiles = data_blocks("summon_tiles", SUMMON_TILE_BLOCKS);
    DATA_BIND(summon_colours, "summon_colours", SUMMON_COLOUR_SETS);
}
