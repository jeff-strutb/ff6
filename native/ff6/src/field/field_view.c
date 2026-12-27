/* field_view.c: what the picture shows of a map round what the original showed of it.
 *
 * The original showed 240 columns and 208 lines of the map, with black about them. Here the whole picture shows the
 * map, whatever its shape, all of it that there is: whoever walks there or not, and whether the party or a script moves
 * the picture. So nothing comes or goes at the edges but by scrolling. Black is only what lies past the edge of a map
 * that has one, and where a map without edges would be seen a second time. Beside some small maps there is more
 * (map_sides.c), and the rooms next door are left dark (map_rooms.c).
 *
 * Near the edge of a map that has one, the picture stops there, while the game's own screen goes on inside it. So it
 * does at the two ends of a map without edges, which goes round there.
 *
 * All this holds across and down alike, so it is worked out for one way at a time.
 */
#include "field/field_events.h"
#include "field/field_frame.h"
#include "field/field_map.h"
#include "field/field_objects.h"

enum { TILE = 16 };
typedef enum { ACROSS, DOWN, WAYS } Way;

s16 field_slide, field_slide_down;
PictureCut field_cut;

/* ---- the picture and the map, one way ---- */

/* The columns or the lines of the picture that there are, and those of them that the original showed. */
typedef struct Reach { int first, last, own_first, own_last; } Reach;

static Reach reach(Way way)
{
    if (way == ACROSS) {
        return (Reach){ -view.margin, SCREEN_WIDTH - 1 + view.margin, MIDDLE_LEFT, MIDDLE_RIGHT };
    }
    return (Reach){
        -view.margin_rows, SCREEN_LINES - 1 + view.margin_rows, MAP_FIRST_LINE, MAP_FIRST_LINE + MAP_LINES - 1
    };
}

/* The dot of a layer in the first column or on the first line that the original showed. */
static int own_dot(Way way, unsigned layer)
{
    return way == ACROSS ? map_scroll_x(layer) : map_scroll_y(layer) + 1 + MAP_FIRST_LINE;
}

/* The dots after which a layer goes round. */
static int size_round(Way way, unsigned layer)
{
    return ((way == ACROSS ? map_last_column(layer) : map_last_row(layer)) + 1) * TILE;
}

/* The dots of layer 1, from the first to the one after the last, that the original's screen can show of a map with
   edges. False if it has none this way. */
static bool find_edges(Way way, int *first, int *end)
{
    static const struct { int first_tile, screen_tiles, more; } screens[WAYS] = { { 1, 15, 1 }, { 0, 14, 0 } };
    int tiles = way == ACROSS ? map_properties.edges.x : map_properties.edges.y;

    if (tiles == 0) {
        return false;
    }
    *first = screens[way].first_tile * TILE;
    *end = ((tiles < screens[way].screen_tiles ? screens[way].screen_tiles : tiles) + screens[way].more) * TILE;
    return true;
}

/* ---- where the picture stands on the map ---- */

/* The slide near one end of a map without edges, by the dots between that end and what the original shows: the picture
   stops at the end. Once the original's own screen goes over the end, the slide goes back, a dot for a dot. */
static int slide_near_end(int dots, int room)
{
    int past = dots < 0 ? -dots : dots;

    return past < room ? room - past : 0;
}

/* A layer without edges goes round, but its two ends seldom fit together. */
static int find_slide_round(Way way, unsigned layer)
{
    Reach seen = reach(way);
    int size = size_round(way, layer);
    int room_before = seen.own_first - seen.first, room_after = seen.last - seen.own_last;
    int before, after;

    if (size < seen.last - seen.first + 1) {
        return 0;
    }
    before = own_dot(way, layer) % size;
    before += before < 0 ? size : 0;
    after = size - (seen.own_last - seen.own_first + 1) - before;
    before -= before > size - room_before ? size : 0;
    return slide_near_end(after, room_after) - slide_near_end(before, room_before);
}

/* How far the game's own screen stands from its place in the picture, so that the picture ends where the map does. A
   map smaller than the picture stands in the middle of it. What the original shows never leaves the picture.
   Where a scenario is chosen there is only the dark, and who was chosen slides to the middle: no edge holds that up. */
static int find_slide(Way way)
{
    enum { SCENARIOS = 9, STORIES = 434 };      /* the second in tools/convert/story_choice.py */
    Reach seen = reach(way);
    int size = seen.last - seen.first + 1;
    int here = own_dot(way, LAYER_1) - (seen.own_first - seen.first);
    int first, end, wanted, slide;

    if (map_number == SCENARIOS || map_number == STORIES) {
        return 0;
    }
    if (!find_edges(way, &first, &end)) {
        return find_slide_round(way, LAYER_1);
    }
    if (size >= end - first) {
        wanted = first - (size - (end - first)) / 2;
    } else if (here < first) {
        wanted = first;
    } else {
        wanted = here > end - size ? end - size : here;
    }
    slide = here - wanted;
    if (slide < seen.first - seen.own_first) {
        return seen.first - seen.own_first;
    }
    return slide > seen.last - seen.own_last ? seen.last - seen.own_last : slide;
}

/* The columns or lines that show the map. */
static void find_cut(Way way, int slide, s16 *cut_first, s16 *cut_last)
{
    Reach seen = reach(way);
    int own_first = seen.own_first + slide, own_last = seen.own_last + slide;
    int corner = own_dot(way, LAYER_1) - own_first;                     /* the dot in column or on line 0 */
    int from, to, first, end;

    if (way == ACROSS && map_has_sides()) {     /* there is something to see beside it */
        from = seen.first;
        to = seen.last;
    } else if (find_edges(way, &first, &end)) {
        from = first - corner;
        to = end - 1 - corner;
    } else {
        int size = size_round(way, LAYER_1);

        from = (own_first + own_last + 1) / 2 - size / 2;
        to = from + size - 1;
        if (size > seen.last - seen.first) {            /* nothing of it is there twice */
            from = seen.first;
            to = seen.last;
        }
    }
    /* what the original shows is shown whatever it is */
    from = from > own_first ? own_first : from;
    to = to < own_last ? own_last : to;
    *cut_first = (s16)(from < seen.first ? seen.first : from);
    *cut_last = (s16)(to > seen.last ? seen.last : to);
}

/*
 * After the frame's scrolling and before anything is placed on the screen by it.
 */
void field_view_frame(void)
{
    castle_dive_frame();
    map_sides_frame(own_dot(ACROSS, LAYER_1));
    map_rooms_frame();
    field_slide = (s16)find_slide(ACROSS);
    field_slide_down = (s16)find_slide(DOWN);
    find_cut(ACROSS, field_slide, &field_cut.left, &field_cut.right);
    find_cut(DOWN, field_slide_down, &field_cut.top, &field_cut.foot);
}

/* A layer that goes as fast as the first keeps its place on it. One that goes at a speed of its own, as a far backdrop,
   has ends of its own to stop at; but not one that drifts by itself, as clouds do: that is made to go round. */
static s16 layer_slide(Way way, unsigned layer)
{
    enum { AS_FAST = 16 };
    const LayerMovement *movement;

    if (layer == LAYER_1 || (way == ACROSS ? map_layers[layer].share_x : map_layers[layer].share_y) == AS_FAST) {
        return way == ACROSS ? field_slide : field_slide_down;
    }
    if (way == ACROSS && map_distance_goes_on(layer)) {
        return 0;
    }
    movement = &layer_movements[map_properties.movement][layer - LAYER_2];
    if ((way == ACROSS ? movement->pan_x : movement->pan_y) != 0) {
        return 0;
    }
    return (s16)find_slide_round(way, layer);
}

s16 field_layer_slide(unsigned layer)
{
    return layer_slide(ACROSS, layer);
}

s16 field_layer_slide_down(unsigned layer)
{
    return layer_slide(DOWN, layer);
}

/* ---- who is seen ---- */

/* Whether something so many dots wide and high can be seen at a place of the picture. */
bool field_view_shows(int column, int line, int width, int height)
{
    enum { NEAR = 8 };                  /* a sprite that hangs over its place */
    Reach across = reach(ACROSS), down = reach(DOWN);

    return column + width > across.first - NEAR && column <= across.last + NEAR
           && line + height > down.first - NEAR && line <= down.last + NEAR;
}

/* A script that puts somebody beside the original's screen has them wait out of sight until they come in. So does who
   is in a room next door that is hidden (map_rooms.c). */
bool field_view_waits_outside(const Object *object)
{
    enum { WIDTH = 16, HEIGHT = 32 };
    int column = object_dots_x(object) - map_scroll_x(LAYER_1) + MIDDLE_LEFT;
    int foot = object_dots_y(object) - map_scroll_y(LAYER_1) + TILE;
    Reach across = reach(ACROSS), down = reach(DOWN);

    if ((!object->placed_by_script || !event_running()) && !map_rooms_hide(object)) {
        return false;
    }
    return column + WIDTH <= across.own_first || column > across.own_last || foot <= down.own_first
           || foot - HEIGHT > down.own_last;
}
