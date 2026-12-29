/* kefka_factory.c: the belt and the crane of the night on which Kefka takes two Espers out of the Magitek Factory
 * (tools/convert/kefka_factory.py).
 *
 * The two ride the factory's own belts, one behind the other, and he has to be at each switch before them. The belt runs
 * while the player walks, and stands while a script does. Where they come to a switch that nobody has thrown the script
 * begins that says what becomes of them. At the last belt he works the crane: its cable and its hook are the ones that
 * are painted in the pit there.
 */
#include <string.h>

#include "data/field_map_tables.h"
#include "field/field_frame.h"
#include "field/field_map.h"
#include "field/field_objects.h"
#include "field/field_watch.h"
#include "field/kefka_factory.h"
#include "input/pads.h"
#include "sound/sound.h"

enum { NIGHT = 446 };
enum { IFRIT = 0x17, SHIVA = 0x18, RIDERS = 2, MISSED = 0x19 };         /* on that map; the last one's event is the
                                                                           script for a switch they have gone past */
/* event flags, as in kefka_factory.py */
enum { FIRST_SWITCH = 0x3A1, SECOND_SWITCH, THIRD_SWITCH, ONE_FELL };
enum { TILE = 16, FINE = 256 };
static const u8 rider_objects[RIDERS] = { IFRIT, SHIVA };

/* ---- the ways of the belts ---- */

typedef struct Spot { s16 x, y; } Spot; /* in dots of the map, as an object's place */
typedef struct Way {
    Spot spots[8];
    u8 count;
    u8 speed;                           /* 1/256 dots a frame */
    u8 apart;                           /* dots between the two */
    s16 behind_from;                    /* from here on they are behind the machines; dots along the way */
} Way;
static const Way ways[] = {
    /* out of the gate by the door, past the scrap pit and behind the wall */
    { { { 248, 128 }, { 248, 232 }, { 304, 232 }, { 344, 272 }, { 440, 272 }, { 456, 288 }, { 640, 288 } }, 7, 56, 32, 300 },
    /* out of the gate below, around the crates and to the lowest belt */
    { { { 632, 416 }, { 632, 464 }, { 648, 488 }, { 648, 608 }, { 592, 688 } }, 5, 128, 32, 0x7FFF },
    /* down that and to the edge of the pit */
    { { { 592, 704 }, { 592, 744 }, { 560, 760 }, { 500, 796 } }, 4, 44, 112, 0x7FFF }
};
enum { TO_THE_PIT = 2 };
/* The switches on them, so many dots along, and the flag of each. */
typedef struct SwitchPlace { u8 way; s16 at; u16 flag; } SwitchPlace;
static const SwitchPlace switches[] = {
    { 0, 270, FIRST_SWITCH }, { 0, 373, SECOND_SWITCH }, { 1, 276, THIRD_SWITCH }
};

static bool belt_on, belt_waits;
static u8 way_now;
static s32 come;                        /* the first of the two along the way, in 1/256 dots */

static int size_of(int way) { return way < 0 ? -way : way; }

/* About: the longer side and three eighths of the shorter one. */
static int length_of(Spot from, Spot to)
{
    int across = size_of(to.x - from.x), down = size_of(to.y - from.y);

    return across > down ? across + down * 3 / 8 : down + across * 3 / 8;
}

static int length_of_way(const Way *way)
{
    int length = 0;

    for (int n = 1; n < way->count; n++) {
        length += length_of(way->spots[n - 1], way->spots[n]);
    }
    return length;
}

/* So many 1/256 dots along; the place in 1/256 dots, as an object's. */
static void place_along(const Way *way, s32 along, s32 *x, s32 *y)
{
    int n = 1;
    Spot from, to;
    s32 length;

    while (n < way->count - 1 && along > length_of(way->spots[n - 1], way->spots[n]) * FINE) {
        along -= length_of(way->spots[n - 1], way->spots[n]) * FINE;
        n++;
    }
    from = way->spots[n - 1];
    to = way->spots[n];
    length = length_of(from, to);
    if (along > length * FINE) {
        along = length * FINE;
    }
    *x = from.x * FINE + (to.x - from.x) * along / length;
    *y = from.y * FINE + (to.y - from.y) * along / length;
}

/* Out of sight while he has not come out of the gate. */
static void put_rider(unsigned n, const Way *way, s32 along)
{
    Object *rider = &objects[rider_objects[n]];

    if (along < 0) {
        object_put(rider, (MapPlace){ 0 });
        return;
    }
    place_along(way, along, &rider->x, &rider->y);
    rider->look.depth = along >= way->behind_from * FINE ? DEPTH_BEHIND : DEPTH_IN_FRONT;
    ObjectFixedLayer(rider);
    rider->placed_by_script = false;
}

static void put_riders(void)
{
    const Way *way = &ways[way_now];

    for (unsigned n = 0; n < RIDERS; n++) {
        put_rider(n, way, come - (s32)n * way->apart * FINE);
    }
}

/* The switch that they come to with this step and that is not thrown. */
static const SwitchPlace *switch_ahead(s32 step)
{
    for (unsigned n = 0; n < COUNT(switches); n++) {
        const SwitchPlace *one = &switches[n];

        if (one->way == way_now && come <= one->at * FINE && come + step > one->at * FINE && !event_flag(one->flag)) {
            return one;
        }
    }
    return NULL;
}

void factory_belt_turn(void)
{
    s32 step;

    if (!belt_on || map_number != NIGHT) {
        return;
    }
    step = ways[way_now].speed;
    if (event_running() && belt_waits) {
        step = 0;
    }
    if (step != 0 && switch_ahead(step) != NULL) {
        if (field_watch_start(objects[MISSED].event)) {
            belt_on = false;
        }
        step = 0;
    }
    if (come < length_of_way(&ways[way_now]) * FINE) {
        come += step;
    }
    put_riders();
}

/* ---- the crane ---- */

enum { RAIL = 41 * TILE + 8, HIGH = 46 * TILE, LOWEST = 50 * TILE };    /* lines: its cable's top, the hook's, resting and lowered */
enum { FARTHEST_LEFT = 21 * TILE, FARTHEST_RIGHT = 34 * TILE + 4, FIRST_PLACE = 28 * TILE };
enum { PLATFORM_EDGE = 22 * TILE + 8, PLATFORM = 48 * TILE };           /* the palace's side: left of it, and where the feet go */
enum { ACROSS = 2, DOWN_SPEED = 3, UP_SPEED = 2, REACH = 11, HANGS_BELOW = 20 };
typedef enum { HOOK_FREE, HOOK_GOES_DOWN, HOOK_GOES_UP } HookState;
typedef enum { ON_THE_BELT, ON_THE_HOOK, SET_DOWN, ACROSS_THE_PIT, FALLS } RiderState;

static bool crane_on;
static HookState hook;
static s16 hook_x, hook_y;              /* of the upper left corner of the hook's picture, which is two squares high */
static RiderState riders[RIDERS];
static u16 falls_for;                   /* frames */
static const Spot waits_at[RIDERS] = { { 21 * TILE, 47 * TILE }, { 22 * TILE, 47 * TILE } };

static int hangs_on_it(void)
{
    for (int n = 0; n < RIDERS; n++) {
        if (riders[n] == ON_THE_HOOK) {
            return n;
        }
    }
    return -1;
}

static void move_rider(unsigned n);

/* All stand where they are when he begins. */
static void begin_crane(bool anew)
{
    crane_on = true;
    belt_on = false;
    way_now = TO_THE_PIT;
    come = 0;
    hook = HOOK_FREE;
    hook_x = FIRST_PLACE;
    hook_y = HIGH;
    falls_for = 0;
    for (unsigned n = 0; n < RIDERS; n++) {
        if (anew || riders[n] != ACROSS_THE_PIT) {
            riders[n] = ON_THE_BELT;
        }
    }
    if (riders[0] == ACROSS_THE_PIT) {  /* the other need not wait for him */
        come = ways[way_now].apart * FINE;
    }
    for (unsigned n = 0; n < RIDERS; n++) {
        move_rider(n);
    }
}

/* Whoever is on the belt and under the hook. */
static bool takes_hold(void)
{
    for (unsigned n = 0; n < RIDERS; n++) {
        const Object *rider = &objects[rider_objects[n]];

        if (riders[n] == ON_THE_BELT && size_of(object_dots_x(rider) - hook_x) <= REACH
            && size_of(object_dots_y(rider) - HANGS_BELOW - hook_y) <= DOWN_SPEED + 3) {
            riders[n] = ON_THE_HOOK;
            return true;
        }
    }
    return false;
}

static void lower_hook(void)
{
    int carried = hangs_on_it();
    bool over_there = hook_x <= PLATFORM_EDGE;
    int lowest = over_there ? PLATFORM - HANGS_BELOW : LOWEST;

    hook_y += DOWN_SPEED;
    if (carried < 0 && takes_hold()) {
        FieldPlayEffect(0xBA);
        hook = HOOK_GOES_UP;
    } else if (hook_y >= lowest || (carried >= 0 && !over_there)) {
        if (carried >= 0 && over_there) {
            riders[carried] = SET_DOWN;
            FieldPlayEffect(0xBA);
        }
        hook = HOOK_GOES_UP;
    }
}

static void move_hook(void)
{
    enum { HUMS_EVERY = 16 };
    bool moved = false;

    if (hook == HOOK_GOES_DOWN) {
        lower_hook();
        return;
    }
    if (hook == HOOK_GOES_UP) {
        hook_y -= UP_SPEED;
        if (hook_y <= HIGH) {
            hook_y = HIGH;
            hook = HOOK_FREE;
        }
        return;
    }
    if ((buttons.held & BUTTON_LEFT) && hook_x > FARTHEST_LEFT) {
        hook_x -= ACROSS;
        moved = true;
    } else if ((buttons.held & BUTTON_RIGHT) && hook_x < FARTHEST_RIGHT) {
        hook_x += ACROSS;
        moved = true;
    }
    if (moved && field_frame_count % HUMS_EVERY == 0) {
        FieldPlayEffect(0xD8);
    }
    if (buttons.pressed & (BUTTON_A | BUTTON_DOWN)) {
        hook = HOOK_GOES_DOWN;
        FieldPlayEffect(0xDF);
    }
}

static int towards(int from, int to) { return from < to ? from + 1 : from > to ? from - 1 : from; }

static void move_rider(unsigned n)
{
    enum { DROP = 4 };
    Object *rider = &objects[rider_objects[n]];
    int x = object_dots_x(rider), y = object_dots_y(rider);

    switch (riders[n]) {
    case ON_THE_BELT:
        put_rider(n, &ways[way_now], come - (s32)n * ways[way_now].apart * FINE);
        if (come - (s32)n * ways[way_now].apart * FINE >= length_of_way(&ways[way_now]) * FINE) {
            riders[n] = FALLS;
            falls_for = 1;
            event_flag_set(ONE_FELL, true);
        }
        return;
    case ON_THE_HOOK:
        x = towards(x, hook_x);
        y = hook_y + HANGS_BELOW;
        break;
    case SET_DOWN:
        x = towards(x, waits_at[n].x);
        y = towards(y, waits_at[n].y);
        if (x == waits_at[n].x && y == waits_at[n].y) {
            riders[n] = ACROSS_THE_PIT;
        }
        break;
    case FALLS:
        y += DROP;
        rider->look.depth = DEPTH_BEHIND;
        ObjectFixedLayer(rider);
        break;
    case ACROSS_THE_PIT:
        x = waits_at[n].x;
        y = waits_at[n].y;
        break;
    }
    rider->x = x * FINE;
    rider->y = y * FINE;
}

/* False when it is over: both are across, or one is down in the pit. */
static bool crane_turn(void)
{
    enum { FALL_FRAMES = 9 };

    if (falls_for == 0) {
        move_hook();
        come += ways[way_now].speed;
    }
    for (unsigned n = 0; n < RIDERS; n++) {
        if (falls_for == 0 || riders[n] == FALLS) {
            move_rider(n);
        }
    }
    if (falls_for != 0 && ++falls_for > FALL_FRAMES) {
        for (unsigned n = 0; n < RIDERS; n++) {
            if (riders[n] != ACROSS_THE_PIT) {
                object_put(&objects[rider_objects[n]], (MapPlace){ 0 });
            }
        }
        return false;
    }
    return riders[0] != ACROSS_THE_PIT || riders[1] != ACROSS_THE_PIT || hook != HOOK_FREE;
}

/* The picture's own pieces of the hook and its cable, in the colours they have there. */
enum { HOOK_TILES = 512, HOOK_PALETTE = 5, SQUARE_TILES = 4, SQUARES = 3 };

void factory_place_hook(void)
{
    static const u16 pieces[SQUARES][SQUARE_TILES] = {
        { 510, 511, 510, 511 }, { 510, 511, 504, 505 }, { 506, 507, 508, 509 }
    };
    enum { MAP_COLOURS_OF_IT = 1, ALL = 16 };
    unsigned place = 0;

    if (!crane_on || map_number != NIGHT) {
        return;
    }
    for (unsigned square = 0; square < SQUARES; square++) {
        for (unsigned corner = 0; corner < SQUARE_TILES; corner++) {
            tiles_write(&field_sprite_tiles, HOOK_TILES + square * 2 + corner / 2 * 16 + corner % 2,
                        tile_at(&field_map_tiles, pieces[square][corner]), 1);
        }
    }
    for (unsigned n = 1; n < 16; n++) {
        picture.colours[128 + 16 * HOOK_PALETTE + n] = picture.colours[16 * MAP_COLOURS_OF_IT + n];
    }
    for (int y = hook_y + TILE; y > RAIL - TILE && place < ALL; y -= TILE) {
        unsigned square = y == hook_y + TILE ? 2 : y == hook_y ? 1 : 0;

        picture.sprites[place++] = (Sprite){
            .x = (s16)(hook_x - map_scroll_x(LAYER_1) + MIDDLE_LEFT + field_slide),
            .y = (s16)(y - TILE - map_scroll_y(LAYER_1) - 1 + field_slide_down),
            .tile = (u16)(HOOK_TILES + square * 2), .palette = HOOK_PALETTE, .priority = 3, .shown = true
        };
    }
}

/* ---- the orders ---- */

EventTurn factory_order(FactoryOrder order, u16 value, u32 length)
{
    switch (order) {
    case FACTORY_BELT_STARTS:
        belt_on = belt_waits = true;
        crane_on = false;
        way_now = (u8)value;
        come = (value >> 8) * TILE * FINE;
        put_riders();
        break;
    case FACTORY_BELT_STOPS:
        belt_on = crane_on = false;
        break;
    case FACTORY_BELT_WAITS:
        belt_waits = value != 0;
        break;
    case FACTORY_CRANE_STANDS:
        begin_crane(value != 0);
        break;
    case FACTORY_CRANE:
        if (crane_turn()) {
            return EVENT_TURN_OVER;
        }
        break;
    }
    return EventNextCommand(length);
}
