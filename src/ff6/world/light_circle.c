/* Circles of light on the world map, drawn with the windows line by line. */
#include "ff6.h"

/*
 * Follows a quarter of a circle, turning by 1, 2 or 4 parts in 256 of a radian
 * at a time (`shift` 0, 1 or 2). $6A is the place across and $6D the place down, both
 * with eight bits of fraction.
 */
static void follow_quarter(u8 shift)
{
    for (;;) {
        u16 across = rd16(world_scratch_long_1 + 1);
        u16 down = (u16)(rd16(world_scratch_long_2) + (across << shift));
        wr16(world_scratch_long_2, down);

        u16 step = rd16(world_scratch_long_2 + 1);
        if (shift != 0) {
            step = (u16)(step << shift);
            wr16(world_scratch_2, step);
        }
        u16 before = rd16(world_scratch_long_1);
        u16 after = (u16)(before - step);
        if (before < step) {
            return;
        }
        wr16(world_scratch_long_1, after);
        u8 distance = rd8(world_scratch_long_1 + 1);
        wr8(world_circle_half_widths + distance, rd8(world_scratch_long_2 + 1));
    }
}

/*
 * @routine EE:AC18 WorldCircleWidths
 * WHAT IT DOES: Works out how wide a circle is at each distance from its centre line.
 * HOW: Walks a quarter of the circle by adding a small part of each coordinate to the
 * other, and notes at $7E:BC62, by the whole part of one, the whole part of the
 * other. Small circles take bigger steps: 1/256 from radius 128, 1/128 from 64,
 * 1/64 below. A radius under 1 does nothing.
 * WAITS: no.
 * Entry: $58 the radius, with eight bits of fraction. Exit: nothing.
 */
void WorldCircleWidths(void)
{
    if (rd8(world_scratch_1 + 1) == 0) {
        return;
    }
    wr16(world_scratch_long_1 + 2, 0);
    wr16(world_scratch_long_2 + 2, 0);
    u16 radius = rd16(world_scratch_1);
    wr16(world_scratch_long_1, radius);
    wr16(world_scratch_long_2, 0);
    if (radius >= 0x8000) {
        follow_quarter(0);
    } else if (radius >= 0x4000) {
        follow_quarter(1);
    } else {
        follow_quarter(2);
    }
}

/* One line of the window table: from the centre as far to the left as to the
   right, cut off at the screen's edges. */
static void set_window_line(u16 entry, u16 distance)
{
    u8 centre = rd8(world_scratch_1);
    u8 half = rd8(world_circle_half_widths + distance);
    wr8(world_window_edges + entry, centre < half ? 0 : (u8)(centre - half));

    centre = rd8(world_scratch_1);
    half = rd8(world_circle_half_widths + distance);
    u16 right = (u16)(centre + half);
    wr8(world_window_edges + 1 + entry, right > 0xFF ? 0xFF : (u8)right);
}

/*
 * @routine EE:ACA1 WorldCircleWindow
 * WHAT IT DOES: Writes a circle into the table that gives the windows for every line
 * of the screen.
 * HOW: From the centre line up, one line for each step of distance, as far as the
 * radius or the top of the screen. Then from the centre line down, two steps
 * of distance to a line, so that the lower half is only half as high, as far as the
 * radius or line 224. The half widths are those of WorldCircleWidths. The first
 * loop is not made for a centre on line 0: it would go round 65536 times.
 * WAITS: no.
 * Entry: $58 the centre across, $5A its line, $5C offset of the table (its buffer
 * and which of the two windows), $5E the radius. Exit: nothing.
 */
void WorldCircleWindow(void)
{
    enum { SCREEN_LINES = 224, ENTRY = 4 };

    u16 radius = rd16(world_scratch_4);
    if (radius == 0) {
        return;
    }
    u16 line = rd16(world_scratch_2);
    u16 entry = (u16)(line * ENTRY + rd16(world_scratch_3));
    radius = rd16(world_scratch_4);
    if (radius < rd16(world_scratch_2)) {
        wr16(world_scratch_5, rd16(world_scratch_4));
    } else {
        wr16(world_scratch_5, rd16(world_scratch_2));
    }
    u16 distance = 0;
    do {
        set_window_line(entry, distance);
        entry = (u16)(entry - ENTRY);
        distance = (u16)(distance + 1);
    } while (distance != rd16(world_scratch_5));

    line = rd16(world_scratch_2);
    entry = (u16)(line * ENTRY + rd16(world_scratch_3));
    wr16(world_scratch_6, (u16)(SCREEN_LINES - rd16(world_scratch_2)));
    radius = rd16(world_scratch_4);
    if (radius >> 1 < rd16(world_scratch_6)) {
        wr16(world_scratch_5, rd16(world_scratch_4));
    } else {
        wr16(world_scratch_5, (u16)(rd16(world_scratch_6) << 1));
    }
    distance = 0;
    do {
        set_window_line(entry, distance);
        entry = (u16)(entry + ENTRY);
        distance = (u16)(distance + 2);
    } while (distance < rd16(world_scratch_5));
}
