/*
 * menu_core_tables.h: the letters, sprites, portraits and colours that all
 * menus use, and menu_core's own tables; made by tools/convert/menu_core.py.
 */
#ifndef FF6_MENU_CORE_TABLES_H
#define FF6_MENU_CORE_TABLES_H

#include "data/data.h"
#include "menu/menu.h"

/* ---- portraits ---- */

enum { PORTRAITS = 19, PORTRAIT_LOOKS = 27 };
extern const Tile (*portraits)[25];             /* 5 rows of 5, by portrait_tile_order (field_objects_tables.h) */
extern const u16 (*portrait_palettes)[16];
extern const u8 *portrait_of_looks;             /* by Character.sprite */
enum { PORTRAIT_IMP = 15 };                     /* in these looks: an imp's, whoever he is */

/* ---- figures as on the maps ---- */

/* A figure that stands: six tiles in object_tiles, two by two from the head down. The upper four go to `to` in the
   sprites' tiles and to 16 behind it, the last two beside the first, and below these stays empty: two pieces of 16
   dots. */
typedef struct MenuFigureTiles { u16 to, from[3]; } MenuFigureTiles;
_Static_assert(sizeof(MenuFigureTiles) == 8, "MenuFigureTiles");
enum { MENU_FIGURES = 22 };
extern const MenuFigureTiles *menu_figures;

enum { SHOP_FIGURE_PAIRS = 8, SHOP_FIGURE_TILES = 32, SHOP_NO_TILE = 0xFFFF };
extern const u16 *menu_shop_figures;            /* for a shop, 32 to a pair: tiles of object_tiles, or SHOP_NO_TILE */

/* ---- tiles and colours ---- */

enum { MENU_LETTERS = 256, MENU_PLAIN_TILES = 8, MENU_SPRITE_TILES = 160, MENU_FRAME_TILES = 28 };
extern const Tile *menu_letter_tiles;           /* by letter; colours 0 to 3 */
extern const Tile *menu_plain_tiles;            /* 8, each of one colour */
extern const Tile *menu_sprite_tiles;
/* A window's tiles in a design, by their use: 16 of the inside pattern, row by row; 2 of the top, 2 of the bottom; left
   and right for the odd lines, and for the even ones; the corners left and right above, left and right below. */
extern const u8 *menu_frame_tiles;

enum { MENU_TEXT_COLOURS = 80 };
extern const u16 *menu_text_colours;            /* the first of picture.colours */
extern const u16 *menu_second_sprite_colours;   /* 16 */
extern const u16 *menu_last_sprite_colours;     /* 4 */
extern const u16 *menu_hand_colours;            /* 4 */

/* The signs of the eight elements in the letters of descriptions, that of the highest bit first; a 0 ends them. */
#define OWNED_LETTERS VER(9, 17)
extern const u8 *owned_word;

/* ---- the hand ---- */

/* Layouts, and where in the places each one's begin. */
enum {
    HANDS_GOGO, HANDS_CONFIG, HANDS_CONFIG_TWO, HANDS_ARRANGE, HANDS_ARRANGE_COMMAND, HANDS_PAD,
    HANDS_BUTTONS                       /* Japanese */
};
#define HAND_LAYOUTS (HANDS_BUTTONS + VER(0, 1))
enum {
    PLACES_GOGO = 0,
    PLACES_CONFIG = PLACES_GOGO + 4
};
#define PLACES_CONFIG_TWO (PLACES_CONFIG + VER(9, 10))
#define PLACES_ARRANGE (PLACES_CONFIG_TWO + 6)
#define PLACES_ARRANGE_COMMAND (PLACES_ARRANGE + 5)     /* 4 for each member */
#define PLACES_PAD (PLACES_ARRANGE_COMMAND + 16)
#define PLACES_BUTTONS (PLACES_PAD + 4)
#define HAND_PLACES (PLACES_BUTTONS + VER(0, 7))
extern const HandLayout *menu_core_hand_layouts;
extern const HandPlace *menu_core_hand_places;

/* ---- from line to line; 0 lines end each ---- */

/* The windows' shading by its arrangement: runs of ShadingRun. */
typedef struct ShadingRun { u8 lines, value; } ShadingRun;
_Static_assert(sizeof(ShadingRun) == 2, "ShadingRun");
extern BlockSet menu_shading_sums;              /* value 1: taken from layer 2; 0: added to it */
extern BlockSet menu_shading_greys;             /* how much grey, 0 to 31 */

extern const LineRun *menu_status_lines;        /* the status screen: layer 3's scroll down */

typedef struct MaskRun { u8 lines, left, right; } MaskRun;
_Static_assert(sizeof(MaskRun) == 3, "MaskRun");
extern const MaskRun *menu_mask_lines;

/* The haze over the ending's ground: so much grey is added to it. `usual`: the scene's own colour mathematics. */
typedef struct HazeRun { u8 lines, grey; bool usual; } HazeRun;
_Static_assert(sizeof(HazeRun) == 3, "HazeRun");
extern const HazeRun *ending_haze_lines;

/* ---- the sword techniques' names, in Japanese ---- */

typedef struct TilesInRow { u16 tile; u8 x, y, count, palette; } TilesInRow;          /* as MenuTileRow takes them */
_Static_assert(sizeof(TilesInRow) == 6, "TilesInRow");
enum { TECHNIQUE_TILE_ROWS = 16 };
extern const TilesInRow *small_technique_tile_rows;

#endif
