/* world_ground_tables.c: the tables of the world map's ground, bound to their sections. */
#include "data/data.h"
#include "data/world_ground_tables.h"

const u16 *map_trigger_starts;
const MapTrigger *map_triggers;
const u16 (*object_colour_sets)[SET_COLOURS];
const WorldGroundSet *world_ground_sets;
const u8 (*world_maps)[256][256];
const u16 *world_map_change_starts;
const WorldMapChange *world_map_changes;
const u8 *world_map_change_squares;
WorldArt world_common_sprites;
WorldArt world_chocobo_sprites;
WorldArt world_more_chocobo_sprites;
WorldArt world_sprites_of[WORLDS];
WorldArt world_sky_art;
const Cell *world_sky_cells;
const u8 (*world_songs)[WORLDS][2];
const WorldGroundScripts *world_ground_scripts;
const WorldPoseHalves *world_pose_halves;
const u8 (*world_walk_poses)[4];
const u8 *world_line_of_distance;
const u8 *world_leap_airship_pictures;
const u8 *trench_battle_mosaic;
const WorldZoomFrame *walk_battle_zoom;

static WorldArt art(const char *name)
{
    WorldArt found;

    found.tiles = data_section(name, sizeof(Tile), 0, &found.count);
    return found;
}

void data_bind_world_ground(void)
{
    DATA_BIND(map_trigger_starts, "map_trigger_starts", TRIGGER_MAPS + 1);
    DATA_BIND(map_triggers, "map_triggers", 0);
    DATA_BIND(object_colour_sets, "object_colour_sets", OBJECT_COLOUR_SETS);

    DATA_BIND(world_ground_sets, "world_ground_sets", WORLDS);
    DATA_BIND(world_maps, "world_maps", WORLDS);
    DATA_BIND(world_map_change_starts, "world_map_change_starts", WORLDS + 1);
    DATA_BIND(world_map_changes, "world_map_changes", 0);
    DATA_BIND(world_map_change_squares, "world_map_change_squares", 0);
    world_common_sprites = art("world_common_sprites");
    world_chocobo_sprites = art("world_chocobo_sprites");
    world_more_chocobo_sprites = art("world_more_chocobo_sprites");
    world_sprites_of[0] = art("world_sprites_1");
    world_sprites_of[1] = art("world_sprites_2");
    world_sky_art = art("world_sky_art");
    DATA_BIND(world_sky_cells, "world_sky_cells", WORLD_SKY_CELLS);
    DATA_BIND(world_songs, "world_songs", 3);
    DATA_BIND(world_ground_scripts, "world_ground_scripts", 1);

    DATA_BIND(world_pose_halves, "world_pose_halves", WORLD_POSES);
    DATA_BIND(world_walk_poses, "world_walk_poses", 4);
    DATA_BIND(world_line_of_distance, "world_line_of_distance", DISTANCES_SEEN);
    DATA_BIND(world_leap_airship_pictures, "world_leap_airship_pictures", 5);
    DATA_BIND(trench_battle_mosaic, "trench_battle_mosaic", TRENCH_MOSAIC_FRAMES);
    DATA_BIND(walk_battle_zoom, "walk_battle_zoom", WALK_ZOOM_FRAMES);
}
