; track_notes.asm: the sequence commands that change how a track's notes are
; played: octave, tuning, slides, length, instrument and envelope.

org !AT_SetSlide

; @routine SPC:1266 SetSlide
; WHAT IT DOES: Sequence command $C8: makes the next note slide to another pitch.
; HOW: Keeps the time, plus one, and the way in semitones; StepTrack starts the slide
; with the next note or tie. $FF gives 256 ticks.
; WAITS: no.
; Entry: X the track, A the ticks. Exit: X kept.
SetSlide:
    inc a
    mov.w !vSlideTime+x,a
    call ReadTrackByte
    mov.w !vSlideInterval+x,a
    ret

; @routine SPC:1271 AddTranspose
; WHAT IT DOES: Sequence command $DA: moves a track's notes up or down from where they
; are transposed to now.
; HOW: Adds to vTranspose; falls into SetTranspose.
; WAITS: no.
; Entry: X the track, A the semitones, signed. Exit: X kept.
AddTranspose:
    clrc
    adc.w a,!vTranspose+x

; @routine SPC:1275 SetTranspose
; WHAT IT DOES: Sequence command $D9: transposes a track.
; HOW: Added to every note from the next on.
; WAITS: no.
; Entry: X the track, A the semitones, signed. Exit: X kept.
SetTranspose:
    mov.w !vTranspose+x,a
    ret

org !AT_RaiseOctave

; @routine SPC:1456 RaiseOctave
; WHAT IT DOES: Sequence command $D7: one octave up.
; HOW: Adds one and goes to SetOctave.
; WAITS: no.
; Entry: X the track. Exit: X kept.
RaiseOctave:
    mov.w a,!vOctave+x
    inc a
    bra SetOctave

; @routine SPC:145C LowerOctave
; WHAT IT DOES: Sequence command $D8: one octave down.
; HOW: Takes one off and falls into SetOctave.
; WAITS: no.
; Entry: X the track. Exit: X kept.
LowerOctave:
    mov.w a,!vOctave+x
    dec a

; @routine SPC:1460 SetOctave
; WHAT IT DOES: Sequence command $D6: sets a track's octave.
; HOW: Used from the next note on.
; WAITS: no.
; Entry: X the track, A the octave. Exit: X kept.
SetOctave:
    mov.w !vOctave+x,a
    ret

org !AT_SetInstrument

; @routine SPC:1502 SetInstrument
; WHAT IT DOES: Sequence command $DC: gives a track an instrument.
; HOW: Copies the instrument's pitch factor and envelope to the track. A music voice
; follows the song's volume again. The DSP hears of it with the next note.
; WAITS: no.
; Entry: X the track, A the instrument. Exit: X kept.
SetInstrument:
    mov.w !vInstrument+x,a
    asl a
    mov y,a
    mov.w a,!InstrumentTuning+y
    mov.w !vTuning+x,a
    mov.w a,!InstrumentTuning+1+y
    mov.w !vTuning+1+x,a
    mov.w a,!InstrumentAdsr+y
    mov.w !vAdsr+x,a
    mov.w a,!InstrumentAdsr+1+y
    mov.w !vAdsr+1+x,a
    cmp x,#$10
    bcs .done
    mov.b a,!zVoiceBit
    tclr !zFullVolume,a
.done:
    ret

; @routine SPC:1529 WriteInstrument
; WHAT IT DOES: Writes a track's instrument to its voice: sample and envelope.
; HOW: The sample's number, then WriteEnvelope.
; WAITS: no.
; Entry: X the track, zVoiceBit its voice. Exit: X kept.
WriteInstrument:
    mov.w a,!vInstrument+x
    mov y,a
    mov a,x
    xcn a
    lsr a
    or a,#$04
    mov.b !DSP_ADDRESS,a
    mov.b !DSP_DATA,y
    bra WriteEnvelope

; @routine SPC:1538 SetAttack
; WHAT IT DOES: Sequence command $DD: sets how fast a track's notes rise.
; HOW: Four bits of the first envelope byte; falls into WriteEnvelope.
; WAITS: no.
; Entry: X the track, A the rate, 0 to 15. Exit: X kept.
SetAttack:
    and a,#$0F
    mov.b !zParam,a
    mov.w a,!vAdsr+x
    and a,#$70
    or.b a,!zParam
    or a,#$80
    mov.w !vAdsr+x,a

; @routine SPC:1548 WriteEnvelope
; WHAT IT DOES: Writes a track's envelope to its voice.
; HOW: Both bytes, unless the track is the music's and an effect has the voice.
; WAITS: no.
; Entry: X the track, zVoiceBit its voice. Exit: X kept.
WriteEnvelope:
    cmp x,#$10
    bcs .write
    mov.b a,!zEffectVoices
    or.b a,!zSystemVoices
    and.b a,!zVoiceBit
    beq .write
    ret
.write:
    mov a,x
    xcn a
    lsr a
    or a,#$05
    mov y,a
    mov.w a,!vAdsr+x
    call WriteDsp
    inc y
    mov.w a,!vAdsr+1+x
    jmp WriteDsp

; @routine SPC:1568 SetDecay
; WHAT IT DOES: Sequence command $DE: sets how fast a track's notes fall to their
; sustain level.
; HOW: Three bits of the first envelope byte, then WriteEnvelope.
; WAITS: no.
; Entry: X the track, A the rate, 0 to 7. Exit: X kept.
SetDecay:
    and a,#$07
    xcn a
    mov.b !zParam,a
    mov.w a,!vAdsr+x
    and a,#$0F
    or.b a,!zParam
    or a,#$80
    mov.w !vAdsr+x,a
    bra WriteEnvelope

; @routine SPC:157B SetSustainLevel
; WHAT IT DOES: Sequence command $DF: sets the level a track's notes are held at.
; HOW: Three bits of the second envelope byte, then WriteEnvelope.
; WAITS: no.
; Entry: X the track, A the level, 0 to 7. Exit: X kept.
SetSustainLevel:
    and a,#$07
    xcn a
    asl a
    mov.b !zParam,a
    mov.w a,!vAdsr+1+x
    and a,#$1F
    or.b a,!zParam
    mov.w !vAdsr+1+x,a
    bra WriteEnvelope

; @routine SPC:158D SetSustainRate
; WHAT IT DOES: Sequence command $E0: sets how fast a held note of a track dies away.
; HOW: Five bits of the second envelope byte, then WriteEnvelope.
; WAITS: no.
; Entry: X the track, A the rate, 0 to 31. Exit: X kept.
SetSustainRate:
    and a,#$1F
    mov.b !zParam,a
    mov.w a,!vAdsr+1+x
    and a,#$E0
    or.b a,!zParam
    mov.w !vAdsr+1+x,a
    bra WriteEnvelope

; @routine SPC:159D ResetEnvelope
; WHAT IT DOES: Sequence command $E1: gives a track its instrument's own envelope back.
; HOW: Copies both bytes from InstrumentAdsr, then WriteEnvelope.
; WAITS: no.
; Entry: X the track. Exit: X kept.
ResetEnvelope:
    mov.w a,!vInstrument+x
    asl a
    mov y,a
    mov.w a,!InstrumentAdsr+y
    mov.w !vAdsr+x,a
    mov.w a,!InstrumentAdsr+1+y
    mov.w !vAdsr+1+x,a
    bra WriteEnvelope

org !AT_SetNoteLength

; @routine SPC:174B SetNoteLength
; WHAT IT DOES: Sequence command $E8: gives the next note a length of its own.
; HOW: Sets the track's wait, which StepTrack then leaves as it is.
; WAITS: no.
; Entry: X the track, A the ticks. Exit: A, X and Y kept.
SetNoteLength:
    mov.b !zTrackWait+x,a
    ret

; @routine SPC:174E SetDetune
; WHAT IT DOES: Sequence command $DB: puts a track slightly out of tune.
; HOW: WorkOutPitch adds it to the high byte of the instrument's pitch factor.
; WAITS: no.
; Entry: X the track, A the amount, signed. Exit: A, X and Y kept.
SetDetune:
    mov.w !vDetune+x,a
    ret
