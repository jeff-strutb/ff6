#include "data/btlgfx_enemies_tables.h"

const EnemyPicture *enemy_pictures;
const Tile *enemy_picture_tiles;
const u8 *monster_foot_offsets;
const Tile *background_enemy_tiles;
const u16 *fallen_enemy_colours;
const EnemyRoom (*enemy_rooms)[MONSTERS];
const Tile *crumble_patterns;
const u8 *crumble_tremble;

const EnemyMotion *enemies_leave;
const EnemyMotion *enemies_come;
const EnemyMotion *enemy_effects;
const u8 *flicker_waits_old, *flicker_waits_new;

const BattleBackground *battle_backgrounds;
const Tile *background_tiles;
const Cell (*background_maps)[BACKGROUND_SIDE * BACKGROUND_SIDE];
const u16 (*background_colours)[BACKGROUND_COLOURS];
const u16 (*animation_background_colours)[BACKGROUND_COLOURS];

const u16 *battle_scenes;
const SceneStep *scene_steps;
const u16 (*scene_party_scripts)[SCENE_LOOKS];

void data_bind_btlgfx_enemies(void)
{
    DATA_BIND(enemy_pictures, "enemy_pictures", ENEMY_PICTURES);
    DATA_BIND(enemy_picture_tiles, "enemy_picture_tiles", 0);
    DATA_BIND(monster_foot_offsets, "monster_foot_offsets", MONSTER_KINDS);
    DATA_BIND(background_enemy_tiles, "background_enemy_tiles", ENEMY_WORK_TILES);
    DATA_BIND(fallen_enemy_colours, "fallen_enemy_colours", 16);
    DATA_BIND(enemy_rooms, "enemy_rooms", FORMATION_LAYOUTS);
    DATA_BIND(crumble_patterns, "crumble_patterns", CRUMBLE_STAGES);
    DATA_BIND(crumble_tremble, "crumble_tremble", 8);
    DATA_BIND(enemies_leave, "enemies_leave", ENEMY_WAYS);
    DATA_BIND(enemies_come, "enemies_come", ENEMY_WAYS);
    DATA_BIND(enemy_effects, "enemy_effects", ENEMY_EFFECTS);
    DATA_BIND(flicker_waits_old, "flicker_waits_old", FLICKER_TURNS);
    DATA_BIND(flicker_waits_new, "flicker_waits_new", FLICKER_TURNS);
    DATA_BIND(battle_backgrounds, "battle_backgrounds", BATTLE_BACKGROUNDS);
    DATA_BIND(background_tiles, "background_tiles", 0);
    DATA_BIND(background_maps, "background_maps", 0);
    DATA_BIND(background_colours, "background_colours", 0);
    DATA_BIND(animation_background_colours, "animation_background_colours", 2);
    DATA_BIND(battle_scenes, "battle_scenes", BATTLE_SCENES);
    DATA_BIND(scene_steps, "scene_steps", 0);
    DATA_BIND(scene_party_scripts, "scene_party_scripts", 0);
}
