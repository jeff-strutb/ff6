/* field_view.c: what a wide picture shows of a map beside the original's screen.
 *
 * The columns at the sides show the map as far as the original's own screen could ever have shown it with the party
 * somewhere it can walk to from here. What lies further off was never meant to be seen from here, as other rooms that
 * share the map, and stays black. So do the places past a map's edge.
 *
 * Near the edge of a map that has one, the picture stops there, while the game's own screen goes on inside it.
 */
#include <string.h>

#include "field/field_events.h"
#include "field/field_frame.h"
#include "field/field_map.h"
#include "field/field_objects.h"

enum { TILE = 16, VIEW_ROWS = LAYOUT_ROWS, VIEW_COLUMNS = 128 };

/* The tiles that the original's screen shows round the one in its middle. */
enum { SEEN_LEFT = 7, SEEN_RIGHT = 7, SEEN_ABOVE = 7, SEEN_BELOW = 6 };

s16 field_slide;
PictureCut field_cuts[SCREEN_LINES];

static bool stale = true;               /* the two below are to be worked out anew */
static bool reached[VIEW_ROWS][VIEW_COLUMNS];   /* the party can walk there */
static bool seen[VIEW_ROWS][VIEW_COLUMNS];      /* the original's screen can show it */

void field_view_forget(void)
{
    stale = true;
}

/* ---- where the party can walk ---- */

static u8 last_row(void)
{
    return layer1_mask_y < VIEW_ROWS ? layer1_mask_y : VIEW_ROWS - 1;
}

static u8 last_column(void)
{
    return layer1_mask_x < VIEW_COLUMNS ? layer1_mask_x : VIEW_COLUMNS - 1;
}

static u8 kind_at(MapPlace place)
{
    return layer_layouts[LAYER_1][place.y][place.x];
}

static bool can_stand(MapPlace place)
{
    return (tile_floors[kind_at(place)] & FLOOR_BITS) != FLOOR_BITS;
}

static MapPlace on_map(int x, int y)
{
    return (MapPlace){ .x = (u8)(x & last_column()), .y = (u8)(y & last_row()) };
}

/* Every tile that leads on from one to the next, whatever floor it is on and whoever stands there. */
static void walk_from(MapPlace start)
{
    static const struct { s8 x, y; u8 exit; } ways[] = {
        { 0, -1, EXIT_UP }, { 1, 0, EXIT_RIGHT }, { 0, 1, EXIT_DOWN }, { -1, 0, EXIT_LEFT }
    };
    static MapPlace open[VIEW_ROWS * VIEW_COLUMNS];
    unsigned count = 0;

    if (reached[start.y][start.x]) {
        return;
    }
    reached[start.y][start.x] = true;
    open[count++] = start;
    while (count != 0) {
        MapPlace at = open[--count];
        u8 kind = kind_at(at);
        bool slope = (tile_floors[kind] & FLOOR_SLOPE) != 0 && can_stand(at);

        for (unsigned i = 0; i < COUNT(ways); i++) {
            MapPlace next = on_map(at.x + ways[i].x, at.y + ways[i].y);

            if ((tile_exit_bits[kind] & ways[i].exit) && !reached[next.y][next.x] && can_stand(next)) {
                reached[next.y][next.x] = true;
                open[count++] = next;
            }
        }
        for (int corner = 0; slope && corner < 4; corner++) {
            MapPlace next = on_map(at.x + (corner & 1 ? 1 : -1), at.y + (corner & 2 ? 1 : -1));

            if (!reached[next.y][next.x] && can_stand(next) && (tile_floors[kind_at(next)] & FLOOR_SLOPE)) {
                reached[next.y][next.x] = true;
                open[count++] = next;
            }
        }
    }
}

/* ---- what the original's screen shows from there ---- */

static u8 held(u8 place, u8 least, u8 most)
{
    return place <= least ? least : place > most ? most : place;
}

/* The middle of the screen while the party is on a tile. */
static MapPlace camera_for(MapPlace party)
{
    return on_map(held(party.x, camera_limits.left, camera_limits.right),
                  held(party.y, camera_limits.top, camera_limits.bottom));
}

static void note_seen(void)
{
    static bool middles[VIEW_ROWS][VIEW_COLUMNS], rows[VIEW_ROWS][VIEW_COLUMNS];

    memset(middles, 0, sizeof middles);
    memset(rows, 0, sizeof rows);
    memset(seen, 0, sizeof seen);
    for (int y = 0; y <= last_row(); y++) {
        for (int x = 0; x <= last_column(); x++) {
            if (reached[y][x]) {
                MapPlace middle = camera_for(on_map(x, y));

                middles[middle.y][middle.x] = true;
            }
        }
    }
    for (int y = 0; y <= last_row(); y++) {
        for (int x = 0; x <= last_column(); x++) {
            for (int across = -SEEN_LEFT; middles[y][x] && across <= SEEN_RIGHT; across++) {
                rows[y][(x + across) & last_column()] = true;
            }
        }
    }
    for (int y = 0; y <= last_row(); y++) {
        for (int x = 0; x <= last_column(); x++) {
            for (int down = -SEEN_ABOVE; rows[y][x] && down <= SEEN_BELOW; down++) {
                seen[(y + down) & last_row()][x] = true;
            }
        }
    }
}

/* The leader's place; and while an event holds the camera somewhere else, where that looks as well. */
static void look_round(void)
{
    MapPlace party = on_map(leader_tile.x, leader_tile.y);
    MapPlace middle = on_map(map_layers[LAYER_1].middle.x, map_layers[LAYER_1].middle.y);
    bool by_camera = camera_held && can_stand(middle);

    if (!stale && reached[party.y][party.x] && (!by_camera || reached[middle.y][middle.x])) {
        return;
    }
    stale = false;
    memset(reached, 0, sizeof reached);
    walk_from(party);
    if (by_camera) {
        walk_from(middle);
    }
    note_seen();
}

/* ---- where the picture stands on the map ---- */

/* The columns of the picture that are used: all of a wide one; of the original's, all but 8 at each side. */
static int first_used(void)
{
    return view.margin != 0 ? -view.margin : MIDDLE_LEFT;
}

static int last_used(void)
{
    return view.margin != 0 ? SCREEN_WIDTH - 1 + view.margin : MIDDLE_RIGHT;
}

/* The dots of layer 1, from the first to the one after the last, that the original's screen can show of a map with
   edges. False if it has none at its sides. */
static bool find_edges(int *first, int *end)
{
    enum { SCREEN_TILES = 15 };
    int tiles = map_properties.edges.x;

    if (tiles == 0) {
        return false;
    }
    *first = TILE;
    *end = TILE + (tiles < SCREEN_TILES ? SCREEN_TILES : tiles) * TILE;
    return true;
}

/* How far the game's own screen stands from the picture's middle, so that the picture ends where the map does. A map
   smaller than the picture stands in the middle of it. The game's own screen never leaves the picture. */
static s16 find_slide(void)
{
    int most = first_used() < 0 ? view.margin : 0;
    int width = last_used() - first_used() + 1;
    int here = map_scroll_x(LAYER_1) - MIDDLE_LEFT + first_used();
    int first, end, wanted, slide;

    if (most == 0 || !find_edges(&first, &end)) {
        return 0;
    }
    if (width >= end - first) {
        wanted = first - (width - (end - first)) / 2;
    } else if (here < first) {
        wanted = first;
    } else {
        wanted = here > end - width ? end - width : here;
    }
    slide = here - wanted;
    return (s16)(slide < -most ? -most : slide > most ? most : slide);
}

/* The last tile that can be shown from the screen's edge outwards, on one row; `step` is -1 to the left, 1 to the
   right. No tile comes twice. */
static int last_tile_seen(int from, int step, int middle, int row)
{
    int half = (last_column() + 1) / 2;
    int tile = from;

    while (step < 0 ? tile > middle - half : tile < middle + half - 1) {
        if (!seen[row][(tile + step) & last_column()]) {
            break;
        }
        tile += step;
    }
    return tile;
}

static void cut_line(unsigned line)
{
    int corner = map_scroll_x(LAYER_1) - MIDDLE_LEFT - field_slide;     /* the dot in column 0 */
    int middle_first = MIDDLE_LEFT + field_slide, middle_last = MIDDLE_RIGHT + field_slide;
    int middle = (corner + field_slide + SCREEN_WIDTH / 2) >> 4;
    int row = ((map_scroll_y(LAYER_1) + (int)line + 1) >> 4) & last_row();
    int left = last_tile_seen((corner + middle_first) >> 4, -1, middle, row) * TILE - corner;
    int right = last_tile_seen((corner + middle_last) >> 4, 1, middle, row) * TILE + TILE - 1 - corner;

    /* what the original shows is shown whatever it is */
    left = left > middle_first ? middle_first : left;
    right = right < middle_last ? middle_last : right;
    field_cuts[line] = (PictureCut){
        .left = (s16)(left < first_used() ? first_used() : left),
        .right = (s16)(right > last_used() ? last_used() : right)
    };
}

/*
 * After the frame's scrolling and before anything is placed on the screen by it.
 */
void field_view_frame(void)
{
    if (view.margin == 0) {
        field_slide = 0;
        for (unsigned line = 0; line < SCREEN_LINES; line++) {
            field_cuts[line] = (PictureCut){ MIDDLE_LEFT, MIDDLE_RIGHT };
        }
        return;
    }
    look_round();
    field_slide = find_slide();
    for (unsigned line = 0; line < SCREEN_LINES; line++) {
        cut_line(line);
    }
}

/* A layer that goes slower than the first when the screen moves takes the same share of the slide. */
s16 field_layer_slide(unsigned layer)
{
    return layer == LAYER_1 ? field_slide : (s16)(field_slide * map_layers[layer].share_x / 16);
}

/* Whether something so many dots wide can be seen at a column of the picture. */
bool field_view_shows(int column, int width)
{
    enum { NEAR = 8 };                  /* a sprite that hangs over its place */

    return column + width > first_used() - NEAR && column <= last_used() + NEAR;
}

/* A script that puts somebody beside the original's screen has them wait out of sight until they come in. */
bool field_view_waits_outside(const Object *object)
{
    enum { WIDTH = 16 };
    int column = object_dots_x(object) - map_scroll_x(LAYER_1) + MIDDLE_LEFT;

    return object->placed_by_script && event_running() && (column + WIDTH <= MIDDLE_LEFT || column > MIDDLE_RIGHT);
}
