/*
 * message.h: what passes between the game's side of the sound and the music
 * code: requests as messages one way, and one small answer the other.
 */
#ifndef FF6_SOUND_MESSAGE_H
#define FF6_SOUND_MESSAGE_H

#include <stdatomic.h>

#include "system/types.h"

typedef enum SoundMessageKind {
    MESSAGE_START,              /* everything anew and silent */
    MESSAGE_SONG,               /* sound: the song; value: its volume; second_part, keep_before */
    MESSAGE_EFFECT,             /* sound: the effect; value: its side */
    MESSAGE_SYSTEM_SOUND,       /* sound: one of the small sounds */
    MESSAGE_VOLUME,             /* of the song, the effects or both; ticks, value */
    MESSAGE_EFFECT_SIDE,        /* ticks, value */
    MESSAGE_TEMPO,              /* ticks, value: struct Mix's tempo_scale */
    MESSAGE_PITCH,              /* ticks, value: struct Mix's pitch_scale */
    MESSAGE_JUMP,               /* the song goes on past the part it repeats */
    MESSAGE_STOP,               /* the song, the effects or both */
    MESSAGE_MONO,               /* on: mono, else stereo */
    MESSAGE_MUTE,               /* value: a bit for each voice that is to be silent */
    MESSAGE_PAUSE,              /* on, or go on */
    MESSAGE_FAST,               /* on: the song as fast as it will go */
    MESSAGE_TAKE_UP             /* it goes on from another state of its own (sound/sound_state.h) */
} SoundMessageKind;

typedef struct SoundMessage {
    u16 number;                 /* counts the messages, so that the answer can say which it has seen */
    u8 kind;
    bool song, effects;         /* which of them is meant */
    bool second_part;           /* the song's second set of tracks */
    bool keep_before;           /* keep the song now playing, to go on with later */
    bool on;
    u8 sound;
    u8 ticks;                   /* a change's time, in steps of 34 ms; 0 at once */
    s16 value;
} SoundMessage;

/* What the music code tells the game, brought up to date every step. */
typedef struct SoundAnswer {
    u16 taken;                  /* the last message it has carried out */
    u8 mark;                    /* the last mark the song has passed */
    u8 jumps_armed;             /* a bit for each track of the song that has still to take the jump asked for */
    u8 voices;                  /* a bit for each track the song still plays */
    u8 fade_left;               /* steps left of a fade of the song's volume */
    bool fading_out;            /* that fade ends in silence */
} SoundAnswer;
_Static_assert(sizeof(SoundAnswer) == 8, "read and written whole");
extern _Atomic SoundAnswer sound_answer;

/* ---- the game's side ---- */

void SoundSend(SoundMessage message);   /* gives it its number and sends it */
u16 SoundMessagesSent(void);            /* the number of the last one */
SoundAnswer SoundAnswerNow(void);       /* as it is once all messages are carried out */
void SoundExpect(SoundAnswer answer);   /* what the last message makes of it */
void SoundPlaySong(u8 song, u8 volume, bool second_part, bool keep_before);
void SoundSongStopped(void);            /* the song playing becomes the song before */
void SoundPlayAnew(void);               /* the song playing starts anew, with nothing else heard and no pause */
void SoundForgetSongs(void);            /* none is playing and none was, as at power on */

#endif
