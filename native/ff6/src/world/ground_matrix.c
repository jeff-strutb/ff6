/* The ground's perspective: the matrix of the turned layer for every line of the picture. */
#include "world/world_flight.h"
#include "world/world_ground.h"

/*
 * @routine EE:3A80 WorldGroundPerspective
 * WHAT IT DOES: Works out the matrix of each line of the ground from the heading and the distances of the first and the
 * last line, so that the map lies flat to the horizon.
 * HOW: Each line's scale (ground_run_scale) is multiplied by the cosine and the sine of the heading, in 256ths. The
 * tables have the sizes for half a turn; the signs follow from the quarter the heading is in.
 */
void WorldGroundPerspective(void)
{
    enum { QUARTER_TURN = 90, HALF_TURN = 180 };
    u16 heading = world_heading();
    u16 angle = heading >= HALF_TURN ? heading - HALF_TURN : heading;
    s32 sine = world_sine_table[angle];
    s32 cosine = world_cosine_table[angle];
    GroundRun run = ground_run_start(&world_view.ground);

    if (heading >= HALF_TURN) {
        sine = -sine;
    }
    if (heading >= QUARTER_TURN && heading < HALF_TURN + QUARTER_TURN) {
        cosine = -cosine;
    }
    for (; run.first <= LINES_LAST; run.first++) {
        s32 scale = ground_run_scale(&run);
        s16 along = (s16)(scale * cosine / 256);    /* the fraction is dropped, whatever the sign */
        s16 aside = (s16)(scale * sine / 256);

        world_matrix[run.first] = (WorldGroundLine){ .a = along, .b = aside, .c = (s16)-aside, .d = along };
    }
}
