/*
 * btlgfx_effects_tables.h: what the attacks' screen effects read and the colours
 * of the fades, made by tools/convert/btlgfx_effects.py.
 */
#ifndef FF6_BTLGFX_EFFECTS_TABLES_H
#define FF6_BTLGFX_EFFECTS_TABLES_H

#include "data/data.h"
#include "video/picture.h"

/* ==== colours ==== */

/* The colours the fades work from, light to dark, as the cartridge has them: turned over, so that a fade uses each with
   every bit the other way. BattleGfxLoadGreys (windows) alone takes the greys as they are. */
enum { FADE_GREYS = 8, FADE_TEXT_COLOURS = 12, COLOUR_TURNED_OVER = 0x7FFF };
extern const u16 *fade_greys;           /* FADE_GREYS: for COLOURS_GREY_BLOCK */
extern const u16 *fade_text_colours;    /* FADE_TEXT_COLOURS: for COLOURS_TEXT_BLOCK */

/* The colours of the characters' figures, on the map and in battle: look_colour_set (btlgfx_party) says which set a
   look has. */
enum { LOOK_COLOUR_SETS = 6 };
extern const u16 (*look_colours)[16];   /* LOOK_COLOUR_SETS */

/* ==== screen effects ==== */

/* The pictures of five espers, numbered as the enemies' are, for effect $79. */
enum { CHOSEN_ESPERS = 5 };
extern const u16 *chosen_esper_pictures;        /* CHOSEN_ESPERS */

/* By how many are struck, 0 to 6 for six or more: how many copies of the animation each gets, and how many of a
   figure's slots are drawn. */
enum { TRAIL_ROWS = 7 };
typedef struct TrailShare { u8 copies, slots; } TrailShare;
extern const TrailShare *trail_shares;  /* TRAIL_ROWS */

/* The three pictures that attacks show turned and scaled: tiles in the colours from COLOURS_LAYER on, and their maps,
   whose empty cells have tile PLANE_TILE_EMPTY. */
typedef enum { PLANE_SOUTHERN_CROSS, PLANE_OVERCAST, PLANE_H_BOMB, PLANE_PICTURES } PlanePictureNumber;
enum { PLANE_PICTURE_TILES = 63, PLANE_TILE_EMPTY = 63, PLANE_PICTURE_CELLS = 32 };
typedef struct PlanePicture {
    Tile tiles[PLANE_PICTURE_TILES];
    u8 map[PLANE_PICTURE_CELLS][PLANE_PICTURE_CELLS];   /* [row][column] */
} PlanePicture;
extern const PlanePicture *plane_pictures;      /* PLANE_PICTURES */

#endif
