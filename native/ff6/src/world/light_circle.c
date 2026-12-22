/* Circles of light on the world map, drawn with the windows line by line. */
#include "world/world_rides.h"

/* Half the width of the circle by the distance from its middle, for every distance within the radius. */
static u8 half_widths[256];

/*
 * @routine EE:AC18 WorldCircleWidths
 * WHAT IT DOES: Works out how wide a circle is at each distance from its middle. A radius under one dot does nothing.
 * HOW: Follows a quarter of the circle by adding a small part of each coordinate to the other, and notes one by the
 * whole part of the other. The part is a 256th from radius 128 on, a 128th from 64 on and a 64th below, so that small
 * circles take no more steps than large ones. No part is more than a dot, so that no distance is passed over.
 */
void WorldCircleWidths(u16 radius)
{
    unsigned doublings = radius >= 0x8000 ? 0 : radius >= 0x4000 ? 1 : 2;
    unsigned distance = radius;         /* both in 256ths of a dot */
    unsigned half_width = 0;

    if (radius < 0x100) {
        return;
    }
    for (;;) {
        unsigned step;

        half_width += (distance >> 8) << doublings;
        step = (half_width >> 8) << doublings;
        if (distance < step) {
            return;
        }
        distance -= step;
        half_widths[distance >> 8] = (u8)(half_width >> 8);
    }
}

/* One line of a window: from the middle as far to the left as to the right, cut off at the screen's edges. */
static WindowEdges line_edges(u8 middle, unsigned distance)
{
    u8 half = half_widths[distance];

    return (WindowEdges){ middle < half ? 0 : (u8)(middle - half), middle + half > 255 ? 255 : (u8)(middle + half) };
}

/*
 * @routine EE:ACA1 WorldCircleWindow
 * WHAT IT DOES: Writes a circle of the widths worked out before into a table of windows.
 * HOW: From the middle up, one line for each dot of distance, as far as the radius or the screen's top line. Then
 * from the middle down, two dots of distance to a line, so that the lower half is only half as high.
 */
void WorldCircleWindow(WindowTable *table, unsigned window, u8 middle_x, u8 middle_y, u16 radius)
{
    unsigned up = radius < middle_y + 1u ? radius : middle_y + 1u;
    unsigned lines_below = SCREEN_LINES - middle_y;
    unsigned down = radius / 2 < lines_below ? radius : lines_below * 2;

    for (unsigned distance = 0; distance < up; distance++) {
        table->line[middle_y - distance][window] = line_edges(middle_x, distance);
    }
    for (unsigned distance = 0; distance < down; distance += 2) {
        table->line[middle_y + distance / 2][window] = line_edges(middle_x, distance);
    }
}
