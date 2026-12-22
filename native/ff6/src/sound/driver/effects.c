/*
 * effects.c: game effects, which take up to two of the upper four voices from
 * the song, and the menus' small sounds, which take one more.
 */
#include "sound/driver/driver.h"

static bool effect_plays(const Track *track)
{
    return track->use == TRACK_EFFECT;
}

/* Ends what a track played and lets its voice go. */
static void let_go(Track *track)
{
    StopTrack(track);
    track->hold = false;
    track->slur = false;
    track->roll = false;
    voices[track->voice].key_on = false;
    voices[track->voice].key_off = true;
}

/* Gives a track its voice, whatever had it before, and starts it anew, in octave 3 with instrument 4. The voice has two
   ticks to fall silent. */
static void take_voice(Track *track, TrackUse use, u32 first_event)
{
    enum { FIRST_WAIT = 2, OCTAVE = 3, INSTRUMENT = 4 };

    let_go(track);
    ResetTrack(track, first_event);
    track->wait = FIRST_WAIT;
    track->use = (u8)use;
    track->octave = OCTAVE;
    SetInstrument(track, INSTRUMENT);
}

/* The track an effect starts on: the highest that the effect before has, or, when none plays, the highest without a
   small sound. Only the upper two are looked at, and else it is the one below them. */
static unsigned track_for_effect(void)
{
    bool any = false;
    unsigned i;

    for (i = 0; i < EFFECT_TRACKS; i++) {
        any = any || effect_plays(&effect_tracks[i]);
    }
    for (i = EFFECT_TRACKS - 1; i > 1; i--) {
        const Track *track = &effect_tracks[i];

        if (any ? effect_plays(track) : track->use != TRACK_SYSTEM_SOUND) {
            break;
        }
    }
    return i;
}

/*
 * @routine SPC:0B3D PlayEffect
 * @routine SPC:1616 FindEffectTrack
 * WHAT IT DOES: Plays a game effect on one or two voices of its own, in place of the effect that played before.
 * HOW: Its second track gets the higher voice, its first the next one down. The side is the whole effect's, and ends a
 * move from side to side that was under way. Nothing happens while the sound is paused.
 */
void PlayEffect(u8 number, u8 side)
{
    unsigned at = track_for_effect();

    if (SoundsPaused()) {
        return;
    }
    for (unsigned i = 0; i < EFFECT_TRACKS; i++) {
        if (effect_plays(&effect_tracks[i])) {
            let_go(&effect_tracks[i]);
        }
    }
    for (int part = EFFECT_PARTS - 1; part >= 0; part--) {
        u32 first_event = sound_effects[number].tracks[part];
        Track *track = &effect_tracks[at];

        if (first_event == NO_TRACK) {
            continue;
        }
        take_voice(track, TRACK_EFFECT, first_event);
        at--;
    }
    fade_set(&mix.effect_side, side);
}

/*
 * @routine SPC:0BF1 PlaySystemSound
 * WHAT IT DOES: Plays one of the menus' small sounds, at full volume in the middle whatever the volumes are set to.
 * HOW: It takes the highest of the upper four voices that is free, or, when none is, the highest that another small
 * sound has; an effect has two at the most, so there is one. Nothing happens while the sound is paused.
 */
void PlaySystemSound(u8 number)
{
    Track *chosen = NULL;

    if (SoundsPaused() || system_sound_tracks[number] == NO_TRACK) {
        return;
    }
    for (int i = EFFECT_TRACKS - 1; i >= 0 && (chosen == NULL || chosen->use != TRACK_STOPPED); i--) {
        Track *track = &effect_tracks[i];

        if (track->use == TRACK_STOPPED || (track->use == TRACK_SYSTEM_SOUND && chosen == NULL)) {
            chosen = track;
        }
    }
    if (chosen != NULL) {
        take_voice(chosen, TRACK_SYSTEM_SOUND, system_sound_tracks[number]);
    }
}
