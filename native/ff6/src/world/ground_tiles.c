/* The ground of the world maps, laid on the turned layer: whole, or the squares that come into sight.
 *
 * The layer is 64 by 64 squares of the map. A square has its place on it by its column and row on the map, modulo 64,
 * so that nothing moves on it when the party goes on: the squares that come into sight take the places of those that
 * fall behind. The original had the 32 squares to each side of the party on it. A wide picture shows more than those of
 * the far ground, and nothing of what lies behind; so here the layer has the squares round the middle of what is seen.
 * When more is seen at once than 64 squares, a layer of 128 takes its place, or one of 256, which holds all of a world.
 */
#include "world/world_flight.h"
#include "world/world_ground.h"

enum { LAYERS_OF_GROUND = 3, LEAST_SQUARES = GROUND_CELLS / 2, MOST_SQUARES = WORLD_SIDE };

static TileMap larger_grounds[LAYERS_OF_GROUND - 1] = {
    MAP(2 * GROUND_CELLS, 2 * GROUND_CELLS), MAP(4 * GROUND_CELLS, 4 * GROUND_CELLS)
};

/* What the layer has now: its number, the side of the map, 0 before any is laid, and the number of the square in each
   place. */
static unsigned ground_layer;
static u32 laid_side;
static u32 laid[MOST_SQUARES][MOST_SQUARES];
enum { NOTHING_LAID = 0xFFFFFFFF };
static bool follows_view;               /* the main program asked for the ground of this frame */

static TileMap *layer_map(void)
{
    return ground_layer == 0 ? &world_ground_map : &larger_grounds[ground_layer - 1];
}

static u32 layer_squares(void)
{
    return (u32)LEAST_SQUARES << ground_layer;
}

/* An empty layer of the size with this number. */
static void take_layer(unsigned number)
{
    ground_layer = number;
    for (u32 y = 0; y < layer_squares(); y++) {
        for (u32 x = 0; x < layer_squares(); x++) {
            laid[y][x] = NOTHING_LAID;
        }
    }
    picture.mode7.map = layer_map();
}

/* The square of the map at a column and row, which go round at the map's side, in its place on the layer. */
static void lay_square(u32 column, u32 row)
{
    u32 across = column % layer_squares(), down = row % layer_squares();
    u32 square = row % laid_side * laid_side + column % laid_side;
    TileMap *map = layer_map();
    const u8 *tiles;

    if (laid[down][across] == square) {
        return;
    }
    laid[down][across] = square;
    tiles = world_squares[world_map[row % laid_side][column % laid_side]];
    map_put(map, across * 2, down * 2, (Cell){ .tile = tiles[0] });
    map_put(map, across * 2 + 1, down * 2, (Cell){ .tile = tiles[1] });
    map_put(map, across * 2, down * 2 + 1, (Cell){ .tile = tiles[2] });
    map_put(map, across * 2 + 1, down * 2 + 1, (Cell){ .tile = tiles[3] });
}

/* The ground that is seen, in dots from the view's place: the outermost of the points at the two ends of its lines. */
typedef struct GroundSeen { int left, right, top, foot; } GroundSeen;

static GroundSeen ground_seen(void)
{
    GroundSeen seen = { 0 };
    int first_line = world_view.ground.lines < SCREEN_LINES ? SCREEN_LINES - world_view.ground.lines
                                                            : picture_first_line();

    for (int line = first_line; line <= picture_last_line(); line++) {
        const WorldGroundLine *matrix = &world_matrix[line];
        int below = line - world_view.centre_y;

        for (int end = 0; end < 2; end++) {
            int aside = (end == 0 ? picture_first_column() : picture_last_column()) - world_centre_screen_x;
            int x = (matrix->a * aside + matrix->b * below) / 256;
            int y = (matrix->c * aside + matrix->d * below) / 256;

            seen.left = x < seen.left ? x : seen.left;
            seen.right = x > seen.right ? x : seen.right;
            seen.top = y < seen.top ? y : seen.top;
            seen.foot = y > seen.foot ? y : seen.foot;
        }
    }
    return seen;
}

/* The squares round the one that lies so many dots from the view's place, over the map's edge too. */
static void lay_round(int across, int down)
{
    enum { SQUARE_DOTS = WORLD_SQUARE / WORLD_DOT };
    int round = (int)laid_side * SQUARE_DOTS;
    u32 column = (u32)(((int)(world_place_x / WORLD_DOT) + across) % round + round) / SQUARE_DOTS;
    u32 row = (u32)(((int)(world_place_y / WORLD_DOT) + down) % round + round) / SQUARE_DOTS;

    column += MOST_SQUARES - layer_squares() / 2;
    row += MOST_SQUARES - layer_squares() / 2;
    for (u32 y = 0; y < layer_squares(); y++) {
        for (u32 x = 0; x < layer_squares(); x++) {
            lay_square(column + x, row + y);
        }
    }
}

/* The frame work lays the ground, so that it is seen together with the view it belongs to. A layer that is too small
   for what is seen gives way to a larger one, which stays until the ground is laid anew. */
void ground_lay_seen(void)
{
    enum { SQUARE_DOTS = WORLD_SQUARE / WORLD_DOT, TO_SPARE = 2 };
    unsigned number = ground_layer;
    GroundSeen seen;
    u32 across, down;

    if (!follows_view) {
        return;
    }
    follows_view = false;
    seen = ground_seen();
    across = (u32)(seen.right - seen.left) / SQUARE_DOTS + TO_SPARE;
    down = (u32)(seen.foot - seen.top) / SQUARE_DOTS + TO_SPARE;
    across = across > down ? across : down;
    while (number + 1 < LAYERS_OF_GROUND && across > (u32)LEAST_SQUARES << number) {
        number++;
    }
    if (number != ground_layer) {
        take_layer(number);
    }
    lay_round((seen.left + seen.right) / 2, (seen.top + seen.foot) / 2);
}

static void lay_whole(u32 side)
{
    laid_side = side;
    follows_view = false;
    take_layer(0);
    lay_round(0, 0);
}

static void lay_next(u32 side)
{
    laid_side = side;
    follows_view = true;
}

/*
 * @routine EE:3363 WorldGroundScrollLarge
 * WHAT IT DOES: On the two large world maps, has the ground that comes into sight laid with this frame's view.
 * HOW: The original laid one row or one column a frame, when the party had gone 16 dots.
 */
void WorldGroundScrollLarge(void)
{
    lay_next(WORLD_SIDE);
}

/*
 * @routine EE:34D5 WorldGroundLayLarge
 * WHAT IT DOES: Lays the whole ground layer round the party on the two large world maps.
 */
void WorldGroundLayLarge(void)
{
    lay_whole(WORLD_SIDE);
}

/*
 * @routine EE:358B WorldGroundScrollSmall
 * WHAT IT DOES: As WorldGroundScrollLarge, on the sea floor, which is 128 by 128 squares.
 */
void WorldGroundScrollSmall(void)
{
    lay_next(SEA_FLOOR_SIDE);
}

/*
 * @routine EE:36FA WorldGroundLaySmall
 * WHAT IT DOES: Lays the whole ground layer round the party on the sea floor.
 */
void WorldGroundLaySmall(void)
{
    lay_whole(SEA_FLOOR_SIDE);
}
