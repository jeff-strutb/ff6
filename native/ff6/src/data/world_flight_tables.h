/* world_flight_tables.h: tables of flying and riding over the world map, and of the pictures of the world map. */
#ifndef FF6_WORLD_FLIGHT_TABLES_H
#define FF6_WORLD_FLIGHT_TABLES_H

#include "system/types.h"

/* What the ground does under each tile of the two worlds: GROUND_ bits (world/world.h). */
enum { WORLD_TILE_KINDS = 256 };
extern const u16 (*world_tile_kinds)[WORLD_TILE_KINDS];     /* [WORLD_OF_BALANCE, WORLD_OF_RUIN] */

/* The pictures of the world map, each made of small sprites. */
typedef struct WorldPictureShape { u16 first, count; } WorldPictureShape;   /* in world_picture_parts */
typedef struct WorldPicturePart {
    s8 x, y;                            /* from the picture's place */
    u16 tile;                           /* 0 to 511 */
    u8 palette, priority;
    bool hflip, vflip;
} WorldPicturePart;
_Static_assert(sizeof(WorldPictureShape) == 4, "WorldPictureShape");
_Static_assert(sizeof(WorldPicturePart) == 8, "WorldPicturePart");
enum { WORLD_PICTURE_SHAPES = 108 };
extern const WorldPictureShape *world_picture_shapes;
extern const WorldPicturePart *world_picture_parts;

/* Sizes of the sine and the cosine in 256ths, by degrees: the sine for 0 to 270, the cosine for 0 to 180. */
enum { WORLD_SINES = 271, WORLD_COSINES = 181 };
extern const u8 *world_sine_table;
extern const u8 *world_cosine_table;

/* Which way the pad's cross points, in degrees to the left of up: by its bits, 1 right, 2 left, 4 down, 8 up. Right with
   left, and up with down, have none. */
enum { PAD_CROSS_WAYS = 11 };
extern const u16 *pad_cross_degrees;

/* How the view goes between ground and air, a row a frame. */
typedef struct WorldBoardingStep {
    u16 scale, distance_first;
    u8 distance_last;
    u8 ground_lines;
    u8 centre_y;                        /* going down; going up it takes ground_lines too */
} WorldBoardingStep;
_Static_assert(sizeof(WorldBoardingStep) == 8, "WorldBoardingStep");
enum { WORLD_BOARDING_STEPS = 32 };
extern const WorldBoardingStep *boarding_view_steps;

/* The airship's first picture, [turning right, not, left][sinking, level, climbing]. */
extern const u8 (*world_airship_attitudes)[3];
extern const u8 *lone_flyer_pictures;       /* 4, shown in turn */
/* A drop's picture by the height of the airship over the water, in steps of eight lines, and by its stage. */
enum { WORLD_PUFF_STAGES = 7, WORLD_SPRAY_HEIGHTS = 7 };
extern const u8 (*world_spray_pictures)[WORLD_PUFF_STAGES];
extern const u8 *beam_puff_pictures;        /* by stage */
extern const u16 *world_flier_colours;      /* 16: of the flier without a shadow */

/* A cloud of dust about the diving castle. */
typedef struct WorldDustCloud {
    u8 x, y;
    u8 picture;                         /* 0 to 3 */
    u8 time, pace;                      /* the pace is added each frame; past 255 the next picture comes */
    u8 shake;                           /* 0 or 1 dot to the right */
} WorldDustCloud;
_Static_assert(sizeof(WorldDustCloud) == 6, "WorldDustCloud");
enum { WORLD_DUST_CLOUDS = 6 };
extern const WorldDustCloud *world_dust_clouds_start;

/* Chance for the shaken flight, which lasts 541 frames: -1 to 1 degree, for each second frame. */
enum { FLIGHT_SHAKES = 271 };
extern const s8 *flight_shakes;

/* Scripts the world map starts by itself: places in the event script. */
typedef struct WorldFlightScripts {
    u32 airship_deck;                   /* X on the airship */
    u32 after_menu;                     /* what the menu has asked for with its answer 2 */
    u32 walk_battle, flight_battle;     /* after a battle whose flags ask for it */
} WorldFlightScripts;
_Static_assert(sizeof(WorldFlightScripts) == 16, "WorldFlightScripts");
extern const WorldFlightScripts *world_flight_scripts;

#endif
