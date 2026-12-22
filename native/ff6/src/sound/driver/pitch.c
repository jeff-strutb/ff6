/*
 * pitch.c: from a semitone to the speed at which a voice plays its sample. A
 * pitch of 4096 is one value of the sample a frame.
 */
#include "sound/driver/driver.h"

/*
 * @routine SPC:0554 WorkOutPitch
 * WHAT IT DOES: Works out the pitch of a track's note for its instrument.
 * HOW: The semitone's pitch is multiplied by the instrument's tuning, moved by the track's detune in 256ths; a tuning
 * below one half stands for one and that much. The result is doubled or halved from octave 4, the table's, to the
 * note's. Far above that it runs over the top and starts again from below, which some effects make use of.
 */
u16 WorkOutPitch(const Track *track)
{
    enum { OCTAVE_AS_TABLED = 4, HALF = 0x80 };
    int base = note_pitches[track->note % SEMITONES];
    int octave = track->note / SEMITONES;
    int coarse = ((track->tuning >> 8) + track->detune) & 0xFF;
    int fine = track->tuning & 0xFF;
    int pitch = coarse * base >> 8;

    pitch += (pitch >> 8) * fine >> 8;
    if (coarse < HALF) {
        pitch += base;
    }
    for (; octave > OCTAVE_AS_TABLED; octave--) {
        pitch = pitch * 2 & 0xFFFF;
    }
    return (u16)(pitch >> (OCTAVE_AS_TABLED - octave));
}

/*
 * @routine SPC:0914 WriteVoicePitch
 * WHAT IT DOES: Gives a voice its pitch: the track's, bent by its vibrato, and for the song raised or lowered as the
 * game has it.
 * HOW: The fastest a voice can go is four values a frame; beyond that it starts again from standing still.
 */
void WriteVoicePitch(const Track *track)
{
    enum { ONE_VALUE = 4096, TOP = 4 * ONE_VALUE };
    int pitch = (int)(track->pitch >> 8 & 0xFFFF) + track->vibrato_pitch;

    pitch &= 0xFFFF;
    if (!track->of_effects) {
        int scale = fade_value(&mix.pitch_scale);

        pitch = scale >= 0 ? pitch + 2 * (pitch * scale >> 8) : pitch * (256 + scale) >> 8;
    }
    synth_rate(track->voice, (float)(pitch % TOP) / ONE_VALUE);
}
