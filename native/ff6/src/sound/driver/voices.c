/*
 * voices.c: what a voice sounds like between its notes: volume, side and
 * pitch as fades, slides, vibrato, tremolo and wandering move them.
 */
#include "sound/driver/driver.h"

/* One tick of a pitch slide. */
static void step_slide(Track *track)
{
    if (track->slide_step == 0) {
        return;
    }
    track->pitch += (u32)track->slide_step;
    track->slide_ticks--;
    if (track->slide_ticks == 0) {
        track->slide_step = 0;
    }
    voices[track->voice].pitch_changed = true;
}

/* One tick of a track that wanders, which turns round at the end of its time. */
static void step_pan_loop(Track *track)
{
    PanLoop *loop = &track->pan_loop;
    int before = loop->level >> 8;

    if (!loop->on) {
        return;
    }
    loop->level = (s16)(loop->level + loop->step);
    if (loop->level >> 8 != before) {
        voices[track->voice].volume_changed = true;
    }
    loop->timer--;
    if (loop->timer == 0) {
        loop->timer = loop->rate;
        loop->step = (s16)-loop->step;
    }
}

/*
 * @routine SPC:0654 StepTrackFades
 * WHAT IT DOES: One tick of everything that moves in a track by itself: the delays of vibrato and tremolo, the fades of
 * volume and side, the pitch slide, the wandering.
 */
void StepTrackFades(Track *track)
{
    if (track->vibrato.delay_left != 0) {
        track->vibrato.delay_left--;
    }
    if (track->tremolo.delay_left != 0) {
        track->tremolo.delay_left--;
    }
    if (fade_tick(&track->volume)) {
        voices[track->voice].volume_changed = true;
    }
    if (fade_tick(&track->pan)) {
        voices[track->voice].volume_changed = true;
    }
    step_slide(track);
    step_pan_loop(track);
}

/*
 * @routine SPC:0961 TurnLfo
 * WHAT IT DOES: Turns a vibrato or tremolo round at the end of a swing, and lets one that still grows get deeper.
 * HOW: The first two shapes swing up from the note and back, or down and back, and grow by a quarter on the turns that
 * leave the note. The third grows on every turn, to twice its step, which takes it from one side of the note to the
 * other. Without a delay it has nothing to grow by, and swings like the first: the songs and effects are written for that.
 */
static void TurnLfo(Lfo *lfo)
{
    s32 next = -lfo->step_now;
    s32 quarter = next < 0 ? -(lfo->step / 4) : lfo->step / 4;

    if (lfo->growth != 0) {
        lfo->growth--;
        if (lfo->shape == LFO_BOTH || (next < 0) == (lfo->shape == LFO_DOWN)) {
            next += quarter;
        }
    }
    lfo->step_now = next;
}

/* One step of the vibrato and what it adds to the pitch: up to 15 256ths of it. At the very top of the full depth it
   turns over to as much below the note, a snap that many effects have in their sound. */
static void step_vibrato(Track *track)
{
    enum { FULL_SWING = 15 };
    Lfo *vibrato = &track->vibrato;
    int before = vibrato->level >> 8;

    vibrato->level = (s16)(vibrato->level + vibrato->step_now);
    if (vibrato->level >> 8 != before) {
        int level = (s16)(vibrato->level * 2);
        int swing = (int)(track->pitch >> 8 & 0xFFFF) * FULL_SWING >> 8;
        int bend = ((level >> 8) * swing >> 8) + ((level & 0xFF) * (swing >> 8) >> 8);

        if (bend != track->vibrato_pitch) {
            track->vibrato_pitch = (s16)bend;
            voices[track->voice].pitch_changed = true;
        }
    }
    vibrato->timer--;
    if (vibrato->timer == 0) {
        vibrato->timer = vibrato->rate;
        TurnLfo(vibrato);
    }
}

/* One step of the tremolo. */
static void step_tremolo(Track *track)
{
    Lfo *tremolo = &track->tremolo;
    int before = tremolo->level >> 8;

    tremolo->level = (s16)(tremolo->level + tremolo->step_now);
    if (tremolo->level >> 8 != before) {
        voices[track->voice].volume_changed = true;
    }
    tremolo->timer--;
    if (tremolo->timer == 0) {
        tremolo->timer = tremolo->rate;
        TurnLfo(tremolo);
    }
}

static int within(int value, int most)
{
    return value < 0 ? 0 : value > most ? most : value;
}

/*
 * @routine SPC:0FD4 AddPan
 * WHAT IT DOES: Where a track stands, from 0 left to 255 right: its own place, moved for an effect by the side the game
 * gave it, and by its wandering, each time no further than the end. In mono, and for the menus' small sounds, the
 * middle.
 */
static int AddPan(const Track *track)
{
    enum { MIDDLE = 0x80, IN_MIDDLE = 0x7F, RIGHT = 0xFF };
    int pan = fade_value(&track->pan);

    if (mix.mono || track->use == TRACK_SYSTEM_SOUND) {
        return IN_MIDDLE;
    }
    if (track->of_effects) {
        pan = within(pan + fade_value(&mix.effect_side) - MIDDLE, RIGHT);
    }
    return within(pan + (track->pan_loop.level >> 8), RIGHT);
}

/* How loud a track is, 0 to 127: its volume, its tremolo, and the volumes over it. */
static int volume_of(const Track *track)
{
    enum { LOUDEST = 0x7F, FULL = 0xFF };
    int volume = fade_value(&track->volume);
    int tremolo = track->tremolo.level >> 8;

    if (tremolo > 0) {
        volume = within(volume + (2 * tremolo * volume >> 8), LOUDEST);
    } else if (tremolo < 0) {
        volume = volume * (256 + 2 * tremolo) >> 8;
    }
    switch ((TrackUse)track->use) {
    case TRACK_EFFECT:
        return volume * fade_value(&mix.effect_volume) >> 8;
    case TRACK_SYSTEM_SOUND:
        return volume * FULL >> 8;
    default:
        volume = volume * fade_value(&mix.song_volume) >> 8;
        return track->own_volume ? volume : volume * song.volume >> 8;
    }
}

/*
 * @routine SPC:0888 WriteVoiceVolume
 * WHAT IT DOES: Works out how loud a voice is on the left and on the right.
 */
static void WriteVoiceVolume(const Track *track)
{
    enum { RIGHT = 0xFF };
    int pan = AddPan(track);
    bool silent = (mix.muted >> track->voice & 1) != 0 || (!track->of_effects && RecordingSounds());
    int volume = silent ? 0 : volume_of(track);

    synth_volume(track->voice, (float)(volume * (RIGHT - pan) >> 8) / 128.0f, (float)(volume * pan >> 8) / 128.0f);
}

/*
 * @routine SPC:0745 UpdateVoice
 * WHAT IT DOES: One step of a sounding voice: moves its vibrato and tremolo once their delays are over, and works out
 * its volume and pitch if they have changed.
 */
void UpdateVoice(Track *track)
{
    Voice *voice = &voices[track->voice];

    if (track->vibrato.depth != 0 && track->vibrato.delay_left == 0) {
        step_vibrato(track);
    }
    if (track->tremolo.depth != 0 && track->tremolo.delay_left == 0) {
        step_tremolo(track);
    }
    if (voice->volume_changed) {
        voice->volume_changed = false;
        WriteVoiceVolume(track);
    }
    if (voice->pitch_changed) {
        voice->pitch_changed = false;
        WriteVoicePitch(track);
    }
}
