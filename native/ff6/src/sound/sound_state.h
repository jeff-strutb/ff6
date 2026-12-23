/*
 * sound_state.h: the sound program as it stands, for the quick save (system/quick_save.h): the song in the middle of
 * its bar, with every note that sounds.
 *
 * It runs on the audio thread, so nobody else can look at it. It puts a copy of itself aside whenever it is paused, and
 * takes another one up when it is told to. Both are asked for by the pause screen alone.
 */
#ifndef FF6_SOUND_STATE_H
#define FF6_SOUND_STATE_H

#include "system/types.h"

void sound_state_start(void);           /* once, before the game */

size_t sound_state_size(void);
/* As a file has it. False: it is not paused, or has not got to it yet. `state` is on an 8 byte boundary. */
bool sound_state_copy(u8 *state);
bool sound_state_unpack(u8 *state);     /* back from a file; false: it is not good */
/* It goes on from there once the pause is over. From NULL the song that plays starts anew, after the game's own state
   has been put back. */
void sound_state_take(const u8 *state);

/* ---- for the sound program ---- */

void sound_state_hold(u16 number);      /* the message that has paused it */
void sound_state_take_up(void);

#endif
