/* arena_sides.c: the colosseum's arena past the edges of its picture.
 *
 * It is one long oval, and whoever fights stands in it. In the original's picture the stands and the wall round the
 * sand come nearer towards both edges: every line of them leaves the horizon in the same measure. Neither a mirror nor
 * the picture over again would do, for either shows a second arena. So the lines go on in that measure, the stands
 * filled with the people of the picture's own edge, the wall with its stone and the ground with its sand; and one more
 * of the posts stands where the next is due. Above, the parapet goes on up in its curve against the same sky.
 *
 * Places are dots of the arena's picture: column 0 its first, those of the left side below 0.
 */
#include <string.h>

#include "data/menu_shops_tables.h"
#include "menu/arena_sides.h"
#include "menu/menu.h"

/* The lines of the picture's first column, and the horizon. */
enum {
    HORIZON = 68, PEOPLE_ABOVE = 17, TIER_FIRST = 35, PEOPLE_BELOW = 42, WALL_FIRST = 56, SAND_FIRST = 75,
    SAND_EVEN = 88
};
enum { TILE = 8, ONE = 1024 };

/* The colours that all of the arena's palettes have in the same places. */
enum { DARKEST = 10, DARK, GREY, LIGHT };

static u8 arena_dot(int x, int y)
{
    const Cell *cell = &arena_map[y / TILE * ARENA_COLUMNS + x / TILE];
    const Tile *tile = &arena_tiles[cell->tile - WINDOWS_ARENA];

    return tile->dots[cell->vflip ? TILE - 1 - y % TILE : y % TILE][cell->hflip ? TILE - 1 - x % TILE : x % TILE];
}

/* A number from 0 to 255 that always is the same for a place. */
static unsigned scattered(int x, int y)
{
    u32 n = (u32)x * 374761393u + (u32)y * 668265263u;

    n = (n ^ (n >> 13)) * 1274126177u;
    return (n ^ (n >> 16)) & 0xFF;
}

/* ---- at the sides ---- */

/* How much larger than at the picture's edge everything is, so many dots past it. */
static int larger(int past)
{
    return ONE + past * 6 + past * past / 100;
}

/* Where a line of the first column is so many dots past it. */
static int line_past(int line, int past)
{
    int from_horizon = (line - HORIZON) * larger(past);

    return HORIZON + (from_horizon + (from_horizon < 0 ? -ONE / 2 : ONE / 2)) / ONE;
}

/* The people of the picture's edge, who sit there in the same order every eight dots, but for their clothes. Those of
   three such pieces are taken, and never one twice in a row. */
static u8 people(int x, int row, int first, int rows, int pieces)
{
    int block = (-1 - x) / TILE, piece = (block + (int)scattered(block / 3, row / rows + first) % pieces) % pieces;

    return arena_dot(piece * TILE + (x % TILE + TILE) % TILE, first + row % rows);
}

static u8 stands_dot(int x, int y, int past)
{
    enum { FADE = 6, ROWS_ABOVE = 9, ROWS_BELOW = 13, SPARSE = 20 };
    int above = line_past(PEOPLE_ABOVE, past), tier = line_past(TIER_FIRST, past);
    int below = line_past(PEOPLE_BELOW, past);

    if (y >= below) {
        return people(x, y - below, PEOPLE_BELOW, ROWS_BELOW, 2);
    }
    if (y >= tier) {                    /* the rail between the two tiers */
        return y == tier ? LIGHT : (x + y) % 2 == 0 ? GREY : y < tier + 4 ? DARK : DARKEST;
    }
    if (y >= above && (int)scattered(x, y) >= (above + FADE - y) * 256 / FADE) {
        return people(x, tier - 1 - y, TIER_FIRST - ROWS_ABOVE, ROWS_ABOVE, 1);
    }
    return (x + y) % 2 == 0 && scattered(x, y) < SPARSE ? DARK : DARKEST;
}

/* The next post towards the viewer: a slanting one from the roof down to the wall, as those in the picture. It is as
   much wider as it is nearer. The colour, or 0 beside it. */
static u8 post_dot(int x, int y)
{
    enum { AT_ROOF = -98, AT_WALL = -60, WALL_THERE = 52, WIDE = 7 };
    int across = x - (AT_ROOF + (AT_WALL - AT_ROOF) * y / WALL_THERE);

    if (across < 0 || across >= WIDE) {
        return 0;
    }
    if (across < 3) {
        return across == 1 || (x + y) % 2 == 0 ? GREY : DARK;
    }
    return (x + y) % 2 == 0 && across < 5 ? DARK : DARKEST;
}

/* The wall keeps its light rim and its foot; between them its stone goes on, whose dots alternate. */
static u8 wall_dot(int x, int y, int first, int end)
{
    enum { KEPT = 8, ROWS = SAND_FIRST - WALL_FIRST };
    int row = y - first, from_foot = end - 1 - y;

    if (row >= KEPT) {
        row = from_foot < ROWS - KEPT - 2 ? ROWS - 1 - from_foot : KEPT + (row - KEPT) % 2;
    }
    return arena_dot((x % TILE + TILE) % TILE, WALL_FIRST + row);
}

static u8 side_dot(int x, int y)
{
    int past = -x, wall = line_past(WALL_FIRST, past), sand = line_past(SAND_FIRST, past);
    unsigned cell = (unsigned)(past - 1) / TILE;
    u8 post;

    if (y < wall) {
        post = post_dot(x, y);
        return post != 0 ? post : stands_dot(x, y, past);
    }
    if (y < sand) {
        return wall_dot(x, y, wall, sand);
    }
    /* the sand's first rows lie a little closer together, down to where all goes on evenly */
    x = (int)arena_sand_column(cell) * TILE + (arena_sand_turned(cell) ? TILE - 1 - (x & (TILE - 1)) : x & (TILE - 1));
    return arena_dot(x, SAND_FIRST + (y - sand) * (SAND_EVEN - SAND_FIRST) / (SAND_EVEN - sand));
}

void arena_sides_draw(Tile to[ARENA_SIDE_TILES])
{
    for (int y = 0; y < ARENA_SIDE_ROWS * TILE; y++) {
        for (int x = 0; x < ARENA_SIDE_COLUMNS * TILE; x++) {
            to[y / TILE * ARENA_SIDE_COLUMNS + x / TILE].dots[y % TILE][x % TILE]
                = side_dot(x - ARENA_SIDE_COLUMNS * TILE, y);
        }
    }
}

/* ---- above ---- */

/* The parapet's upper edge, in a curve that grows steeper outwards. */
static int parapet(int x)
{
    int out = 30 - x;

    return 7 - (out * 68 + out * out * 2 / 5) / 100;
}

/* The battlements that stand on it, outwards from the one that the picture cuts off. */
static bool battlement(int x, int y, int *across)
{
    static const struct { s16 left, right; } ones[] = {
        { 20, 28 }, { 7, 17 }, { -8, 4 }, { -25, -11 }, { -44, -29 }, { -66, -49 }, { -90, -71 }
    };

    for (unsigned n = 0; n < COUNT(ones); n++) {
        if (x >= ones[n].left && x < ones[n].right) {
            *across = x - ones[n].left;
            return y >= parapet(ones[n].left) - 5 + (*across == 0);
        }
    }
    return false;
}

/* A number to and fro between 0 and `size` - 1. */
static int to_and_fro(int n, int size)
{
    n = (n % (2 * size) + 2 * size) % (2 * size);
    return n < size ? n : 2 * size - 1 - n;
}

/* The sky goes on as in a mirror, and where the arena stands before it with what is further in. */
static u8 sky_dot(int x, int y)
{
    enum { ROWS = 22, FIRST = 76, WIDTH = 104 };        /* here nothing but sky is in the picture */

    if (x < FIRST || x >= FIRST + WIDTH) {
        x = FIRST + to_and_fro(x - FIRST, WIDTH);
    }
    return arena_dot(x, to_and_fro(-1 - y, ROWS));
}

static u8 above_dot(int x, int y)
{
    int left = x < SCREEN_WIDTH / 2 ? x : SCREEN_WIDTH - 1 - x, across = 0;     /* both sides are alike */
    int edge = parapet(left), out = 30 - left, beam;

    if (left >= 28 || y < edge) {
        if (left >= 28 || !battlement(left, y, &across)) {
            return sky_dot(x, y);
        }
        return across == 0 ? LIGHT : across == 1 ? GREY : DARKEST;
    }
    for (int n = 0; n < 2; n++) {       /* the two beams under it */
        beam = edge + (n == 0 ? 5 : 9) * (160 + out) / 160;
        if (y == beam || y == beam + 1) {
            return (left + y) % 2 == 0 ? GREY : DARK;
        }
    }
    if (left < 0) {                     /* so far out the uppermost seats and the post reach up here */
        u8 post = post_dot(left, y);

        return post != 0 ? post : stands_dot(left, y, -left);
    }
    return (left + y) % 2 == 0 && scattered(left, y) < 20 ? DARK : DARKEST;
}

void arena_above_draw(Tile to[ARENA_ABOVE_TILES])
{
    for (int y = 0; y < ARENA_ABOVE_ROWS * TILE; y++) {
        for (int x = 0; x < ARENA_ABOVE_COLUMNS * TILE; x++) {
            to[y / TILE * ARENA_ABOVE_COLUMNS + x / TILE].dots[y % TILE][x % TILE]
                = above_dot(x - ARENA_SIDE_COLUMNS * TILE, y - ARENA_ABOVE_ROWS * TILE);
        }
    }
}
