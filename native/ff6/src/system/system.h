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
 * While the pause screen is up (pause/pause.h) none of the three happens.
 */
#ifndef FF6_SYSTEM_H
#define FF6_SYSTEM_H

#include "system/types.h"

typedef void (*FrameWork)(void);

/* The frame work from the next frame on; NULL for none. Hands back the one before, for a program that lends the
   screen to another and takes it back. */
FrameWork system_frame_work(FrameWork work);

/* Starts the game again from power on, at the next frame. The calling routine returns flow_wait(). */
void system_restart(void);

#endif
