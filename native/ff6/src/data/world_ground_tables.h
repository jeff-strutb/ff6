/* world_ground_tables.h: the tables of the world map's ground, of walking on it and of loading it. */
#ifndef FF6_WORLD_GROUND_TABLES_H
#define FF6_WORLD_GROUND_TABLES_H

#include "data/field_map_tables.h"
#include "system/types.h"
#include "video/picture.h"

/* ---- maps of the whole game ---- */

/* A square that starts a script when the party steps on it. Those of map m are map_trigger_starts[m] up to, and
   without, map_trigger_starts[m + 1]. */
typedef struct MapTrigger {
    u32 script;                         /* an offset in the event script */
    u8 x, y;
} MapTrigger;
_Static_assert(sizeof(MapTrigger) == 8, "MapTrigger is as the converter writes it");
enum { TRIGGER_MAPS = MAPS };
extern const u16 *map_trigger_starts;   /* [TRIGGER_MAPS + 1] */
extern const MapTrigger *map_triggers;

/* Sets of sixteen colours for sprites; the first eight are the objects' palettes. */
enum { OBJECT_COLOUR_SETS = 32, SET_COLOURS = 16 };
extern const u16 (*object_colour_sets)[SET_COLOURS];

/* ---- the worlds ---- */

enum { WORLDS = 2 };                    /* with maps this large; the sea floor is world_rides' */

/* The ground of a world: its tiles, and the four that make up each kind of square of the map. */
typedef struct WorldGroundSet {
    u8 squares[256][4];                 /* above left and right, below left and right */
    Tile tiles[256];                    /* of 256 colours */
} WorldGroundSet;
_Static_assert(sizeof(WorldGroundSet) == 256 * 4 + 256 * 64, "WorldGroundSet is as the converter writes it");
extern const WorldGroundSet *world_ground_sets;         /* [WORLDS] */

extern const u8 (*world_maps)[256][256];                /* [WORLDS]: squares by row and column */

/* A piece of map that an event flag puts in place of what was there. Those of world w are world_map_change_starts[w] up
   to, and without, world_map_change_starts[w + 1]; a later one lies over an earlier one. */
typedef struct WorldMapChange {
    u32 first_square;                   /* in world_map_change_squares, row by row */
    u16 flag;                           /* event flag */
    u8 x, y, width, height;             /* in squares */
} WorldMapChange;
_Static_assert(sizeof(WorldMapChange) == 12, "WorldMapChange is as the converter writes it");
extern const u16 *world_map_change_starts;              /* [WORLDS + 1] */
extern const WorldMapChange *world_map_changes;
extern const u8 *world_map_change_squares;

/* Tiles of a picture, as many as it has. */
typedef struct WorldArt { const Tile *tiles; u32 count; } WorldArt;
extern WorldArt world_common_sprites;   /* what every way to travel uses */
extern WorldArt world_chocobo_sprites;
extern WorldArt world_more_chocobo_sprites;
extern WorldArt world_sprites_of[WORLDS];

/* The sky above the horizon: its tiles, and its map, the left half and then the right, 32 by 32 cells each. */
enum { WORLD_SKY_CELLS = 2 * 32 * 32 };
extern WorldArt world_sky_art;
extern const Cell *world_sky_cells;     /* [WORLD_SKY_CELLS] */

/* Songs by TRAVEL_, by the world, and by an event flag. */
extern const u8 (*world_songs)[WORLDS][2];              /* [3] */

/* Scripts the world map starts by itself: offsets in the event script. */
typedef struct WorldGroundScripts {
    u32 airship_tile;                   /* A on the airship's tile, when the story keeps the party from boarding */
    u32 landing_second, landing_first;  /* at the two marked landing places */
} WorldGroundScripts;
_Static_assert(sizeof(WorldGroundScripts) == 12, "WorldGroundScripts is as the converter writes it");
extern const WorldGroundScripts *world_ground_scripts;

/* ---- pictures ---- */

/* Whether each half of the leader's figure is drawn the other way round in a pose. */
typedef struct WorldPoseHalves { bool first_flipped, second_flipped; } WorldPoseHalves;
_Static_assert(sizeof(WorldPoseHalves) == 2, "WorldPoseHalves is as the converter writes it");
enum { WORLD_POSES = 128 };
extern const WorldPoseHalves *world_pose_halves;        /* [WORLD_POSES] */
extern const u8 (*world_walk_poses)[4];                 /* [4]: by WorldFacing, four steps of a walk */

/* The line of the screen for a place on the map, from FARTHEST_SEEN dots above the party to 55 below. */
enum { FARTHEST_SEEN = 122, DISTANCES_SEEN = 178 };
extern const u8 *world_line_of_distance;

/* The mount when the leader has leapt from it: four pictures in turn while it leaves, and one before that. */
extern const u8 *world_leap_airship_pictures;           /* [5] */

/* ---- into battle ---- */

enum { TRENCH_MOSAIC_FRAMES = 41, WALK_ZOOM_FRAMES = 34 };
extern const u8 *trench_battle_mosaic;                  /* dots square of the coarse pixels in each frame */
typedef struct WorldZoomFrame {
    u16 scale;                          /* of the ground (world_scale) */
    u8 brightness;
} WorldZoomFrame;
_Static_assert(sizeof(WorldZoomFrame) == 4, "WorldZoomFrame is as the converter writes it");
extern const WorldZoomFrame *walk_battle_zoom;

#endif
