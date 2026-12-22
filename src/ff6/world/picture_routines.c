/* The routines that move the world map's pictures: who is run, and the one that takes all away. */
#include "ff6.h"

/*
 * @routine EE:43BD WorldPictureRoutinesRun
 * WHAT IT DOES: Runs the routines that choose and place the world map's pictures for this frame.
 * HOW: $CA has four words, each the number of a routine or 0 for none. The number is doubled into
 * the table at EE:43DB. A routine may put another number into $CA to hand over to it.
 * WAITS: no.
 * Entry: the numbers in $CA to $D1. Exit: nothing.
 */
void WorldPictureRoutinesRun(void)
{
    u16 slot;

    for (slot = 0; slot != 8; slot += 2) {
        u16 routine = rd16(DP(world_picture_routines, slot));

        if (routine != 0) {
            WorldPictureRoutineTable((u16)(routine << 1));
        }
    }
}

/*
 * @routine EE:4F16 WorldPictureNone
 * WHAT IT DOES: Keeps the first two pictures off the screen.
 * HOW: Sets their numbers to 0.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void WorldPictureNone(void)
{
    wr16(world_picture_list, 0);
    wr16(world_picture_list + 8, 0);
}
