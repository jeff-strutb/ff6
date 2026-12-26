/* arena_sides.h: how the colosseum's arena goes on past the picture that the original has of it: at both sides, and
 * above it. The menu and the battle show the same picture (menu/colosseum_backdrop.c, btlgfx/wide_layers.c). */
#ifndef FF6_ARENA_SIDES_H
#define FF6_ARENA_SIDES_H

#include "video/picture.h"

/* The tiles beside the picture's first rows, for its left side: row by row, the last column next to the picture. The
   right side is the same turned round, as it is in the picture itself. Under them only sand goes on. */
enum { ARENA_SIDE_COLUMNS = 16, ARENA_SIDE_ROWS = 11, ARENA_SIDE_TILES = ARENA_SIDE_COLUMNS * ARENA_SIDE_ROWS };
void arena_sides_draw(Tile to[ARENA_SIDE_TILES]);

/* What is above the picture: the left side, then the picture's own columns. */
enum { ARENA_ABOVE_ROWS = 8, ARENA_ABOVE_COLUMNS = ARENA_SIDE_COLUMNS + SCREEN_COLUMNS };
enum { ARENA_ABOVE_TILES = ARENA_ABOVE_COLUMNS * ARENA_ABOVE_ROWS };
void arena_above_draw(Tile to[ARENA_ABOVE_TILES]);

/* The arena's palettes, counted from its first: which of them these tiles are in, by the arena's row. */
enum { ARENA_STANDS_COLOURS = 2, ARENA_GROUND_COLOURS = 1, ARENA_WALL_ROW = 8 };
static inline u8 arena_side_colours(int row)
{
    return row < ARENA_WALL_ROW ? ARENA_STANDS_COLOURS : ARENA_GROUND_COLOURS;
}

/* The column of the picture whose sand goes on so many cells before its first one. Its two ends fit together. */
static inline unsigned arena_sand_column(unsigned past)
{
    enum { FEW = 6 };                   /* further in, the sand is trodden light: that is the arena's middle */

    past %= 2 * FEW;
    return SCREEN_COLUMNS - 1 - (past < FEW ? past : 2 * FEW - 1 - past);
}
static inline bool arena_sand_turned(unsigned past) { return past / 6 % 2 != 0; }

#endif
