/*
 * picture.h: the picture. The part of the game that has the screen says what is
 * on it: which tile sets and maps the layers show, their scrolls, the sprites,
 * the colours, the windows, the colour mathematics, and what changes from line to line.
 * picture_send() gives the tiles and maps to the engine at the end of each update, picture_draw() the rest once a
 * picture.
 *
 * It all stays as it was set until it is changed or picture_reset().
 *
 * Columns: 0 to 255 are the game's own screen, in the middle of the picture. A wide window has columns on both sides of
 * it (view.h), black unless `picture.wide` says that this screen has something to show there, or `picture.side_ground`
 * gives them a ground. Layers, sprites and
 * windows all count from the same column 0, so whoever shows a wide picture sees to it that they hold what belongs
 * there.
 *
 * Above and below the screen a narrow window has rows (view.h), black unless `picture.tall` or `picture.side_ground`
 * says otherwise. They go on from the screen's first and last line: what changes from line to line is there as on that
 * line, unless picture_lines_tall gives them values of their own.
 *
 * Rows: scrolls and the sprites' places are given just as the game has them. Row 0 of the screen shows a layer's row
 * scroll_y + 1, which the engine sees to for every layer and for Mode 7's plane; a sprite's y is the row its top is in.
 * Nobody adds or takes away a row for it.
 *
 * Tile sets and maps are the game's own arrays. A routine writes to them and
 * says what it changed; the engine's copy follows at the end of the update. Each
 * part of the game has its own, named for what they hold (<area>/<area>_video.h):
 * there is no shared video memory and no address in it.
 */
#ifndef FF6_PICTURE_H
#define FF6_PICTURE_H

#include "nshvc/nshvc.h"
#include "system/types.h"
#include "video/view.h"

enum { SCREEN_WIDTH = 256, SCREEN_LINES = 224, SCREEN_COLUMNS = 32 };

/* ---- tiles ---- */

/* A tile: 8 rows of 8 dots, each dot the number of a colour in its palette, 0 see-through. */
typedef struct Tile { u8 dots[8][8]; } Tile;

/* A set's tiles go to the engine by rows of TILES_SENT, as its picture of them has them: each row is a copy there. */
enum { TILES_SENT = 16, TILE_ROWS = 256 };

/* A set of tiles of 4, 16 or 256 colours. Declare with TILES; the arrays are made at the first use, in an update. */
typedef struct TileSet {
    u16 colours;
    u16 count;
    Tile *tiles;
    nshvc_tiles handle;
    u64 changed[TILE_ROWS / 64];   /* a bit for each row of tiles to send */
} TileSet;
#define TILES(colours_, count_) { .colours = (colours_), .count = (count_) }

Tile *tile_at(TileSet *set, u32 tile);  /* a tile, to read or to change; then tiles_changed */
void tiles_changed(TileSet *set, u32 first, u32 count);
void tiles_write(TileSet *set, u32 first, const Tile *tiles, u32 count);    /* count tiles copied in */
void tiles_clear(TileSet *set, u32 first, u32 count);

/* ---- maps ---- */

/* One cell: tile, palette, priority, hflip, vflip. */
typedef nshvc_map_entry Cell;

typedef struct TileMap {
    u16 width, height;                  /* in tiles */
    Cell *cells;                        /* row by row */
    nshvc_map handle;
    u16 changed_from, changed_to;       /* rows to send; none when equal */
    u8 scenery;                         /* a bit for each palette, 1 << n, that scenery has here: its gradients, as in
                                           a sky, are drawn smooth. Windows and letters have others, and keep theirs */
} TileMap;
enum { ALL_PALETTES = 0xFF };
#define MAP(width_, height_) { .width = (width_), .height = (height_) }
#define SCENE_MAP(width_, height_, palettes) { .width = (width_), .height = (height_), .scenery = (palettes) }

Cell *map_at(TileMap *map, u32 x, u32 y);       /* x and y go round at the map's size; then map_changed */
void map_changed(TileMap *map, u32 y, u32 rows);
void map_put(TileMap *map, u32 x, u32 y, Cell cell);
void map_fill(TileMap *map, u32 x, u32 y, u32 width, u32 height, Cell cell);

/* ---- sprites ---- */

typedef struct Sprite {
    s16 x, y;                           /* top left on the screen; out of it is not shown */
    u16 tile;                           /* in picture.sprite_tiles; a large one: 16 tiles a row, in its block of 256 */
    u8 palette;                         /* 0 to 7 */
    u8 priority;                        /* 0 to 3 */
    bool hflip, vflip;
    bool large;                         /* picture.sprite_large dots square, else sprite_small */
    bool shown;
} Sprite;

/* A haze over ground far away, along a horizon that may lean. The original made it of large sprites side by side,
   HAZE_ROWS of them one above the other, all lines of whose art are of one colour. The rows of OVER_SKY hide the sky,
   those below are added to the ground, and between the two there is an edge: the horizon. Here it is drawn as one
   smooth gradient, worked out from that art and the colours as they are, which has the plain rows of the sky too that
   layer 2 shows above it. It comes behind all sprites. */
enum { HAZE_ROWS = 5, HAZE_ROWS_OVER_SKY = 2, HAZE_LOWEST = 31, HAZE_LOWEST_OVER = 36 };
typedef struct HazePiece { u8 tile, palette; } HazePiece;       /* in picture.sprite_tiles */
typedef struct Haze {
    const HazePiece *pieces;            /* HAZE_ROWS of them; NULL: no haze */
    s16 line;                           /* where the first line of the art is seen, at the higher side of the screen */
    s16 lean;                           /* how many lines the horizon goes up over the screen's width, below 0 down.
                                           Where it would be more than HAZE_LOWEST lines below `line`, and so uncover
                                           the ground's edge, it goes level */
    s16 over;                           /* it goes so many lines above `line` past the screen's side, and then level.
                                           With these it may be HAZE_LOWEST_OVER lines from its highest place to its
                                           lowest */
    s16 sky_row;                        /* the row of layer 2's picture that is seen at the first line's place */
} Haze;

enum { SPRITES = 128 };

/* ---- the whole ---- */

enum { LAYER_1, LAYER_2, LAYER_3, LAYER_4, LAYER_SPRITES, LAYER_BACKDROP, LAYERS = 4 };
/* sets of layers, as the screen's settings in the game's tables have them */
enum { SHOW_1 = 1, SHOW_2 = 2, SHOW_3 = 4, SHOW_4 = 8, SHOW_SPRITES = 16, SHOW_BACKDROP = 32 };

typedef struct Layer {
    TileSet *tiles;                     /* NULL: the layer is empty */
    TileMap *map;
    u16 first_tile;                     /* added to every cell's tile: where in the set this layer's tiles start */
    bool big_tiles;                     /* 16 by 16 */
    s16 scroll_x, scroll_y;
    u8 mosaic;                          /* blocks of so many dots, 0 or 1 for none */
    bool by_column;                     /* mode 2, layers 1 and 2: each column of 8 dots has its own scroll down */
    s16 column_scroll_y[SCREEN_COLUMNS];    /* in place of scroll_y, from the screen's second column on */
    s16 (*side_scroll_y)(int column);   /* the same for the columns before those, -1 the screen's first, and for those
                                           after them; NULL: scroll_y */
} Layer;

/* The turned layer. It is layer 1 on every line in mode 7, be that the picture's mode or the line's own
   (NSHVC_LINE_MODE); on the others layer 1 is what layer[LAYER_1] says, nothing when that has no tiles. */
typedef struct Mode7 {
    TileSet *tiles;                     /* 256 tiles of 256 colours */
    TileMap *map;                       /* 128 by 128, or a larger square whose side is a power of two */
    s16 a, b, c, d;                     /* the matrix, 8.8 */
    s16 centre_x, centre_y, scroll_x, scroll_y;
    u8 outside;                         /* 0 repeats, 1 see-through, 2 tile 0 */
    bool flip_x, flip_y;
} Mode7;

typedef enum { REGION_NEVER, REGION_OUTSIDE, REGION_INSIDE, REGION_ALWAYS } ColourRegion;

enum { SIDE_GROUND_CELLS = 4, SIDE_GROUND_FIRST = 7, SIDE_GROUND_END = 215 };
enum { SIDE_PICTURE_COLUMNS = 64, SIDE_PICTURE_ROWS = 40, SIDE_PICTURE_ABOVE = 4 };

typedef struct Picture {
    u8 brightness;                      /* 0 to 15 */
    bool off;                           /* the screen is black */

    bool wide;                          /* the columns beside the game's own screen are shown too */
    bool tall;                          /* and the rows above and below it */
    bool at_foot;                       /* all those rows are above it: for a picture that is cut off at its foot */
    bool at_head;                       /* or below it: something hangs in from above, and there is no more of it */
    s16 head_rows;                      /* at_head: but for so many, as far as there are any */
    /* The middle of the lines from lowered_first up to lowered_end is seen so many lines further down, as the windows of
       a battle at the foot of a tall picture. Where it was, and beside it, is what those lines have at their sides. The
       sprites are not moved. 0: everything is in its place. */
    s16 lowered_first, lowered_end, lowered_by;

    /* A screen that is not wide can have a pattern at its sides in place of black: cells of layer 2's tiles, over and
       over, on the lines from SIDE_GROUND_FIRST up to SIDE_GROUND_END, with those lines' mathematics, or what
       picture_lines_beside has for the sides. */
    bool side_ground_on;
    Cell side_ground[SIDE_GROUND_CELLS][SIDE_GROUND_CELLS];     /* rows of columns; the first at line and column 0 */
    /* Or in place of the pattern a picture that is there once, in cells of layer 2's tiles too: SIDE_PICTURE_ROWS rows
       of SIDE_PICTURE_COLUMNS, an array of whoever shows it. Its first row is SIDE_PICTURE_ABOVE rows above layer 2's
       own first one, and its columns are the layer's: those left of the screen are the last ones. NULL: none. */
    const Cell *side_picture;

    u8 mode;                            /* 0 to 7 */
    bool layer_3_front;                 /* mode 1: layer 3's cells of priority 1 lie over everything */
    Layer layer[LAYERS];
    Mode7 mode7;
    u8 main, sub;                       /* SHOW_ bits */

    u16 colours[256];                   /* 15-bit, red lowest; 0 the backdrop, 128 up the sprites' */

    TileSet *sprite_tiles;              /* 512 tiles of 16 colours */
    u8 sprite_small, sprite_large;      /* dots */
    Sprite sprites[SPRITES];            /* the first in front */
    const Sprite *side_sprites;         /* more of them for the sides of a wide picture, behind those: an array of
                                           whoever shows them */
    u32 side_sprite_count;
    Haze haze;

    nshvc_window window[2];             /* first and last column inside; left past right: empty. In a wide picture a
                                           window over all of it goes from PICTURE_LEFT to PICTURE_RIGHT */
    u8 window_use[6];                   /* by LAYER_: NSHVC_WIN bits; [LAYER_BACKDROP] is the colour window's */
    u8 window_main, window_sub;         /* SHOW_ bits: layers the windows cut out of each screen */

    bool math_subtract, math_half;
    bool math_with_sub;                 /* with the other screen's dot; else with the fixed colour */
    u8 math_layers;                     /* SHOW_ bits */
    ColourRegion math_black, math_off;  /* where the main screen is black, and where no mathematics is done */
    u16 fixed_colour;                   /* 15-bit */
} Picture;

extern Picture picture;

/* Columns past any picture's edges. */
enum { PICTURE_LEFT = -0x4000, PICTURE_RIGHT = 0x4000 };

/* The first and the last column that are seen, and the first and the last row. */
static inline int picture_first_column(void) { return picture.wide ? -view.margin : 0; }
static inline int picture_last_column(void) { return SCREEN_WIDTH - 1 + (picture.wide ? view.margin : 0); }
static inline int picture_rows_above(void)
{
    int all = 2 * view.margin_rows;

    if (picture.at_head) {
        return picture.head_rows < all ? picture.head_rows : all;
    }
    return picture.at_foot ? all : view.margin_rows;
}
static inline int picture_rows_below(void) { return 2 * view.margin_rows - picture_rows_above(); }
static inline int picture_first_line(void) { return picture.tall ? -picture_rows_above() : 0; }
static inline int picture_last_line(void) { return SCREEN_LINES - 1 + (picture.tall ? picture_rows_below() : 0); }

void picture_reset(void);               /* everything as at power on: off, no layers, no lines */
void picture_send(void);                /* at the end of an update: what has changed of the shown tiles and maps */
void picture_came_back(void);           /* after a quick save took the place of the state: all is sent anew */
void picture_draw(void);                /* once a picture, by the loop; changes nothing of it */

/* ---- what changes from line to line ----
 *
 * The values of one field for each of the screen's lines; while a field has
 * lines they stand in place of the field above. The game's own per-line tables
 * are written straight into them, a value a line.
 *
 *     s32 *scroll = picture_lines(NSHVC_LINE_SCROLL_Y + LAYER_2);
 *     for (unsigned line = 0; line < SCREEN_LINES; line++) scroll[line] = ...;
 *
 * Fields that are sets in the picture (main, sub, the windows' use, the mathematics) are one field a layer in the
 * engine: picture_line_set gives such a set for one line.
 */
s32 *picture_lines(nshvc_line_field field);     /* SCREEN_LINES values; begins with the picture's present one */
void picture_lines_off(nshvc_line_field field);

/* The same with values for the rows above and below the screen, from LINES_FIRST to LINES_LAST: whoever calls it gives
   them, at the least from picture_first_line to picture_last_line. Until then they are those of the first and the last
   line. */
enum { MARGIN_ROWS_MOST = 2048, LINES_FIRST = -MARGIN_ROWS_MOST, LINES_LAST = SCREEN_LINES - 1 + MARGIN_ROWS_MOST };
s32 *picture_lines_tall(nshvc_line_field field);
void picture_lines_off_all(void);

/* A shade that changes by whole steps down the lines (NSHVC_LINE_FIXED), as a haze over ground far away, is seen as a
   smooth one from line `first` up to `end`: the steps stay as they are in the field's lines, and the drawing goes from
   each to the next at the window's own resolution. An edge that is meant is where such a stretch begins or ends. It
   lasts until the field's lines are off. */
void picture_shade_smooth(int first, int end);

/* In a picture with `wide`, or with a pattern at its sides, a line can be one thing in the middle and another at its
   sides, as where a window of text lies over a map. The middle goes from MIDDLE_LEFT to MIDDLE_RIGHT, which is what the
   original showed, so there are sides in a picture of any shape. The field's values there are these. Without them a
   line is the same from edge to edge. */
enum { MIDDLE_LEFT = 8, MIDDLE_RIGHT = SCREEN_WIDTH - 9 };
s32 *picture_lines_beside(nshvc_line_field field);  /* from LINES_FIRST to LINES_LAST; begins with picture_lines's */

typedef enum { LINE_SET_MAIN, LINE_SET_SUB, LINE_SET_WINDOW_MAIN, LINE_SET_WINDOW_SUB } LineSet;
void picture_line_set(LineSet set, unsigned line, u8 layers);
void picture_line_set_tall(LineSet set, int line, u8 layers);   /* the same for a row of a tall picture, any of them */
void picture_line_set_beside(LineSet set, int line, u8 layers);
void picture_line_sets_off(LineSet set);

#endif
