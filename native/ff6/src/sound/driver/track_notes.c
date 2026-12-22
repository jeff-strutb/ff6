/*
 * track_notes.c: the commands that change how a track's notes are played:
 * slides, instrument and envelope.
 */
#include "sound/driver/driver.h"

/*
 * @routine SPC:1266 SetSlide
 * WHAT IT DOES: Makes the next note or tie slide to another pitch, `semitones` off, over one tick more than `ticks`.
 */
void SetSlide(Track *track, u8 ticks, s8 semitones)
{
    track->slide_ticks = (u16)(ticks + 1);
    track->slide_way = semitones;
}

static Envelope own_envelope(u8 instrument)
{
    const SoundInstrument *own = &sound_instruments[instrument];

    return (Envelope){ own->attack, own->decay, own->sustain_level, own->sustain_rate };
}

/*
 * @routine SPC:1502 SetInstrument
 * WHAT IT DOES: Gives a track an instrument, with its tuning and its envelope. It is heard from the next note on.
 * HOW: A track of the song follows the song's volume again. An effect can ask for the first instrument the song playing
 * brought along, whichever that is.
 */
void SetInstrument(Track *track, u8 instrument)
{
    if (instrument == INSTRUMENT_OF_SONG) {
        instrument = song_loaded == SOUND_NO_SONG ? NO_INSTRUMENT : sound_songs[song_loaded].own_instrument;
    }
    track->instrument = instrument;
    if (instrument != NO_INSTRUMENT) {
        track->tuning = sound_instruments[instrument].tuning;
        track->envelope = own_envelope(instrument);
    }
    if (!track->of_effects) {
        track->own_volume = false;
    }
}

/*
 * @routine SPC:1529 WriteInstrument
 * WHAT IT DOES: Gives a track's instrument to its voice: the sample and the envelope.
 */
void WriteInstrument(const Track *track)
{
    voices[track->voice].instrument = track->instrument;
    WriteEnvelope(track);
}

/*
 * @routine SPC:1548 WriteEnvelope
 * @routine SPC:1538 SetAttack
 * @routine SPC:1568 SetDecay
 * @routine SPC:157B SetSustainLevel
 * @routine SPC:158D SetSustainRate
 * WHAT IT DOES: Gives a track's envelope to its voice, where the note that sounds follows it at once, unless the track
 * is the song's and an effect has the voice.
 */
void WriteEnvelope(const Track *track)
{
    const Envelope *envelope = &track->envelope;

    if (!track->of_effects && effect_on_voice(track->voice) != NULL) {
        return;
    }
    synth_envelope(track->voice, synth_envelope_of(envelope->attack, envelope->decay, envelope->sustain_level,
                                                   envelope->sustain_rate));
}

/*
 * @routine SPC:159D ResetEnvelope
 * WHAT IT DOES: Gives a track its instrument's own envelope back.
 */
void ResetEnvelope(Track *track)
{
    if (track->instrument != NO_INSTRUMENT) {
        track->envelope = own_envelope(track->instrument);
        WriteEnvelope(track);
    }
}
