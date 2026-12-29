/* kefka_narshe.c: the snowfield of Narshe, seen from below (tools/convert/kefka_narshe.py).
 *
 * Three ways lead up it, and a pair of heroes holds each. When one of Kefka's three columns comes near a way, its pair
 * goes down to meet it, and to the nearest if there are more; when none is near any longer, it goes back. So a column
 * can draw a pair away from its way while another goes up there. A pair that has been beaten goes back to the top, rests
 * there, and comes down again later. They take the shortest way over the map, as anybody could walk it. What happens
 * when they meet is the script's, which begins by the original's own touch (object_touch.c).
 */
#include <string.h>

#include "field/field_events.h"
#include "field/field_frame.h"
#include "field/field_map.h"
#include "field/kefka_narshe.h"

enum { PAIRS = 3, COLUMNS = 3 };        /* the columns are the game's three parties */
enum { SIDE = 64, FAR = 0xFF };         /* of the map; and further than anything */
enum { COMES_DOWN_FROM = 12 };          /* tiles between a column and a way, on foot */
enum { MARCHING = 2, RUNNING = 3 };
enum { TURNS_BETWEEN_STEPS = 2, TURNS_OF_REST = 600 };  /* a turn is four frames */
enum { KNEELS = 9 };                    /* among poses */
enum { ONLY_ENDS = 0x5EB3 };            /* a script that does nothing */

typedef enum { HOLDS, GOES_BACK, RESTS } Doing;
typedef struct Pair {
    Doing doing;
    u16 rest;                           /* turns still to rest */
    u32 event;                          /* what happens when they meet a column; nothing while they go back and rest */
} Pair;

static const MapPlace ways[PAIRS] = { { 17, 17 }, { 22, 17 }, { 30, 16 } };
static const MapPlace tops[PAIRS] = { { 18, 10 }, { 20, 9 }, { 22, 9 } };

static Pair pairs[PAIRS];
static u8 first_pair;                   /* number of its object; 0: nobody holds anything */
static u8 steps_to[SIDE][SIDE];         /* from every tile to the one that was asked for last */

static bool can_be_walked(int x, int y)
{
    u8 floors;

    if (x < 0 || y < 0 || x >= SIDE || y >= SIDE) {
        return false;
    }
    floors = tile_floors[layer_layouts[LAYER_1][y][x]] & FLOOR_BITS;
    return floors != FLOOR_BITS && floors != 0;
}

/* Fills steps_to for a tile. */
static void measure(MapPlace to)
{
    static u16 line[SIDE * SIDE];
    unsigned first = 0, end = 0;

    memset(steps_to, FAR, sizeof steps_to);
    steps_to[to.y % SIDE][to.x % SIDE] = 0;
    line[end++] = (u16)(to.y % SIDE * SIDE + to.x % SIDE);
    while (first < end) {
        int x = line[first] % SIDE, y = line[first] / SIDE;
        u8 steps = steps_to[y][x];

        first++;
        for (Direction way = DIRECTION_UP; way <= DIRECTION_LEFT && steps < FAR - 1; way++) {
            int next_x = x + direction_steps[way].x, next_y = y + direction_steps[way].y;

            if (can_be_walked(next_x, next_y) && steps_to[next_y][next_x] == FAR) {
                steps_to[next_y][next_x] = (u8)(steps + 1);
                line[end++] = (u16)(next_y * SIDE + next_x);
            }
        }
    }
}

static u8 steps_from(MapPlace tile)
{
    return steps_to[tile.y % SIDE][tile.x % SIDE];
}

/* Who is seen of a column; NULL if it is no more. */
static const Object *column_leader(unsigned column)
{
    for (unsigned n = 0; n < CHARACTERS; n++) {
        const Object *object = &objects[n];

        if (object->state.shown && object->state.present && object->state.party == column + 1
            && object->map == map_number) {
            return object;
        }
    }
    return NULL;
}

/* The nearest of those columns that are near his way. False if there is none. */
static bool find_column(const Object *object, unsigned pair, MapPlace *tile)
{
    u8 nearest = FAR;

    for (unsigned column = 0; column < COLUMNS; column++) {
        const Object *leader = column_leader(column);

        if (leader == NULL) {
            continue;
        }
        measure(leader->tile);
        if (steps_from(ways[pair]) <= COMES_DOWN_FROM && steps_from(object->tile) < nearest) {
            nearest = steps_from(object->tile);
            *tile = leader->tile;
        }
    }
    return nearest != FAR;
}

/* One step on the shortest way there that nobody stands in. False if he cannot go, or is there. */
static bool step_towards(Object *object, MapPlace to, u8 speed)
{
    Direction best = DIRECTION_NONE;
    u8 fewest;

    measure(to);
    fewest = steps_from(object->tile);
    for (Direction way = DIRECTION_UP; way <= DIRECTION_LEFT; way++) {
        MapPlace ahead = { (u8)(object->tile.x + direction_steps[way].x), (u8)(object->tile.y + direction_steps[way].y) };

        if (steps_from(ahead) < fewest && object_on_tile[ahead.y][ahead.x] == TILE_FREE) {
            fewest = steps_from(ahead);
            best = way;
        }
    }
    if (best == DIRECTION_NONE) {
        return false;
    }
    object->facing = (Facing)(best - DIRECTION_UP);
    object->direction = best;
    object->speed = speed;
    object->steps_left = 1;
    ObjectWalkOn(object);
    return true;
}

static bool is_there(const Object *object, MapPlace tile)
{
    return object->tile.x == tile.x && object->tile.y == tile.y;
}

static void goes_back(Object *object, unsigned pair)
{
    if (is_there(object, tops[pair])) {
        pairs[pair].doing = RESTS;
        pairs[pair].rest = TURNS_OF_REST;
        object_stop(object);
        ObjectFace(object, FACING_DOWN);
        object->pose = KNEELS;
    } else if (!step_towards(object, tops[pair], RUNNING)) {
        object_stop(object);
        ObjectFace(object, object->facing);
    }
}

static void holds(Object *object, unsigned pair)
{
    MapPlace column;
    bool moves;

    if (find_column(object, pair, &column)) {
        moves = step_towards(object, column, MARCHING);
    } else {
        moves = !is_there(object, ways[pair]) && step_towards(object, ways[pair], MARCHING);
        if (!moves) {
            object_stop(object);
            ObjectFace(object, FACING_DOWN);
            return;
        }
    }
    if (moves) {
        object->wait = TURNS_BETWEEN_STEPS;
    } else {
        object_stop(object);
        ObjectFace(object, object->facing);
    }
}

void ObjectHoldWay(Object *object)
{
    unsigned pair = object_number(object) - first_pair;

    if (first_pair == 0 || pair >= PAIRS || event_running()) {
        object_stop(object);
        return;
    }
    if (pairs[pair].doing == RESTS) {
        object_stop(object);
        if (--pairs[pair].rest == 0) {
            pairs[pair].doing = HOLDS;
            object->movement.acts_on_touch = true;
            object->event = pairs[pair].event;
        }
        return;
    }
    if (object->wait != 0) {
        object->wait--;
        object_stop(object);
        return;
    }
    if (pairs[pair].doing == GOES_BACK) {
        goes_back(object, pair);
    } else {
        holds(object, pair);
    }
}

/* ---- the orders ---- */

static void hold_the_ways(u8 first)
{
    first_pair = first;
    for (unsigned pair = 0; pair < PAIRS; pair++) {
        Object *object = &objects[first + pair];

        pairs[pair] = (Pair){ HOLDS, 0, object->event };
        object->movement = (ObjectMovement){ .mover = MOVED_BY_HOLDING, .acts_on_touch = true };
        object->wait = 0;
        object->steps_left = 0;
    }
}

/* He is held for the event, and goes when it is over (ObjectMoveHeld). */
static void fall_back(unsigned pair)
{
    Object *object = &objects[first_pair + pair];

    pairs[pair].doing = GOES_BACK;
    object->event = ONLY_ENDS;
    object->movement.acts_on_touch = false;
    object->movement_kept.mover = MOVED_BY_HOLDING;
    object->wait = 0;
}

static void stand_still(void)
{
    for (unsigned pair = 0; pair < PAIRS && first_pair != 0; pair++) {
        objects[first_pair + pair].movement = (ObjectMovement){ .mover = MOVED_BY_NOTHING };
    }
    first_pair = 0;
}

void kefka_narshe_order(NarsheOrder order, u16 value)
{
    switch (order) {
    case NARSHE_HOLD_THE_WAYS:
        hold_the_ways((u8)value);
        break;
    case NARSHE_FALL_BACK:
        fall_back(value);
        break;
    case NARSHE_STAND_STILL:
        stand_still();
        break;
    case NARSHE_WHO_WAS_MET:
        for (unsigned column = 0; column < COLUMNS; column++) {
            event_flag_set(value + column, game.party == column + 1);
        }
        break;
    case NARSHE_NEXT_COLUMN:
        FieldSwitchToParty(party_to_restore);
        break;
    }
}
