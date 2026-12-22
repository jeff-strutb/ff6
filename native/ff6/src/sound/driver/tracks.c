/*
 * tracks.c: reading a track's events: notes, rests, ties and commands, and
 * whether a note is held into the next.
 */
#include "sound/driver/driver.h"

/* True when the note under way in a slur goes on into this one, which is then not struck. The slur's first note is
   struck; in a roll all are. */
static bool slurred_on(Track *track)
{
    bool under_way = track->slurred;

    if (track->roll || !track->slur) {
        return false;
    }
    track->slurred = true;
    return under_way;
}

/* Whether the note in hand is held into the next event: a tie holds it, a note does in a slur or a roll, and a rest or
   the track's end puts an end to both. */
static void hold_note(Track *track, SoundEventKind next)
{
    if (next == EVENT_TIE) {
        track->hold = true;
    } else if (next == EVENT_NOTE) {
        track->hold = track->slur || track->roll;
    } else {
        track->slur = false;
        track->roll = false;
        track->hold = false;
    }
}

/* A new note: its pitch, its vibrato and tremolo from the start, and the voice struck, unless a slur carries it or an
   effect has the voice. Of a slide under way only what its step has below a whole pitch goes on until its time is over:
   the new note creeps up by a trace, and in a few effects by more. */
static void start_note(Track *track, u8 semitone)
{
    enum { NOTE_OF_OCTAVE_0 = -10, BELOW_WHOLE = 0xFF };
    Voice *voice = &voices[track->voice];

    /* Beyond the highest notes the count starts again from the lowest, which some effects make use of. */
    track->note = (u8)(track->octave * SEMITONES + semitone + track->transpose + NOTE_OF_OCTAVE_0);
    track->pitch = (u32)WorkOutPitch(track) << 8 | (track->pitch & BELOW_WHOLE);
    if (track->vibrato.depth != 0) {
        RestartVibrato(track);
    }
    if (track->tremolo.depth != 0) {
        RestartTremolo(track);
    }
    track->vibrato_pitch = 0;
    track->tremolo.level = 0;
    track->slide_step &= BELOW_WHOLE;

    if (!track->of_effects) {
        track->sounds = true;
        if (effect_on_voice(track->voice) != NULL) {
            return;
        }
    }
    if (!slurred_on(track)) {
        voice->key_on = true;
    }
    voice->volume_changed = true;
    voice->pitch_changed = true;
    WriteInstrument(track);
}

/* Starts the slide the track has asked for, from the pitch now to that of the note some semitones off. */
static void start_slide(Track *track)
{
    s32 way;

    if (track->slide_way == 0) {
        return;
    }
    track->note = (u8)(track->note + track->slide_way);
    way = (s32)WorkOutPitch(track) - (s32)(track->pitch >> 8);
    track->slide_step = way * 256 / track->slide_ticks;
    track->slide_way = 0;
    track->pitch &= ~0xFFu;
}

/*
 * @routine SPC:05B5 RunTrackCommand
 * @routine SPC:05C9 ReadTrackByte
 * @routine SPC:1271 AddTranspose
 * @routine SPC:1275 SetTranspose
 * @routine SPC:1456 RaiseOctave
 * @routine SPC:145C LowerOctave
 * @routine SPC:1460 SetOctave
 * @routine SPC:1464 EchoOn
 * @routine SPC:147D EchoOff
 * @routine SPC:148D NoiseOn
 * @routine SPC:14BB NoiseOff
 * @routine SPC:14D9 PitchModOn
 * @routine SPC:14F2 PitchModOff
 * @routine SPC:15B0 IgnoreSongVolume
 * @routine SPC:1602 PlayEffectTrack1
 * @routine SPC:1606 PlayEffectTrack2
 * @routine SPC:1608 GoToEffectTrack
 * @routine SPC:164A JumpTrack
 * @routine SPC:174B SetNoteLength
 * @routine SPC:174E SetDetune
 * @routine SPC:1752 RaiseSongMark
 * @routine SPC:1755 ClearSongMark
 * @routine SPC:1770 EndTrack
 * WHAT IT DOES: Carries out an event that is not a note, tie or rest. False when it was the end of the track.
 * HOW: The ends of a slur and of a roll do nothing here: FindNextNote has seen them during the note before.
 */
static bool RunTrackCommand(Track *track, const SoundEvent *event)
{
    switch ((SoundEventKind)event->kind) {
    case EVENT_NOTE:
    case EVENT_TIE:
    case EVENT_REST:
    case EVENT_SLUR_OFF:
    case EVENT_ROLL_OFF:
        break;
    case EVENT_END:
        StopTrack(track);
        return false;

    case EVENT_VOLUME:
    case EVENT_VOLUME_FADE:
        FadeTrackVolume(track, event->ticks, event->value);
        break;
    case EVENT_PAN:
    case EVENT_PAN_FADE:
        FadeTrackPan(track, event->ticks, event->value);
        break;
    case EVENT_PAN_LOOP:
        SetPanLoop(track, event->ticks, (s8)event->value);
        break;
    case EVENT_PAN_LOOP_OFF:
        StopPanLoop(track);
        break;

    case EVENT_SLIDE:
        SetSlide(track, event->ticks, (s8)event->value);
        break;
    case EVENT_VIBRATO:
        SetVibrato(track, event);
        break;
    case EVENT_VIBRATO_OFF:
        StopVibrato(track);
        break;
    case EVENT_TREMOLO:
        SetTremolo(track, event);
        break;
    case EVENT_TREMOLO_OFF:
        StopTremolo(track);
        break;

    case EVENT_NOISE_RATE:
        SetNoiseFrequency(track, event->value);
        break;
    case EVENT_NOISE:
        track->noise = event->value != 0;
        break;
    case EVENT_PITCH_MOD:
        track->pitch_mod = event->value != 0;
        break;
    case EVENT_ECHO:
        track->echo = event->value != 0;
        break;

    case EVENT_OCTAVE:
        track->octave = event->value;
        break;
    case EVENT_OCTAVE_STEP:
        track->octave = (u8)(track->octave + (s8)event->value);
        break;
    case EVENT_TRANSPOSE:
        track->transpose = (s8)event->value;
        break;
    case EVENT_TRANSPOSE_STEP:
        track->transpose = (s8)(track->transpose + (s8)event->value);
        break;
    case EVENT_DETUNE:
        track->detune = (s8)event->value;
        break;
    case EVENT_LENGTH:
        track->wait = event->ticks;
        break;

    case EVENT_INSTRUMENT:
        SetInstrument(track, event->value);
        break;
    case EVENT_ATTACK:
        track->envelope.attack = event->value;
        WriteEnvelope(track);
        break;
    case EVENT_DECAY:
        track->envelope.decay = event->value;
        WriteEnvelope(track);
        break;
    case EVENT_SUSTAIN_LEVEL:
        track->envelope.sustain_level = event->value;
        WriteEnvelope(track);
        break;
    case EVENT_SUSTAIN_RATE:
        track->envelope.sustain_rate = event->value;
        WriteEnvelope(track);
        break;
    case EVENT_ENVELOPE_RESET:
        ResetEnvelope(track);
        break;

    case EVENT_LOOP_START:
        StartLoop(track, event->value);
        break;
    case EVENT_LOOP_END:
        EndLoop(track);
        break;
    case EVENT_JUMP_ON_PASS:
        JumpOnPass(track, event);
        break;
    case EVENT_JUMP:
    case EVENT_EFFECT_TRACK:
        track->next = event->target;
        break;
    case EVENT_JUMP_IF_ARMED:
        JumpIfArmed(track, event);
        break;
    case EVENT_SLUR_ON:
        SlurOn(track);
        break;
    case EVENT_ROLL_ON:
        RollOn(track);
        break;

    case EVENT_TEMPO:
    case EVENT_TEMPO_FADE:
        fade_start(&song.tempo, event->value, event->ticks);
        break;
    case EVENT_ECHO_VOLUME:
    case EVENT_ECHO_VOLUME_FADE:
        fade_start(&song.echo_volume, (s8)event->value, event->ticks);
        break;
    case EVENT_ECHO_FEEDBACK:
        fade_start(&song.echo_feedback, (s8)event->value, event->ticks);
        break;
    case EVENT_ECHO_FILTER:
        FadeEchoFilter(event->ticks, event->value);
        break;
    case EVENT_SONG_VOLUME:
        song.volume = event->value;     /* heard from each voice's next change on */
        break;
    case EVENT_OWN_VOLUME:
        track->own_volume = true;
        break;
    case EVENT_MARK_RAISE:
        song.mark++;
        break;
    case EVENT_MARK_CLEAR:
        song.mark = 0;
        break;
    }
    return true;
}

/*
 * @routine SPC:03D9 StepTrack
 * WHAT IT DOES: Reads a track on when its last event has run out: carries out every command up to the next note, tie or
 * rest and starts that.
 * HOW: A length that a command has set goes before the event's own. After a note or a tie FindNextNote looks ahead for
 * what follows, to hold the note into a tie, slur or roll, and a slide the track has asked for sets out. A rest does
 * neither: a slide waits for the next note.
 */
void StepTrack(Track *track)
{
    const SoundEvent *event;

    for (;;) {
        event = &sound_events[track->next];
        track->next++;
        if (event->kind <= EVENT_REST) {
            break;
        }
        if (!RunTrackCommand(track, event)) {
            return;
        }
    }
    if (track->wait == 0) {
        track->wait = event->ticks;
    }
    if (event->kind == EVENT_REST) {
        return;
    }
    if (event->kind == EVENT_NOTE) {
        start_note(track, event->value);
    }
    hold_note(track, FindNextNote(track));
    start_slide(track);
}

/*
 * @routine SPC:1772 StopTrack
 * WHAT IT DOES: Takes a voice away from a track and switches off the noise, the bending and the echo it had.
 * HOW: A slur of the song has lost its note to an effect, so when the voice comes back its next note is struck anew.
 */
void StopTrack(Track *track)
{
    track->use = TRACK_STOPPED;
    track->paused = false;
    track->jump_armed = false;
    track->noise = false;
    track->pitch_mod = false;
    track->echo = false;
    if (track->of_effects) {
        song.tracks[track->voice].slurred = false;
    }
}
