/* The matrix of the turned layer, line by line, for a ground that is seen without being turned. */
#include "world/world_flight.h"
#include "world/world_ground.h"

static WorldGroundLine matrix_rows[LINES_LAST - LINES_FIRST + 1];
WorldGroundLine *const world_matrix = &matrix_rows[-LINES_FIRST];

int world_ground_first_line(void)
{
    return SCREEN_LINES - world_view.ground.lines - world_view.ground.lines_over;
}

/* The first line of the ground, and what the scale of the first is worked out from. A ground that fills the screen, or
   more lines than that, goes on over it to the picture's top. One of no lines at all has nothing to work out. */
GroundRun ground_run_start(const WorldGroundView *view)
{
    GroundRun run = { .first = LINES_LAST + 1, .scale = view->scale, .distance = view->distance_first };

    if (view->lines == 0) {
        return run;
    }
    run.step = (view->distance_last - view->distance_first) / view->lines;
    run.first = SCREEN_LINES - view->lines;
    run.own_first = run.first < 0 ? 0 : run.first;
    if (run.first <= 0) {
        run.distance += (LINES_FIRST - run.first) * run.step;
        run.first = LINES_FIRST;
    } else {
        run.distance -= view->lines_over * run.step;
        run.first -= view->lines_over;
    }
    return run;
}

/* The scale of the run's present line, 8.8; then it goes on to the next. A line at no distance has the scale 0xFFFF,
   which the turned layer takes for a very small one, below 0. Over the lines that the original had the ground comes to
   no horizon: from LEAST on its lines are all as far away. */
u16 ground_run_scale(GroundRun *run)
{
    enum { LEAST = 0x0800 };
    s32 distance = run->distance;
    s32 whole;

    if (run->first < run->own_first && distance < LEAST) {
        distance = LEAST;
    }
    whole = distance >> 8;
    run->distance += run->step;
    return whole == 0 ? 0xFFFF : (u16)(run->scale / whole);
}

void ground_level(const WorldGroundView *view, WorldGroundLine *lines)
{
    GroundRun run = ground_run_start(view);

    for (; run.first <= LINES_LAST; run.first++) {
        s16 scale = (s16)ground_run_scale(&run);

        lines[run.first] = (WorldGroundLine){ .a = scale, .b = 0, .c = 0, .d = scale };
    }
}

/*
 * @routine EE:3E51 WorldGroundMatrixLevel
 * WHAT IT DOES: Works out the matrix of every line of the ground for views in which the ground is not turned: each line
 * has a scale and no rotation.
 * HOW: The distance goes from that of the first line to that of the last in even steps, and a line's scale is the
 * view's divided by the whole part of its distance.
 */
void WorldGroundMatrixLevel(void)
{
    ground_level(&world_view.ground, world_matrix);
}
