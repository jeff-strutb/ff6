/* The ground of the world maps, laid on the turned layer: whole, or the row or column that comes into reach.
 *
 * The layer is 64 by 64 squares of the map, those round the party, 32 to each side. A square has its place on it by its
 * column and row on the map, modulo 64, so that nothing moves on it when the party goes on: the squares that come into
 * reach take the places of those that fall behind.
 */
#include "world/world_flight.h"
#include "world/world_ground.h"

s16 world_gone_x, world_gone_y;

enum { LAYER_SQUARES = GROUND_CELLS / 2, VIEW_BACK = LAYER_SQUARES / 2 };

/* The strip that has come into reach in this frame; the frame work lays it, so that it is seen together with the view
   it belongs to. */
typedef enum { STRIP_NONE, STRIP_ROW, STRIP_COLUMN } StripKind;
static struct {
    StripKind kind;
    u32 side;                           /* of the map */
    u32 column, row;                    /* its first square */
} strip;

/* The square of the map at a column and row, which go round at the map's side, in its place on the layer. */
static void lay_square(u32 side, u32 column, u32 row)
{
    const u8 *tiles = world_squares[world_map[row % side][column % side]];
    u32 x = column % LAYER_SQUARES * 2, y = row % LAYER_SQUARES * 2;

    map_put(&world_ground_map, x, y, (Cell){ .tile = tiles[0] });
    map_put(&world_ground_map, x + 1, y, (Cell){ .tile = tiles[1] });
    map_put(&world_ground_map, x, y + 1, (Cell){ .tile = tiles[2] });
    map_put(&world_ground_map, x + 1, y + 1, (Cell){ .tile = tiles[3] });
}

/* The column and the row the layer begins at: 32 squares left of the party and above it, round the map's edge. */
static u32 first_square(u32 side, u32 place)
{
    return (place / WORLD_SQUARE + side - VIEW_BACK) % side;
}

/* What is taken off the way gone when a new strip comes, for one that lies ahead or behind; 0 when none does. */
static s16 square_gone(s16 gone)
{
    if (gone >= WORLD_SQUARE) {
        return WORLD_SQUARE;
    }
    return gone < 0 ? -WORLD_SQUARE : 0;
}

/* One strip a frame: a row, or else a column. */
static void scroll_in(u32 side)
{
    u32 column = first_square(side, world_place_x);
    u32 row = first_square(side, world_place_y);
    s16 down = square_gone(world_gone_y);
    s16 across = down == 0 ? square_gone(world_gone_x) : 0;

    strip.kind = STRIP_NONE;
    strip.side = side;
    if (down != 0) {
        world_gone_y = (s16)(world_gone_y - down);
        strip.kind = STRIP_ROW;
        strip.column = column;
        strip.row = down > 0 ? row + LAYER_SQUARES - 1 : row;
    } else if (across != 0) {
        world_gone_x = (s16)(world_gone_x - across);
        strip.kind = STRIP_COLUMN;
        strip.column = across > 0 ? column + LAYER_SQUARES - 1 : column;
        strip.row = row;
    }
}

void ground_strip_lay(void)
{
    if (strip.kind != STRIP_NONE) {
        for (u32 i = 0; i < LAYER_SQUARES; i++) {
            if (strip.kind == STRIP_ROW) {
                lay_square(strip.side, strip.column + i, strip.row);
            } else {
                lay_square(strip.side, strip.column, strip.row + i);
            }
        }
        strip.kind = STRIP_NONE;
    }
}

static void lay_whole(u32 side)
{
    u32 column = first_square(side, world_place_x);
    u32 row = first_square(side, world_place_y);

    for (u32 down = 0; down < LAYER_SQUARES; down++) {
        for (u32 across = 0; across < LAYER_SQUARES; across++) {
            lay_square(side, column + across, row + down);
        }
    }
    strip.kind = STRIP_NONE;
}

/*
 * @routine EE:3363 WorldGroundScrollLarge
 * WHAT IT DOES: On the two large world maps, gets ready the row or the column of ground that comes into the layer when
 * the party has gone 16 dots.
 * HOW: The way gone is counted down and across. When it has reached 16 dots, or has fallen below 0, 16 are taken off or
 * put on, and the row at that edge is due. Only when there is no row a column is looked for; else it waits for the next
 * frame.
 */
void WorldGroundScrollLarge(void)
{
    scroll_in(WORLD_SIDE);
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
    scroll_in(SEA_FLOOR_SIDE);
}

/*
 * @routine EE:36FA WorldGroundLaySmall
 * WHAT IT DOES: Lays the whole ground layer round the party on the sea floor.
 */
void WorldGroundLaySmall(void)
{
    lay_whole(SEA_FLOOR_SIDE);
}
