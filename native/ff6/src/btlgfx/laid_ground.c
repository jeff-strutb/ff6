/* laid_ground.c: what a background has below its last row and above its first in a tall picture, and what is beside the
 * airship in a wide one.
 *
 * The cartridge has 19 rows of tiles for each background; a picture narrower than 4:3 shows more. On ordinary ground
 * the rest is laid from the background's own floor tiles, each chosen by how well its edges go on from the tiles
 * above and beside it, and none again soon after it was used. So nothing hangs upside down or comes back in bands.
 *
 * Where the battle stands at a drawn place the picture is shown once, right above the windows, and what is above it is
 * more of its sky: the airship's is the map of clouds that its own picture was made from. The stage, the rafters, the
 * cart and the last battle's statues are in the dark, and their edges go over into it dot by dot.
 *
 * The raft on the river and the rails before the ghost train are drawn places too, but there is a landscape above them.
 * That stays at the picture's head, and more water, or more of the dark ground, is laid between the two.
 */
#include <string.h>

#include "btlgfx/btlgfx_anim_screen.h"
#include "btlgfx/btlgfx_enemies.h"

enum { RAFT = 13, RAILS = 33 };
enum { SIDE = BACKGROUND_SIDE, OWN_ROWS = GROUND_ROWS / 8, TILE = 8, FIRST_PALETTE = COLOURS_GROUND / 16 };

/* A background as it is on the cartridge, one of its two places in battle_tiles, and what is made of it. */
typedef struct Laying {
    const BattleBackground *background;
    const Cell *cells;                  /* its map: SIDE cells a row */
    bool next;
    unsigned rows;                      /* so many are wanted below */
    LaidGround *to;
} Laying;

static const Cell *own_cell(const Laying *laying, int row, int column)
{
    return &laying->cells[row * SIDE + column];
}

/* ---- dots ---- */

/* A dot of a cell: its colour's number in the cell's palette, 0 where the cell shows nothing. */
static u8 cell_dot(const Laying *laying, const Cell *cell, int down, int across)
{
    enum { SET = 128 };
    static const u16 firsts[3] = { 0, SET, TILES_GROUND_3 - TILES_GROUND };

    for (unsigned n = 0; n < COUNT(firsts); n++) {
        const BackgroundTiles *set = &laying->background->sets[n];

        if (cell->tile >= firsts[n] && cell->tile < firsts[n] + set->count) {
            const Tile *tile = &background_tiles[set->first + cell->tile - firsts[n]];

            return tile->dots[cell->vflip ? TILE - 1 - down : down][cell->hflip ? TILE - 1 - across : across];
        }
    }
    return 0;
}

static u16 colour_of(const Laying *laying, u8 palette, u8 dot)
{
    unsigned colour = (unsigned)(palette - FIRST_PALETTE) * 16 + dot;

    return dot == 0 || palette < FIRST_PALETTE || colour >= BACKGROUND_COLOURS
        ? 0 : background_colours[laying->background->colours][colour];
}

static int colours_apart(u16 a, u16 b)
{
    int apart = 0;

    for (unsigned part = 0; part < 15; part += 5) {
        int by = (a >> part & 31) - (b >> part & 31);

        apart += by * by;
    }
    return apart;
}

/* ---- ordinary ground ---- */

/* The first of the rows of tiles that a floor is laid from. 0: a sky, whose map is full and goes round. */
static const u8 floor_first_rows[BATTLE_BACKGROUNDS] = {
    10, 10, 10, 10, 10, 10, 10, 0, 13, 10, 10, 10, 10, 13, 12, 14,
    17, 10, 10, 13, 17, 10, 10, 18, 13, 12, 12, 11, 11, 11, 14, 0,
    18, 13, 11, 12, 13, 10, 12, 13, 10, 10, 10, 11, 10, 11, 11, 10,
    10, 10, 10, 10, 10, 10, 17, 16
};

/* The part of the background that a floor is laid from. A tile comes from its own column, or from one near it. */
typedef struct Floor {
    u8 first, end;                      /* rows */
    u8 left, right;                     /* the first column and the last */
    u8 aside;                           /* how many columns away */
    u8 turned;                          /* so many rows are the last ones upside down, before it begins */
} Floor;

static Floor floor_of(u8 number)
{
    Floor floor = { floor_first_rows[number], OWN_ROWS, 0, SIDE - 1, 5, 0 };

    switch (number) {
    case 5:                             /* holes lie across the last row: they get their other half */
        floor.end = 17;
        floor.turned = 2;
        break;
    case RAFT:                          /* the water beside the raft */
        floor.first = 9;
        floor.right = 19;
        break;
    case 20:                            /* the edge of a shadow */
        floor.aside = 0;
        break;
    case RAILS:                         /* under the rails, which are there once */
        floor.first = 18;
        floor.aside = 0;
        break;
    case 32:                            /* not the wall, which ends with the last row */
        floor.left = 2;
        break;
    default:
        break;
    }
    return floor;
}

typedef struct Edges { u16 top[TILE], bottom[TILE], left[TILE], right[TILE]; } Edges;

static int edges_apart(const u16 *a, const u16 *b)
{
    int apart = 0;

    for (unsigned n = 0; n < TILE; n++) {
        apart += colours_apart(a[n], b[n]);
    }
    return apart;
}

static void find_edges(const Laying *laying, Edges edges[OWN_ROWS][SIDE])
{
    for (int row = 0; row < OWN_ROWS; row++) {
        for (int column = 0; column < SIDE; column++) {
            const Cell *cell = own_cell(laying, row, column);
            Edges *to = &edges[row][column];

            for (int n = 0; n < TILE; n++) {
                to->top[n] = colour_of(laying, cell->palette, cell_dot(laying, cell, 0, n));
                to->bottom[n] = colour_of(laying, cell->palette, cell_dot(laying, cell, TILE - 1, n));
                to->left[n] = colour_of(laying, cell->palette, cell_dot(laying, cell, n, 0));
                to->right[n] = colour_of(laying, cell->palette, cell_dot(laying, cell, n, TILE - 1));
            }
        }
    }
}

typedef struct Place { u8 row, column; } Place;

/* A row of the background's last ones, counted back from the last, upside down. */
static void put_turned_row(const Laying *laying, int down)
{
    for (int column = 0; column < SIDE; column++) {
        Cell cell = *own_cell(laying, OWN_ROWS - 1 - down, column);

        cell.vflip = !cell.vflip;
        laying->to->below[down][column] = ground_cell(laying->background, cell, laying->next);
    }
}

/* A tile fits under another if it begins as the one does that is under that in the background itself, and beside one in
   the same way. A little chance keeps the choice from falling into a round; it is the same in every battle. */
static void lay_floor(const Laying *laying, Floor floor, int under_row, Cell (*to)[SIDE])
{
    enum { SIDEWAYS = 13, SOON = 9, AGAIN = 74, CHANCE = 15, WHOLE = 100, LONG_AGO = -100 };
    Edges edges[OWN_ROWS][SIDE];
    int used[OWN_ROWS][SIDE];
    Place above[SIDE];
    u32 chance = (u32)(laying->background - battle_backgrounds) + 1u;

    find_edges(laying, edges);
    for (int column = 0; column < SIDE; column++) {
        above[column] = (Place){ (u8)(floor.turned > 0 ? floor.end - 2 : under_row), (u8)column };
        for (int row = 0; row < OWN_ROWS; row++) {
            used[row][column] = LONG_AGO;
        }
    }
    for (int down = 0; down < (int)laying->rows; down++) {
        if (down < floor.turned) {
            put_turned_row(laying, down);
            continue;
        }
        for (int column = 0; column < SIDE; column++) {
            int near = column < floor.left ? floor.left : column > floor.right ? floor.right : column;
            Place up = above[column], best = up;
            const u16 *under = up.row + 1 < OWN_ROWS ? edges[up.row + 1][up.column].top
                                                     : edges[up.row][up.column].bottom;
            const u16 *beside = NULL;
            int least = INT32_MAX;

            if (column > 0) {
                Place left = above[column - 1];     /* of this row already */

                beside = left.column + 1 < SIDE ? edges[left.row][left.column + 1].left
                                                : edges[left.row][left.column].right;
            }
            for (int row = floor.first; row < floor.end; row++) {
                for (int from = near - floor.aside; from <= near + floor.aside; from++) {
                    int apart, ago;

                    if (from < floor.left || from > floor.right) {
                        continue;
                    }
                    ago = down - used[row][from];
                    apart = edges_apart(edges[row][from].top, under)
                            + (beside != NULL ? edges_apart(edges[row][from].left, beside) : 0)
                            + (from < near ? near - from : from - near) * SIDEWAYS
                            + (ago < SOON ? (SOON - ago) * AGAIN : 0);
                    chance = chance * 1103515245u + 12345u;
                    apart = apart * (WHOLE + (int)(chance >> 16) % CHANCE) / WHOLE;
                    if (apart < least) {
                        least = apart;
                        best = (Place){ (u8)row, (u8)from };
                    }
                }
            }
            above[column] = best;
            used[best.row][best.column] = down;
            to[down][column] = ground_cell(laying->background, *own_cell(laying, best.row, best.column), laying->next);
        }
    }
}

/* The raft's edge goes on slanting: two rows of tiles to a column. Behind it are its boards. */
static void lay_raft(const Laying *laying)
{
    enum { EDGE = 23, FIRST = 17, ROWS = 2, BOARDS = SIDE - 1 };

    for (int down = 0; down < (int)laying->rows; down++) {
        int past = OWN_ROWS + down - FIRST, row = FIRST + past % ROWS, edge = EDGE + past / ROWS;

        for (int column = edge; column < SIDE; column++) {
            laying->to->below[down][column] = ground_cell(laying->background,
                                                          *own_cell(laying, row, column == edge ? EDGE : BOARDS),
                                                          laying->next);
        }
    }
}

static bool same_cell(const Cell *a, const Cell *b)
{
    return a->tile == b->tile && a->palette == b->palette && a->hflip == b->hflip && a->vflip == b->vflip;
}

/* The metal floor: four rows to a plate, and the slanting seams go three columns further out from one plate to the
   next. The seam in the middle goes straight on. */
static bool is_plates(u8 number)
{
    return number == 27 || number == 29;
}

static void lay_plates(const Laying *laying)
{
    enum { PLATE_FIRST = 15, PLATE = 4, OUT = 3, MIDDLE_LEFT = 15, MIDDLE_RIGHT = 16 };

    for (int down = 0; down < (int)laying->rows; down++) {
        int past = OWN_ROWS + down - PLATE_FIRST, row = PLATE_FIRST + past % PLATE, out = past / PLATE * OUT;

        for (int column = 0; column < SIDE; column++) {
            bool left = column < MIDDLE_LEFT;
            int from = left ? column + out : column - out;
            const Cell *cell = own_cell(laying, row, left ? column & 1 : SIDE - 2 + (column & 1));

            if (column == MIDDLE_LEFT || column == MIDDLE_RIGHT) {
                cell = own_cell(laying, row, column);
            } else if (left ? from < MIDDLE_LEFT : from > MIDDLE_RIGHT) {
                const Cell *seam = own_cell(laying, row, from);

                if (!same_cell(seam, own_cell(laying, row, 0)) && !same_cell(seam, own_cell(laying, row, 1))
                    && !same_cell(seam, own_cell(laying, row, SIDE - 2))
                    && !same_cell(seam, own_cell(laying, row, SIDE - 1))) {
                    cell = seam;
                }
            }
            laying->to->below[down][column] = ground_cell(laying->background, *cell, laying->next);
        }
    }
}

/* ---- the airship ---- */

/* The clouds' map, whose rows CLOUDS_FIRST on go round, and how far to the side the airship's picture has it. */
enum { CLOUDS = 31, CLOUDS_FIRST = 2 };

static int clouds_to_side(u8 number)
{
    return number == 37 ? 0 : 5;
}

static const Cell *cloud_cell(int row, int column)
{
    return &background_maps[CLOUDS][(CLOUDS_FIRST + row % CLOUD_ROWS) * SIDE + column % SIDE];
}

/* The deck goes on below: back up from its last row, the other way up, and down again. The pictures have one row more
   than the windows left of them; but in one of the three the deck itself is missing from it. */
typedef struct DeckRow { int row; bool turned; } DeckRow;   /* of the picture */

static DeckRow deck_row(u8 number, int down)
{
    enum { DECK_ROWS = 2 };
    int more = number == 37 ? 0 : 1, last = OWN_ROWS - 1 + more;
    int past = (down + 2 * DECK_ROWS - more) % (2 * DECK_ROWS);

    if (down < more) {
        return (DeckRow){ last, false };
    }
    return past < DECK_ROWS ? (DeckRow){ last - past, true } : (DeckRow){ last + 1 - 2 * DECK_ROWS + past, false };
}

enum { FIRST_IN_ROUND = 5 };            /* the picture begins with this row of the round of clouds */

/* The clouds are beside the deck. The row that the windows left over says how wide the ship is there. */
static void lay_deck(const Laying *laying, u8 number)
{
    int aside = clouds_to_side(number);

    for (int row = 0; row < CLOUD_ROWS; row++) {
        for (int column = 0; column < SIDE; column++) {
            laying->to->above[row][column] = ground_cell(laying->background,
                                                         *cloud_cell(row + FIRST_IN_ROUND, column + aside),
                                                         laying->next);
        }
    }
    for (int down = 0; down < (int)laying->rows; down++) {
        DeckRow deck = deck_row(number, down);

        for (int column = 0; column < SIDE; column++) {
            Cell cell = *own_cell(laying, deck.row, column);

            if (same_cell(own_cell(laying, OWN_ROWS, column), cloud_cell(FIRST_IN_ROUND - 1, column + aside))) {
                cell = *cloud_cell(down + FIRST_IN_ROUND - 1, column + aside);
            } else if (deck.turned) {
                cell.vflip = !cell.vflip;
            }
            laying->to->below[down][column] = ground_cell(laying->background, cell, laying->next);
        }
    }
}

/* The clouds behind the ship in a row of its picture: ten rows of their map, over and over. */
static const Cell *cloud_behind(int row, int column)
{
    enum { FIRST = 20, ROUND = 10, BEGINS = 3 };

    return cloud_cell(FIRST + (row + BEGINS) % ROUND, column);
}

/* Beside the ship are more clouds. One of the three pictures has the whole of it. The other two have the same ship
   further to the right, where the screen cut its bow off: it goes on there as it is in the first. That one has less of
   the deck, and below its last row the ship's other half is there instead, the other way round. */
void ground_beside_ship(u8 number, bool next, int row, Cell *beside)
{
    enum { WHOLE = 37, WHOLE_TO_SIDE = 11, BOW_COLUMNS = 8, BOTH_ENDS = 53 };
    const BattleBackground *background = &battle_backgrounds[number];
    const Cell *whole = background_maps[battle_backgrounds[WHOLE].maps[0]];
    const Cell *own = background_maps[background->maps[0]];
    int aside = clouds_to_side(number);

    for (int past = 0; past < SIDE; past++) {
        int column = SIDE + past;
        Cell cell = row < 0 ? *cloud_cell(row + CLOUD_ROWS + FIRST_IN_ROUND, column + aside)
                  : row < OWN_ROWS ? *cloud_behind(row, column + aside)
                  : *cloud_cell(row - OWN_ROWS + FIRST_IN_ROUND - 1, column + aside);

        if (number != WHOLE && past < BOW_COLUMNS && row >= 0) {
            if (row < OWN_ROWS) {
                const Cell *ship = &whole[row * SIDE + column - WHOLE_TO_SIDE];

                if (!same_cell(ship, cloud_behind(row, column - WHOLE_TO_SIDE))) {
                    cell = *ship;
                }
            } else if (!same_cell(&own[OWN_ROWS * SIDE + BOTH_ENDS - column],
                                  cloud_cell(FIRST_IN_ROUND - 1, BOTH_ENDS - column + aside))) {
                DeckRow deck = deck_row(number, row - OWN_ROWS);

                cell = own[deck.row * SIDE + BOTH_ENDS - column];
                cell.hflip = !cell.hflip;
                cell.vflip = cell.vflip != deck.turned;
            }
        }
        beside[past] = ground_cell(background, cell, next);
    }
}

/* ---- in the dark ---- */

/* The dark of a picture is the colour that most of it has. */
typedef struct Dark { u8 palette, dot; } Dark;

static Dark find_dark(const Laying *laying)
{
    u32 many[8][16] = { { 0 } };
    Dark dark = { FIRST_PALETTE, 0 };

    for (int row = 0; row < OWN_ROWS; row++) {
        for (int column = 0; column < SIDE; column++) {
            const Cell *cell = own_cell(laying, row, column);

            for (int dot = 0; dot < TILE * TILE; dot++) {
                many[cell->palette & 7][cell_dot(laying, cell, dot / TILE, dot % TILE) & 15]++;
            }
        }
    }
    for (u8 palette = FIRST_PALETTE; palette < 8; palette++) {
        for (u8 dot = 0; dot < 16; dot++) {
            if (many[palette][dot] > many[dark.palette][dark.dot]) {
                dark = (Dark){ palette, dot };
            }
        }
    }
    return dark;
}

/* The dark in another palette, or what comes nearest to it there. */
static u8 dark_in(const Laying *laying, Dark dark, u8 palette)
{
    u16 wanted = colour_of(laying, dark.palette, dark.dot);
    u8 best = 0;

    if (dark.dot == 0 || palette == dark.palette) {
        return dark.dot;
    }
    for (u8 dot = 1; dot < 16; dot++) {
        if (colours_apart(colour_of(laying, palette, dot), wanted)
            < colours_apart(colour_of(laying, palette, best), wanted)) {
            best = dot;
        }
    }
    return best;
}

/* The order in which the dots of each 4 by 4 come out of the dark. */
static const u8 dots_order[4][4] = { { 0, 8, 2, 10 }, { 12, 4, 14, 6 }, { 3, 11, 1, 9 }, { 15, 7, 13, 5 } };

/* A cell of an edge, with a tile of its own. `line` is its first dots' distance from the edge's dark end, `step` how it
   goes on from there, and `lines` the whole edge. */
static Cell edge_cell(const Laying *laying, Dark dark, Cell own, int line, int step, int lines, u16 place)
{
    u8 black = dark_in(laying, dark, own.palette);
    Tile tile;

    for (int down = 0; down < TILE; down++) {
        int light = (line + down * step) * 16 / lines;

        for (int across = 0; across < TILE; across++) {
            u8 dot = cell_dot(laying, &own, down, across);

            tile.dots[down][across] = dots_order[down % 4][across % 4] < light ? dot : black;
        }
    }
    battle_tiles_write(place, &tile, 1);
    own = ground_cell(laying->background, own, laying->next);
    own.tile = place;
    own.hflip = own.vflip = 0;
    return own;
}

static void lay_dark(const Laying *laying, u8 number)
{
    enum { RAFTERS = 24, TOP_LINES = LAID_TOP_ROWS * TILE, FOOT_ROWS = 3, FOOT_LINES = FOOT_ROWS * TILE };
    u16 place = laying->next ? TILES_NEXT_GROUND_EDGES : TILES_GROUND_EDGES;
    Dark dark = find_dark(laying);
    bool edges = dark.dot != 0;         /* a picture on nothing needs none */
    Cell nothing = { .tile = 0, .palette = dark.palette };
    int last = number == RAFTERS ? OWN_ROWS : OWN_ROWS - 1;     /* the windows covered one more row of those */
    Tile tile;

    memset(&tile, dark.dot, sizeof tile);
    battle_tiles_write(place, &tile, 1);
    nothing = ground_cell(laying->background, nothing, laying->next);
    nothing.tile = place++;
    for (int column = 0; column < SIDE; column++) {
        for (int row = 0; row < CLOUD_ROWS; row++) {
            laying->to->above[row][column] = nothing;
        }
        for (int row = 0; row < LAID_TOP_ROWS; row++) {
            Cell cell = *own_cell(laying, row, column);

            laying->to->top[row][column] = edges ? edge_cell(laying, dark, cell, row * TILE, 1, TOP_LINES, place++)
                                                 : ground_cell(laying->background, cell, laying->next);
        }
        for (int down = 0; down < (int)laying->rows; down++) {
            int row = OWN_ROWS + down;
            Cell cell;

            if (down >= FOOT_ROWS || !edges) {
                laying->to->below[down][column] = nothing;
                continue;
            }
            cell = *own_cell(laying, row <= last ? row : 2 * last + 1 - row, column);
            if (row > last) {
                cell.vflip = !cell.vflip;
            }
            laying->to->below[down][column] = edge_cell(laying, dark, cell, FOOT_LINES - down * TILE, -1, FOOT_LINES,
                                                        place++);
        }
    }
}

/* ---- each background ---- */

GroundAbove ground_above(u8 background)
{
    switch (background) {
    case 37: case 41: case 48:
        return ABOVE_CLOUDS;
    case 23: case 24: case 44: case 49: case 50: case 51: case 52: case 53:
        return ABOVE_DARK;
    case 54:
        return ABOVE_RAYS;
    default:
        return ABOVE_NOTHING;
    }
}

int ground_parts_at(u8 background)
{
    return background == RAFT ? 88 : background == RAILS ? 112 : 0;
}

bool ground_place_at_foot(u8 background)
{
    return background == RAFT || ground_above(background) != ABOVE_NOTHING;
}

void ground_lay(u8 number, bool next, unsigned rows, LaidGround *to)
{
    const BattleBackground *background = &battle_backgrounds[number];
    Laying laying = { background, background_maps[background->maps[0]], next, rows, to };

    switch (ground_above(number)) {
    case ABOVE_CLOUDS:
        lay_deck(&laying, number);
        break;
    case ABOVE_DARK:
        lay_dark(&laying, number);
        break;
    default:
        if (is_plates(number)) {
            lay_plates(&laying);
        } else if (floor_first_rows[number] != 0) {
            lay_floor(&laying, floor_of(number), OWN_ROWS - 1, to->below);
            if (ground_parts_at(number) != 0) {
                lay_floor(&laying, floor_of(number), ground_parts_at(number) / TILE - 1, to->between);
            }
            if (number == RAFT) {
                lay_raft(&laying);
            }
        }
    }
}
