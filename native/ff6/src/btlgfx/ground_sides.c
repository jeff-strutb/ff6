/* ground_sides.c: what some backgrounds have beside the original's screen in a wide picture.
 *
 * Nearly all of them have new scenery there, composed of pieces (ground_pieces.c). A few places that run aslant past the
 * edge are laid here from the background's own tiles, cell by cell, as the lines of the place ask for it: a wall down
 * past the picture's foot, a stair along a bastion, the boards of a floor.
 *
 * It is laid in bands of rows. A band says for each cell, counted outward from the edge, which of the background's
 * columns it is like.
 */
#include "btlgfx/btlgfx_anim_screen.h"
#include "btlgfx/btlgfx_enemies.h"

enum { SIDE = BACKGROUND_SIDE, OWN_ROWS = GROUND_ROWS / 8 };

/* The backgrounds by their numbers. */
enum { GALLERY = 26, HALL = 32, BOARDS = 45, SNAKES = 55 };

enum { LEFT, RIGHT, OWN = 127 };        /* OWN: a cell that another band has, or that is as in a mirror */
#define T(column) (~(column))           /* turned round */

/* Rows `first` up to `end` at one side. They are like the rows `down` further down in the background. */
typedef struct Band {
    u8 background, side, first, end;
    s8 down, columns[GROUND_SIDE_CELLS];
} Band;

/* Where two bands have a cell the first counts. */
static const Band bands[] = {
    /* The gallery: the wall of the bastion, down which the stairs go out of sight. */
    { GALLERY, LEFT, 0, 1, 0, { 0, OWN, OWN, OWN, OWN, OWN, OWN, OWN, OWN, OWN, OWN, OWN, OWN, OWN, OWN, OWN } },
    { GALLERY, LEFT, 0, 1, 1, { OWN, 0, OWN, OWN, OWN, OWN, OWN, OWN, OWN, OWN, OWN, OWN, OWN, OWN, OWN, OWN } },
    { GALLERY, LEFT, 5, 8, -1, { 2, 1, 0, OWN, OWN, OWN, OWN, OWN, OWN, OWN, OWN, OWN, OWN, OWN, OWN, OWN } },
    { GALLERY, LEFT, 7, 8, -2, { OWN, OWN, OWN, 2, 1, 0, OWN, OWN, OWN, OWN, OWN, OWN, OWN, OWN, OWN, OWN } },
    { GALLERY, LEFT, 0, 2, 3, { T(1), 0, 2, T(0), 1, T(2), 0, T(1), 2, 0, T(2), 1, T(0), 2, T(1), 0 } },
    { GALLERY, LEFT, 2, 6, 0, { T(1), 0, 2, T(0), 1, T(2), 0, T(1), 2, 0, T(2), 1, T(0), 2, T(1), 0 } },
    { GALLERY, LEFT, 6, 8, -3, { T(1), 0, 2, T(0), 1, T(2), 0, T(1), 2, 0, T(2), 1, T(0), 2, T(1), 0 } },
    /* The same gallery over the snakes. */
    { SNAKES, LEFT, 0, 1, 0, { 0, OWN, OWN, OWN, OWN, OWN, OWN, OWN, OWN, OWN, OWN, OWN, OWN, OWN, OWN, OWN } },
    { SNAKES, LEFT, 0, 1, 1, { OWN, 0, OWN, OWN, OWN, OWN, OWN, OWN, OWN, OWN, OWN, OWN, OWN, OWN, OWN, OWN } },
    { SNAKES, LEFT, 4, 7, -1, { 2, 1, 0, OWN, OWN, OWN, OWN, OWN, OWN, OWN, OWN, OWN, OWN, OWN, OWN, OWN } },
    { SNAKES, LEFT, 6, 7, -2, { OWN, OWN, OWN, 2, 1, 0, OWN, OWN, OWN, OWN, OWN, OWN, OWN, OWN, OWN, OWN } },
    { SNAKES, LEFT, 0, 2, 2, { T(1), 0, 2, T(0), 1, T(2), 0, T(1), 2, 0, T(2), 1, T(0), 2, T(1), 0 } },
    { SNAKES, LEFT, 2, 5, 0, { T(1), 0, 2, T(0), 1, T(2), 0, T(1), 2, 0, T(2), 1, T(0), 2, T(1), 0 } },
    { SNAKES, LEFT, 5, 7, -3, { T(1), 0, 2, T(0), 1, T(2), 0, T(1), 2, 0, T(2), 1, T(0), 2, T(1), 0 } },
    /* The hall: the slanting wall goes on without a second picture, the row of pillars and windows at the right. */
    { HALL, RIGHT, 0, 8, 0, { 10, 11, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27 } },
    { HALL, RIGHT, 8, 19, 0, { 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31 } },
    /* The planks: more of them in another order; the boards of the floor go on slanting (boards_to_left). */
    { BOARDS, LEFT, 0, 1, 0, { 31, 30, 29, 28, 27, 26, 25, 24, 23, 22, 21, 20, 19, 18, 17, 16 } },
    { BOARDS, LEFT, 1, 11, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { BOARDS, RIGHT, 0, 1, 0, { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15 } },
    { BOARDS, RIGHT, 1, 11, 0, { 20, 21, 14, 15, 16, 17, 22, 23, 18, 19, 28, 29, 20, 21, 24, 25 } },
    { BOARDS, RIGHT, 11, 19, 0, { 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31 } },
};

/* The cell of the background that one beside it is like. */
typedef struct Source { int row, column; bool turned; } Source;

/* A floor goes on past the background's last column with its last half again. */
static int column_of_floor(int column)
{
    return column < SIDE ? column : SIDE / 2 + column % (SIDE / 2);
}

/* The hall's slanting wall and the floor before it go down one row to a column. What is on their line is like the end
   of it in the picture, and all above it is the wall's paper, two rows of which come again and again. */
static Source hall_to_left(int row, int past)
{
    enum { PAPER = 12, LINE_FIRST = 15, LAST_WHOLE = 17 };
    int line = row - 1 - past;

    if (row < OWN_ROWS - 1 || line < LINE_FIRST) {
        return (Source){ row < PAPER ? row : PAPER + row % 2, 0, false };
    }
    if (line < LAST_WHOLE) {
        return (Source){ line, 0, false };
    }
    return (Source){ LAST_WHOLE, column_of_floor(line - LAST_WHOLE), false };
}

/* The boards of a floor go down one row to two columns, and the dark at their end with them. */
static Source boards_to_left(int row, int past)
{
    int rows = past / 2 + 1, least = row - (OWN_ROWS - 1);

    rows = rows < least ? least : rows;
    return (Source){ row - rows, column_of_floor(2 * rows - 1 - past), false };
}

static bool find_source(u8 background, bool right, int row, int past, Source *source)
{
    enum { FLOOR_FIRST = 11, BOARD_ROWS = 4 };

    if (background == HALL && !right) {
        *source = hall_to_left(row, past);
        return true;
    }
    if (background == BOARDS && !right && row >= FLOOR_FIRST) {
        *source = boards_to_left(row, past);
        return true;
    }
    if (background == BOARDS && row >= OWN_ROWS) {
        row = OWN_ROWS - BOARD_ROWS + (row - OWN_ROWS) % BOARD_ROWS;
    }
    for (unsigned n = 0; n < COUNT(bands); n++) {
        const Band *band = &bands[n];
        int column;

        if (band->background != background || (band->side == RIGHT) != right || row < band->first || row >= band->end
            || band->columns[past] == OWN) {
            continue;
        }
        column = band->columns[past];
        *source = (Source){ row + band->down, column < 0 ? ~column : column, column < 0 };
        return true;
    }
    return false;
}

/* The cell `past` cells beside a background, at its left or at its right, in one of its rows or in one that is laid
   below them. False where it has none of its own. */
bool ground_side_cell(u8 number, bool next, bool right, int row, unsigned past, Cell *cell)
{
    const BattleBackground *background = &battle_backgrounds[number];
    Source from;

    if (row < 0 || past >= GROUND_SIDE_CELLS || !find_source(number, right, row, (int)past, &from)) {
        return false;
    }
    *cell = background_maps[background->maps[0]][from.row * SIDE + from.column];
    if (from.turned) {
        cell->hflip = !cell->hflip;
    }
    *cell = ground_cell(background, *cell, next);
    return true;
}
