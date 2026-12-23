/* btlgfx_acts_tables.c: the sections of btlgfx_acts_tables.h. */
#include "data/btlgfx_acts_tables.h"

const u8 *command_poses;
const u16 *command_animations;
const u16 *casting_glows;
const bool *background_kept_by_dance;
const u16 *item_animations;
const ItemLook *item_looks;
const Parry *parries;
const FigureStep (*protector_steps)[PROTECTORS];
const s8 (*row_steps_back)[MEMBERS];
const s8 (*row_steps_front)[MEMBERS];
const ArenaPlace *arena_places;
const u8 *number_jump;

void data_bind_btlgfx_acts(void)
{
    DATA_BIND(command_poses, "command_poses", COMMAND_POSES);
    DATA_BIND(command_animations, "command_animations", COMMAND_ANIMATIONS);
    DATA_BIND(casting_glows, "casting_glows", 3);
    DATA_BIND(background_kept_by_dance, "background_kept_by_dance", BATTLE_BACKGROUNDS);
    DATA_BIND(item_animations, "item_animations", USED_ITEMS);
    DATA_BIND(item_looks, "item_looks", ITEMS);
    DATA_BIND(parries, "parries", PARRIES);
    DATA_BIND(protector_steps, "protector_steps", 2);
    DATA_BIND(row_steps_back, "row_steps_back", 4);
    DATA_BIND(row_steps_front, "row_steps_front", 4);
    DATA_BIND(arena_places, "arena_places", RIVALS);
    DATA_BIND(number_jump, "number_jump", NUMBER_JUMP_STEPS);
}
