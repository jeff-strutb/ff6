/* Moving over the world map in a direction, turning aside at what is in the way, and coming down to land. */
#include "system/game.h"
#include "world/world_flight.h"
#include "world/world_ground.h"

enum { HALF_TURN = 180, QUARTER_TURN = 90 };

/* Where the view was before the last move. */
static struct {
    u32 place_x, place_y;
    s16 gone_x, gone_y;
} before;

/* The direction that movement follows: the one the view has, but a scene can have the ground go by another way. */
static u16 movement_direction(void)
{
    return world_flight.off & FLIGHT_GROUND_HEADING ? world_ground_heading : world_heading();
}

WorldWay world_way(u16 degrees)
{
    unsigned half = degrees >= HALF_TURN ? degrees - HALF_TURN : degrees;

    return (WorldWay){
        .across = world_sine_table[half],
        .down = world_cosine_table[half],
        .left = degrees < HALF_TURN,
        .up = degrees < QUARTER_TURN || degrees >= HALF_TURN + QUARTER_TURN
    };
}

/* The place goes round at the edges of the world; how far the ground has still to follow is counted along. */
static void move_along(u8 part, bool back, u16 distance, u32 *place, s16 *gone)
{
    s32 way = (s32)(part * (u32)distance / 256);

    if (back) {
        way = -way;
    }
    *place = (*place + (u32)way) & (WORLD_ROUND - 1);
    *gone = (s16)(*gone + way);
}

void world_move(WorldWay way, u16 distance)
{
    move_along(way.down, way.up, distance, &world_place_y, &world_gone_y);
    move_along(way.across, way.left, distance, &world_place_x, &world_gone_x);
}

/*
 * @routine EE:174E WorldMoveAhead
 * WHAT IT DOES: Moves the view over the world map by one frame's way, in the direction of travel.
 */
void WorldMoveAhead(void)
{
    world_move(world_way(movement_direction()), world_flight.speed);
}

/* Tries a frame's way in one direction. False, and back at the old place, if something is there. */
static bool try_direction(u16 degrees)
{
    world_heading_set(degrees);
    WorldMoveAhead();
    if (!(WorldTileUnderView() & GROUND_BARS_CHOCOBO)) {
        return true;
    }
    WorldMoveUndo();
    return false;
}

/*
 * @routine EE:1B9A WorldSlideAside
 * WHAT IT DOES: When the way ahead is blocked, lets the mount slide along the obstacle instead of standing still.
 * HOW: Tries to move a quarter turn to one side, and if that is blocked too a quarter turn to the other. The side
 * nearer to the way it looks is tried first. Straight along an axis nothing is tried. The heading is put back after.
 */
void WorldSlideAside(void)
{
    u16 heading = world_heading();
    u16 left = (u16)((heading + QUARTER_TURN) % WORLD_WHOLE_TURN);
    u16 right = (u16)((heading + WORLD_WHOLE_TURN - QUARTER_TURN) % WORLD_WHOLE_TURN);

    if (heading % QUARTER_TURN == 0) {
        return;
    }
    if (heading % QUARTER_TURN < QUARTER_TURN / 2) {
        if (!try_direction(left)) {
            (void)try_direction(right);
        }
    } else {
        if (!try_direction(right)) {
            (void)try_direction(left);
        }
    }
    world_heading_set(heading);
}

/*
 * @routine EE:1C56 WorldAirshipSink
 * WHAT IT DOES: One frame of coming down to land: it sinks faster and faster, up to a limit, until it would go below
 * the ground; then it is down.
 */
void WorldAirshipSink(void)
{
    enum { FASTER = 0x20, FASTEST_DOWN = -0x200 };

    if (world_flight.height + world_flight.climb_speed >= 0) {
        if (world_flight.climb_speed - FASTER >= FASTEST_DOWN) {
            world_flight.climb_speed -= FASTER;
        }
    } else {
        world_flight.climb_speed = 0;
        world_leave = WORLD_LANDED;
    }
}

/*
 * @routine EE:1CB5 WorldTileUnderView
 * WHAT IT DOES: Tells what the ground does where the vehicle is, by the kind of its square.
 * HOW: The sea floor goes round after half as many squares as the two worlds, and is read by the World of Balance's
 * kinds.
 */
u16 WorldTileUnderView(void)
{
    unsigned side = game.map == WORLD_SEA_FLOOR ? SEA_FLOOR_SIDE : WORLD_SIDE;
    u8 square = world_map[world_place_y / WORLD_SQUARE % side][world_place_x / WORLD_SQUARE % side];

    return world_tile_kinds[game.map == WORLD_OF_RUIN ? WORLD_OF_RUIN : WORLD_OF_BALANCE][square];
}

void world_place_keep(void)
{
    before.place_x = world_place_x;
    before.place_y = world_place_y;
    before.gone_x = world_gone_x;
    before.gone_y = world_gone_y;
}

/*
 * @routine EE:1CEF WorldMoveUndo
 * WHAT IT DOES: Takes the vehicle back to where it was before the last move.
 */
void WorldMoveUndo(void)
{
    world_place_x = before.place_x;
    world_place_y = before.place_y;
    world_gone_x = before.gone_x;
    world_gone_y = before.gone_y;
}
