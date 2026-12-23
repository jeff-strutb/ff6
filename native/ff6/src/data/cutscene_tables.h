/*
 * cutscene_tables.h: the cutscenes' own data: their art and maps, colours, the
 * pictures made of sprites and the lists that play them, and the pages of the
 * credits. Made by tools/convert/cutscene.py.
 */
#ifndef FF6_CUTSCENE_TABLES_H
#define FF6_CUTSCENE_TABLES_H

#include "data/data.h"
#include "video/picture.h"

/* ---- art and maps ---- */

enum {
    TITLE_TILES = 1024, TITLE_MAP_SIDE = 64, TITLE_NEXT_ROWS = 31, SCENE_MAP_SIDE = 32,
    TITLE_FAR_TILES = 64, TITLE_NEAR_TILES = 107,
    MARCH_GROUND_SIDE = 128, MARCH_GROUND_TILES = 256,
    MARCH_SKY_TILES = 272, MARCH_SKY_ROWS = 27, MARCH_SPRITE_TILES = 74, CREDITS_TILES = 55,
    SHRINK_TILES = 62, SHRINK_ROWS = 10,
    SPLIT_TILES = 127, SPLIT_ROWS = 28, SPLIT_SPRITE_TILES = 111
};
#define TITLE_WAVE_ROWS VER(8, 7)
#define TITLE_SPRITE_TILES VER(126, 139)

extern const Tile *title_picture_tiles;         /* layer 1: the sky and the logo */
extern const Cell (*title_picture_map)[TITLE_MAP_SIDE];     /* four screens: sky, logo, more sky, one dark tile */
extern const Cell (*title_next_rows)[SCENE_MAP_SIDE];       /* the sky that comes in over the first screen's rows */
extern const Cell (*title_far_cells)[SCENE_MAP_SIDE];       /* layer 2, TITLE_WAVE_ROWS */
extern const Cell (*title_near_cells)[SCENE_MAP_SIDE];      /* layer 3, TITLE_WAVE_ROWS */
extern const Tile *title_far_art, *title_near_art, *title_sprite_art;
extern const Cell *title_revealed_cells;        /* 32: in Japanese the row under the logo that comes up from left to right */

extern const Tile *march_ground_art;            /* of 256 colours */
extern const Cell (*march_ground_cells)[MARCH_GROUND_SIDE];
extern const Tile *march_sky_art, *march_sprite_art, *credits_art;
extern const Cell (*march_sky_cells)[SCENE_MAP_SIDE];
extern const u16 *march_shades;                 /* SCREEN_LINES: what each line of the ground loses of its colours */

extern const Tile *shrink_art;
extern const Cell (*shrink_cells)[SCENE_MAP_SIDE];
extern const Tile *split_art, *split_sprite_art;
extern const Cell (*split_cells)[SCENE_MAP_SIDE];

_Static_assert(sizeof(Tile) == 64 && sizeof(Cell) == 6, "game.dat");

/* ---- colours ---- */

enum { SCENE_COLOURS = 16 };
typedef enum CutscenePalette {
    COLOURS_BLACK, COLOURS_WHITE,
    COLOURS_TITLE_LETTERS, COLOURS_TITLE_SPENT, COLOURS_TITLE_FAR, COLOURS_TITLE_LOGO, COLOURS_TITLE_LOGO_DARK,
    COLOURS_CLOUDS, COLOURS_CLOUDS_5, COLOURS_CLOUDS_6,
    COLOURS_FLASH_1, COLOURS_FLASH_2, COLOURS_FLASH_3, COLOURS_FLASH_4, COLOURS_FLASH_5,
    COLOURS_FLICKER_1, COLOURS_FLICKER_2,
    COLOURS_WALKERS, COLOURS_SNOW, COLOURS_GROUND_1, COLOURS_GROUND_2, COLOURS_GROUND_3, COLOURS_CREDITS,
    COLOURS_SHRINK,
    COLOURS_SPLIT_BACK, COLOURS_HALVES, COLOURS_BURSTS, COLOURS_HALVES_GLOWING,
    COLOURS_ONE_LANGUAGE,                /* the last is not the same thing in the two languages */
    COLOURS_TITLE_UPPER_LETTERS = COLOURS_ONE_LANGUAGE,          /* Japanese */
    COLOURS_NOTICE = COLOURS_ONE_LANGUAGE,                       /* English */
    CUTSCENE_PALETTES
} CutscenePalette;
extern const u16 (*cutscene_palettes)[SCENE_COLOURS];

/* ---- pictures made of sprites ---- */

typedef struct ScenePiece {
    u16 tile;
    u8 x, y;                            /* beside the task's own place */
    u8 palette, priority;
    bool large, hflip, vflip;
} ScenePiece;
typedef struct ScenePicture { u16 first, count; } ScenePicture;       /* in picture_pieces */
extern const ScenePiece *picture_pieces;
extern const ScenePicture *sprite_pictures;
_Static_assert(sizeof(ScenePiece) == 10 && sizeof(ScenePicture) == 4, "game.dat");

/* ---- lists that are played ---- */

/* What a list shows, one thing after another: a number in sprite_pictures, or for some lists a palette, a page of the
   credits, or a height. */
typedef struct SceneListEntry {
    u16 shown;
    u8 frames;                          /* how long, or one of these two */
} SceneListEntry;
enum { FRAMES_HOLD = 0xFE, FRAMES_AGAIN = 0xFF };       /* stays for good; the list begins again */
_Static_assert(sizeof(SceneListEntry) == 4, "game.dat");

enum { BOLT_SHAPES = 3, WALKER_PIECES = 6, SNOWFLAKE_KINDS = 8 };
typedef enum CutsceneList {
    LIST_FLASH,                         /* palettes: the clouds lit by lightning */
    LIST_BOLT,                          /* BOLT_SHAPES */
    LIST_TITLE_TEXT_1 = LIST_BOLT + BOLT_SHAPES, LIST_TITLE_TEXT_2,
    LIST_WALKER,                        /* WALKER_PIECES */
    LIST_SNOWFLAKE = LIST_WALKER + WALKER_PIECES,       /* SNOWFLAKE_KINDS */
    LIST_WALKER_BOB = LIST_SNOWFLAKE + SNOWFLAKE_KINDS, /* heights in lines */
    LIST_CREDITS,                       /* credits_pages */
    LIST_HALF_1, LIST_HALF_2, LIST_SMALL_BURST, LIST_LARGE_BURST, LIST_CRACK_FLASH,
    CUTSCENE_LISTS
} CutsceneList;
extern const u16 *cutscene_list_starts;         /* CUTSCENE_LISTS: where each begins in cutscene_list_entries */
extern const SceneListEntry *cutscene_list_entries;
static inline const SceneListEntry *cutscene_list(CutsceneList list)
{
    return &cutscene_list_entries[cutscene_list_starts[list]];
}

/* ---- the march ---- */

typedef struct WalkerPiece { s8 x, y; } WalkerPiece;    /* where a piece is beside its walker */
extern const WalkerPiece *walker_pieces;        /* WALKER_PIECES */

enum { CREDITS_LINES = 4 };                     /* parts of the screen whose lines can be moved half a letter */
typedef struct CreditsPage {
    u16 first, count;                   /* in credits_letters_placed */
    u8 shift[CREDITS_LINES];            /* dots to the right */
} CreditsPage;
typedef struct PlacedLetter { u8 x, y; Cell cell; } PlacedLetter;       /* column and row in the credits' map */
extern const CreditsPage *credits_pages;
extern const PlacedLetter *credits_letters_placed;
_Static_assert(sizeof(WalkerPiece) == 2 && sizeof(CreditsPage) == 8 && sizeof(PlacedLetter) == 8, "game.dat");

/* ---- the body that breaks in two ---- */

enum { CRACK_PLACES = 10, BURST_PLACES = 4 };
typedef struct ScreenPlace { u8 x, y; } ScreenPlace;     /* in dots */
extern const ScreenPlace *crack_places;         /* CRACK_PLACES, one after the other along the crack */
extern const ScreenPlace *burst_places;         /* BURST_PLACES */
_Static_assert(sizeof(ScreenPlace) == 2, "game.dat");

#endif
