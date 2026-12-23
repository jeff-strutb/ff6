/* sound_parts.h: the forms of songs and instruments (the game's src/data/sound_tables.h), for convert_sound.c and
 * bonus_music.c. */
#ifndef CONVERT_SOUND_PARTS_H
#define CONVERT_SOUND_PARTS_H

#include "parts.h"

/* The kinds of an event, in the order of the game's SoundEventKind. */
typedef enum Kind {
    NOTE, TIE, REST, END, VOLUME, VOLUME_FADE, PAN, PAN_FADE, SLIDE, VIBRATO, VIBRATO_OFF, TREMOLO, TREMOLO_OFF,
    PAN_LOOP, PAN_LOOP_OFF, NOISE_RATE, NOISE, PITCH_MOD, ECHO, OCTAVE, OCTAVE_STEP, TRANSPOSE, TRANSPOSE_STEP, DETUNE,
    INSTRUMENT, ATTACK, DECAY, SUSTAIN_LEVEL, SUSTAIN_RATE, ENVELOPE_RESET, LOOP_START, LOOP_END, SLUR_ON, SLUR_OFF,
    ROLL_ON, ROLL_OFF, LENGTH, EFFECT_TRACK, TEMPO, TEMPO_FADE, ECHO_VOLUME, ECHO_VOLUME_FADE, SONG_VOLUME,
    JUMP_ON_PASS, JUMP, ECHO_FEEDBACK, ECHO_FILTER, MARK_RAISE, MARK_CLEAR, OWN_VOLUME, JUMP_IF_ARMED
} Kind;

#define EVENT_BYTES 12          /* SoundEvent */
#define SONG_BYTES 68           /* SoundSong */
#define INSTRUMENT_BYTES 20     /* SoundInstrument */
#define NO_TRACK 0xFFFFFFFFu

/* Instruments that are always there, and then those of the songs. */
#define FIXED_INSTRUMENTS 8
#define SONG_SAMPLES 63

#endif
