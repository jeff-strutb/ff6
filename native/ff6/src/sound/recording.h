/*
 * recording.h: recorded music in place of the songs. The files are the player's own, one for each song, in the folder
 * "music" (data/own_files.h).
 *
 * They are those of the MSU-1 packs: "MSU1", then the frame that the end goes back to, in 32 bits, then 16-bit stereo
 * at 44100 Hz. The number at the end of a file's name is its song's.
 *
 * The song itself goes on unheard, with its marks, jumps and end, which the game's scenes go by. A song without a file
 * is heard as ever, and so is every effect.
 *
 * The files are read on the game's thread, ahead of what is played. The audio thread asks for a place in a file, and
 * plays from a ring as soon as that is there.
 */
#ifndef FF6_RECORDING_H
#define FF6_RECORDING_H

#include "system/types.h"

/* ---- the game's side ---- */

void recording_start(void);             /* once, when the data is there: looks for files, reads what was chosen */
void recording_update(void);            /* once an update: reads on */
bool recording_any(void);               /* there is a file for some song */
bool recording_chosen(void);            /* the player wants the recordings, where there are any */
void recording_switch(void);            /* to them or back. With no file yet it looks for them anew */

/* ---- the audio thread's ---- */

/* Where a song is in its recording: a part of the song, and kept aside with it. */
typedef struct Recording {
    u32 stream;                         /* the reading that it plays from; 0 when it has asked for none */
    u32 place;                          /* the frame of the file that is next; unheard, it may be past the end */
    u8 number;                          /* the file's; 0 for none */
    bool over;                          /* it was played to its end */
} Recording;

void RecordingBegin(u8 of_song);        /* the song begins */
void RecordingNextPart(void);           /* the song is to go on past the part it repeats */
void RecordingStep(void);               /* each step, before the voices */
void RecordingTakeUp(void);             /* the song is back: it was put aside, or in a quick save */
bool RecordingSounds(void);             /* the recording is heard, not the song */
bool RecordingEndsSong(void);           /* the game waits for the recording's end, not for the song's */
bool RecordingIsOver(void);             /* that end has come */
void recording_mix(float *lr, u32 frames);      /* adds it to the sound, at NSHVC_SOUND_FINE_HZ */

#endif
