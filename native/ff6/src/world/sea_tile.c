/* The moving sea of the world map: a square of the ground whose lines drift at their own speeds. */
#include "system/game.h"
#include "world/world_ground.h"
#include "world/world_rides.h"

#include <string.h>

/* The square is four of the ground's tiles: SEA_UPPER and the one after it, SEA_LOWER and the one after it. */
enum { SEA_UPPER = 68, SEA_LOWER = 84, SEA_LINES = 16, LINE_ROUND = 16 };

/* When each line moves: a counter that goes up in every frame, in 16ths of a move. */
static u8 line_counts[SEA_LINES];

/* A line moves a dot to the left, and its first dot comes in again on the right. */
static void move_line(unsigned line)
{
    u32 tile = line < 8 ? SEA_UPPER : SEA_LOWER;
    u8 *left = tile_at(&world_ground_tiles, tile)->dots[line % 8];
    u8 *right = tile_at(&world_ground_tiles, tile + 1)->dots[line % 8];
    u8 first = left[0];

    memmove(left, left + 1, 7);
    left[7] = right[0];
    memmove(right, right + 1, 7);
    right[7] = first;
    tiles_changed(&world_ground_tiles, tile, 2);
}

/* Three colours of the sea change places every sixteenth frame. */
static void turn_colours(void)
{
    enum { FIRST = 109, EVERY = 16 };
    static u8 frames_left;
    u16 *sea = &picture.colours[FIRST];
    u16 first = sea[0];

    if (frames_left == 0) {
        frames_left = EVERY;
    }
    frames_left--;
    if (frames_left == 0) {
        sea[0] = sea[1];
        sea[1] = sea[2];
        sea[2] = first;
    }
}

/*
 * @routine EE:AAAD WorldMoveSea
 * WHAT IT DOES: Moves the sea on by one frame, and in the World of Balance turns three of its colours round every
 * sixteenth frame.
 * HOW: Each line moves every sixteenth frame; they start apart, so they move at different times.
 */
void WorldMoveSea(void)
{
    for (unsigned line = 0; line < SEA_LINES; line++) {
        line_counts[line]++;
        if (line_counts[line] == LINE_ROUND) {
            line_counts[line] = 0;
            move_line(line);
        }
    }
    if (game.map == WORLD_OF_BALANCE) {
        turn_colours();
    }
}

/*
 * @routine EE:AE75 WorldFetchSea
 * WHAT IT DOES: Makes the moving sea ready: how far each line is on its way to its first move.
 */
void WorldFetchSea(void)
{
    static const u8 start[SEA_LINES] = { 8, 0, 4, 1, 10, 6, 3, 11, 15, 2, 7, 12, 13, 5, 9, 14 };

    memcpy(line_counts, start, sizeof line_counts);
}
