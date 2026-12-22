/*
 * track_notes.c: the sequence commands that change how a track's notes are
 * played: octave, tuning, slides, length, instrument and envelope.
 */
#include "driver.h"

enum {
    ENVELOPE_ON = 0x80, ATTACK_BITS = 0x0F, DECAY_BITS = 0x70, SUSTAIN_LEVEL_BITS = 0xE0,
    SUSTAIN_RATE_BITS = 0x1F
};

/* The number of a track's voice in a DSP register: bits 4 to 6. */
static u8 voice_register(u8 track)
{
    return (u8)(track << 4 | track >> 4) >> 1;
}

/*
 * @routine SPC:1266 SetSlide
 * WHAT IT DOES: Sequence command $C8: makes the next note slide to another pitch.
 * HOW: Keeps the time, plus one, and the way in semitones; StepTrack starts the slide
 * with the next note or tie. $FF gives 256 ticks.
 * WAITS: no.
 * Entry: X the track, A the ticks. Exit: X kept.
 */
void SetSlide(u8 track, u8 param)
{
    wr8(vSlideTime + track, param + 1);
    wr8(vSlideInterval + track, ReadTrackByte(track));
}

/*
 * @routine SPC:1271 AddTranspose
 * WHAT IT DOES: Sequence command $DA: moves a track's notes up or down from where they
 * are transposed to now.
 * HOW: Adds to vTranspose; falls into SetTranspose.
 * WAITS: no.
 * Entry: X the track, A the semitones, signed. Exit: X kept.
 */
void AddTranspose(u8 track, u8 param)
{
    SetTranspose(track, param + rd8(vTranspose + track));
}

/*
 * @routine SPC:1275 SetTranspose
 * WHAT IT DOES: Sequence command $D9: transposes a track.
 * HOW: Added to every note from the next on.
 * WAITS: no.
 * Entry: X the track, A the semitones, signed. Exit: X kept.
 */
void SetTranspose(u8 track, u8 param)
{
    wr8(vTranspose + track, param);
}

/*
 * @routine SPC:1456 RaiseOctave
 * WHAT IT DOES: Sequence command $D7: one octave up.
 * HOW: Adds one and goes to SetOctave.
 * WAITS: no.
 * Entry: X the track. Exit: X kept.
 */
void RaiseOctave(u8 track)
{
    SetOctave(track, rd8(vOctave + track) + 1);
}

/*
 * @routine SPC:145C LowerOctave
 * WHAT IT DOES: Sequence command $D8: one octave down.
 * HOW: Takes one off and falls into SetOctave.
 * WAITS: no.
 * Entry: X the track. Exit: X kept.
 */
void LowerOctave(u8 track)
{
    SetOctave(track, rd8(vOctave + track) - 1);
}

/*
 * @routine SPC:1460 SetOctave
 * WHAT IT DOES: Sequence command $D6: sets a track's octave.
 * HOW: Used from the next note on.
 * WAITS: no.
 * Entry: X the track, A the octave. Exit: X kept.
 */
void SetOctave(u8 track, u8 param)
{
    wr8(vOctave + track, param);
}

/*
 * @routine SPC:1502 SetInstrument
 * WHAT IT DOES: Sequence command $DC: gives a track an instrument.
 * HOW: Copies the instrument's pitch factor and envelope to the track. A music voice
 * follows the song's volume again. The DSP hears of it with the next note.
 * WAITS: no.
 * Entry: X the track, A the instrument. Exit: X kept.
 */
void SetInstrument(u8 track, u8 instrument)
{
    u8 entry = (u8)(instrument << 1);

    wr8(vInstrument + track, instrument);
    copy8(vTuning + track, InstrumentTuning + entry);
    copy8(vTuning + 1 + track, InstrumentTuning + 1 + entry);
    copy8(vAdsr + track, InstrumentAdsr + entry);
    copy8(vAdsr + 1 + track, InstrumentAdsr + 1 + entry);
    if (track < FIRST_EFFECT_TRACK)
        clear_bits(zFullVolume, rd8(zVoiceBit));
}

/*
 * @routine SPC:1529 WriteInstrument
 * WHAT IT DOES: Writes a track's instrument to its voice: sample and envelope.
 * HOW: The sample's number, then WriteEnvelope.
 * WAITS: no.
 * Entry: X the track, zVoiceBit its voice. Exit: X kept.
 */
void WriteInstrument(u8 track)
{
    u8 sample = rd8(vInstrument + track);

    wr8(DSP_ADDRESS, voice_register(track) | DSP_SAMPLE);
    wr8(DSP_DATA, sample);
    WriteEnvelope(track);
}

/*
 * @routine SPC:1538 SetAttack
 * WHAT IT DOES: Sequence command $DD: sets how fast a track's notes rise.
 * HOW: Four bits of the first envelope byte; falls into WriteEnvelope.
 * WAITS: no.
 * Entry: X the track, A the rate, 0 to 15. Exit: X kept.
 */
void SetAttack(u8 track, u8 param)
{
    u8 envelope;

    wr8(zParam, param & ATTACK_BITS);
    envelope = rd8(vAdsr + track) & DECAY_BITS;
    envelope |= rd8(zParam);
    wr8(vAdsr + track, envelope | ENVELOPE_ON);
    WriteEnvelope(track);
}

/*
 * @routine SPC:1548 WriteEnvelope
 * WHAT IT DOES: Writes a track's envelope to its voice.
 * HOW: Both bytes, unless the track is the music's and an effect has the voice.
 * WAITS: no.
 * Entry: X the track, zVoiceBit its voice. Exit: X kept.
 */
void WriteEnvelope(u8 track)
{
    u8 dsp_register;

    if (track < FIRST_EFFECT_TRACK) {
        u8 taken = rd8(zEffectVoices);

        taken |= rd8(zSystemVoices);
        if (taken & rd8(zVoiceBit))
            return;
    }
    dsp_register = voice_register(track) | DSP_ENVELOPE;
    WriteDsp(dsp_register, rd8(vAdsr + track));
    WriteDsp(dsp_register + 1, rd8(vAdsr + 1 + track));
}

/*
 * @routine SPC:1568 SetDecay
 * WHAT IT DOES: Sequence command $DE: sets how fast a track's notes fall to their
 * sustain level.
 * HOW: Three bits of the first envelope byte, then WriteEnvelope.
 * WAITS: no.
 * Entry: X the track, A the rate, 0 to 7. Exit: X kept.
 */
void SetDecay(u8 track, u8 param)
{
    u8 envelope;

    wr8(zParam, (u8)((param & 7) << 4));
    envelope = rd8(vAdsr + track) & ATTACK_BITS;
    envelope |= rd8(zParam);
    wr8(vAdsr + track, envelope | ENVELOPE_ON);
    WriteEnvelope(track);
}

/*
 * @routine SPC:157B SetSustainLevel
 * WHAT IT DOES: Sequence command $DF: sets the level a track's notes are held at.
 * HOW: Three bits of the second envelope byte, then WriteEnvelope.
 * WAITS: no.
 * Entry: X the track, A the level, 0 to 7. Exit: X kept.
 */
void SetSustainLevel(u8 track, u8 param)
{
    u8 envelope;

    wr8(zParam, (u8)((param & 7) << 5));
    envelope = rd8(vAdsr + 1 + track) & SUSTAIN_RATE_BITS;
    envelope |= rd8(zParam);
    wr8(vAdsr + 1 + track, envelope);
    WriteEnvelope(track);
}

/*
 * @routine SPC:158D SetSustainRate
 * WHAT IT DOES: Sequence command $E0: sets how fast a held note of a track dies away.
 * HOW: Five bits of the second envelope byte, then WriteEnvelope.
 * WAITS: no.
 * Entry: X the track, A the rate, 0 to 31. Exit: X kept.
 */
void SetSustainRate(u8 track, u8 param)
{
    u8 envelope;

    wr8(zParam, param & SUSTAIN_RATE_BITS);
    envelope = rd8(vAdsr + 1 + track) & SUSTAIN_LEVEL_BITS;
    envelope |= rd8(zParam);
    wr8(vAdsr + 1 + track, envelope);
    WriteEnvelope(track);
}

/*
 * @routine SPC:159D ResetEnvelope
 * WHAT IT DOES: Sequence command $E1: gives a track its instrument's own envelope back.
 * HOW: Copies both bytes from InstrumentAdsr, then WriteEnvelope.
 * WAITS: no.
 * Entry: X the track. Exit: X kept.
 */
void ResetEnvelope(u8 track)
{
    u8 entry = (u8)(rd8(vInstrument + track) << 1);

    copy8(vAdsr + track, InstrumentAdsr + entry);
    copy8(vAdsr + 1 + track, InstrumentAdsr + 1 + entry);
    WriteEnvelope(track);
}

/*
 * @routine SPC:174B SetNoteLength
 * WHAT IT DOES: Sequence command $E8: gives the next note a length of its own.
 * HOW: Sets the track's wait, which StepTrack then leaves as it is.
 * WAITS: no.
 * Entry: X the track, A the ticks. Exit: A, X and Y kept.
 */
void SetNoteLength(u8 track, u8 param)
{
    wr8(zTrackWait + track, param);
}

/*
 * @routine SPC:174E SetDetune
 * WHAT IT DOES: Sequence command $DB: puts a track slightly out of tune.
 * HOW: WorkOutPitch adds it to the high byte of the instrument's pitch factor.
 * WAITS: no.
 * Entry: X the track, A the amount, signed. Exit: A, X and Y kept.
 */
void SetDetune(u8 track, u8 param)
{
    wr8(vDetune + track, param);
}
