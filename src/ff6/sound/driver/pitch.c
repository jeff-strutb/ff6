/*
 * pitch.c: from a semitone number to the pitch a voice's DSP registers get.
 */
#include "driver.h"

enum { OCTAVE_AS_TABLED = 4 };

/*
 * @routine SPC:0554 WorkOutPitch
 * WHAT IT DOES: Works out the DSP pitch of a note for the track's instrument.
 * HOW: The note over 12 is octave and semitone. The semitone's frequency is multiplied
 * by the instrument's 16-bit fraction, its high byte moved by the track's detune. A
 * fraction below one half stands for one and that much: the frequency itself is added.
 * The result is doubled or halved until it is in the note's octave, octave 4 being the
 * table's. The test for a negative octave never holds: 255 over 12 is 21.
 * WAITS: no.
 * Entry: A the note, X the track, also in zTrack. Exit: zMath the pitch, X kept.
 */
void WorkOutPitch(u8 track, u8 note)
{
    Division d = divide(note, 12);
    u8 semitone, high, tuning, fine, octave, at;
    u16 pitch;

    track = rd8(zTrack);
    wr8(zTemp2, d.quotient);
    semitone = (u8)(d.remainder * 2);
    copy8(zMath2, NoteFrequencies + semitone);
    high = rd8(NoteFrequencies + 1 + semitone);
    wr8(zMath2 + 1, high);

    tuning = rd8(vTuning + track);
    tuning += rd8(vDetune + track);
    wr16(zMath, (u16)(tuning * high));
    pitch = scale(tuning, rd8(zMath2));
    pitch += rd16(zMath);
    wr16(zMath, pitch);
    fine = rd8(vTuning + 1 + track);
    if (fine != 0) {
        pitch = scale(high_byte(pitch), fine);
        pitch += rd16(zMath);
    } else {
        pitch = word(rd8(zMath), high_byte(pitch));
    }
    if (!(tuning & 0x80))
        pitch += rd16(zMath2);
    wr16(zMath, pitch);

    at = OCTAVE_AS_TABLED;
    octave = rd8(zTemp2);
    if (!(octave & 0x80)) {
        if (rd8(zTemp2) > OCTAVE_AS_TABLED) {
            do {
                double16(zMath);
                at++;
            } while (rd8(zTemp2) != at);
            return;
        }
        if (rd8(zTemp2) == OCTAVE_AS_TABLED)
            return;
    }
    do {
        halve16(zMath);
        at--;
    } while (rd8(zTemp2) != at);
}

/*
 * @routine SPC:0914 WriteVoicePitch
 * WHAT IT DOES: Writes a voice's pitch to the DSP: the note's, with its vibrato and,
 * for the music, the S-CPU's pitch ratio.
 * HOW: A ratio below $80 adds twice its part of the pitch, $80 and up takes the pitch
 * down to that part, 0 leaves it alone. The two registers are written only where they
 * differ.
 * WAITS: no.
 * Entry: X the track; zTemp + 1 the voice's DSP_PITCH register. Exit: X kept.
 */
void WriteVoicePitch(u8 track)
{
    u16 pitch;
    u8 dsp_register;

    wr16(zTemp + 2, rd16_high_first(vPitch + track));
    pitch = rd16_high_first(vVibratoPitch + track);
    pitch += rd16(zTemp + 2);
    wr16(zTemp + 2, pitch);
    if (track >= FIRST_EFFECT_TRACK) {
        pitch = rd16(zTemp + 2);
    } else {
        u8 ratio = rd8(zPitchScale + 1);

        wr16(zTemp + 4, (u16)(ratio * high_byte(pitch)));
        pitch = scale(ratio, rd8(zTemp + 2));
        pitch += rd16(zTemp + 4);
        if (!(ratio & 0x80)) {
            pitch = (u16)(pitch << 1);
            pitch += rd16(zTemp + 2);
        }
    }

    dsp_register = rd8(zTemp + 1);
    wr8(DSP_ADDRESS, dsp_register);
    if (rd8(DSP_DATA) != low_byte(pitch))
        wr8(DSP_DATA, low_byte(pitch));
    wr8(DSP_ADDRESS, dsp_register + 1);
    if (rd8(DSP_DATA) != high_byte(pitch))
        wr8(DSP_DATA, high_byte(pitch));
}
