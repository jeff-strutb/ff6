/* world_rides_tables.c: the tables of world_rides_tables.h, bound to their sections. */
#include "data/world_rides_tables.h"

const u8 *random_table;
const BattleGroup *event_battle_groups;
const u16 (*world_color_sets)[WORLD_COLOURS];
const Tile *world_party_sprites_1, *world_party_sprites_2;
const Tile *world_more_sprites;

const u8 (*sea_floor_map)[SEA_FLOOR_SQUARES];
const u8 (*sea_floor_squares)[4];
const Tile *sea_floor_tiles;
const u16 *sea_floor_colours;
const u8 *sea_floor_songs;

const Blast *blast_records;
const Tile *beam_scene_tiles;
const Cell (*beam_scene_map)[BEAM_SCENE_MAP];
const u16 *beam_scene_colours;
const u16 *far_flight_colours;

const TrenchStep *trench_course;
const TrenchBendDown *trench_bends_down;
const s8 (*trench_bends_across)[TRENCH_HALF];
const s8 (*trench_bend_parts)[TRENCH_HALF];
const u8 (*trench_shape_lines)[TRENCH_HALF];
const TunnelDot (*trench_shapes)[TRENCH_ROW_DOTS];
const u8 *trench_row_scales;
const u8 *trench_bend_scales;

BlockSet tunnel_pictures;
const u16 *tunnel_colours;
const u8 *tunnel_song;

void data_bind_world_rides(void)
{
    DATA_BIND(random_table, "random_table", RANDOM_NUMBERS);
    DATA_BIND(event_battle_groups, "event_battle_groups", BATTLE_GROUPS);
    DATA_BIND(world_color_sets, "world_color_sets", WORLD_COLOUR_SETS);
    DATA_BIND(world_party_sprites_1, "world_party_sprites_1", WORLD_PARTY_SPRITE_TILES);
    DATA_BIND(world_party_sprites_2, "world_party_sprites_2", WORLD_PARTY_SPRITE_TILES);
    DATA_BIND(world_more_sprites, "world_more_sprites", WORLD_MORE_SPRITE_TILES);

    DATA_BIND(sea_floor_map, "sea_floor_map", SEA_FLOOR_SQUARES);
    DATA_BIND(sea_floor_squares, "sea_floor_squares", SEA_FLOOR_KINDS);
    DATA_BIND(sea_floor_tiles, "sea_floor_tiles", SEA_FLOOR_TILES);
    DATA_BIND(sea_floor_colours, "sea_floor_colours", 256);
    DATA_BIND(sea_floor_songs, "sea_floor_songs", 2);

    DATA_BIND(blast_records, "blast_records", BLASTS);
    DATA_BIND(beam_scene_tiles, "beam_scene_tiles", BEAM_SCENE_TILES);
    DATA_BIND(beam_scene_map, "beam_scene_map", BEAM_SCENE_MAP);
    DATA_BIND(beam_scene_colours, "beam_scene_colours", BEAM_SCENE_COLOURS);
    DATA_BIND(far_flight_colours, "far_flight_colours", WORLD_COLOURS);

    DATA_BIND(trench_course, "trench_course", TRENCH_STEPS);
    DATA_BIND(trench_bends_down, "trench_bends_down", TRENCH_BENDS_DOWN);
    DATA_BIND(trench_bends_across, "trench_bends_across", TRENCH_BENDS_ACROSS);
    DATA_BIND(trench_bend_parts, "trench_bend_parts", TRENCH_BEND_PARTS);
    DATA_BIND(trench_shape_lines, "trench_shape_lines", TRENCH_SHAPE_LINES);
    DATA_BIND(trench_shapes, "trench_shapes", TRENCH_SHAPES);
    DATA_BIND(trench_row_scales, "trench_row_scales", TRENCH_ROW_SCALES);
    DATA_BIND(trench_bend_scales, "trench_bend_scales", TRENCH_BEND_SCALES);

    tunnel_pictures = data_blocks("tunnel_pictures", TUNNEL_PICTURES * TUNNEL_SIZES);
    DATA_BIND(tunnel_colours, "tunnel_colours", 256);
    DATA_BIND(tunnel_song, "tunnel_song", 1);
}
