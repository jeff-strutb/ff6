/*
 * songs.c: starting a song, and keeping one aside to go back to.
 */
#include "sound/driver/driver.h"

enum { SONG_NOT_KEPT = 0x2F };          /* a short one that may come between a kept song and its return */

u8 song_number;
u8 song_loaded;

static Song saved_song;
static u8 saved_number;                 /* or SOUND_NO_SONG */

void ForgetSavedSong(void)
{
    saved_number = SOUND_NO_SONG;
}

/*
 * @routine SPC:1054 SaveSong
 * WHAT IT DOES: Keeps the song now playing aside, so that the one about to start, a battle's, can give way to it again.
 */
void SaveSong(void)
{
    if (song_number != SONG_NOT_KEPT) {
        saved_number = song_number;
        saved_song = song;
    }
}

/*
 * @routine SPC:1095 RestoreSong
 * WHAT IT DOES: Brings back the song that was kept and fades it in, from an eighth of its volume to all of it.
 */
static void RestoreSong(void)
{
    enum { FADE_FROM = 0x20, FADE_STEPS = 16 };

    ForgetSavedSong();
    song = saved_song;
    RecordingTakeUp();
    for (unsigned v = 0; v < SONG_TRACKS; v++) {
        Track *track = &song.tracks[v];

        track->jump_armed = false;
        track->paused = false;
    }
    fade_set(&mix.song_volume, FADE_FROM);
    SetVolumes(true, false, FADE_STEPS, SOUND_FULL);
}

static bool song_plays(void)
{
    for (unsigned v = 0; v < SONG_TRACKS; v++) {
        if (track_plays(&song.tracks[v])) {
            return true;
        }
    }
    return false;
}

/* A song goes on where it was kept. It was kept in the middle of a tick, so every wait is one longer. The notes that
   sounded are struck again; their volumes come up with the first step of the fade. */
static void resume_song(void)
{
    for (unsigned v = 0; v < SONG_TRACKS; v++) {
        Track *track = &song.tracks[v];

        track->wait++;
        WriteInstrument(track);
        WriteVoicePitch(track);
        synth_volume(v, 0.0f, 0.0f);
        voices[v].key_on = track->sounds;
    }
}

/*
 * @routine SPC:0B12 ResetTrack
 * WHAT IT DOES: Makes a track ready for new events: no loops, slides, vibrato, tremolo or wandering, no detune or
 * transposition, a little over half its volume, in the middle. The next tick reads its first event.
 * HOW: An end of a loop without a start is passed over: there is a loop on its last pass in every place for one.
 */
void ResetTrack(Track *track, u32 first_event)
{
    enum { VOLUME = 0x41, MIDDLE = 0x80 };

    track->next = first_event;
    track->wait = 1;
    track->loop = 0;
    for (unsigned i = 0; i < LOOP_SLOTS; i++) {
        track->loops[i] = (Loop){ .start = first_event, .passes_left = 1, .pass = 1 };
    }
    track->slide_way = 0;
    track->slide_step = 0;
    track->vibrato.depth = 0;
    track->tremolo.depth = 0;
    StopPanLoop(track);
    fade_set(&track->volume, VOLUME);
    fade_set(&track->pan, MIDDLE);
    track->detune = 0;
    track->transpose = 0;
}

/* A song from its beginning, every track in octave 4 with instrument 0 until it says otherwise. The echo stays as the
   song before left it until this one sets its own, but does not go on fading. */
static void begin_song(u8 number, bool second_part)
{
    enum { START_TEMPO = 1, CLOCK_ABOUT_TO_TICK = 0xFF, OCTAVE = 4, INSTRUMENT = 0 };
    const u32 *first_events = sound_songs[number].tracks[second_part ? 1 : 0];

    fade_set(&song.tempo, START_TEMPO);
    song.echo_volume.ticks_left = 0;
    song.echo_feedback.ticks_left = 0;
    for (unsigned tap = 0; tap < ECHO_TAPS; tap++) {
        song.echo_filter[tap].ticks_left = 0;
    }
    song.clock = CLOCK_ABOUT_TO_TICK;
    song.volume = SOUND_FULL;
    song.mark = 0;
    RecordingBegin(number);
    for (unsigned v = 0; v < SONG_TRACKS; v++) {
        Track *track = &song.tracks[v];

        track->use = TRACK_STOPPED;
        track->sounds = false;
        track->hold = false;
        track->slur = false;
        track->roll = false;
        track->noise = false;
        track->pitch_mod = false;
        track->echo = false;
        track->own_volume = false;
        if (first_events[v] != NO_TRACK) {
            track->use = TRACK_SONG;
            ResetTrack(track, first_events[v]);
            track->octave = OCTAVE;
            SetInstrument(track, INSTRUMENT);
        }
    }
}

/*
 * @routine SPC:0A29 StartSong
 * WHAT IT DOES: Silences everything and starts a song, or goes on with the one kept aside when that is the one asked
 * for.
 * HOW: Effects, a pause, fast forward and a fade are over. A kept song that had no track left starts anew.
 */
void StartSong(u8 number, bool second_part, u8 volume)
{
    bool resumed = false;

    for (unsigned v = 0; v < SYNTH_VOICES; v++) {
        synth_key_off(v);
        voices[v] = (Voice){ .instrument = voices[v].instrument };
        song.tracks[v].paused = false;
        song.tracks[v].jump_armed = false;
    }
    for (unsigned i = 0; i < EFFECT_TRACKS; i++) {
        effect_tracks[i].use = TRACK_STOPPED;
        effect_tracks[i].paused = false;
        effect_tracks[i].noise = false;
        effect_tracks[i].pitch_mod = false;
        effect_tracks[i].echo = false;
    }
    fade_set(&mix.song_volume, volume);
    mix.fading_out = false;
    mix.fast = false;
    mix.held = false;

    song_number = number;
    song_loaded = number;
    if (saved_number == number) {
        RestoreSong();
        resumed = song_plays();
    }
    if (resumed) {
        resume_song();
    } else {
        begin_song(number, second_part);
    }
    for (unsigned v = 0; v < SYNTH_VOICES; v++) {
        voices[v].volume_changed = false;
        voices[v].pitch_changed = false;
    }
}
