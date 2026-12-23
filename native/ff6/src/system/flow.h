/*
 * flow.h: routines that take more than one frame, each wait an explicit state.
 *
 * The game's main program is one chain of calls: the field calls the battle,
 * the battle asks the display for an animation, the animation waits a frame.
 * update() must return every frame, so a routine that waits returns FLOW_WAITS
 * all the way up, and the next frame the chain is run again from its top. Each
 * routine on it goes on from the step it had reached, kept in its flow record.
 *
 *     Flow FadeOutAndLeave(u8 speed)
 *     {
 *         enum { START, FADING, SHOWN };
 *         struct { u8 left; } *k;
 *         FlowStep *step = FLOW_ENTER(k);
 *
 *         switch (step->at) {
 *         case START:
 *             k->left = 30;
 *             step->at = FADING;
 *             // fall through
 *         case FADING:
 *             if (ScreenFade(speed) == FLOW_WAITS) {
 *                 return FLOW_WAITS;
 *             }
 *             step->at = SHOWN;
 *             // fall through
 *         case SHOWN:
 *             if (k->left != 0) {
 *                 k->left--;
 *                 return flow_wait();
 *             }
 *         }
 *         return flow_done();
 *     }
 *
 * The rules:
 *  - Whatever must live across a wait is in the record `k`, never in a local.
 *    The record is all zeros when the routine is entered anew. It holds no
 *    pointers, which would lead nowhere from a quick save (system/state.h).
 *  - The step that calls a routine that waits begins with that call: all of the
 *    step before the call would run again each frame. Set step->at first.
 *  - The arguments of a call that waits are the same on every frame of it, or
 *    are read by the callee only in its first step.
 *  - Every way out is flow_wait(), flow_done(), or passing on a callee's
 *    FLOW_WAITS.
 *  - A result goes back through a pointer or the area's state, written before
 *    flow_done().
 *  - A routine that never waits is an ordinary function and has none of this.
 */
#ifndef FF6_FLOW_H
#define FF6_FLOW_H

#include "system/types.h"

typedef enum { FLOW_DONE, FLOW_WAITS } Flow;

enum { FLOW_DEPTH = 48, FLOW_KEEP = 192 };

typedef struct FlowStep {
    u16 at;                             /* the step the routine has reached; 0 when entered anew */
    _Alignas(max_align_t) u8 keep[FLOW_KEEP];
} FlowStep;

FlowStep *flow_enter(size_t keep_size); /* use FLOW_ENTER, or FLOW_ENTER_PLAIN for a routine that keeps nothing */
Flow flow_wait(void);                   /* the rest of this frame is over */
Flow flow_wait_frames(u16 *left);       /* waits while *left is not 0, one less each frame; then FLOW_DONE (not flow_done) */
Flow flow_done(void);                   /* the calling routine has finished: its record is dropped */

#define FLOW_ENTER(k) flow_enter_keep(sizeof *(k), (void **)&(k))
#define FLOW_ENTER_PLAIN() flow_enter(0)
FlowStep *flow_enter_keep(size_t keep_size, void **keep);

/* One frame of the main program: runs the chain from its top. */
void flow_run(Flow (*top)(void));
/* Drops the whole chain, so that the next flow_run starts `top` anew. Only the loop calls it. */
void flow_restart(void);

#endif
