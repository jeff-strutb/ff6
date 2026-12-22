/*
 * ending_scenes_tables.h: the art, maps and colours of the ending's scenes and
 * of THE END; made by tools/convert/ending_scenes.py.
 */
#ifndef FF6_ENDING_SCENES_TABLES_H
#define FF6_ENDING_SCENES_TABLES_H

#include "data/data.h"
#include "menu/menu.h"

/* ---- the turned ground ---- */

enum { ENDING_GROUND_TILES = 256, ENDING_GROUND_SIDE = 128, ENDING_GROUND_ROWS = 64 };
/* Its tiles, of 256 colours, in two sets. */
enum { GROUND_TILES_SMALLER, GROUND_TILES_LARGER, GROUND_TILE_SETS };
extern const Tile (*ending_ground_art)[ENDING_GROUND_TILES];
/* Its maps: a tile's number for each place. This is the upper half; the lower is the same again. */
typedef enum EndingGround {
    GROUND_PRODUCER, GROUND_DIRECTOR, GROUND_RECEDE,    /* of the smaller set of tiles */
    GROUND_SEA, GROUND_FIELD, GROUND_DESIGNERS,         /* of the larger */
    ENDING_GROUNDS
} EndingGround;
extern const u8 (*ending_ground_maps)[ENDING_GROUND_ROWS][ENDING_GROUND_SIDE];
extern const s16 *ending_sines;                 /* 256 to a turn, 0x7FFF the largest */

/* ---- sprites ---- */

enum {
    ENDING_SPRITE_TILES = 190, ENDING_EXTRA_TILES = 44, ENDING_NAME_TILES = 144, CREDIT_LETTERS = 64,
    CREDIT_SPREAD_TILES = 2 * CREDIT_LETTERS, ENDING_SMALL_TILES = 32
};
extern const Tile *ending_sprite_art;           /* over the ground */
extern const Tile *ending_extra_art;            /* what only the last names' scene has */
extern const Tile *ending_letter_art;           /* the first CREDIT_LETTERS are the credits' */
extern const Tile *credit_spread_art;           /* those in another order, each with an empty tile behind it */
extern const Tile *ending_small_art;

enum { COMMON_FIGURE_TILES = 112, SECOND_FIGURE_TILES = 64, GAU_FIGURE_TILES = 12, SHADOW_FIGURE_TILES = 28 };
extern const Tile *ending_common_figures, *ending_second_figures, *ending_gau_figures, *ending_shadow_figures;

/* Pictures of the sprites that the scenes over the ground start. */
enum {
    SCENE_CROSSING_UPPER, SCENE_CROSSING_LOWER,         /* the director's scene: a thing of two pieces */
    SCENE_COMER_FIRST, SCENE_COMER_SECOND,              /* the planners': two that come in from the right */
    SCENE_BOBBING, SCENE_STANDING,                      /* the designers' */
    SCENE_SWAYING,                                      /* the engineers' */
    SCENE_AT_LEFT,                                      /* the last names' */
    SCENE_PICTURE_LISTS
};
extern MenuPictures ending_scene_pictures;

/* ---- lists that a task goes through as through pictures (MenuPicturesBegin, MenuPicturesStep) ---- */

/* The camera's moves: a frame's `picture` is the set of buttons held. */
enum {
    MOVES_CREDITS, MOVES_PIECES, MOVES_THANKS, MOVES_DESIGNERS, MOVES_ENGINEERS, MOVES_FOUR_SECONDS, MOVES_TWO_SECONDS,
    MOVES_LISTS
};
extern MenuPictures ending_moves;

/* The part of the flat scenes' layer 1 that moves: a frame's `picture` is one of the ENDING_PIECES. */
enum { PIECES_STRAGO, PIECES_STILL_SCENE, PIECES_TITLE_SCENE, PIECES_OTHER, PIECES_LISTS };
extern MenuPictures ending_map_lists;

/* ---- the flat scenes ---- */

enum {
    /* the tiles, in three runs: the first, the second, and the rest */
    ENDING_FLAT_TILES = 453, ENDING_FLAT_FIRST = 251, ENDING_FLAT_SECOND = 90,
    ENDING_FLAT_ROWS = 30, ENDING_PART_ROWS = 17
};
extern const Tile *ending_flat_art;
extern const Cell (*ending_flat_cells)[32];     /* the picture all scenes share */
extern const Cell (*ending_behind_cells)[32];   /* what lies behind it */
extern const Cell (*ending_part_cells)[32];     /* the scenes' own parts, side by side and below each other */
/* The part that moves, as it stands at each moment. */
enum { ENDING_PIECES = 6, ENDING_PIECE_WIDTH = 14, ENDING_PIECE_HEIGHT = 6 };
extern const Cell (*ending_pieces)[ENDING_PIECE_HEIGHT][ENDING_PIECE_WIDTH];

/* ---- colours, by sixteens ---- */

enum {
    ENDING_SET_BACKDROP, ENDING_SET_FIGURES_WARM, ENDING_SET_ALIKE,
    ENDING_SET_GROUND,              /* six: palettes 1 to 4, 6 and 7 */
    ENDING_SET_SCENE_1 = ENDING_SET_GROUND + 6, ENDING_SET_SCENE_2, ENDING_SET_SCENE_5,
    ENDING_SET_SCENE_6,
    ENDING_SET_LETTERS, ENDING_SET_LETTERS_SECOND, ENDING_SET_FIGURES,
    ENDING_SET_WHITE,               /* the end of the director's scene */
    ENDING_SETS
};
extern const u16 (*ending_colours)[16];

/* ---- THE END ---- */

enum { THE_END_TILES = 112, THE_END_COLOURS = 128 };
extern const Tile *the_end_art;                 /* the letters, the picture and the stars */
extern const u16 *the_end_colours;              /* for the layers, and the same again for the sprites */

#endif
