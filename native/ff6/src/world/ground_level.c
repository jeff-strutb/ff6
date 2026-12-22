/* The matrix of the turned layer, line by line, for a ground that is seen without being turned. */
#include "world/world_flight.h"
#include "world/world_ground.h"

WorldGroundLine world_matrix[SCREEN_LINES];

/* The first line of the ground on the screen, how many there are, and what the scale of the first is worked out from. A
   ground of more lines than the screen has begins above it, and only what is in sight is worked out. One of no lines at
   all has nothing to work out. */
GroundRun ground_run_start(const WorldGroundView *view)
{
    GroundRun run = { .first = 0, .count = view->lines, .scale = view->scale, .distance = view->distance_first };

    if (view->lines == 0) {
        return run;
    }
    run.step = (view->distance_last - view->distance_first) / view->lines;
    if (view->lines > SCREEN_LINES) {
        run.distance = (u16)(run.distance + (view->lines - SCREEN_LINES) * run.step);
        run.count = SCREEN_LINES;
    } else {
        run.first = (u16)(SCREEN_LINES - view->lines);
    }
    return run;
}

/* The scale of the run's present line, 8.8; then it goes on to the next. A line at no distance has the scale 0xFFFF,
   which the turned layer takes for a very small one, below 0. */
u16 ground_run_scale(GroundRun *run)
{
    u16 whole = run->distance >> 8;
    u16 scale = whole == 0 ? 0xFFFF : run->scale / whole;

    run->distance = (u16)(run->distance + run->step);
    return scale;
}

void ground_level(const WorldGroundView *view, WorldGroundLine *lines)
{
    GroundRun run = ground_run_start(view);

    for (unsigned i = 0; i < run.count; i++) {
        s16 scale = (s16)ground_run_scale(&run);

        lines[run.first + i] = (WorldGroundLine){ .a = scale, .b = 0, .c = 0, .d = scale };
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
