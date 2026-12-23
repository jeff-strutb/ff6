/*
 * system.h: the frame. Each update is one frame of the original:
 *
 *   1. the pads are read;
 *   2. the frame work of the program that has the screen runs: what the
 *      original's vertical blank and line interrupts did for the game itself
 *      (counters, fades, scrolls, animated tiles, what was queued for the
 *      picture);
 *   3. the main program goes on from where it waited, to its next wait.
 *
 * draw() then shows the picture as the two left it (video/picture.h).
 *
 * Run-ahead: most programs draw in 3 what 2 shows a frame later, so that a button's answer is seen that much late. The
 * picture is therefore of the game run ahead by just so many updates, with the same buttons held, all of which is put
 * back before the next real one (state.h). As it is no more than that, what is seen is what would have been seen
 * anyway, only sooner. Only where a program shows some answers earlier than others, as a battle does its windows before
 * its hands, has the picture to be put right when a button changes, by a frame or two of the earlier ones.
 *
 * While the pause screen is up (pause/pause.h) none of the three happens, and the picture stays as far ahead as it was.
 * When the window takes another shape meanwhile, as a phone that is turned, the picture follows it by those steps ahead,
 * and has one where there was none.
 */
#ifndef FF6_SYSTEM_H
#define FF6_SYSTEM_H

#include "system/types.h"

enum { FRAMES_LATE_MOST = 3 };

typedef struct FrameWork {
    void (*run)(void);
    u8 frames_late;                     /* from the frame that reads a button to the first that shows its answer: 0 when
                                           the main program draws into the picture itself */
} FrameWork;

/* The frame work from the next frame on; NULL for none. Hands back the one before, for a program that lends the
   screen to another and takes it back. */
const FrameWork *system_frame_work(const FrameWork *work);
const FrameWork *system_frame_work_now(void);   /* whose program has the screen; NULL: nobody's */

/* Starts the game again from power on, at the next frame. The calling routine returns flow_wait(). */
void system_restart(void);

#endif
