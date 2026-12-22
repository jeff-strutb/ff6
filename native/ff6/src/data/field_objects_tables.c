/* field_objects_tables.c: the sections of field_objects_tables.h. */
#include "data/field_objects_tables.h"

const Tile *object_tiles;
const u16 *object_picture_sets;
const Pose *poses;
const u8 (*walk_pictures)[4];
const u8 (*vehicle_pictures)[4];
const u8 *standing_pictures;
const u8 *clock_pictures;
const VehicleQuarters (*armor_pictures)[4];
const VehicleQuarters *raft_pictures;
const VehicleQuarters *chocobo_right_pictures;
const VehicleQuarters *chocobo_left_pictures;
const s8 *chocobo_side_bob;
const ChocoboStep *chocobo_behind_steps, *chocobo_front_steps;
const DirectionMove *direction_moves;
const u8 *object_speed_factors;
const u8 (*jump_curves)[64];
const u8 *portrait_tile_order;
const CharacterStart *character_starts;
const u8 (*character_names)[6];
const u8 *level_hp_gains;
const u8 *level_mp_gains;
const u8 *sword_skill_levels;
const u8 *blitz_levels;
const SpellAtLevel *celes_spell_levels;

void data_bind_field_objects(void)
{
    DATA_BIND(object_tiles, "object_tiles", OBJECT_TILES);
    DATA_BIND(object_picture_sets, "object_picture_sets", PICTURE_SETS);
    DATA_BIND(poses, "poses", OBJECT_POSES);
    DATA_BIND(walk_pictures, "walk_pictures", 4);
    DATA_BIND(vehicle_pictures, "vehicle_pictures", 4);
    DATA_BIND(standing_pictures, "standing_pictures", 4);
    DATA_BIND(clock_pictures, "clock_pictures", 8);
    DATA_BIND(armor_pictures, "armor_pictures", 4);
    DATA_BIND(raft_pictures, "raft_pictures", 4);
    DATA_BIND(chocobo_right_pictures, "chocobo_right_pictures", 4);
    DATA_BIND(chocobo_left_pictures, "chocobo_left_pictures", 4);
    DATA_BIND(chocobo_side_bob, "chocobo_side_bob", 4);
    DATA_BIND(chocobo_behind_steps, "chocobo_behind_steps", 4);
    DATA_BIND(chocobo_front_steps, "chocobo_front_steps", 4);
    DATA_BIND(direction_moves, "direction_moves", 16);
    DATA_BIND(object_speed_factors, "object_speed_factors", 10);
    DATA_BIND(jump_curves, "jump_curves", 2);
    DATA_BIND(portrait_tile_order, "portrait_tile_order", PORTRAIT_TILES);
    DATA_BIND(character_starts, "character_starts", CHARACTER_STARTS);
    DATA_BIND(character_names, "character_names", CHARACTER_NAMES);
    DATA_BIND(level_hp_gains, "level_hp_gains", LEVEL_GAINS);
    DATA_BIND(level_mp_gains, "level_mp_gains", LEVEL_GAINS);
    DATA_BIND(sword_skill_levels, "sword_skill_levels", SKILLS_BY_LEVEL);
    DATA_BIND(blitz_levels, "blitz_levels", SKILLS_BY_LEVEL);
    DATA_BIND(celes_spell_levels, "celes_spell_levels", SPELLS_BY_LEVEL);
}
