/*
 * sound.h: what the game asks of the sound program, and what it hears back.
 * The sound program itself is the music code on the audio thread
 * (sound/driver/) with the synthesizer it plays (sound/synth.h); a request is a
 * message to it and never waits.
 */
#ifndef FF6_SOUND_H
#define FF6_SOUND_H

#include "system/types.h"

/* A request as the game's scripts and tables hold it: a command and up to three operands. */
typedef struct SoundRequestData { u8 command, operands[3]; } SoundRequestData;

/* Commands. 0x18 is an effect, 0x20 to 0x2F are the menus' small sounds; 0x30 to 0x3F are short for songs 0 to
   15 at full volume; 0x80 up are settings of the sound program (fades, volume, side, speed, pitch, pause). */
enum {
    SOUND_SONG = 0x10,                  /* operands: song, volume */
    SOUND_SONG_FROM_MARK = 0x14,        /* the same, and the song now playing is kept as it stands: when it is asked for
                                           again it goes on from there */
    SOUND_EFFECT = 0x18,                /* operands: effect, side (0x80 the middle) */
    SOUND_SONG_SHORT = 0x30,
    SOUND_STOP_ALL = 0xF0, SOUND_STOP_SONG = 0xF1, SOUND_PAUSE = 0xF5
};
enum { SOUND_NO_SONG = 0xFF, SOUND_MIDDLE = 0x80, SOUND_FULL = 0xFF };

/* At power on: the sound program's start, silent. */
void SoundStart(void);
/* Carries out one request, by the original's rules for each kind of command. The third operand means nothing. */
void SoundRequest(u8 command, u8 operand_1, u8 operand_2, u8 operand_3);
/* A command straight to the sound program, past the rules above, as the battle and the world map send their effects. */
void SoundSendDirect(u8 command, u8 operand_1, u8 operand_2, u8 operand_3);

u8 SoundSongBefore(void);               /* the song that played before the one playing now */
void SoundForgetPlayingSong(void);      /* no song counts as playing, so that asking for the same one starts it; the
                                           sound goes on, and the song before stays as it is */

/* What the sound program tells the game of its own state. After a request these answer for it at once, before the
   sound has got to it. */
u8 SoundSongMark(void);                 /* the last mark the song has passed */
u8 SoundJumpArmed(void);                /* not 0 while a jump the game asked for waits for its place in the song */
u8 SoundSongVoices(void);               /* a bit for each voice of the song still playing, or while it fades to silence
                                           the steps left; 0 when it is over */

/* The music code, for system/main.c. The rules run a step every 4.875 ms, 205.13 times a second. sound_mix counts the
   steps in the frames it makes, so that they are exact; sound_tick only takes the game's requests, about as often. */
enum { SOUND_TICK_HZ = 205, SOUND_QUEUE_BYTES = 65536 };
void sound_tick(void);
void sound_mix(float *lr, u32 frames);  /* the rules and the synthesizer they play, added into the engine's stream */

#endif
