/* World map effect: the airship shakes and sinks while pieces fly off it. */
#include <string.h>

#include "data/world_rides_tables.h"
#include "world/world_flight.h"
#include "world/world_ground.h"

enum { PIECES = 5, AIRSHIP_PICTURE = 6 };       /* the pieces are the first five of the list */

typedef struct Piece {
    u8 shape;                           /* WORLD_NO_SHAPE for no piece */
    u8 frames_each, frames_left;        /* to a picture */
    u8 y;
    s16 speed;                          /* across, in 256ths of a dot a frame */
    u16 x;                              /* in the same */
} Piece;

static struct {
    u8 random;                          /* the present place in random_table */
    u8 frames_to_jolt;
    s8 jolt_x, jolt_y;                  /* the present one, in dots */
    u16 height;                         /* place down, in 256ths of a line */
    u8 first;                           /* the piece whose turn it is to be drawn first */
    Piece pieces[PIECES];
} breakup;

/* The effect goes through the random numbers by itself, from the first on, so that it is always the same and the game's
   own place among them stays. */
static u8 next_random(void)
{
    return random_table[breakup.random++];
}

/* A jolt of -1 to 2 dots. */
static s8 next_jolt(void)
{
    return (s8)(next_random() % 4 - 1);
}

/* Shows the next picture of a piece when it is time, and moves it. */
static void step_piece(Piece *piece)
{
    enum { LAST_PICTURE = 0x5E, FALL = 3 };

    if (piece->shape == WORLD_NO_SHAPE) {
        return;
    }
    piece->frames_left--;
    if (piece->frames_left == 0) {
        piece->shape = piece->shape == LAST_PICTURE ? WORLD_NO_SHAPE : (u8)(piece->shape + 1);
        piece->frames_left = piece->frames_each;
    }
    piece->y += FALL;
    piece->x += piece->speed;
}

/* A new piece leaves the airship, seven times out of eight, and flies off to either side by up to a dot a frame. */
static void start_piece(Piece *piece)
{
    enum { FIRST_PICTURE = 0x5B, START_X = 0x8400, NONE_BELOW = 32, SLOWEST_PACE = 4, SPEEDS = 512 };
    u8 pace;
    unsigned speed;

    if (next_random() < NONE_BELOW) {
        return;
    }
    pace = (u8)(next_random() % SLOWEST_PACE + 1);
    speed = next_random() * 2u;
    speed += next_random() % 2;
    *piece = (Piece){
        .shape = FIRST_PICTURE,
        .frames_each = pace,
        .frames_left = pace,
        .y = (u8)world_pictures[AIRSHIP_PICTURE].y,
        .speed = (s16)(SPEEDS / 2 - (int)speed),
        .x = START_X
    };
}

/*
 * @routine EE:51C1 WorldBreakupStart
 * WHAT IT DOES: Starts the effect of the shaking airship that loses pieces, and shows its first frame.
 * HOW: The pieces have colours of their own, brought in here.
 */
void WorldBreakupStart(void)
{
    enum { PIECES_COLOURS = WORLD_SPRITE_COLOURS + 96, FIRST_BEAT = 10, FIRST_JOLT = 2, HEIGHT = 0x5900 };

    memcpy(&picture.colours[WORLD_FLIER_COLOURS], &picture.colours[PIECES_COLOURS],
           SET_COLOURS * sizeof *picture.colours);
    memset(&breakup, 0, sizeof breakup);
    breakup.frames_to_jolt = FIRST_JOLT;
    breakup.height = HEIGHT;
    world_beat.frames_left = FIRST_BEAT;
    world_picture_routine = WORLD_PICTURE_BREAKUP;
    WorldBreakupStep();
}

/*
 * @routine EE:5211 WorldBreakupStep
 * @routine EE:5213 WorldBreakupFrame
 * WHAT IT DOES: One frame of the airship that shakes and sinks: moves it, moves the pieces that fly off, and starts a
 * new piece when there is room and chance has it.
 * HOW: Every third frame it sinks an eighth of a dot and has a new jolt. Each frame another piece is drawn first, so
 * that they take turns at being in front. The place tried for a new piece is two behind the one now first.
 */
void WorldBreakupStep(void)
{
    enum { JOLT_FRAMES = 3, SINKS = 0x20, BEAT_FRAMES = 8, MIDDLE = 0x80, FIRST_PICTURE = 1 };
    Piece *fresh;

    breakup.frames_to_jolt--;
    if (breakup.frames_to_jolt == 0) {
        breakup.height += SINKS;
        breakup.jolt_x = next_jolt();
        breakup.jolt_y = next_jolt();
        breakup.frames_to_jolt = JOLT_FRAMES;
    }

    world_beat.frames_left--;
    if (world_beat.frames_left == 0) {
        world_beat.second = !world_beat.second;
        world_beat.frames_left = BEAT_FRAMES;
    }
    world_pictures[AIRSHIP_PICTURE] = (WorldPicture){
        .shape = (u8)(FIRST_PICTURE + world_beat.second),
        .x = (s16)(MIDDLE + breakup.jolt_x),
        .y = (u8)(breakup.height / 256 + breakup.jolt_y)
    };

    for (unsigned i = 0; i < PIECES; i++) {
        Piece *piece = &breakup.pieces[(breakup.first + i) % PIECES];

        step_piece(piece);
        world_pictures[i] = (WorldPicture){ .shape = piece->shape, .x = (s16)(piece->x / 256), .y = piece->y };
    }

    breakup.first = (u8)((breakup.first + 1) % PIECES);
    fresh = &breakup.pieces[(breakup.first + PIECES - 2) % PIECES];
    if (fresh->shape == WORLD_NO_SHAPE) {
        start_piece(fresh);
    }
}
