/* Shapes of light on the field's screen: the lamp round the party, the beam over an object, and the two searchlights.
   Each is a left and a right edge on every line of the map (light_edges), which the frame work shows. */
#include <stdlib.h>
#include <string.h>

#include "data/field_frame_tables.h"
#include "field/field_events.h"
#include "field/field_frame.h"
#include "field/field_map.h"
#include "field/field_objects.h"

/* What a place on the screen is to an object's place less the scroll. */
enum { OBJECT_MIDDLE_X = 16 };

Lamp field_lamp;

static u16 light_angle;                 /* turns the beam, or swings the searchlights */
static u16 searchlight_places[2];       /* of each in its sweep, 8.8 */

/* As at power on: no lamp, and the beam and the searchlights at the beginning of their turn. */
void field_lights_forget(void)
{
    field_lamp = (Lamp){ 0 };
    light_angle = 0;
    memset(searchlight_places, 0, sizeof searchlight_places);
}

/* ---- drawing on the lines of the map ---- */

/* Light on a line from one column to another. */
static void light_line(int line, int left, int right)
{
    if (line >= LINES_FIRST && line <= LINES_LAST) {
        light_edges[line] = (LightEdge){ .left = (s16)left, .right = (s16)right };
    }
}

/*
 * @routine C0:068D FieldLightClear
 * @routine C0:0B6E FieldLightEmptyLines
 * WHAT IT DOES: Takes the light away: every line is dark. Every drawing begins with this.
 */
void FieldLightClear(void)
{
    for (int line = LINES_FIRST; line <= LINES_LAST; line++) {
        light_edges[line] = (LightEdge){ .left = 1, .right = 0 };
    }
}

/* Where an object is on the screen, which may be outside the picture: its middle across, its foot down. */
static int screen_x(const Object *object)
{
    return (s16)(object_dots_x(object) - map_scroll_x(LAYER_1)) + OBJECT_MIDDLE_X;
}

static int screen_y(const Object *object)
{
    return (s16)(object_dots_y(object) - map_scroll_y(LAYER_1));
}

/*
 * @routine C0:063C FieldLightWindows
 * WHAT IT DOES: Sets which layers the light cuts, as the map says, while one of the lights is on. Otherwise only the
 * picture's edges at each side are cut off.
 */
void FieldLightWindows(void)
{
    enum { EDGES = NSHVC_WIN1 | NSHVC_WIN1_INVERT, OUTSIDE_LIGHT = NSHVC_WIN2 | NSHVC_WIN2_INVERT };
    static const LightWindows plain = {
        .use = {
            [LAYER_1] = EDGES, [LAYER_2] = EDGES, [LAYER_3] = EDGES, [LAYER_SPRITES] = EDGES,
            [LAYER_BACKDROP] = EDGES | OUTSIDE_LIGHT
        }
    };
    bool light = field_lamp.on || field_lamp.half_radius != 0 || beam_on || map_properties.searchlights;
    const LightWindows *windows = light ? &light_windows[map_properties.light_windows] : &plain;

    memcpy(picture.window_use, windows->use, sizeof picture.window_use);
}

/* ---- the lamp ---- */

enum { LAMP_RADIUS_MOST = 62 };

/* Half the lamp's width on each line, by its distance from the middle. Small steps round the circle: the width goes
   down from the radius, the distance up from 0, and each moves by the other over the radius. */
static void lamp_half_widths(u8 radius, u8 *half_widths)
{
    unsigned part = 256u / radius;      /* one over the radius, 0.8 */
    s32 width = radius * 256 + 128;     /* 8.8, and so is the distance */
    unsigned distance = 0;

    for (;;) {
        width -= (s32)(part * (distance >> 8));
        if (width < 0) {
            break;
        }
        half_widths[distance >> 8] = (u8)(width >> 8);
        distance += part * (unsigned)(width >> 8);
    }
}

/*
 * @routine C0:06AF FieldLampFrame
 * WHAT IT DOES: Draws the round light the party carries in the dark, and lets it grow or shrink by two dots a frame.
 * When it has shrunk to nothing the lamp is off.
 */
void FieldLampFrame(void)
{
    enum { ABOVE_FOOT = 9 };
    const Object *leader = leader_object();
    u8 half_widths[LAMP_RADIUS_MOST + 2] = { 0 };
    u8 wanted = (u8)(field_lamp.half_radius * 2);
    int middle_x, middle_line;
    u8 radius;

    if (!field_lamp.on) {
        return;
    }
    if (field_lamp.radius < wanted) {
        field_lamp.radius += 2;
    } else if (field_lamp.radius > wanted) {
        field_lamp.radius -= 2;
    }
    radius = field_lamp.radius;
    if (radius == 0) {
        FieldLightClear();
        field_lamp.on = false;
        field_lamp.half_radius = 0;
        return;
    }

    middle_x = screen_x(leader);
    middle_line = screen_y(leader) - ABOVE_FOOT;
    lamp_half_widths(radius, half_widths);

    FieldLightClear();
    for (int distance = 1 - radius; distance < radius; distance++) {
        int half_width = half_widths[abs(distance)];

        light_line(middle_line + distance, middle_x - half_width, middle_x + half_width);
    }
}

/* ---- the beam ---- */

typedef struct Corner { int x, y; } Corner;

/* A point on a circle `size` across: from half a size before its middle to half behind. */
static int circle_point(u8 size, u8 angle)
{
    return (sine_table[angle] + 128) * size / 256 - size / 2;
}

/*
 * @routine C0:07E2 FieldBeamSine
 * WHAT IT DOES: How far down from the middle a point going round a circle is; the angle has 256 to a turn.
 */
static int FieldBeamSine(u8 size, u8 angle)
{
    return circle_point(size, angle);
}

/*
 * @routine C0:0801 FieldBeamCosine
 * WHAT IT DOES: How far right of the middle a point going round a circle is.
 */
static int FieldBeamCosine(u8 size, u8 angle)
{
    enum { QUARTER_TURN = 64 };

    return circle_point(size, (u8)(angle + QUARTER_TURN));
}

static void swap_corners(Corner *a, Corner *b)
{
    Corner kept = *a;

    *a = *b;
    *b = kept;
}

static void upper_first(Corner *a, Corner *b)
{
    if (a->y >= b->y) {
        swap_corners(a, b);
    }
}

static void left_first(Corner *a, Corner *b)
{
    if (a->x >= b->x) {
        swap_corners(a, b);
    }
}

/*
 * @routine C0:0B7F FieldBeamSlope
 * WHAT IT DOES: How far a side of the beam moves from one line to the next, in 1/256 dots, to the left below 0.
 */
static int FieldBeamSlope(Corner from, Corner to)
{
    int lines = to.y - from.y;

    return lines == 0 ? 0 : (to.x - from.x) * 256 / lines;
}

/* Lines down to `end`, both edges moving by their slopes; they are in 1/256 dots. */
static void draw_sides(int from, int end, s32 *left, s32 *right, int left_slope, int right_slope)
{
    for (int line = from; line < end; line++) {
        *left += left_slope;
        *right += right_slope;
        light_line(line, *left >> 8, *right >> 8);
    }
}

/*
 * @routine C0:0823 FieldBeamFrame
 * WHAT IT DOES: Draws a three cornered beam of light over an object, whose foot turns round it.
 * HOW: One corner is 48 lines above the object, the other two are on a flat circle round it, an eighth of a turn to
 * either side of the angle. The angle goes on by a little each frame and by a quarter turn as well, so that the beam
 * looks like several. The shape is drawn from the top corner down between a left and a right edge; where the middle
 * corner is, the edge it is on takes on the slope of the third side. A level top or foot has no such place.
 */
void FieldBeamFrame(void)
{
    enum { ANGLE_STEP = 0x40, QUARTERS = 0xC0, ABOVE = 48, EIGHTH_TURN = 32, CIRCLE_HIGH = 32, CIRCLE_WIDE = 64 };
    const Object *object = &objects[beam_object];
    Corner corners[3];
    Corner *top = &corners[0], *left = &corners[1], *right = &corners[2];
    int middle_x, middle_y;
    s32 left_edge, right_edge;
    u8 angle;
    int left_slope, right_slope;

    if (!beam_on) {
        return;
    }
    middle_x = screen_x(object);
    middle_y = screen_y(object);
    light_angle += ANGLE_STEP;
    angle = (u8)((light_angle >> 8) * 2 + (light_angle & QUARTERS));

    corners[0] = (Corner){ middle_x, middle_y - ABOVE };
    for (unsigned foot = 1; foot <= 2; foot++) {
        u8 at = (u8)(foot == 1 ? angle - EIGHTH_TURN : angle + EIGHTH_TURN);

        corners[foot] = (Corner){
            .x = middle_x + FieldBeamCosine(CIRCLE_WIDE, at), .y = middle_y + FieldBeamSine(CIRCLE_HIGH, at)
        };
    }
    upper_first(&corners[0], &corners[1]);
    upper_first(&corners[1], &corners[2]);
    upper_first(&corners[0], &corners[1]);

    FieldLightClear();
    if (corners[0].y == corners[1].y) {         /* a level top */
        left_first(&corners[0], &corners[1]);
        left_edge = corners[0].x * 256;
        right_edge = corners[1].x * 256;
        draw_sides(corners[0].y, corners[2].y, &left_edge, &right_edge, FieldBeamSlope(corners[0], corners[2]),
                   FieldBeamSlope(corners[1], corners[2]));
        return;
    }

    left_first(left, right);
    left_slope = FieldBeamSlope(*top, *left);
    right_slope = FieldBeamSlope(*top, *right);
    if (left->y != right->y && left_slope >= right_slope) {     /* both lean the same way, the lower one less */
        int kept = left_slope;

        swap_corners(left, right);
        left_slope = right_slope;
        right_slope = kept;
    }
    left_edge = top->x * 256;
    right_edge = left_edge;
    if (left->y <= right->y) {
        draw_sides(top->y, left->y, &left_edge, &right_edge, left_slope, right_slope);
        draw_sides(left->y, right->y, &left_edge, &right_edge, FieldBeamSlope(*left, *right), right_slope);
    } else {
        draw_sides(top->y, right->y, &left_edge, &right_edge, left_slope, right_slope);
        draw_sides(right->y, left->y, &left_edge, &right_edge, left_slope, FieldBeamSlope(*right, *left));
    }
}

/* ---- the searchlights ---- */

/* An edge that has reached the screen's side stays there. */
static s32 move_edge(s32 edge, s32 slope)
{
    s32 left_side = (picture_first_column() - field_slide) * 256;
    s32 right_side = (picture_last_column() - field_slide) * 256 + 255;
    s32 moved = edge + slope;

    return moved < left_side ? left_side : moved > right_side ? right_side : moved;
}

/*
 * @routine C0:0BBD FieldSearchlightFrame
 * WHAT IT DOES: Draws the two searchlights that sweep a map from the top of the picture.
 * HOW: By turns, one light a frame, so that both seem to shine. Each has a place of its own at the top, which goes to
 * and fro at its own speed, and the direction swings with the frames. A light is 12 dots wide at the top and grows
 * wider by 48/256 of a dot for every second line, on which alone its edges move.
 */
void FieldSearchlightFrame(void)
{
    static const struct { u8 speed, sweep_from, at_left, swing_from; } lights[2] = {
        { .speed = 50, .sweep_from = 0, .at_left = 0, .swing_from = 0 },
        { .speed = 30, .sweep_from = 64, .at_left = 112, .swing_from = 64 }
    };
    enum { WIDTH_AT_TOP = 12 * 256, HALF_SPREAD = 24 };
    int first_line = picture_first_line() - MAP_FIRST_LINE - field_slide_down;
    int last_line = picture_last_line() - MAP_FIRST_LINE - field_slide_down;
    unsigned which = light_angle % 2;
    s32 left, right, slope;
    u8 sweep, swing;

    if (!map_properties.searchlights) {
        return;
    }
    searchlight_places[which] += lights[which].speed;
    sweep = (u8)((searchlight_places[which] >> 8) + lights[which].sweep_from);
    light_angle++;
    swing = (u8)(light_angle / 2 + lights[which].swing_from);
    slope = sine_table[swing] * 2;
    left = ((sine_table[sweep] + 128) / 2 + lights[which].at_left) * 256;
    right = left + WIDTH_AT_TOP;

    FieldLightClear();
    /* over the original's screen the light comes to a point */
    for (int line = -2; line >= first_line; line -= 2) {
        int steps = -line / 2;

        light_line(line, (left - steps * (slope - HALF_SPREAD)) >> 8, (right - steps * (slope + HALF_SPREAD)) >> 8);
        light_edges[line + 1] = light_edges[line];
    }
    for (int line = 0; line <= last_line; line += 2) {
        left = move_edge(left, slope - HALF_SPREAD);
        right = move_edge(right, slope + HALF_SPREAD);
        light_line(line, left >> 8, right >> 8);
        light_line(line + 1, left >> 8, right >> 8);
    }
}
