/* flow.c: the chain of routines that wait (flow.h). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "system/flow.h"

static FlowStep steps[FLOW_DEPTH];
static unsigned depth;          /* records entered so far in this frame's run */
static unsigned live;           /* records that hold a step from before */

FlowStep *flow_enter(size_t keep_size)
{
    FlowStep *step;

    if (depth == FLOW_DEPTH || keep_size > FLOW_KEEP) {
        fprintf(stderr, "flow: the chain is too deep (%u) or a record too large (%zu)\n", depth, keep_size);
        abort();
    }
    step = &steps[depth];
    if (depth >= live) {
        memset(step, 0, sizeof *step);
        live = depth + 1;
    }
    depth++;
    return step;
}

FlowStep *flow_enter_keep(size_t keep_size, void **keep)
{
    FlowStep *step = flow_enter(keep_size);

    *keep = step->keep;
    return step;
}

Flow flow_wait(void)
{
    return FLOW_WAITS;
}

Flow flow_wait_frames(u16 *left)
{
    if (*left == 0) {
        return FLOW_DONE;
    }
    (*left)--;
    return FLOW_WAITS;
}

Flow flow_done(void)
{
    depth--;
    live = depth;
    return FLOW_DONE;
}

void flow_run(Flow (*top)(void))
{
    depth = 0;
    if (top() == FLOW_DONE) {
        live = 0;
    }
}

void flow_restart(void)
{
    depth = 0;
    live = 0;
}
