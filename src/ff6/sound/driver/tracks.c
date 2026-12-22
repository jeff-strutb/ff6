/*
 * tracks.c: reading a track's sequence: notes, rests, ties and commands,
 * and the look-ahead that decides whether a note is held into the next.
 */
#include "driver.h"

/* True when a voice in a roll or slur already sounds and is not to be keyed
   on again; the slur's first note marks it. Three masks of voices are given:
   in a roll, in a slur, and slurs under way. */
static bool slurred_on(u16 rolls, u16 slurs, u16 under_way)
{
    u8 voice = rd8(zVoiceBit);

    if (voice & rd8(rolls))
        return false;
    voice = rd8(zVoiceBit);
    voice &= rd8(slurs);
    if (voice == 0)
        return false;
    if (voice & rd8(under_way))
        return true;
    set_bits(under_way, rd8(zVoiceBit));
    return false;
}

/* Marks whether the note in hand is held into the next event. A tie holds
   it, a rest ends slur and roll, and a note holds it in a slur or a roll. */
static void hold_note(u8 next, u8 voice, u16 holds, u16 slurs, u16 rolls)
{
    u8 held;

    if (next >= NOTE_TIE && next < NOTE_REST) {
        set_bits(holds, voice);
        return;
    }
    if (next >= NOTE_REST) {
        clear_bits(slurs, voice);
        clear_bits(rolls, voice);
    }
    clear_bits(holds, voice);
    held = rd8(slurs);
    held |= rd8(rolls);
    held &= rd8(zVoiceBit);
    set_bits(holds, held);
}

/* A new note: its pitch, its vibrato and tremolo from the start, and the
   voice keyed on unless a slur carries it or an effect has the voice. */
static void start_note(u8 track)
{
    u8 note = divide(rd8(zParam), NOTE_LENGTHS).quotient;
    u8 depth;

    wr8(zParam, note);
    track = rd8(zTrack);
    note = (u8)(rd8(vOctave + track) * 12);
    note += rd8(zParam);
    note += rd8(vTranspose + track);
    note -= 10;
    wr8(vNote + track, note);
    WorkOutPitch(track, note);
    copy8(vPitch + track, zMath);
    copy8(vPitch + 1 + track, zMath + 1);

    depth = rd8(vVibratoDepth + track);
    if (depth != 0) {
        wr8(zParam, depth);
        RestartVibrato(track);
    }
    depth = rd8(vTremoloDepth + track);
    if (depth != 0) {
        wr8(zParam, depth);
        RestartTremolo(track);
    }
    wr16(vVibratoPitch + track, 0);
    wr16(vTremoloLevel + track, 0);
    wr16(vSlideStep + track, 0);

    if (track < FIRST_EFFECT_TRACK) {
        u8 taken;

        set_bits(zMusicStarted, rd8(zVoiceBit));
        taken = rd8(zEffectVoices);
        taken |= rd8(zSystemVoices);
        if (taken & rd8(zVoiceBit))
            return;
        if (!slurred_on(zMusicRoll, zMusicSlur, zMusicSlurred))
            set_bits(zKeyOn, rd8(zVoiceBit));
    } else {
        if (!slurred_on(zEffectRoll, zEffectSlur, zEffectSlurred))
            set_bits(zKeyOn, rd8(zVoiceBit));
    }
    set_bits(zVolumeChanged, rd8(zVoiceBit));
    set_bits(zPitchChanged, rd8(zVoiceBit));
    WriteInstrument(track);
}

/* Starts the slide the track has asked for: the way to the note some
   semitones off, divided by the slide's ticks, as a 24-bit step. */
static void start_slide(u8 track)
{
    u8 note = rd8(vSlideInterval + track);
    u16 from, to;
    u8 ticks;
    bool up;

    if (note == 0)
        return;
    note += rd8(vNote + track);
    wr8(vNote + track, note);
    WorkOutPitch(track, note);
    from = rd16_high_first(vPitch + track);
    wr16(zTemp, from);
    to = rd16(zMath);
    from = rd16(zTemp);
    up = to >= from;
    wr16(zTemp, (u16)(to - from));
    if (!up)
        negate16(zTemp);

    ticks = rd8(vSlideTime + track);
    if (ticks == 0) {
        wr8(zTemp + 2, 0);              /* 256 ticks: the difference is the fraction */
    } else {
        Division d = divide(rd8(zTemp + 1), ticks);

        wr8(zTemp + 2, d.quotient);
        d = divide(word(rd8(zTemp), d.remainder), ticks);
        wr8(zTemp + 1, d.quotient);
        d = divide(word(0, d.remainder), ticks);
        wr8(zTemp, d.quotient);
    }
    if (!up) {
        flip_bits(zTemp, 0xFF);
        flip_bits(zTemp + 1, 0xFF);
        flip_bits(zTemp + 2, 0xFF);
        if (increase16(zTemp) == 0)
            (void)increase(zTemp + 2);
    }
    track = rd8(zTrack);
    wr16(vSlideStep + track, rd16(zTemp + 1));
    copy8(vSlideStepLow + track, zTemp);
    wr8(vSlideInterval + track, 0);
    wr8(vSlideFraction + track, 0);
}

/*
 * @routine SPC:03D9 StepTrack
 * WHAT IT DOES: Reads a track on when its last event has run out: takes every command
 * up to the next note, tie or rest and starts that.
 * HOW: Commands ($C4 up) run until one ends the track or a note comes. The byte modulo
 * 14 picks the length from NoteLengths, unless a command has set one. Notes are below
 * $A8, the byte over 14 a semitone in the track's octave; the octave times 12, the
 * transposition and the note less 10 make the semitone number. A note starts vibrato
 * and tremolo anew and keys the voice on, but not in a slur under way and not while an
 * effect has the voice. $A8 to $B5 are ties, which only wait. $B6 up are rests, which
 * end here. After a note or a tie FindNextNote looks ahead for what follows, to hold
 * the note into a tie, slur or roll, and a slide the track has asked for is worked out
 * as a 24-bit step per tick. An effect voice's tie or rest works as the music's does,
 * with masks of its own.
 * WAITS: no.
 * Entry: X the track, also in zTrack; zVoiceBit its voice. Exit: X kept. An ended track
 * returns from here too: EndTrack drops the way back into this loop.
 */
void StepTrack(u8 track)
{
    u8 next, note;
    bool effect;

    for (;;) {
        note = ReadTrackByte(track);
        if (note < TRACK_COMMAND)
            break;
        if (RunTrackCommand(track, note))
            return;
    }
    if (rd8(zTrackWait + track) == 0) {
        Division d = divide(note, NOTE_LENGTHS);

        track = rd8(zTrack);
        copy8(zTrackWait + track, NoteLengths + d.remainder);
    }
    if (rd8(zParam) < NOTE_TIE)
        start_note(track);
    else if (rd8(zParam) >= NOTE_REST)
        return;

    next = FindNextNote(track);
    effect = track >= FIRST_EFFECT_TRACK;
    if (effect)
        hold_note(next, rd8(zVoiceBit), zEffectHold, zEffectSlur, zEffectRoll);
    else
        hold_note(next, rd8(zVoiceBit), zMusicHold, zMusicSlur, zMusicRoll);
    start_slide(track);
}

/* The routine of a sequence command. True when the command ends the track. */
static bool run_command(u8 track, u8 command, u8 param)
{
    switch (command) {
    case 0xC4: SetTrackVolume(track, param); return false;
    case 0xC5: FadeTrackVolume(track, param); return false;
    case 0xC6: SetTrackPan(track, param); return false;
    case 0xC7: FadeTrackPan(track, param); return false;
    case 0xC8: SetSlide(track, param); return false;
    case 0xC9: SetVibrato(track, param); return false;
    case 0xCA: StopVibrato(track, param); return false;
    case 0xCB: SetTremolo(track, param); return false;
    case 0xCC: StopTremolo(track, param); return false;
    case 0xCD: SetPanLoop(track, param); return false;
    case 0xCE: StopPanLoop(track, param); return false;
    case 0xCF: SetNoiseFrequency(track, param); return false;
    case 0xD0: NoiseOn(track); return false;
    case 0xD1: NoiseOff(track); return false;
    case 0xD2: PitchModOn(track); return false;
    case 0xD3: PitchModOff(track); return false;
    case 0xD4: EchoOn(track); return false;
    case 0xD5: EchoOff(track); return false;
    case 0xD6: SetOctave(track, param); return false;
    case 0xD7: RaiseOctave(track); return false;
    case 0xD8: LowerOctave(track); return false;
    case 0xD9: SetTranspose(track, param); return false;
    case 0xDA: AddTranspose(track, param); return false;
    case 0xDB: SetDetune(track, param); return false;
    case COMMAND_INSTRUMENT: SetInstrument(track, param); return false;
    case 0xDD: SetAttack(track, param); return false;
    case 0xDE: SetDecay(track, param); return false;
    case 0xDF: SetSustainLevel(track, param); return false;
    case 0xE0: SetSustainRate(track, param); return false;
    case 0xE1: ResetEnvelope(track); return false;
    case 0xE2: StartLoop(track); return false;
    case COMMAND_END_LOOP: EndLoop(track); return false;
    case 0xE4: SlurOn(track); return false;
    case COMMAND_SLUR_OFF: NoCommand(); return false;
    case 0xE6: RollOn(track); return false;
    case COMMAND_ROLL_OFF: NoCommand(); return false;
    case 0xE8: SetNoteLength(track, param); return false;
    case COMMAND_EFFECT_1: return PlayEffectTrack1(track, param);
    case COMMAND_EFFECT_2: return PlayEffectTrack2(track, param);
    case 0xF0: SetTempo(param); return false;
    case 0xF1: FadeTempo(track, param); return false;
    case 0xF2: SetEchoVolume(param); return false;
    case 0xF3: FadeEchoVolume(track, param); return false;
    case 0xF4: SetSongVolume(param); return false;
    case COMMAND_JUMP_ON_PASS: JumpOnPass(track, param); return false;
    case COMMAND_JUMP: JumpTrack(track, param); return false;
    case 0xF7: FadeEchoFeedback(track, param); return false;
    case 0xF8: FadeEchoFilter(track, param); return false;
    case 0xF9: RaiseSongMark(); return false;
    case 0xFA: ClearSongMark(); return false;
    case 0xFB: IgnoreSongVolume(); return false;
    case 0xFC: JumpIfArmed(track, param); return false;
    default: return EndTrack(track);
    }
}

/*
 * @routine SPC:05B5 RunTrackCommand
 * WHAT IT DOES: Runs a sequence command: finds its routine, reads its first parameter
 * and goes there.
 * HOW: The routine's address from TrackCommands is pushed for the RET that goes to it.
 * A command whose length in TrackCommandLengths is not 0 has a first byte to read, so
 * the code falls into ReadTrackByte and that RET goes to the routine; the others get 0.
 * WAITS: no.
 * Entry: A the command, $C4 up, with the carry set; X the track, also in zTrack. Exit:
 * X kept; true when the track ended (the way back is dropped off the stack then).
 */
bool RunTrackCommand(u8 track, u8 command)
{
    u8 index = command - TRACK_COMMAND;
    u8 param = 0;

    (void)rd16_high_first(TrackCommands + 2 * index);   /* run_command knows it */
    if (rd8(TrackCommandLengths + index) != 0)
        param = ReadTrackByte(track);
    return run_command(track, command, param);
}

/*
 * @routine SPC:05C9 ReadTrackByte
 * WHAT IT DOES: Takes the next byte of a track's sequence.
 * HOW: Reads through zTrackPos, keeps the byte in zParam and moves the position on.
 * WAITS: no.
 * Entry: X the track. Exit: A the byte, X and Y kept.
 */
u8 ReadTrackByte(u8 track)
{
    u8 value = rd8(rd16(zTrackPos + track));

    wr8(zParam, value);
    if (increase(zTrackPos + track) == 0)
        (void)increase(zTrackPos + 1 + track);
    return value;
}

/*
 * @routine SPC:05D4 FindNextNote
 * WHAT IT DOES: Looks ahead in a track for its next note, tie or rest without playing
 * anything, so the note in hand knows how it will end.
 * HOW: Walks from the track's position with zPointer. Loops and jumps are followed as
 * they will go, loop slots with zPeekDepth. Commands that end a slur or a roll do so
 * here, not when they are reached: their own routines do nothing. An instrument change
 * ends both. Other commands are stepped over by length. The instrument change is not:
 * its parameter is read as the next event, an original bug that does no harm, since
 * instrument numbers read as notes, but it hides a tie that follows. The end of the
 * track and a move to an effect's sequence read as an end.
 * WAITS: no.
 * Entry: X the track, zVoiceBit its voice. Exit: A the note, tie or rest byte, or $EB
 * for the end; X kept.
 */
u8 FindNextNote(u8 track)
{
    wr16(zPointer, rd16(zTrackPos + track));
    copy8(zPeekDepth, zLoopDepth + track);
    for (;;) {
        u8 event = rd8(rd16(zPointer));
        u8 length;

        if (event < TRACK_COMMAND)
            return event;
        (void)increase16(zPointer);
        switch (event) {
        case COMMAND_END:
            return event;
        case COMMAND_JUMP:
            PeekJump(0);
            break;
        case COMMAND_END_LOOP:
            PeekEndLoop(track);
            break;
        case COMMAND_JUMP_ON_PASS:
            PeekJumpOnPass(track);
            break;
        case COMMAND_SLUR_OFF:
            SlurOff(track);
            break;
        case COMMAND_ROLL_OFF:
            RollOff(track);
            break;
        case COMMAND_EFFECT_1:
            if (PeekEffectTrack1(0))
                return COMMAND_END;
            break;
        case COMMAND_EFFECT_2:
            if (PeekEffectTrack2(0))
                return COMMAND_END;
            break;
        case COMMAND_INSTRUMENT:
            SlurOff(track);
            RollOff(track);
            break;
        default:
            for (length = rd8(TrackCommandLengths + event - TRACK_COMMAND); length != 0; length--)
                (void)increase16(zPointer);
            break;
        }
    }
}

/*
 * @routine SPC:1770 EndTrack
 * WHAT IT DOES: Ends a track: the sequence command $EB, which every unused command
 * number also runs.
 * HOW: Pulls the return address, so that the RET leaves StepTrack and not just the
 * command, and falls into StopTrack.
 * WAITS: no.
 * Entry: X the track, zVoiceBit its voice; called from StepTrack's loop. Exit: X kept;
 * returns to StepTrack's caller.
 */
bool EndTrack(u8 track)
{
    StopTrack(track);
    return true;
}

/*
 * @routine SPC:1772 StopTrack
 * WHAT IT DOES: Takes a voice away from a track and switches off what the track had on
 * it: noise, pitch modulation and echo.
 * HOW: The voice leaves zMusicVoices, or for an effect track both effect masks. The
 * effect case also clears zMusicSlurred; its own mask is zEffectSlurred, an original
 * slip. Then NoiseOff, PitchModOff, EchoOff.
 * WAITS: no.
 * Entry: X the track, zVoiceBit its voice. Exit: X kept.
 */
void StopTrack(u8 track)
{
    u8 voice = rd8(zVoiceBit);

    if (track < FIRST_EFFECT_TRACK) {
        clear_bits(zMusicVoices, voice);
    } else {
        clear_bits(zEffectVoices, voice);
        clear_bits(zSystemVoices, voice);
        clear_bits(zMusicSlurred, voice);
    }
    NoiseOff(track);
    PitchModOff(track);
    EchoOff(track);
}
