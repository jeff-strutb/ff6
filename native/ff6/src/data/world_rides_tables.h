/*
 * world_rides_tables.h: the game's data for the world map's scripts, scenes and
 * underwater rides, made by tools/convert/world_rides.py. A few of these
 * tables are read by other parts too.
 */
#ifndef FF6_WORLD_RIDES_TABLES_H
#define FF6_WORLD_RIDES_TABLES_H

#include "data/data.h"
#include "video/picture.h"

/* ---- read by other parts too ---- */

enum { RANDOM_NUMBERS = 256, BATTLE_GROUPS = 256, WORLD_COLOURS = 128 };

extern const u8 *random_table;                  /* RANDOM_NUMBERS bytes in a mixed order */

/* Battles a script asks for: two formations each, the second one time in four. */
typedef struct BattleGroup { u16 formation[2]; } BattleGroup;
extern const BattleGroup *event_battle_groups;  /* BATTLE_GROUPS */
_Static_assert(sizeof(BattleGroup) == 4, "game.dat");

/* The two large worlds' colours: the ground's for colours 0 to 127, the sprites' for 128 up. */
enum { WORLD_COLOURS_GROUND_1, WORLD_COLOURS_GROUND_2, WORLD_COLOURS_SPRITES_1, WORLD_COLOURS_SPRITES_2,
       WORLD_COLOUR_SETS };
extern const u16 (*world_color_sets)[WORLD_COLOURS];

/* Sprite tiles of the airship and the walking party for each of the two worlds, and those that go with both. */
enum { WORLD_PARTY_SPRITE_TILES = 192, WORLD_MORE_SPRITE_TILES = 192 };
extern const Tile *world_party_sprites_1, *world_party_sprites_2;
extern const Tile *world_more_sprites;
_Static_assert(sizeof(Tile) == 64, "game.dat");

/* ---- the sea floor ---- */

enum { SEA_FLOOR_SQUARES = 128, SEA_FLOOR_TILES = 256, SEA_FLOOR_KINDS = 256 };
extern const u8 (*sea_floor_map)[SEA_FLOOR_SQUARES];    /* a kind of square for each place, row by row */
extern const u8 (*sea_floor_squares)[4];        /* the tiles of each kind: two above, then two below */
extern const Tile *sea_floor_tiles;             /* of 256 colours */
extern const u16 *sea_floor_colours;            /* 256: the ground's, then the sprites' */
extern const u8 *sea_floor_songs;               /* 2: the second once the flag for it is set */

/* ---- scenes ---- */

/* A disc of light that grows. x, y and wait are whole, the rest in 256ths of a dot. */
typedef struct Blast {
    u16 x, y;                           /* middle */
    u16 radius;
    u16 growth;                         /* a turn */
    u16 limit;                          /* the radius stays below it */
    u16 wait;                           /* turns before it begins */
} Blast;
enum { BLASTS = 9 };
extern const Blast *blast_records;
_Static_assert(sizeof(Blast) == 12, "game.dat");

/* The sky behind the four swinging beams. */
enum { BEAM_SCENE_TILES = 64, BEAM_SCENE_MAP = 32, BEAM_SCENE_COLOURS = 16 };
extern const Tile *beam_scene_tiles;            /* of 16 colours */
extern const Cell (*beam_scene_map)[BEAM_SCENE_MAP];
extern const u16 *beam_scene_colours;
_Static_assert(sizeof(Cell) == 6, "game.dat");

extern const u16 *far_flight_colours;           /* WORLD_COLOURS: the ground's in the flight seen from afar */

/* ---- the Serpent Trench ---- */

enum { TRENCH_HALF = 32, TRENCH_STEPS = 52, TRENCH_ROW_DOTS = 12, TRENCH_SHAPES = 20 };

/* A step of the course: what the next TRENCH_HALF rows are like, by the number of a line in each table below, and the
   order that is carried out when they come in (world/trench_orders.c). */
typedef struct TrenchStep { u8 bend_down, bend_across, shapes, bend_parts, order; } TrenchStep;
extern const TrenchStep *trench_course;         /* TRENCH_STEPS */
_Static_assert(sizeof(TrenchStep) == 5, "game.dat");

typedef struct TrenchBendDown {
    s8 bend[TRENCH_HALF];               /* how far down each row bends */
    s8 depth[TRENCH_HALF];              /* how far down the tunnel starts when the party is in that row */
} TrenchBendDown;
enum { TRENCH_BENDS_DOWN = 13, TRENCH_BENDS_ACROSS = 3, TRENCH_BEND_PARTS = 1, TRENCH_SHAPE_LINES = 5 };
extern const TrenchBendDown *trench_bends_down;
extern const s8 (*trench_bends_across)[TRENCH_HALF];
extern const s8 (*trench_bend_parts)[TRENCH_HALF];      /* 256ths of the bend across that each row in view takes */
extern const u8 (*trench_shape_lines)[TRENCH_HALF];     /* the shape of each row */
_Static_assert(sizeof(TrenchBendDown) == 64, "game.dat");

/* One dot of a row's shape: where the middle of its picture is, and which picture. Both places 0: there is none. */
typedef struct TunnelDot { u8 x, y, picture; } TunnelDot;
extern const TunnelDot (*trench_shapes)[TRENCH_ROW_DOTS];       /* TRENCH_SHAPES */
_Static_assert(sizeof(TunnelDot) == 3, "game.dat");

enum { TRENCH_ROW_SCALES = 40, TRENCH_BEND_SCALES = 25 };
extern const u8 *trench_row_scales;             /* 256ths of its size that a row is drawn at, by its distance */
extern const u8 *trench_bend_scales;            /* 256ths of the depth that a row takes, by how many rows are left */

/* The pictures the tunnel's walls are made of, each in twelve sizes, square, a byte a dot, rows from the bottom up, 0
   see-through. Picture n in size s is block n * TUNNEL_SIZES + s. */
enum { TUNNEL_PICTURES = 29, TUNNEL_SIZES = 12 };       /* sizes: 16, 14, 12, 11, 10 and so on to 3 dots */
extern BlockSet tunnel_pictures;
extern const u16 *tunnel_colours;               /* 256 */
extern const u8 *tunnel_song;                   /* 1 */

#endif
