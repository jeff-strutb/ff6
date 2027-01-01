/*
 * main.c: the driver's start, its steps, and the clocks that make music and
 * effect ticks of them.
 */
#include "sound/driver/driver.h"

/* A step is 4.875 ms, and the synthesizer makes four frames in an eighth of a millisecond. Fast forward has a step in
   each eighth. */
enum { STEP_FRAMES = 39 * 4, STEP_FRAMES_FAST = 4 };
enum { FADE_STEPS = 7, EFFECT_TEMPO = 0x78, FADE_START = 0xFF };
enum { ECHO_FRAMES = 5 * 512 };         /* 80 ms, for every song */
#define MAIN_VOLUME (63.0f / 128.0f)

Song song;
Track effect_tracks[EFFECT_TRACKS];
Voice voices[SYNTH_VOICES];
Mix mix;
u8 effect_noise_rate;

static bool started;
static u16 last_message;
static u32 frames_left;                 /* to the next step */
static u8 fade_divider;                 /* steps to the next one of the game's fades */
static u8 effect_clock;                 /* an effect tick each time it runs over */

/*
 * @routine SPC:0200 DriverStart
 * WHAT IT DOES: Starts everything anew: no song playing or kept, all voices silent, effects at full volume.
 */
void DriverStart(void)
{
    song = (Song){ 0 };
    for (u8 v = 0; v < SONG_TRACKS; v++) {
        song.tracks[v].voice = v;
        song.tracks[v].instrument = NO_INSTRUMENT;
    }
    for (u8 i = 0; i < EFFECT_TRACKS; i++) {
        effect_tracks[i] = (Track){ .voice = (u8)(FIRST_EFFECT_VOICE + i), .of_effects = true,
                                    .instrument = NO_INSTRUMENT };
    }
    for (unsigned v = 0; v < SYNTH_VOICES; v++) {
        voices[v] = (Voice){ .instrument = NO_INSTRUMENT };
    }
    mix = (Mix){ 0 };
    fade_set(&mix.effect_volume, FADE_START);
    ForgetSavedSong();
    song_number = SOUND_NO_SONG;
    song_loaded = SOUND_NO_SONG;
    effect_noise_rate = 0;
    frames_left = 0;
    fade_divider = FADE_STEPS;
    effect_clock = 0;

    synth_reset();
    synth_echo_length(ECHO_FRAMES);
    synth_main_volume(MAIN_VOLUME);
    started = true;
}

/* What the game can ask about: how the song stands. */
static void answer_game(void)
{
    SoundAnswer answer = {
        .taken = last_message, .mark = song.mark,
        .fading_out = mix.fading_out, .fade_left = mix.song_volume.ticks_left
    };

    for (unsigned v = 0; v < SONG_TRACKS; v++) {
        if (song.tracks[v].use != TRACK_STOPPED) {
            answer.voices |= (u8)(1u << v);
        }
        if (song.tracks[v].jump_armed) {
            answer.jumps_armed |= (u8)(1u << v);
        }
    }
    if (RecordingEndsSong()) {              /* a scene waits until no voice is left */
        answer.voices = RecordingIsOver() ? 0 : 0xFF;
    }
    atomic_store(&sound_answer, answer);
}

/*
 * @routine SPC:1470 UpdateEcho
 * @routine SPC:1499 UpdateNoise
 * @routine SPC:14E5 UpdatePitchMod
 * WHAT IT DOES: Hands the synthesizer what the last step decided: the echo, what goes through it, the noise, the notes
 * struck and the notes let go. A voice an effect has sounds as the effect wants, not the song.
 * HOW: There is one noise for all, at the effects' rate while one of them uses it, else at the song's. A voice struck
 * and let go in the same step stays silent. One struck just as a pause begins waits for its end.
 */
static void play_step(void)
{
    float taps[ECHO_TAPS];
    bool effect_noise = false;

    for (unsigned tap = 0; tap < ECHO_TAPS; tap++) {
        taps[tap] = (float)fade_value(&song.echo_filter[tap]) / 128.0f;
    }
    synth_echo((float)fade_value(&song.echo_volume) / 128.0f, (float)fade_value(&song.echo_feedback) / 128.0f, taps);

    for (unsigned v = 0; v < SYNTH_VOICES; v++) {
        const Track *effect = effect_on_voice(v);
        const Track *track = effect != NULL ? effect : &song.tracks[v];
        Voice *voice = &voices[v];

        effect_noise = effect_noise || (effect != NULL && effect->noise);
        synth_route(v, track->noise, track->echo, track->pitch_mod);
        if (voice->key_on && SoundsPaused()) {
            continue;
        }
        if (voice->key_on) {
            SynthSample sample = { NULL, 0, 0 };

            if (voice->instrument != NO_INSTRUMENT) {
                const SoundInstrument *instrument = &sound_instruments[voice->instrument];

                sample = (SynthSample){ sound_sample_values + instrument->start, instrument->length, instrument->loop };
            }
            synth_key_on(v, sample);
        }
        if (voice->key_off) {
            synth_key_off(v);
        }
        voice->key_on = false;
        voice->key_off = false;
    }
    synth_noise_rate(effect_noise ? effect_noise_rate : song.noise_rate);
}

/* Adds the song's tempo to its clock; true when a music tick is due. The game can speed it up, to no more than 255, or
   slow it down, to no less than 1, or let it run as fast as it will. */
static bool music_tick_due(void)
{
    int tempo = fade_value(&song.tempo);
    int scale = fade_value(&mix.tempo_scale);

    if (mix.fast) {
        return true;
    }
    if (scale > 0) {
        tempo += 2 * (tempo * scale >> 8);
        tempo = tempo > 0xFF ? 0xFF : tempo;
    } else if (scale < 0) {
        tempo = tempo * (256 + scale) >> 8;
        tempo = tempo == 0 ? 1 : tempo;
    }
    tempo += song.clock;
    song.clock = (u8)tempo;
    return tempo > 0xFF;
}

/* One tick of one track: its next event when the wait is over. Two ticks before that the note is let go, unless it is
   held, or belongs to the song while an effect has the voice. */
static void tick_track(Track *track)
{
    enum { LAST_WAIT = 2 };

    track->wait--;
    if (track->wait == 0) {
        StepTrack(track);
    } else if (track->wait == LAST_WAIT && !track->hold) {
        if (track->of_effects) {
            voices[track->voice].key_off = true;
        } else {
            track->sounds = false;
            if (effect_on_voice(track->voice) == NULL) {
                voices[track->voice].key_off = true;
            }
        }
    }
    StepTrackFades(track);
}

/*
 * @routine SPC:0308 TickTracks
 * WHAT IT DOES: Makes music and effect ticks out of the steps: the song runs at its own tempo, the effects at a fixed
 * one, a little under every second step.
 */
static void TickTracks(void)
{
    unsigned clock = effect_clock + EFFECT_TEMPO;

    if (music_tick_due()) {
        for (unsigned v = 0; v < SONG_TRACKS; v++) {
            if (track_plays(&song.tracks[v])) {
                tick_track(&song.tracks[v]);
            }
        }
        StepSongFades();
    }
    effect_clock = (u8)clock;
    if (clock > 0xFF) {
        for (unsigned i = 0; i < EFFECT_TRACKS; i++) {
            if (track_plays(&effect_tracks[i])) {
                tick_track(&effect_tracks[i]);
            }
        }
    }
}

/*
 * @routine SPC:0272 MainLoop
 * WHAT IT DOES: One step: hands the synthesizer what the step before decided, tells the game how the song stands, moves
 * the tracks on and works out what the voices should sound like next.
 * HOW: While paused nothing moves. The game's fades go on every seventh step. A track of the song is worked out while
 * its note sounds and no effect has the voice.
 */
static void MainLoop(void)
{
    RecordingStep();
    play_step();
    answer_game();
    if (!SoundsPaused()) {
        fade_divider--;
        if (fade_divider == 0) {
            fade_divider = FADE_STEPS;
            StepSoundFades();
        }
        TickTracks();
        for (unsigned v = 0; v < SYNTH_VOICES; v++) {
            Track *effect = effect_on_voice(v);
            Track *track = &song.tracks[v];

            if (effect != NULL) {
                UpdateVoice(effect);
            } else if (track_plays(track) && track->sounds) {
                UpdateVoice(track);
            }
        }
    }
    for (unsigned v = 0; v < SYNTH_VOICES; v++) {
        voices[v].volume_changed = false;
        voices[v].pitch_changed = false;
    }
}

/*
 * @routine SPC:09E1 PollCommand
 * WHAT IT DOES: Carries out what the game has asked for since the last time, in order.
 */
void sound_tick(void)
{
    SoundMessage message;

    while (nshvc_music_receive(&message, sizeof message) != 0) {
        RunMessage(&message);
        last_message = message.number;
    }
    if (started) {
        answer_game();
    }
}

void sound_mix(float *lr, u32 frames)
{
    if (!started) {
        return;
    }
    while (frames != 0) {
        u32 part;

        if (frames_left == 0) {
            MainLoop();
            frames_left = mix.fast ? STEP_FRAMES_FAST : STEP_FRAMES;
        }
        part = frames < frames_left ? frames : frames_left;
        synth_render(lr, part);
        lr += 2 * part;
        frames -= part;
        frames_left -= part;
    }
}
