/* Moving over the world map in a direction, turning aside at what is in the way, and landing. */
#include "ff6.h"

enum {
    WHOLE_TURN = 360,
    HALF_TURN = 180,
    QUARTER_TURN = 90
};

/* The direction that movement follows: normally the one the view has, but a scene can ask with bit 5
   of $1E for the one at $75. */
static u16 movement_direction(void)
{
    if ((rd16(world_flight_off) & 0x0020) != 0) {
        return rd16(world_ground_heading);
    }
    return rd16(world_heading);
}

/* Moves along one axis: speed times `part` in 256ths, off or onto the 32-bit place and the 16-bit
   way the map has still to scroll. */
static void move_axis(u32 part, u32 backwards, u32 place, u32 scroll)
{
    bool carry;
    u16 product, high, way, low, sum;

    wr8(WRMPYA, rd8(part));
    wr8(WRMPYB, rd8(world_speed));
    wr16(world_scratch_long_1, rd16(RDMPYL));
    wr8(WRMPYB, rd8(world_speed + 1));
    product = rd16(RDMPYL);
    high = rd16(world_scratch_long_1 + 1);
    way = (u16)(product + high);
    wr16(world_scratch_long_1, way);

    if (rd8(backwards) == 0) {
        low = rd16(place);
        carry = false;
        sum = add16(way, low, &carry);
        wr16(place, sum);
        wr16(place + 2, add16(rd16(place + 2), 0, &carry));
        wr16(scroll, (u16)(rd16(scroll) + way));
    } else {
        wr16(world_scratch_long_1, way);
        carry = true;
        wr16(place, sub16(rd16(place), way, &carry));
        wr16(place + 2, sub16(rd16(place + 2), 0, &carry));
        wr16(scroll, (u16)(rd16(scroll) - way));
    }
}

/*
 * @routine EE:174E WorldMoveAhead
 * WHAT IT DOES: Moves the view over the world map by one frame's way, in the direction of travel.
 * HOW: The direction is in degrees. Two tables of a half turn give the sine and the cosine in
 * 256ths, and $5B and $5A say whether across and down count backwards. Speed times each, done with
 * the hardware multiplier in two halves, goes onto the 32-bit places at $33 (across) and $37
 * (down), whose lowest byte is a fraction, and onto $3C and $40, the way the map has to scroll.
 * The places wrap at 4096 pixels.
 * WAITS: no.
 * Entry: speed in $26, direction in $73 or $75. Exit: nothing.
 */
void WorldMoveAhead(void)
{
    u16 direction, half;

    direction = movement_direction();
    half = direction >= HALF_TURN ? (u16)(direction - HALF_TURN) : direction;
    wr16(world_sine, rd16(world_sine_table + LO(half)));
    wr16(world_cosine, rd16(world_cosine_table + LO(half)));

    direction = movement_direction();
    if (direction >= HALF_TURN) {
        wr8(world_scratch_2 + 1, 0);
        wr8(world_scratch_2, direction >= HALF_TURN + QUARTER_TURN ? 1 : 0);
    } else {
        wr8(world_scratch_2 + 1, 1);
        wr8(world_scratch_2, direction < QUARTER_TURN ? 1 : 0);
    }

    wr16(world_scratch_long_1 + 1, 0);
    move_axis(world_cosine, world_scratch_2, world_place_y_fraction, world_gone_y);
    move_axis(world_sine, world_scratch_2 + 1, world_place_x_fraction, world_gone_x);

    wr16(world_place_x, rd16(world_place_x) & 0x0FFF);
    wr16(world_place_y, rd16(world_place_y) & 0x0FFF);
}

/* Tries a frame's way in one direction. False, and back at the old place, if something is there. */
static bool try_direction(u16 direction)
{
    wr16(world_heading, direction);
    WorldMoveAhead();
    if ((WorldTileUnderView() & 0x0001) == 0) {
        return true;
    }
    WorldMoveUndo();
    return false;
}

/*
 * @routine EE:1B9A WorldSlideAside
 * WHAT IT DOES: When the way ahead is blocked, lets the mount slide along the obstacle instead of
 * standing still.
 * HOW: Tries to move a quarter turn to one side, and if that is blocked too a quarter turn to the
 * other. In the first half of each quadrant the greater angle comes first, in the second half the
 * smaller one. Straight along an axis nothing is tried. The direction is put back after.
 * WAITS: no.
 * Entry: the place before the move at $48 to $57. Exit: nothing.
 */
void WorldSlideAside(void)
{
    u16 direction = rd16(world_heading);

    if (direction != 0 && direction != 90 && direction != 180 && direction != 270) {
        u16 greater = (u16)(direction + QUARTER_TURN);
        u16 smaller = (u16)(direction - QUARTER_TURN);

        if (greater >= WHOLE_TURN) {
            greater = (u16)(greater - WHOLE_TURN);
        }
        if (direction < QUARTER_TURN) {
            smaller = (u16)(smaller + WHOLE_TURN);
        }
        if (direction < 315 && direction % QUARTER_TURN < 45) {
            if (!try_direction(greater)) {
                (void)try_direction(smaller);
            }
        } else {
            if (!try_direction(smaller)) {
                (void)try_direction(greater);
            }
        }
    }
    wr16(world_heading, direction);
}

/*
 * @routine EE:1C56 WorldAirshipSink
 * WHAT IT DOES: One frame of coming down to land.
 * HOW: While height plus climb is not below zero the climb loses $20, down to -$200. When it would
 * go below, the climb is 0 and bit 2 of $19 says that the ground is reached.
 * WAITS: no.
 * Entry: height in $2F, climb in $2D. Exit: nothing.
 */
void WorldAirshipSink(void)
{
    enum { FASTEST_DOWN = 0xFE00 };
    u16 height = rd16(world_height);
    u16 climb = rd16(world_climb_speed);

    if (((u16)(height + climb) & 0x8000) == 0) {
        climb = (u16)(climb - 0x0020);
        if (((u16)(climb - FASTEST_DOWN) & 0x8000) == 0) {
            wr16(world_climb_speed, climb);
        }
    } else {
        wr16(world_climb_speed, 0);
        wr16(world_leave_asked, (rd16(world_leave_asked) & 0x00FE) | 0x0004);
    }
}

/*
 * @routine EE:1C80 WorldTurnToNorth
 * WHAT IT DOES: One frame of turning the view back to direction 0, by the shorter way. Nothing
 * calls it.
 * HOW: Two degrees a frame, down in the first half turn and up in the second, always to an even
 * number. At 0 bit 1 of $19 goes off and bit 3 on.
 * WAITS: no.
 * Entry: direction in $73. Exit: nothing.
 */
void WorldTurnToNorth(void)
{
    u16 direction = rd16(world_heading);

    if (direction == 0) {
        wr16(world_leave_asked, (rd16(world_leave_asked) & 0x00FD) | 0x0008);
    } else if (direction < HALF_TURN) {
        wr16(world_heading, (u16)(direction - 2) & 0x0FFE);
    } else {
        direction = (u16)(direction + 2) & 0x0FFE;
        wr16(world_heading, direction == WHOLE_TURN ? 0 : direction);
    }
}

/*
 * @routine EE:1CB5 WorldTileUnderView
 * WHAT IT DOES: Tells what kind of tile the vehicle is over.
 * HOW: A tile has 16 by 16 pixels and the map 256 by 256 tiles. The tile's number leads into a
 * table of one word a tile, with 256 words for each of the two worlds.
 * WAITS: no.
 * Entry: the place in $34 and $38. Exit: the tile's bits; bit 0 is set where a mount cannot go.
 */
u16 WorldTileUnderView(void)
{
    u16 world_words = (rd16(map_number_with_flags) & 0x01FF) != 0 ? 0x0200 : 0x0000;
    u16 row, place, tile;

    wr16(world_scratch_7, world_words);
    row = (u16)(rd16(world_place_y) << 4) & 0xFF00;
    wr16(world_scratch_1, row);
    place = (u16)((rd16(world_place_x) >> 4 & 0x00FF) + row);
    tile = rd8(world_map + place);
    return rd16(world_tile_kinds + (u16)(tile * 2 + world_words));
}

/*
 * @routine EE:1CEF WorldMoveUndo
 * WHAT IT DOES: Takes the vehicle back to where it was before the last move.
 * HOW: Copies the places and the way to scroll from $48 to $55 back to $33 to $41. The last word,
 * $56, is read but never stored, so $42 keeps its value; the move does not change it.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void WorldMoveUndo(void)
{
    wr16(world_place_x_fraction, rd16(world_place_before));
    wr16(world_place_x + 1, rd16(world_place_before + 2));
    wr16(world_place_y_fraction, rd16(world_place_before + 4));
    wr16(world_place_y + 1, rd16(world_place_before + 6));
    wr16(world_gone_x, rd16(world_place_before + 8));
    wr16(trench_matrix_a + 1, rd16(world_place_before + 10));
    wr16(world_gone_y, rd16(world_place_before + 12));
    (void)rd16(world_place_before + 14);
}
