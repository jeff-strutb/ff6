/*
 * commands.c: what the game asks for, but for the songs, the effects and the
 * settings that fade.
 */
#include "sound/driver/driver.h"
#include "sound/sound_state.h"

/*
 * @routine SPC:0D6F StopSounds
 * WHAT IT DOES: Stops the song, the effects, or both.
 * HOW: The song's voices are let go unless an effect has them; no song is playing, paused or kept from then on. Only
 * the game's effects are stopped: a small sound of the menus plays on.
 */
void StopSounds(bool of_song, bool of_effects)
{
    if (of_song) {
        for (unsigned v = 0; v < SYNTH_VOICES; v++) {
            Track *track = &song.tracks[v];

            if (effect_on_voice(v) == NULL) {
                voices[v].key_off = true;
                voices[v].key_on = false;
            }
            StopTrack(track);
        }
        ForgetSavedSong();
        song_number = SOUND_NO_SONG;
        mix.fading_out = false;
    }
    if (of_effects) {
        for (unsigned v = FIRST_EFFECT_VOICE; v < SYNTH_VOICES; v++) {
            Track *track = effect_on_voice(v);

            if (track != NULL && track->use == TRACK_EFFECT) {
                voices[v] = (Voice){ .key_off = true, .instrument = voices[v].instrument };
                StopTrack(track);
            }
        }
    }
}

/* The volumes of all voices are to be worked out again. */
void change_all_volumes(void)
{
    for (unsigned v = 0; v < SYNTH_VOICES; v++) {
        voices[v].volume_changed = true;
    }
}

/* True while a pause holds any track. */
bool SoundsPaused(void)
{
    for (unsigned v = 0; v < SONG_TRACKS; v++) {
        if (song.tracks[v].paused) {
            return true;
        }
    }
    for (unsigned i = 0; i < EFFECT_TRACKS; i++) {
        if (effect_tracks[i].paused) {
            return true;
        }
    }
    return false;
}

/* Holds a track that plays; true if it did. */
static bool pause_track(Track *track)
{
    if (!track_plays(track)) {
        return false;
    }
    track->paused = true;
    return true;
}

static void pause_sounds(void)
{
    bool any = false;

    for (unsigned v = 0; v < SYNTH_VOICES; v++) {
        synth_hold(v, true);
        synth_volume(v, 0.0f, 0.0f);
        any = pause_track(&song.tracks[v]) || any;
    }
    for (unsigned i = 0; i < EFFECT_TRACKS; i++) {
        any = pause_track(&effect_tracks[i]) || any;
    }
    if (any) {
        for (unsigned v = 0; v < SYNTH_VOICES; v++) {
            voices[v].volume_changed = false;
        }
    }
}

static void go_on(void)
{
    for (unsigned v = 0; v < SYNTH_VOICES; v++) {
        synth_hold(v, false);
    }
    if (SoundsPaused()) {
        change_all_volumes();
        for (unsigned v = 0; v < SONG_TRACKS; v++) {
            song.tracks[v].paused = false;
            voices[v].pitch_changed = true;     /* the game may have set the pitch meanwhile */
        }
        for (unsigned i = 0; i < EFFECT_TRACKS; i++) {
            effect_tracks[i].paused = false;
        }
    }
}

/*
 * @routine SPC:0DCA PauseSounds
 * WHAT IT DOES: Holds the song and the effects where they are, or lets them go on.
 * HOW: Every note stands still, unheard, and no track moves. A note struck just then begins when they
 * go on. While paused, effects and small sounds asked for are not played.
 */
static void PauseSounds(bool on)
{
    mix.held = on;
    if (on) {
        pause_sounds();
    } else {
        go_on();
    }
}

/*
 * @routine SPC:0D61 SetMono
 * WHAT IT DOES: Chooses mono or stereo sound, the menu's setting.
 */
static void SetMono(bool on)
{
    mix.mono = on;
    change_all_volumes();
}

/*
 * @routine SPC:0DC3 MuteVoices
 * WHAT IT DOES: Silences some voices while they play on.
 */
static void MuteVoices(u8 muted)
{
    mix.muted = muted;
    change_all_volumes();
}

/*
 * @routine SPC:0F83 SetFastForward
 * WHAT IT DOES: Runs the music as fast as it will go, or at its own speed again.
 * HOW: The steps come 39 times as often, and each is a music tick. A song that starts ends it.
 */
static void SetFastForward(bool on)
{
    mix.fast = on;
}

/*
 * @routine SPC:0F9C ArmSongJump
 * WHAT IT DOES: Lets the song go on past the part it repeats, for music that follows what happens in the game.
 * HOW: Every track that plays takes its next jump of that kind.
 */
static void ArmSongJump(void)
{
    for (unsigned v = 0; v < SONG_TRACKS; v++) {
        song.tracks[v].jump_armed = song.tracks[v].use != TRACK_STOPPED;
    }
    RecordingNextPart();
}

/*
 * @routine SPC:0C54 RunControlCommand
 * @routine SPC:0A1B SaveAndPlaySong
 * @routine SPC:0A1E PlaySong
 * @routine SPC:0A23 SaveAndPlaySongPart2
 * @routine SPC:0A26 PlaySongPart2
 * WHAT IT DOES: Carries out one message of the game's.
 */
void RunMessage(const SoundMessage *message)
{
    switch ((SoundMessageKind)message->kind) {
    case MESSAGE_START:
        DriverStart();
        break;
    case MESSAGE_SONG:
        if (message->keep_before) {
            SaveSong();
        }
        StartSong(message->sound, message->second_part, (u8)message->value);
        break;
    case MESSAGE_EFFECT:
        PlayEffect(message->sound, (u8)message->value);
        break;
    case MESSAGE_SYSTEM_SOUND:
        PlaySystemSound(message->sound);
        break;
    case MESSAGE_VOLUME:
        SetVolumes(message->song, message->effects, message->ticks, (u8)message->value);
        break;
    case MESSAGE_EFFECT_SIDE:
        SetEffectPan(message->ticks, (u8)message->value);
        break;
    case MESSAGE_TEMPO:
        SetTempoScale(message->ticks, (s8)message->value);
        break;
    case MESSAGE_PITCH:
        SetPitchScale(message->ticks, (s8)message->value);
        break;
    case MESSAGE_JUMP:
        ArmSongJump();
        break;
    case MESSAGE_STOP:
        StopSounds(message->song, message->effects);
        break;
    case MESSAGE_MONO:
        SetMono(message->on);
        break;
    case MESSAGE_MUTE:
        MuteVoices((u8)message->value);
        break;
    case MESSAGE_PAUSE:
        PauseSounds(message->on);
        if (message->on) {
            sound_state_hold(message->number);
        }
        break;
    case MESSAGE_FAST:
        SetFastForward(message->on);
        break;
    case MESSAGE_TAKE_UP:
        sound_state_take_up();
        RecordingTakeUp();
        break;
    }
}
