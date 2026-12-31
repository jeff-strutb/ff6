/*
 * driver.h: the rules of the music and the effects, on the audio thread.
 *
 * A song has eight tracks, one for each voice. The effects have four, for the
 * upper four voices: a game effect plays on up to two of them, a small sound of
 * the menus on one. An effect takes the voice from the song, whose track goes on
 * unheard and has the voice back with its next note.
 *
 * Everything runs in steps of 4.875 ms. Music ticks and effect ticks are
 * counted out of them, each at a tempo of its own.
 */
#ifndef FF6_SOUND_DRIVER_H
#define FF6_SOUND_DRIVER_H

#include "data/sound_tables.h"
#include "sound/message.h"
#include "sound/recording.h"
#include "sound/synth.h"
#include "system/types.h"

/* ---- levels that fade ---- */

/* A level in 256ths and what a fade adds to it each tick. */
typedef struct Fade { s32 level, step; s16 target; u8 ticks_left; } Fade;

static inline int fade_value(const Fade *fade) { return fade->level >> 8; }     /* whole, rounded down */

void fade_set(Fade *fade, int value);           /* at once; a fade under way is over */
void fade_start(Fade *fade, int value, u8 ticks);   /* 0 ticks: at once */
bool fade_tick(Fade *fade);                     /* one tick, if a fade is under way; true when the whole part changed */

/* ---- tracks ---- */

typedef struct Envelope { u8 attack, decay, sustain_level, sustain_rate; } Envelope;    /* as in SoundInstrument */

/* A place the track goes back to. */
typedef struct Loop {
    u32 start;
    u8 passes_left;             /* 0: for ever */
    u8 pass;                    /* the one it is in, from 1 */
} Loop;

/* Which way a vibrato or tremolo swings from the note. */
typedef enum LfoShape { LFO_UP, LFO_DOWN, LFO_BOTH } LfoShape;

typedef struct Lfo {
    u8 depth;                   /* 1 to 64; 0: none */
    u8 shape;                   /* LfoShape */
    u8 delay, delay_left;       /* ticks from a note until it sets in */
    u8 rate, timer;             /* steps from one turn to the next; 0 counts as 256 */
    u8 growth;                  /* turns on which it still gets deeper */
    s32 step;                   /* what a step adds at full depth, in 256ths */
    s32 step_now;               /* what it adds now, with its direction */
    s16 level;                  /* where it is, in 256ths */
} Lfo;

/* A track that wanders from side to side. */
typedef struct PanLoop {
    bool on;
    u8 rate, timer;             /* ticks from one turn to the next; 0 counts as 256 */
    s16 step, level;            /* in 256ths */
} PanLoop;

typedef enum TrackUse { TRACK_STOPPED, TRACK_SONG, TRACK_EFFECT, TRACK_SYSTEM_SOUND } TrackUse;

enum { LOOP_SLOTS = 4 };

typedef struct Track {
    u8 voice;
    bool of_effects;            /* one of the four, not of the song */
    u8 use;                     /* TrackUse */
    bool paused;

    u32 next;                   /* its next event */
    u8 wait;                    /* ticks to that */
    u8 loop;                    /* the loop it is in; the four are used in a ring */
    Loop loops[LOOP_SLOTS];

    u8 octave;
    s8 transpose, detune;
    u8 instrument;
    u16 tuning;
    Envelope envelope;

    u8 note;                    /* the semitone that sounds */
    u32 pitch;                  /* its pitch in 256ths */
    s8 slide_way;               /* semitones that the next note slides by; 0: none */
    u16 slide_ticks;            /* the time of the slide */
    s32 slide_step;             /* what it adds to the pitch each tick */

    Fade volume, pan;
    PanLoop pan_loop;
    Lfo vibrato, tremolo;
    s16 vibrato_pitch;          /* what the vibrato adds to the pitch */

    bool sounds;                /* it has a note under way */
    bool hold;                  /* the note goes on into the next event */
    bool slur, slurred;         /* notes run into each other; the first of them has been struck */
    bool roll;                  /* notes are struck but not let go */
    bool noise, pitch_mod, echo;
    bool own_volume;            /* the song's volume leaves it alone */
    bool jump_armed;            /* it takes the next jump that waits for the game */
} Track;

static inline bool track_plays(const Track *track) { return track->use != TRACK_STOPPED && !track->paused; }

/* ---- the song ---- */

/* All that is kept when a song is put aside. */
typedef struct Song {
    Track tracks[SONG_TRACKS];
    Fade tempo;                 /* what a step adds to the clock */
    u8 clock;                   /* a music tick each time it runs over 255 */
    u8 volume;
    u8 noise_rate;
    u8 mark;                    /* a count that the game waits for */
    Fade echo_volume, echo_feedback, echo_filter[ECHO_TAPS];    /* 128 is all of the sound */
    Recording recording;        /* what is heard in its place, if there is a file */
} Song;
extern Song song;

/* ---- what is not the song's ---- */

enum { EFFECT_TRACKS = 4, FIRST_EFFECT_VOICE = 4 };
extern Track effect_tracks[EFFECT_TRACKS];
extern u8 effect_noise_rate;

/* A voice's work until the next step. */
typedef struct Voice {
    bool key_on, key_off;
    bool volume_changed, pitch_changed;
    u8 instrument;              /* the one its next note starts with */
} Voice;
extern Voice voices[SYNTH_VOICES];

/* What the game sets: volumes and side with their fades, and the two ratios. A ratio is 0 for the song as it is
   written; above that twice its 256ths are added, below that its 256ths are taken away. */
typedef struct Mix {
    Fade song_volume, effect_volume, effect_side;
    Fade tempo_scale, pitch_scale;
    bool fading_out;            /* the song's volume was last sent to silence */
    bool mono;
    bool held;                  /* paused: the recording waits */
    u8 muted;                   /* a bit for each silent voice */
    bool fast;
} Mix;
extern Mix mix;

extern u8 song_number;          /* the song playing, or SOUND_NO_SONG */
extern u8 song_loaded;          /* the last song started, still so when it has stopped */

/* The voice's effect track when an effect or small sound has the voice, paused or not, else NULL. */
static inline Track *effect_on_voice(unsigned v)
{
    Track *track = v < FIRST_EFFECT_VOICE ? NULL : &effect_tracks[v - FIRST_EFFECT_VOICE];

    return track != NULL && track->use != TRACK_STOPPED ? track : NULL;
}

/* ---- the routines, by file ---- */

/* main.c */
void DriverStart(void);

/* commands.c */
void RunMessage(const SoundMessage *message);
void StopSounds(bool of_song, bool of_effects);
bool SoundsPaused(void);
void change_all_volumes(void);

/* songs.c */
void StartSong(u8 number, bool second_part, u8 volume);
void SaveSong(void);
void ForgetSavedSong(void);
void ResetTrack(Track *track, u32 first_event);

/* effects.c */
void PlayEffect(u8 number, u8 side);
void PlaySystemSound(u8 number);

/* tracks.c */
void StepTrack(Track *track);
void StopTrack(Track *track);

/* track_jumps.c */
void JumpOnPass(Track *track, const SoundEvent *event);
void StartLoop(Track *track, u8 passes);
void EndLoop(Track *track);
void JumpIfArmed(Track *track, const SoundEvent *event);
SoundEventKind FindNextNote(Track *track);

/* track_notes.c */
void SetSlide(Track *track, u8 ticks, s8 semitones);
void SetInstrument(Track *track, u8 instrument);
void WriteInstrument(const Track *track);
void WriteEnvelope(const Track *track);
void ResetEnvelope(Track *track);

/* track_levels.c */
void FadeTrackVolume(Track *track, u8 ticks, u8 value);
void FadeTrackPan(Track *track, u8 ticks, u8 value);

/* track_lfo.c */
void SetVibrato(Track *track, const SoundEvent *event);
void RestartVibrato(Track *track);
void StopVibrato(Track *track);
void SetTremolo(Track *track, const SoundEvent *event);
void RestartTremolo(Track *track);
void StopTremolo(Track *track);
void SetPanLoop(Track *track, u8 ticks, s8 depth);
void StopPanLoop(Track *track);

/* track_switches.c */
void SetNoiseFrequency(const Track *track, u8 rate);
void SlurOn(Track *track);
void RollOn(Track *track);

/* pitch.c */
u16 WorkOutPitch(const Track *track);
void WriteVoicePitch(const Track *track);

/* voices.c */
void StepTrackFades(Track *track);
void UpdateVoice(Track *track);

/* song_fades.c */
void StepSongFades(void);
void FadeEchoFilter(u8 ticks, u8 filter);

/* sound_fades.c, with the fades above */
void SetVolumes(bool of_song, bool of_effects, u8 ticks, u8 value);
void SetEffectPan(u8 ticks, u8 value);
void SetTempoScale(u8 ticks, s8 value);
void SetPitchScale(u8 ticks, s8 value);
void StepSoundFades(void);

#endif
