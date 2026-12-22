/* Shapes of light on the field's screen, drawn with window 2: the lamp round the party,
   the beam over an object, and the two searchlights. Each shape is a table of the window's
   left and right edge for every line, which is sent to the picture chip line by line. */
#include "ff6.h"

enum {
    LINES = 0xD0,                   /* the table's lines */
    EDGES_A = 0x7E8CB3,             /* the two tables, drawn and shown by turns */
    EDGES_B = 0x7E8E53,
    CENTRE_X = 0x10                 /* what screen x is to a sprite's or object's place */
};

/* Writing 16 bits one place below the work RAM port sends the high byte alone: there is nothing
   at the lower place. An edge is 8.8 fixed point, so this sends its whole dots. */
#define WMDATA_HIGH (WMDATA - 1)

/* The lamp's half widths, by the line's distance from the middle. */
#define LAMP_WIDTHS VER(lamp_widths, lamp_widths + 48)

/* Turns to the table that is not being shown, and sets the work RAM port at its start. */
static void begin_edges(void)
{
    inc8(light_table_turn);
    if (rd8(light_table_turn) & 1) {
        wr16(WMADDL, PTR(EDGES_B));
    } else {
        wr16(WMADDL, PTR(EDGES_A));
    }
    wr8(WMADDH, BANK(EDGES_A));
}

/*
 * @routine C0:063C FieldLightWindows
 * WHAT IT DOES: Sets which layers the windows cut, by whether one of the lights is on.
 * HOW: With the lamp, the beam or the searchlights on, the three registers come from one of
 * four rows in ROM, picked by the map. Otherwise they are the plain ones, where window 1 cuts
 * the edges of the picture.
 * WAITS: no.
 * Entry: what the accumulator holds; its high byte should be 0. Exit: nothing.
 */
void FieldLightWindows(u16 left)
{
    enum { SEARCHLIGHTS = 0x20 };

    if (rd8(lamp_order) != 0 || rd8(beam_on) != 0 || (rd8(map_flags) & SEARCHLIGHTS) != 0) {
        u16 row = W(HI(left), (rd8(map_properties + 6) & 0x03) << 2);

        wr8(W12SEL, rd8(light_window_rows + row));
        wr8(W34SEL, rd8(light_window_rows + 1 + row));
        wr8(WOBJSEL, rd8(light_window_rows + 2 + row));
    } else {
        wr8(W12SEL, 0x33);
        wr8(W34SEL, 0x03);
        wr8(WOBJSEL, 0xF3);
    }
}

/*
 * @routine C0:068D FieldLightClear
 * WHAT IT DOES: Takes the light away: an empty window on every line.
 * HOW: Fills the table that is not shown, which the next frame shows. The original counts the
 * lines with the whole accumulator, so it counts on a high byte of 0 from its caller.
 * WAITS: no.
 * Entry: what the accumulator holds; its high byte should be 0. Exit: nothing.
 */
void FieldLightClear(u16 left)
{
    begin_edges();
    FieldLightEmptyLines_x16(W(HI(left), LINES));
}

/* One line of the lamp, `distance` lines from its middle, cut off at the screen's sides. */
static void lamp_line(u8 middle, u8 distance)
{
    u8 width = rd8(LAMP_WIDTHS + distance);
    u8 right;

    wr8(WMDATA, middle >= width ? (u8)(middle - width) : 0x00);
    width = rd8(LAMP_WIDTHS + distance);
    right = (u8)(middle + width);
    wr8(WMDATA, right >= middle ? right : 0xFF);
}

/*
 * @routine C0:06AF FieldLampFrame
 * WHAT IT DOES: Draws the round light the party carries in the dark, and lets it grow or shrink.
 * HOW: The order at $077B has bit 7 for on, and half the radius to reach in its low five bits; the
 * radius at $077C goes towards that by 2 a frame. At radius 0 the table is emptied and the lamp is off.
 * Else the half width for each distance from the middle is worked out by going round the
 * circle in small steps with the multiplier: the width w (from the radius down) and the
 * distance d (up from 0), both 8.8 fixed point, each move by the other over the
 * radius until w is negative. The width goes into the list the wrong way round so that its whole
 * dots land at d; the byte after it is written over by the next step. The lines then are
 * empty ones down to the circle, its upper half, its lower half from the middle, and empty ones to the end.
 * If the party stands at the very top of the screen the upper half counts through 256 lines.
 * WAITS: no.
 * Entry: what the accumulator holds. Exit: the accumulator: the order if the lamp is off, else
 * the last value written.
 */
u16 FieldLampFrame(u16 left)
{
    enum { ON = 0x80, HALF_RADIUS = 0x1F };
    u8 order = rd8(lamp_order);
    u8 wanted, radius, part, middle_x, middle_y, distance, rest;
    u16 leader;

    if ((order & ON) == 0) {
        return W(HI(left), order);
    }
    wanted = (u8)((order & HALF_RADIUS) << 1);
    radius = rd8(lamp_radius);
    if (wanted > radius) {
        inc8(lamp_radius);
        inc8(lamp_radius);
    } else if (wanted < radius) {
        dec8(lamp_radius);
        dec8(lamp_radius);
    }

    leader = rd16(leader_object);
    middle_x = rd8(object_x + leader);
    part = rd8(layer1_scroll_x);
    wr8(light_middle_x, (u8)(middle_x - part + CENTRE_X));
    middle_y = rd8(object_y + leader);
    part = rd8(layer1_scroll_y);
    wr8(light_middle_y, (u8)(middle_y - part - 8));

    begin_edges();
    radius = rd8(lamp_radius);
    wr8(field_scratch_1, radius);
    if (radius == 0) {
        FieldLightEmptyLines_x16(W(HI(left), LINES));
        wr8(lamp_order, 0);
        return W(HI(left), 0xFF);
    }

    wr16(WRDIVL, 0x0100);
    wr8(WRDIVB, rd8(field_scratch_1));
    wr8(WRMPYA, rd8(RDDIVL));               /* one over the radius */
    wr8(field_scratch_7 + 1, rd8(field_scratch_1));           /* the width: the radius and a half */
    wr8(field_scratch_7, 0x80);
    wr8(field_scratch_8, 0);                       /* the distance: 0 */
    wr8(field_scratch_8 + 1, 0);
    for (;;) {
        u16 width, across, down;

        distance = rd8(field_scratch_8 + 1);
        wr8(WRMPYB, distance);
        width = rd16(field_scratch_7);
        across = rd16(RDMPYL);
        width = (u16)(width - across);
        wr16(field_scratch_7, width);
        if (width & 0x8000) {
            break;
        }
        wr16(LAMP_WIDTHS + distance, W(LO(width), HI(width)));
        wr8(WRMPYB, rd8(field_scratch_7 + 1));
        across = rd16(field_scratch_8);
        down = rd16(RDMPYL);
        wr16(field_scratch_8, (u16)(across + down));
    }

    middle_y = rd8(light_middle_y);
    radius = rd8(field_scratch_1);
    if (middle_y >= radius) {
        FieldLightEmptyLines((u8)(middle_y - radius));
    }

    middle_x = rd8(light_middle_x);
    distance = rd8(field_scratch_1);
    if (distance >= rd8(light_middle_y)) {
        distance = rd8(light_middle_y);
    }
    distance--;
    do {
        lamp_line(middle_x, distance);
        distance--;
    } while (distance != 0);

    middle_x = rd8(light_middle_x);
    distance = rd8(field_scratch_1);
    middle_y = rd8(light_middle_y);
    if (middle_y >= LINES) {
        return middle_y;
    }
    radius = rd8(field_scratch_1);
    if ((u8)(middle_y + radius) >= LINES) {
        distance = (u8)(LINES - rd8(light_middle_y));
    }
    wr8(field_scratch_pointer, distance);
    distance = rd8(zero_word);               /* always 0 */
    do {
        lamp_line(middle_x, distance);
        distance++;
    } while (distance != rd8(field_scratch_pointer));

    rest = (u8)(LINES + 1 - rd8(field_scratch_1));
    rest = (u8)(rest - rd8(light_middle_y));
    FieldLightEmptyLines(rest);
    return rest != 0 ? 0x00FF : 0x0000;
}

/* A point on a circle `size` across: the wave at `angle`, from half a size below 0 to half above. */
static u8 circle_point(u16 angle)
{
    u8 wave = (u8)(rd8(sine_table + angle) + 0x80);
    u8 product;

    wr8(WRMPYB, wave);
    product = rd8(RDMPYH);
    return (u8)(product - rd8(field_scratch_1));
}

/* Gives the multiplier the size, and leaves half of it for circle_point. */
static void circle_size(void)
{
    u8 size = rd8(field_scratch_1);

    wr8(WRMPYA, size);
    wr8(field_scratch_1, size >> 1);
}

/*
 * @routine C0:07E2 FieldBeamSine
 * WHAT IT DOES: How far down from the middle a point going round a circle is.
 * HOW: The circle's size times the sine (made positive), less half the size. The size is halved in place.
 * WAITS: no.
 * Entry: the circle's size at $1A, the angle at $1B (256 to a turn); of the parameter only the
 * high byte counts, and should be 0. Exit: the distance, signed.
 */
u8 FieldBeamSine(u16 left)
{
    circle_size();
    return circle_point(W(HI(left), rd8(field_scratch_1 + 1)));
}

/*
 * @routine C0:0801 FieldBeamCosine
 * WHAT IT DOES: How far right of the middle a point going round a circle is.
 * HOW: As the sine, a quarter of a turn on.
 * WAITS: no.
 * Entry: the circle's size at $1A, the angle at $1B; of the parameter only the high byte counts, and
 * should be 0. Exit: the distance, signed.
 */
u8 FieldBeamCosine(u16 left)
{
    enum { QUARTER_TURN = 0x40 };

    circle_size();
    return circle_point(W(HI(left), rd8(field_scratch_1 + 1) + QUARTER_TURN));
}

/* Exchanges two 16-bit places. */
static void swap_places(u32 first, u32 second)
{
    u16 a = rd16(first);
    u16 b = rd16(second);

    wr16(second, a);
    wr16(first, b);
}

/* Puts two corners (x, then y) in order by one of their bytes; equal ones change places too. */
static void order_corners(u32 first, u32 second, u32 first_key, u32 second_key)
{
    u8 key = rd8(first_key);

    if (key >= rd8(second_key)) {
        swap_places(first, second);
    }
}

/* The beam's angle, as far as it is common to its two lower corners. It is left at $1B. */
static u8 beam_angle(void)
{
    u8 turn;

    wr8(field_scratch_1 + 1, rd8(light_angle) & 0xC0);
    turn = (u8)(rd8(light_angle + 1) << 1);
    return (u8)(turn + rd8(field_scratch_1 + 1));
}

/* One lower corner of the beam, on a flat circle round the object. */
static void beam_corner(u8 angle, u32 corner_x, u32 corner_y)
{
    enum { CIRCLE_HIGH = 0x20, CIRCLE_WIDE = 0x40 };
    u8 away;

    wr8(field_scratch_1 + 1, angle);
    wr8(field_scratch_1, CIRCLE_HIGH);
    away = FieldBeamSine(CIRCLE_HIGH);
    wr8(corner_y, (u8)(away + rd8(light_middle_y)));
    wr8(field_scratch_1, CIRCLE_WIDE);
    away = FieldBeamCosine(CIRCLE_WIDE);
    wr8(corner_x, (u8)(away + rd8(light_middle_x)));
}

/* The slope of the side between two corners, in 1/256 dots a line. `lines` is left at $28. */
static struct r_a16_y16 side_slope(u8 lines, u32 to_x, u32 from_x)
{
    u8 from;

    wr8(field_scratch_8, lines);
    wr8(field_scratch_7, rd8(to_x));
    from = rd8(from_x);
    wr8(field_scratch_7 + 1, from);
    return FieldBeamSlope(from);
}

/* The lines between two corners. */
static u8 lines_between(u32 lower_y, u32 upper_y)
{
    u8 lower = rd8(lower_y);

    return (u8)(lower - rd8(upper_y));
}

/* Draws lines while both edges move by their slopes. */
static void draw_sides(u8 lines, u16 *left_edge, u16 *right_edge, u32 left_slope, u32 right_slope)
{
    if (lines == 0) {
        return;
    }
    wr8(field_scratch_5, lines);
    wr8(field_scratch_5 + 1, 0);
    do {
        *left_edge = (u16)(*left_edge + rd16(left_slope));
        wr16(WMDATA_HIGH, *left_edge);
        *right_edge = (u16)(*right_edge + rd16(right_slope));
        wr16(WMDATA_HIGH, *right_edge);
    } while (dec16(field_scratch_5) != 0);
}

/* Draws a three cornered shape. At the middle corner one of the sides takes on the third
   slope. Gives back the last value written. */
static u16 draw_beam(u16 left_edge, u16 right_edge, bool right_side_bends)
{
    u8 rest;

    FieldLightEmptyLines_x16(rd8(field_scratch_pointer + 2));
    draw_sides(lines_between(beam_middle_line, field_scratch_pointer + 2), &left_edge, &right_edge, field_scratch_pointer, field_scratch_pointer_2);
    if (right_side_bends) {
        draw_sides(lines_between(field_scratch_pointer_2 + 2, beam_middle_line), &left_edge, &right_edge, field_scratch_pointer, beam_third_slope);
    } else {
        draw_sides(lines_between(field_scratch_pointer_2 + 2, beam_middle_line), &left_edge, &right_edge, beam_third_slope, field_scratch_pointer_2);
    }
    rest = (u8)(LINES - rd8(field_scratch_pointer_2 + 2));
    FieldLightEmptyLines_x16(rest);
    return rest != 0 ? 0x00FF : 0x0000;
}

/*
 * @routine C0:0823 FieldBeamFrame
 * WHAT IT DOES: Draws a three cornered beam of light over an object, whose foot turns round it.
 * HOW: One corner is 48 lines above the object, the other two are on a flat circle round it, an
 * eighth of a turn to either side of the angle. The angle is made of the count at $0790, which
 * grows by 64 a frame: its two lowest moving bits are taken as quarter turns, so the beam also
 * jumps a quarter turn each frame and looks like several. The corners are put in order from the
 * top down, then
 * the shape is drawn as lines between a left and a right edge that move by their slopes. A
 * level top or foot needs one stretch of lines, any other shape two: where the middle corner is,
 * the side it is on changes its slope. At $2A is the left slope, at $2D the right, at $30 the one after
 * the bend; at $2C is the first line, at $32 the bend and at $2F the end.
 * When the lower two corners have been set left to right they need not be top to bottom
 * any more, which is why the last slope is worked out for either order.
 * WAITS: no.
 * Entry: what the accumulator holds. Exit: the accumulator: low byte 0 if the beam is off, else
 * the last value written.
 */
u16 FieldBeamFrame(u16 left)
{
    enum { ANGLE_STEP = 0x0040, ABOVE = 0x30, TO_SIDE = 0x20 };
    struct r_a16_y16 side;
    u16 object, edge, other_edge;
    u8 place, part, angle, falls_left, lines;
    bool middle_first;

    if (rd8(beam_on) == 0) {
        return W(HI(left), 0);
    }
    object = rd16(beam_object);
    place = rd8(object_x + object);
    part = rd8(layer1_scroll_x);
    wr8(light_middle_x, (u8)(place - part + CENTRE_X));
    place = rd8(object_y + object);
    part = rd8(layer1_scroll_y);
    wr8(light_middle_y, (u8)(place - part));
    wr16(light_angle, (u16)(rd16(light_angle) + ANGLE_STEP));

    /* the top corner, on a circle of no size */
    angle = beam_angle();
    wr8(field_scratch_1 + 1, angle);
    wr8(field_scratch_1, 0);
    part = FieldBeamSine(angle);
    place = (u8)(part + rd8(light_middle_y) - ABOVE);
    wr8(beam_corners + 1, place);
    wr8(field_scratch_1, 0);
    part = FieldBeamCosine(place);
    wr8(beam_corners, (u8)(part + rd8(light_middle_x)));

    angle = beam_angle();
    beam_corner((u8)(angle - TO_SIDE), beam_corners + 2, beam_corners + 3);
    angle = beam_angle();
    beam_corner((u8)(angle + TO_SIDE), beam_corners + 4, beam_corners + 5);

    begin_edges();
    order_corners(beam_corners, beam_corners + 2, beam_corners + 1, beam_corners + 3);
    order_corners(beam_corners + 2, beam_corners + 4, beam_corners + 3, beam_corners + 5);
    order_corners(beam_corners, beam_corners + 2, beam_corners + 1, beam_corners + 3);

    place = rd8(beam_corners + 1);
    if (place == rd8(beam_corners + 3)) {
        /* a level top: both edges start from corners of their own */
        order_corners(beam_corners, beam_corners + 2, beam_corners, beam_corners + 2);
        side = side_slope(lines_between(beam_corners + 5, beam_corners + 1), beam_corners + 4, beam_corners);
        wr16(field_scratch_pointer, side.y);
        side = side_slope(lines_between(beam_corners + 5, beam_corners + 3), beam_corners + 4, beam_corners + 2);
        wr16(field_scratch_pointer_2, side.y);
        wr8(field_scratch_pointer + 2, rd8(beam_corners + 1));
        place = rd8(beam_corners + 5);
        wr8(beam_middle_line, place);
        wr8(field_scratch_pointer_2 + 2, place);
        edge = (u16)(rd16(beam_corners) << 8);
        other_edge = (u16)(rd16(beam_corners + 2) << 8);
        return draw_beam(edge, other_edge, false);
    }

    order_corners(beam_corners + 2, beam_corners + 4, beam_corners + 2, beam_corners + 4);
    place = rd8(beam_corners + 3);
    if (place == rd8(beam_corners + 5)) {
        /* a level foot */
        side = side_slope(lines_between(beam_corners + 3, beam_corners + 1), beam_corners + 2, beam_corners);
        wr16(field_scratch_pointer, side.y);
        side = side_slope(lines_between(beam_corners + 5, beam_corners + 1), beam_corners + 4, beam_corners);
        wr16(field_scratch_pointer_2, side.y);
        wr8(field_scratch_pointer + 2, rd8(beam_corners + 1));
        place = rd8(beam_corners + 5);
        wr8(field_scratch_pointer_2 + 2, place);
        wr8(beam_middle_line, place);
        edge = W(rd8(beam_corners), 0);
        return draw_beam(edge, edge, false);
    }

    wr8(field_scratch_pointer + 2, rd8(beam_corners + 1));
    side = side_slope(lines_between(beam_corners + 3, beam_corners + 1), beam_corners + 2, beam_corners);
    wr8(field_scratch_1, LO(side.a));
    wr16(field_scratch_pointer, side.y);
    side = side_slope(lines_between(beam_corners + 5, beam_corners + 1), beam_corners + 4, beam_corners);
    wr16(field_scratch_pointer_2, side.y);
    falls_left = rd8(field_scratch_1);
    if (LO(side.a) == falls_left) {
        /* both sides lean the same way: the one that leans less to the right is the left one */
        u16 slope = rd16(field_scratch_pointer);

        if (slope >= rd16(field_scratch_pointer_2)) {
            swap_places(beam_corners + 2, beam_corners + 4);
            swap_places(field_scratch_pointer, field_scratch_pointer_2);
        }
    }

    lines = rd8(beam_corners + 5);
    part = rd8(beam_corners + 3);
    middle_first = lines >= part;
    lines = (u8)(lines - part);
    if (middle_first) {
        side = side_slope(lines, beam_corners + 4, beam_corners + 2);
        wr16(beam_third_slope, side.y);
        wr8(beam_middle_line, rd8(beam_corners + 3));
        wr8(field_scratch_pointer_2 + 2, rd8(beam_corners + 5));
        edge = W(rd8(beam_corners), 0);
        return draw_beam(edge, edge, false);
    }
    side = side_slope((u8)-lines, beam_corners + 2, beam_corners + 4);
    wr16(beam_third_slope, side.y);
    wr8(beam_middle_line, rd8(beam_corners + 5));
    wr8(field_scratch_pointer_2 + 2, rd8(beam_corners + 3));
    edge = W(rd8(beam_corners), 0);
    return draw_beam(edge, edge, true);
}

/* `lines` lines with an empty window. */
static void empty_lines(u16 lines)
{
    while (lines != 0) {
        wr8(WMDATA, 0xFF);
        wr8(WMDATA, 0x00);
        lines--;
    }
}

/*
 * @routine C0:0B6E FieldLightEmptyLines
 * WHAT IT DOES: Writes lines with an empty window into the edge table.
 * HOW: Left edge 255, right edge 0. No lines are asked for with 0. With 16-bit index registers the
 * count is the whole accumulator, high byte too.
 * WAITS: no.
 * Entry: how many lines. Exit: nothing.
 */
void FieldLightEmptyLines(u8 lines)
{
    empty_lines(lines);
}

void FieldLightEmptyLines_x16(u16 lines)
{
    empty_lines(lines);
}

/*
 * @routine C0:0B7F FieldBeamSlope
 * WHAT IT DOES: Works out how far a side of the beam moves from one line to the next.
 * HOW: The way across, times 256, over the lines, with the dividing register. A side that goes to
 * the left is divided as if to the right, and the result made negative.
 * WAITS: no.
 * Entry: where the side goes to at $26, where it comes from at $27, its lines at $28; the high byte of
 * the parameter adds a fraction to the way across and should be 0. Exit: the slope in
 * 1/256 dots, and 1 if it goes to the left, 0 if not.
 */
struct r_a16_y16 FieldBeamSlope(u16 left)
{
    struct r_a16_y16 result;
    u8 to = rd8(field_scratch_7);
    u8 from = rd8(field_scratch_7 + 1);

    if (to >= from) {
        wr16(WRDIVL, W(to - from, HI(left)));
        wr8(WRDIVB, rd8(field_scratch_8));
        result.a = 0;
        result.y = rd16(RDDIVL);
    } else {
        u16 slope;

        wr16(WRDIVL, W(from - to, HI(left)));
        wr8(WRDIVB, rd8(field_scratch_8));
        slope = rd16(RDDIVL);
        slope ^= rd16(all_ones_word);            /* always all ones */
        result.a = 1;
        result.y = (u16)(slope + 1);
    }
    return result;
}

/* Turns a slope that goes left into how far it goes. */
static void negate_slope(u32 slope)
{
    u16 value = rd16(slope);

    value ^= rd16(all_ones_word);                /* always all ones */
    wr16(slope, (u16)(value + 1));
}

/* Moves a searchlight's edge right. At the screen's side it stays there and its slope is
   cleared. Gives back the edge to draw. */
static u16 edge_right(u16 *edge, u32 slope)
{
    bool past = false;

    *edge = add16(*edge, rd16(slope), &past);
    if (past) {
        *edge = rd16(all_ones_word);             /* always all ones */
        wr16(slope, 0);
        if (slope == field_scratch_6) {
            wr16(field_scratch_6 + 1, 0);              /* a slip in the original: one byte too far on */
        }
    }
    return *edge;
}

/* The same to the left. */
static u16 edge_left(u16 *edge, u32 slope)
{
    bool room = true;

    *edge = sub16(*edge, rd16(slope), &room);
    if (!room) {
        *edge = rd16(zero_word);             /* always 0 */
        wr16(slope, *edge);
        return 0;
    }
    return *edge;
}

/*
 * @routine C0:0BBD FieldSearchlightFrame
 * WHAT IT DOES: Draws the two searchlights that sweep a map from the top of the picture.
 * HOW: By turns, one light a frame, so that both seem to shine. Each has a count of its own that
 * moves its place at the top along the sine table; the direction swings with the frame count.
 * The direction is the slope of the left edge; the right edge starts 12 dots further on and
 * spreads by 48/256 of a dot more each line. The edges are drawn for 104 pairs of lines, with
 * one step a pair; one that reaches the side of the screen stays there. Three cases, by whether
 * each edge goes left or right (a left edge that goes right has a right edge that does too).
 * WAITS: no.
 * Entry: what the accumulator holds. Exit: 0; with the lights off the high byte is as it came.
 */
u16 FieldSearchlightFrame(u16 left)
{
    enum {
        SEARCHLIGHTS = 0x20,
        QUARTER_TURN = 0x40,
        FIRST_SPEED = 0x0032,
        SECOND_SPEED = 0x001E,
        SECOND_PLACE = 0x70,
        HALF_SPREAD = 0x0018,
        WIDTH_AT_TOP = 0x0C00,
        PAIRS_OF_LINES = 0x68
    };
    u16 swing, slope, left_edge, right_edge;
    u8 place;
    bool left_goes_left, right_goes_left;

    if ((rd8(map_flags) & SEARCHLIGHTS) == 0) {
        return W(HI(left), 0);
    }
    begin_edges();
    wr8(field_scratch_7, 0);
    if ((rd8(light_angle) & 1) == 0) {
        wr16(searchlight_place_1, (u16)(rd16(searchlight_place_1) + FIRST_SPEED));
        place = rd8(searchlight_place_1 + 1);
        place = (u8)(rd8(sine_table + place) + 0x80);
        wr8(field_scratch_7 + 1, place >> 1);
        inc16(light_angle);
        swing = (rd16(light_angle) >> 1) & 0x00FF;
    } else {
        wr16(searchlight_place_2, (u16)(rd16(searchlight_place_2) + SECOND_SPEED));
        place = (u8)(rd8(searchlight_place_2 + 1) + QUARTER_TURN);
        place = (u8)(rd8(sine_table + place) + 0x80);
        wr8(field_scratch_7 + 1, (u8)((place >> 1) + SECOND_PLACE));
        inc16(light_angle);
        swing = ((rd16(light_angle) >> 1) + QUARTER_TURN) & 0x00FF;
    }

    slope = rd8(sine_table + swing);
    if (slope & 0x80) {
        /* a negative byte: made positive, doubled, and made negative again */
        slope ^= rd16(all_ones_word);
        slope = (u16)((slope + 1) << 1);
        slope ^= rd16(all_ones_word);
        slope = (u16)(slope + 1) | 0xFE00;
    } else {
        slope = (u16)(slope << 1);
    }
    slope = (u16)(slope - HALF_SPREAD);
    wr16(field_scratch_4, slope);
    wr16(field_scratch_6, (u16)(slope + 2 * HALF_SPREAD));

    left_edge = rd16(field_scratch_7);
    right_edge = (u16)(left_edge + WIDTH_AT_TOP);
    left_goes_left = (rd8(field_scratch_4 + 1) & 0x80) != 0;
    right_goes_left = left_goes_left && (rd8(field_scratch_6 + 1) & 0x80) != 0;
    wr8(field_scratch_5, PAIRS_OF_LINES);
    wr8(field_scratch_5 + 1, 0);
    if (left_goes_left) {
        negate_slope(field_scratch_4);
    }
    if (right_goes_left) {
        negate_slope(field_scratch_6);
    }
    do {
        u16 shown = left_goes_left ? edge_left(&left_edge, field_scratch_4) : edge_right(&left_edge, field_scratch_4);

        wr16(WMDATA_HIGH, shown);
        shown = right_goes_left ? edge_left(&right_edge, field_scratch_6) : edge_right(&right_edge, field_scratch_6);
        wr16(WMDATA_HIGH, shown);
        wr16(WMDATA_HIGH, left_edge);
        wr16(WMDATA_HIGH, right_edge);
    } while (dec16(field_scratch_5) != 0);
    return 0;
}

/*
 * @routine C0:0D5D FieldColourRowsPatch
 * WHAT IT DOES: The end of an unused effect on the fixed colour: gives the plain rows of the table that
 * is sent line by line rows of the effect's own. Nothing calls it.
 * HOW: Of the table's thirty entries (a count and a pointer), those that point to the plain
 * colours at $8753 get one of four pointers from ROM instead, in turn. The routine begins by setting
 * the data bank to $7E, with a push; read at the wrong width that push looks like part of a number,
 * and the bank like something its caller pushed. The C takes the bank for $7E, which
 * the pointers and the table show it to be.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FieldColourRowsPatch(void)
{
    enum { COLOUR_ENTRIES = 0x7E7D08, PLAIN_COLOURS = 0x8753, ENTRY = 3, TABLE_BYTES = 0x5A };
    u16 entry = rd16(zero_word);             /* always 0 */
    u16 next = entry;

    do {
        if (rd16(COLOUR_ENTRIES + entry) == PLAIN_COLOURS) {
            wr16(COLOUR_ENTRIES + entry, rd16(effect_colour_rows + next));
        }
        next = (next + 2) & 0x0007;
        entry = (u16)(entry + ENTRY);
    } while (entry != TABLE_BYTES);
}
