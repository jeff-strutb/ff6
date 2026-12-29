/* field_watch.c: people of a map who look about them and who can be overheard, for the scenes that are played as Kefka
 * (tools/convert/kefka_chapter.py).
 *
 * An event script says who watches, how far he sees and hears, and what happens then. He sees the leader who stands in
 * front of him, unless a wall is between them. A leader he does not see, but who has come close, overhears him; a wall
 * is no hindrance to that. Whoever has seen the leader takes no more notice of him until he has gone away.
 */
#include <string.h>

#include "data/field_events_tables.h"
#include "field/field_events.h"
#include "field/field_frame.h"
#include "field/field_map.h"
#include "field/field_objects.h"
#include "field/field_watch.h"

typedef struct Watcher {
    u8 object;                          /* 0: nobody */
    u8 sight, hearing;                  /* in tiles; 0: he sees nothing, or is not to be overheard */
    bool has_noticed;                   /* the leader, who has not gone away since */
    u32 when_seen, when_heard;          /* scripts */
} Watcher;
enum { WATCHERS = 8 };

static Watcher watchers[WATCHERS];
static u32 menu_script;                 /* what the menu button starts in the menu's place; NO_SCRIPT: nothing */

void field_watchers_forget(void)
{
    memset(watchers, 0, sizeof watchers);
}

void field_watch_reset(void)
{
    field_watchers_forget();
    menu_script = NO_SCRIPT;
}

static int size_of(int way)
{
    return way < 0 ? -way : way;
}

/* The tiles from one to another across and down, by the longer way. */
static int tiles_between(int across, int down)
{
    return size_of(across) > size_of(down) ? size_of(across) : size_of(down);
}

/* Whether a wall stands on the straight line from a tile to the leader's. */
static bool wall_between(MapPlace from, int across, int down)
{
    int steps = tiles_between(across, down);

    for (int step = 1; step < steps; step++) {
        int half_x = across < 0 ? -steps / 2 : steps / 2, half_y = down < 0 ? -steps / 2 : steps / 2;
        u8 column = (u8)(from.x + (across * step + half_x) / steps) & layer1_mask_x;
        u8 row = (u8)(from.y + (down * step + half_y) / steps) & layer1_mask_y;

        if ((tile_floors[layer_layouts[LAYER_1][row][column]] & FLOOR_BITS) == FLOOR_BITS) {
            return true;
        }
    }
    return false;
}

/* What is in front of him is seen: the further off, the more to the sides as well. */
static bool sees(const Watcher *watcher, const Object *object, int across, int down)
{
    TileStep ahead = direction_steps[DIRECTION_UP + object->facing];
    int forward = across * ahead.x + down * ahead.y;
    int aside = size_of(across * ahead.y) + size_of(down * ahead.x);

    return forward > 0 && forward <= watcher->sight && aside <= (forward + 1) / 2
        && !wall_between(object->tile, across, down);
}

/* The leader stands still for the script, as for one that begins on a tile. */
static void start_for_leader(u32 script)
{
    Object *leader = leader_object();

    leader->speed_x = 0;
    leader->speed_y = 0;
    leader->direction = DIRECTION_NONE;
    event_start(script);
    leader->movement_kept = leader->movement;
    leader->movement = (ObjectMovement){ .mover = MOVED_BY_EVENT };
    ScrollFollowObject(leader);
    MapNameCloseWindow();
}

/* The map is running, no event is, and the leader, moved by the player, stands square on a tile. */
static bool leader_is_free(void)
{
    const Object *leader = leader_object();

    return !map_wanted && !field_menu_wanted && object_on_whole_tile(leader) && !event_running()
        && leader->movement.mover == MOVED_BY_PLAYER && touch_state == TOUCH_NONE;
}

bool field_watch_start(u32 script)
{
    if (!leader_is_free()) {
        return false;
    }
    start_for_leader(script);
    return true;
}

/* One watcher's turn. True if he has started a script. */
static bool take_notice(Watcher *watcher)
{
    enum { GONE_AWAY = 1 };             /* tiles further than he sees */
    const Object *object = &objects[watcher->object];
    int across, down, away;

    if (watcher->object == 0 || !object->state.shown) {
        return false;
    }
    across = leader_tile.x - object->tile.x;
    down = leader_tile.y - object->tile.y;
    away = tiles_between(across, down);
    if (watcher->has_noticed) {
        watcher->has_noticed = away <= watcher->sight + GONE_AWAY;
        return false;
    }
    if (watcher->when_seen != NO_SCRIPT && sees(watcher, object, across, down)) {
        watcher->has_noticed = true;
        start_for_leader(watcher->when_seen);
        return true;
    }
    if (watcher->when_heard != NO_SCRIPT && away <= watcher->hearing) {
        start_for_leader(watcher->when_heard);
        return true;
    }
    return false;
}

void field_watchers_look(void)
{
    if (!leader_is_free()) {
        return;
    }
    for (unsigned n = 0; n < WATCHERS; n++) {
        if (take_notice(&watchers[n])) {
            return;
        }
    }
}

bool field_menu_script_start(void)
{
    if (menu_script == NO_SCRIPT || !leader_is_free()) {
        return false;
    }
    start_for_leader(menu_script);
    return true;
}

/* The one that an object has already, or else a free one; NULL if there is none. */
static Watcher *watcher_for(u8 object)
{
    Watcher *found = NULL;

    for (unsigned n = 0; n < WATCHERS; n++) {
        if (watchers[n].object == object) {
            return &watchers[n];
        }
        if (watchers[n].object == 0 && found == NULL) {
            found = &watchers[n];
        }
    }
    return found;
}

/* Event command 0xEC: somebody of the map watches from now on. The operands are his number, how many tiles he sees,
   from how many he is overheard, and the scripts for the one and for the other. */
EventTurn EventWatch(const u8 *operand)
{
    enum { COMMAND_LENGTH = 10 };
    Watcher *watcher = watcher_for(operand[0]);

    if (watcher != NULL) {
        *watcher = (Watcher){
            .object = operand[0], .sight = operand[1], .hearing = operand[2],
            .has_noticed = watcher->object == operand[0] && watcher->has_noticed,
            .when_seen = script_place(operand + 3), .when_heard = script_place(operand + 6)
        };
    }
    return EventNextCommand(COMMAND_LENGTH);
}

/* Event command 0xED: he does so no longer. */
EventTurn EventWatchEnd(const u8 *operand)
{
    Watcher *watcher = watcher_for(operand[0]);

    if (watcher != NULL) {
        *watcher = (Watcher){ 0 };
    }
    return EventNextCommand(2);
}

/* Event command 0xEE: the script that the menu button starts from now on, or NO_SCRIPT. */
EventTurn EventMenuScript(const u8 *operand)
{
    menu_script = script_place(operand);
    return EventNextCommand(4);
}
