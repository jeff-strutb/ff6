/*
 * effects.c: game effects, which take up to two of the upper four voices
 * from the music, and system sounds, which take one more.
 */
#include "driver.h"

enum {
    VOICE_3_BIT = 0x08, VOICE_5_BIT = 0x20,
    EFFECT_VOLUME = 0x41, EFFECT_PAN = 0x80, EFFECT_OCTAVE = 3, EFFECT_INSTRUMENT = 4
};

/* The voice in hand is an effect's from here on: nothing the music or an
   effect before it switched on stays. */
static void free_voices_for_effect(u8 voices)
{
    clear_bits(zEffectHold, voices);
    clear_bits(zEffectSlur, voices);
    clear_bits(zEffectRoll, voices);
}

/*
 * @routine SPC:0B3D PlayEffect
 * WHAT IT DOES: Command $18: plays a game effect on one or two voices of its own, in
 * place of the effect that played before.
 * HOW: The effect's two track addresses are at EffectTracks. The second goes to the
 * highest voice the last effect had, or, when none plays, to the highest voice no
 * system sound has; the search looks at voices 7 and 6 and else settles for 5. The
 * first goes to the next voice down. Each starts with volume $41, middle pan, octave 3,
 * instrument 4, its fades off and a wait of two ticks. The voices are keyed off, those
 * of the last effect stopped, and the effect's pan is the second parameter. An address
 * of 0 leaves its track out; its skip steps the table index back through a DEC Y that
 * hides in the operand of a MOV.
 * WAITS: no.
 * Entry: zParam1 the effect, zParam2 its pan. Exit: nothing kept. Ignored while paused.
 */
void PlayEffect(void)
{
    u8 track, voices, old;
    int at;

    if (rd16(zPausedMusic) != 0)
        return;
    copy8(zPointer, zParam1);
    wr8(zPointer + 1, 0);
    double16(zPointer);
    double16(zPointer);
    wr16(zPointer, (u16)(EffectTracks + rd16(zPointer)));

    track = LAST_TRACK;
    wr8(zVoiceBit, LAST_TRACK_BIT);
    voices = rd8(zEffectVoices);
    if (voices == 0)
        voices = rd8(zSystemVoices) ^ EFFECT_VOICES;
    wr8(zTemp2, voices);
    do {
        voices = rd8(zTemp2);
        if (voices & rd8(zVoiceBit))
            break;
        (void)shift_down(zVoiceBit);
        track -= 2;
    } while (!(rd8(zVoiceBit) & VOICE_5_BIT));

    wr8(zTemp2, 0);
    for (at = 3; at > 0; at -= 2) {
        u8 page = rd8((u16)(rd16(zPointer) + at));

        if (page == 0)
            continue;
        wr8(zTrackPos + 1 + track, page);
        page = rd8((u16)(rd16(zPointer) + at - 1));
        wr8(zTrackPos + track, page);
        set_bits(zTemp2, rd8(zVoiceBit));
        ResetTrack(track);
        (void)increase(zTrackWait + track);
        wr8(vVolume + 1 + track, EFFECT_VOLUME);
        wr8(vPan + 1 + track, EFFECT_PAN);
        wr8(vOctave + track, EFFECT_OCTAVE);
        wr8(vVolumeFadeTime + track, 0);
        wr8(vPanFadeTime + track, 0);
        StopTrack(track);
        SetInstrument(track, EFFECT_INSTRUMENT);
        track -= 2;
        (void)shift_down(zVoiceBit);
    }

    voices = rd8(zEffectVoices);
    voices |= rd8(zTemp2);
    clear_bits(zKeyOn, voices);
    free_voices_for_effect(voices);
    set_bits(zKeyOff, voices);
    copy8(zParam, zEffectVoices);
    track = LAST_TRACK;
    wr8(zVoiceBit, LAST_TRACK_BIT);
    do {
        old = shift_up(zParam);
        if (old & 0x80)
            StopTrack(track);
        track -= 2;
        (void)shift_down(zVoiceBit);
    } while (!(rd8(zVoiceBit) & VOICE_3_BIT));
    voices = rd8(zTemp2);
    wr8(zEffectVoices, voices);
    clear_bits(zEchoOn, voices);
    clear_bits(zPitchModOn, voices);
    clear_bits(zNoiseOn, voices);
    copy8(zEffectPan + 1, zParam2);
}

/*
 * @routine SPC:0BF1 PlaySystemSound
 * WHAT IT DOES: Commands $20 to $2F: plays one of the driver's own short sounds, at
 * full volume in the middle whatever the volumes are set to.
 * HOW: Its sequence comes from SystemSounds, 0 for none. It takes the highest of the
 * upper four voices that is free, or, when none is, the highest that another system
 * sound has. If effects held all four, the search would run on to voice 3 with the
 * track of voice 4, an original bug that cannot happen, since an effect has two voices
 * at the most. The voice is keyed off and all switches on it cleared.
 * WAITS: no.
 * Entry: X the command. Exit: nothing kept. Ignored while paused.
 */
void PlaySystemSound(u8 command)
{
    u16 sequence = SystemSounds + 2 * (command & 0x0F);
    u8 track = TRACK_END;
    u8 taken, page, voice;

    if (rd16(zPausedMusic) != 0)
        return;
    taken = rd8(zEffectVoices);
    taken |= rd8(zSystemVoices);
    taken &= EFFECT_VOICES;
    wr8(zVoiceBit, LAST_TRACK_BIT);
    if (taken != EFFECT_VOICES) {
        for (;;) {
            bool free = !(taken & 0x80);

            track -= 2;
            taken = (u8)(taken << 1);
            if (free)
                break;
            (void)shift_down(zVoiceBit);
            if (rd8(zVoiceBit) & VOICE_3_BIT)
                break;
        }
    } else {
        do {
            track -= 2;
            voice = rd8(zSystemVoices);
            if (voice & rd8(zVoiceBit))
                break;
            (void)shift_down(zVoiceBit);
        } while (!(rd8(zVoiceBit) & VOICE_3_BIT));
    }

    page = rd8(sequence + 1);
    if (page == 0)
        return;
    wr8(zTrackPos + 1 + track, page);
    copy8(zTrackPos + track, sequence);
    ResetTrack(track);
    (void)increase(zTrackWait + track);
    StopTrack(track);
    voice = rd8(zVoiceBit);
    free_voices_for_effect(voice);
    set_bits(zKeyOff, voice);
    clear_bits(zKeyOn, voice);
    clear_bits(zEchoOn, voice);
    clear_bits(zPitchModOn, voice);
    clear_bits(zNoiseOn, voice);
    set_bits(zSystemVoices, rd8(zVoiceBit));
}
