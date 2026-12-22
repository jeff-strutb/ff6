/*
 * track_switches.c: the sequence commands that switch something on or off for
 * a track's voice: echo, noise, pitch modulation, slur, roll.
 *
 * Music and effects each have a mask. What the DSP gets is the music's, less
 * the voices effects have taken, and the effects'.
 */
#include "driver.h"

enum { NOISE_FREQUENCY = 0x1F, OTHER_FLAGS = 0xE0 };

/* Voices the music plays on: all that no effect or system sound has. */
static u8 music_voices(void)
{
    u8 taken = rd8(zEffectVoices);

    taken |= rd8(zSystemVoices);
    return (u8)~taken;
}

/* One of a pair of masks, the music's first, by the track that asks. */
static u16 mask_of(u8 track, u16 masks)
{
    return track < FIRST_EFFECT_TRACK ? masks : (u16)(masks + 1);
}

/*
 * @routine SPC:1464 EchoOn
 * WHAT IT DOES: Sequence command $D4: gives a track echo.
 * HOW: Its voice goes into its mask; falls into UpdateEcho.
 * WAITS: no.
 * Entry: X the track, zVoiceBit its voice. Exit: X kept.
 */
void EchoOn(u8 track)
{
    set_bits(mask_of(track, zMusicEcho), rd8(zVoiceBit));
    UpdateEcho();
}

/*
 * @routine SPC:1470 UpdateEcho
 * WHAT IT DOES: Works out which voices have echo.
 * HOW: The music's on its own voices, and the effects'.
 * WAITS: no.
 * Entry: nothing. Exit: X kept, zEchoOn.
 */
void UpdateEcho(void)
{
    u8 voices = music_voices();

    voices &= rd8(zMusicEcho);
    voices |= rd8(zEffectEcho);
    wr8(zEchoOn, voices);
}

/*
 * @routine SPC:147D EchoOff
 * WHAT IT DOES: Sequence command $D5: takes a track's echo away.
 * HOW: Its voice leaves its mask; then UpdateEcho.
 * WAITS: no.
 * Entry: X the track, zVoiceBit its voice. Exit: X kept.
 */
void EchoOff(u8 track)
{
    clear_bits(mask_of(track, zMusicEcho), rd8(zVoiceBit));
    UpdateEcho();
}

/*
 * @routine SPC:148D NoiseOn
 * WHAT IT DOES: Sequence command $D0: makes a track play noise instead of its sample.
 * HOW: Its voice goes into its mask; falls into UpdateNoise.
 * WAITS: no.
 * Entry: X the track, zVoiceBit its voice. Exit: X kept.
 */
void NoiseOn(u8 track)
{
    set_bits(mask_of(track, zMusicNoise), rd8(zVoiceBit));
    UpdateNoise();
}

/*
 * @routine SPC:1499 UpdateNoise
 * WHAT IT DOES: Works out which voices play noise, and how high it is.
 * HOW: The DSP has one noise frequency: the effects' while one of them plays noise,
 * else the song's. Voice 0 is dropped from the effects' mask, which none of them can
 * be.
 * WAITS: no.
 * Entry: nothing. Exit: X kept, zNoiseOn, zDspFlags.
 */
void UpdateNoise(void)
{
    u8 flags, voices;

    copy8(zTemp, zEffectNoise);
    clear_bits(zTemp, 1);
    flags = rd8(zDspFlags) & OTHER_FLAGS;
    if (rd8(zEffectNoise) != 0)
        flags |= rd8(zEffectNoiseClock);
    else
        flags |= rd8(zMusicNoiseClock);
    wr8(zDspFlags, flags);
    voices = music_voices();
    voices &= rd8(zMusicNoise);
    voices |= rd8(zTemp);
    wr8(zNoiseOn, voices);
}

/*
 * @routine SPC:14BB NoiseOff
 * WHAT IT DOES: Sequence command $D1: makes a track play its sample again.
 * HOW: Its voice leaves its mask; then UpdateNoise.
 * WAITS: no.
 * Entry: X the track, zVoiceBit its voice. Exit: X kept.
 */
void NoiseOff(u8 track)
{
    clear_bits(mask_of(track, zMusicNoise), rd8(zVoiceBit));
    UpdateNoise();
}

/*
 * @routine SPC:14CB SetNoiseFrequency
 * WHAT IT DOES: Sequence command $CF: sets how high the noise is.
 * HOW: One frequency for the song and one for the effects; then UpdateNoise.
 * WAITS: no.
 * Entry: X the track, A the frequency, 0 to 31. Exit: X kept.
 */
void SetNoiseFrequency(u8 track, u8 param)
{
    wr8(mask_of(track, zMusicNoiseClock), param & NOISE_FREQUENCY);
    UpdateNoise();
}

/*
 * @routine SPC:14D9 PitchModOn
 * WHAT IT DOES: Sequence command $D2: lets the voice below a track bend its pitch.
 * HOW: Its voice goes into its mask; falls into UpdatePitchMod.
 * WAITS: no.
 * Entry: X the track, zVoiceBit its voice. Exit: X kept.
 */
void PitchModOn(u8 track)
{
    set_bits(mask_of(track, zMusicPitchMod), rd8(zVoiceBit));
    UpdatePitchMod();
}

/*
 * @routine SPC:14E5 UpdatePitchMod
 * WHAT IT DOES: Works out which voices have pitch modulation.
 * HOW: The music's on its own voices, and the effects'.
 * WAITS: no.
 * Entry: nothing. Exit: X kept, zPitchModOn.
 */
void UpdatePitchMod(void)
{
    u8 voices = music_voices();

    voices &= rd8(zMusicPitchMod);
    voices |= rd8(zEffectPitchMod);
    wr8(zPitchModOn, voices);
}

/*
 * @routine SPC:14F2 PitchModOff
 * WHAT IT DOES: Sequence command $D3: ends a track's pitch modulation.
 * HOW: Its voice leaves its mask; then UpdatePitchMod.
 * WAITS: no.
 * Entry: X the track, zVoiceBit its voice. Exit: X kept.
 */
void PitchModOff(u8 track)
{
    clear_bits(mask_of(track, zMusicPitchMod), rd8(zVoiceBit));
    UpdatePitchMod();
}

/*
 * @routine SPC:15B0 IgnoreSongVolume
 * WHAT IT DOES: Sequence command $FB: keeps a track at its own volume when the song's
 * changes.
 * HOW: A mask WriteVoiceVolume looks at; the next instrument change takes it back.
 * WAITS: no.
 * Entry: zVoiceBit the voice. Exit: A, X and Y kept.
 */
void IgnoreSongVolume(void)
{
    set_bits(zFullVolume, rd8(zVoiceBit));
}

/*
 * @routine SPC:15B4 SlurOn
 * WHAT IT DOES: Sequence command $E4: starts a slur: the notes run into each other and
 * only the first is struck.
 * HOW: The voice goes into the slur mask, its first note not yet had, and out of the
 * roll mask.
 * WAITS: no.
 * Entry: X the track, zVoiceBit its voice. Exit: X kept.
 */
void SlurOn(u8 track)
{
    u8 voice = rd8(zVoiceBit);

    set_bits(mask_of(track, zMusicSlur), voice);
    clear_bits(mask_of(track, zMusicSlurred), voice);
    clear_bits(mask_of(track, zMusicRoll), voice);
}

/*
 * @routine SPC:15CF SlurOff
 * WHAT IT DOES: Ends a slur. FindNextNote does this when it sees sequence command $E5
 * or an instrument change ahead, so that the slur's last note is let go.
 * HOW: The voice leaves the slur mask.
 * WAITS: no.
 * Entry: X the track, zVoiceBit its voice. Exit: X kept.
 */
void SlurOff(u8 track)
{
    clear_bits(mask_of(track, zMusicSlur), rd8(zVoiceBit));
}

/*
 * @routine SPC:15DE RollOn
 * WHAT IT DOES: Sequence command $E6: starts a roll: every note is struck while the one
 * before still sounds.
 * HOW: The voice goes into the roll mask and out of the slur mask.
 * WAITS: no.
 * Entry: X the track, zVoiceBit its voice. Exit: X kept.
 */
void RollOn(u8 track)
{
    u8 voice = rd8(zVoiceBit);

    set_bits(mask_of(track, zMusicRoll), voice);
    clear_bits(mask_of(track, zMusicSlur), voice);
}

/*
 * @routine SPC:15F3 RollOff
 * WHAT IT DOES: Ends a roll, as SlurOff does a slur, for sequence command $E7.
 * HOW: The voice leaves the roll mask.
 * WAITS: no.
 * Entry: X the track, zVoiceBit its voice. Exit: X kept.
 */
void RollOff(u8 track)
{
    clear_bits(mask_of(track, zMusicRoll), rd8(zVoiceBit));
}
