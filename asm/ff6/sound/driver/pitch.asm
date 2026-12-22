; pitch.asm: from a semitone number to the pitch a voice's DSP registers get.

org !AT_WorkOutPitch

; @routine SPC:0554 WorkOutPitch
; WHAT IT DOES: Works out the DSP pitch of a note for the track's instrument.
; HOW: The note over 12 is octave and semitone. The semitone's frequency is multiplied
; by the instrument's 16-bit fraction, its high byte moved by the track's detune. A
; fraction below one half stands for one and that much: the frequency itself is added.
; The result is doubled or halved until it is in the note's octave, octave 4 being the
; table's. The test for a negative octave never holds: 255 over 12 is 21.
; WAITS: no.
; Entry: A the note, X the track, also in zTrack. Exit: zMath the pitch, X kept.
WorkOutPitch:
    mov x,#$0C
    mov y,#$00
    div ya,x
    mov.b x,!zTrack
    mov.b !zTemp2,a
    mov a,y
    asl a
    mov y,a
    mov.w a,NoteFrequencies+y
    mov.b !zMath2,a
    mov.w a,NoteFrequencies+1+y
    mov.b !zMath2+1,a
    mov y,a
    mov.w a,!vTuning+x
    clrc
    adc.w a,!vDetune+x
    push p
    push a
    mul ya
    movw !zMath,ya
    mov.b y,!zMath2
    pop a
    mul ya
    mov a,y
    mov y,#$00
    addw ya,!zMath
    movw !zMath,ya
    mov.w a,!vTuning+1+x
    beq .no_fine
    mul ya
    mov a,y
    mov y,#$00
    addw ya,!zMath
    bra .whole
.no_fine:
    mov.b a,!zMath
.whole:
    pop p
    bmi .to_octave
    addw ya,!zMath2
    ; the table is octave 4
.to_octave:
    movw !zMath,ya
    mov a,#$04
    mov.b y,!zTemp2
    bmi .halve
    cmp.b a,!zTemp2
    bcs .at_most_4
.double:
    asl.b !zMath
    rol.b !zMath+1
    inc a
    cbne !zTemp2,.double
    bra .done
.halve:
    lsr.b !zMath+1
    ror.b !zMath
    dec a
.at_most_4:
    cbne !zTemp2,.halve
.done:
    ret

org !AT_WriteVoicePitch

; @routine SPC:0914 WriteVoicePitch
; WHAT IT DOES: Writes a voice's pitch to the DSP: the note's, with its vibrato and,
; for the music, the S-CPU's pitch ratio.
; HOW: A ratio below $80 adds twice its part of the pitch, $80 and up takes the pitch
; down to that part, 0 leaves it alone. The two registers are written only where they
; differ.
; WAITS: no.
; Entry: X the track; zTemp + 1 the voice's DSP_PITCH register. Exit: X kept.
WriteVoicePitch:
    mov.w a,!vPitch+1+x
    mov y,a
    mov.w a,!vPitch+x
    movw !zTemp+2,ya
    mov.w a,!vVibratoPitch+1+x
    mov y,a
    mov.w a,!vVibratoPitch+x
    addw ya,!zTemp+2
    movw !zTemp+2,ya
    cmp x,#$10
    bcc .music_ratio
    movw ya,!zTemp+2
    bra .write
.music_ratio:
    mov.b a,!zPitchScale+1
    push p
    push a
    mul ya
    movw !zTemp+4,ya
    pop a
    mov.b y,!zTemp+2
    mul ya
    mov a,y
    mov y,#$00
    addw ya,!zTemp+4
    pop p
    bmi .write
    asl a
    push a
    mov a,y
    rol a
    mov y,a
    pop a
    addw ya,!zTemp+2
.write:
    push x
    mov.b x,!zTemp+1
    mov.b !DSP_ADDRESS,x
    cmp.b a,!DSP_DATA
    beq .low_done
    mov.b !DSP_DATA,a
.low_done:
    inc x
    mov.b !DSP_ADDRESS,x
    cmp.b y,!DSP_DATA
    beq .high_done
    mov.b !DSP_DATA,y
.high_done:
    pop x
    ret
