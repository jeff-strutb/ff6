/*
 * sound_fades.c: how a level fades, and what the game itself sets and fades:
 * the volumes, the effects' side, and the song's speed and pitch.
 */
#include "sound/driver/driver.h"

void fade_set(Fade *fade, int value)
{
    fade->level = value * 256;
    fade->ticks_left = 0;
}

/*
 * @routine SPC:0CC5 FadeStep
 * WHAT IT DOES: Starts a fade from where a level is now. One that would end where it stands is dropped. The last tick
 * brings any other to the very value asked for.
 */
void fade_start(Fade *fade, int value, u8 ticks)
{
    int way = value - fade_value(fade);

    if (ticks == 0) {
        fade_set(fade, value);
        return;
    }
    fade->ticks_left = way == 0 ? 0 : ticks;
    fade->step = way * 256 / ticks;
    fade->target = (s16)value;
}

bool fade_tick(Fade *fade)
{
    int before = fade_value(fade);

    if (fade->ticks_left == 0) {
        return false;
    }
    fade->ticks_left--;
    fade->level = fade->ticks_left == 0 ? fade->target * 256 : fade->level + fade->step;
    return fade_value(fade) != before;
}

/*
 * @routine SPC:0C6A SetVolumes
 * WHAT IT DOES: Brings the volume of the song, of the effects, or of both to a new one, over some steps or at once for
 * 0.
 * HOW: The game can follow the song's fade when it ends in silence.
 */
void SetVolumes(bool of_song, bool of_effects, u8 ticks, u8 value)
{
    if (of_song) {
        mix.fading_out = value == 0;
        fade_start(&mix.song_volume, value, ticks);
    }
    if (of_effects) {
        fade_start(&mix.effect_volume, value, ticks);
    }
    for (unsigned v = 0; v < SYNTH_VOICES; v++) {
        voices[v].volume_changed = true;
    }
}

/*
 * @routine SPC:0CE5 SetEffectPan
 * WHAT IT DOES: Moves the effects between left and right, for one that follows something on the screen.
 */
void SetEffectPan(u8 ticks, u8 value)
{
    fade_start(&mix.effect_side, value, ticks);
    for (unsigned v = 0; v < SYNTH_VOICES; v++) {
        voices[v].volume_changed = true;
    }
}

/*
 * @routine SPC:0D09 SetTempoScale
 * WHAT IT DOES: Speeds the song up or slows it down, from half to nearly double.
 */
void SetTempoScale(u8 ticks, s8 value)
{
    fade_start(&mix.tempo_scale, value, ticks);
}

/*
 * @routine SPC:0D35 SetPitchScale
 * WHAT IT DOES: Raises or lowers the pitch of the whole song, up to an octave either way.
 */
void SetPitchScale(u8 ticks, s8 value)
{
    fade_start(&mix.pitch_scale, value, ticks);
    for (unsigned v = 0; v < SYNTH_VOICES; v++) {
        voices[v].pitch_changed = true;
    }
}

/*
 * @routine SPC:1138 StepSoundFades
 * WHAT IT DOES: One step of every fade the game has started.
 * HOW: Effects that have faded to silence are stopped, and their volume is full again for the next one.
 */
void StepSoundFades(void)
{
    enum { FULL = 0xFF };
    bool effects_faded = mix.effect_volume.ticks_left != 0;
    bool song_moved = fade_tick(&mix.song_volume);
    bool effects_moved = fade_tick(&mix.effect_volume);
    bool side_moved = fade_tick(&mix.effect_side);
    bool pitch_moved;

    fade_tick(&mix.tempo_scale);
    pitch_moved = fade_tick(&mix.pitch_scale);
    for (unsigned v = 0; v < SYNTH_VOICES; v++) {
        if (effect_on_voice(v) != NULL) {
            voices[v].volume_changed = voices[v].volume_changed || effects_moved || side_moved;
        } else if (track_plays(&song.tracks[v])) {
            voices[v].volume_changed = voices[v].volume_changed || song_moved;
            voices[v].pitch_changed = voices[v].pitch_changed || pitch_moved;
        }
    }
    if (effects_faded && mix.effect_volume.ticks_left == 0 && fade_value(&mix.effect_volume) == 0) {
        fade_set(&mix.effect_volume, FULL);
        StopSounds(false, true);
    }
}
