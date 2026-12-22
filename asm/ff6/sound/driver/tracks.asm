; tracks.asm: reading a track's sequence: notes, rests, ties and commands,
; and the look-ahead that decides whether a note is held into the next.

org !AT_StepTrack

; @routine SPC:03D9 StepTrack
; WHAT IT DOES: Reads a track on when its last event has run out: takes every command
; up to the next note, tie or rest and starts that.
; HOW: Commands ($C4 up) run until one ends the track or a note comes. The byte modulo
; 14 picks the length from NoteLengths, unless a command has set one. Notes are below
; $A8, the byte over 14 a semitone in the track's octave; the octave times 12, the
; transposition and the note less 10 make the semitone number. A note starts vibrato
; and tremolo anew and keys the voice on, but not in a slur under way and not while an
; effect has the voice. $A8 to $B5 are ties, which only wait. $B6 up are rests, which
; end here. After a note or a tie FindNextNote looks ahead for what follows, to hold
; the note into a tie, slur or roll, and a slide the track has asked for is worked out
; as a 24-bit step per tick. An effect voice's tie or rest works as the music's does,
; with masks of its own.
; WAITS: no.
; Entry: X the track, also in zTrack; zVoiceBit its voice. Exit: X kept. An ended track
; returns from here too: EndTrack drops the way back into this loop.
StepTrack:
    call ReadTrackByte
    cmp a,#$C4
    bcc .event
    call RunTrackCommand
    bra StepTrack
    ; a note or tie or rest: its length unless a command has set one
.event:
    mov.b y,!zTrackWait+x
    bne .has_length
    mov y,#$00
    mov x,#$0E
    div ya,x
    mov.b x,!zTrack
    mov.w a,NoteLengths+y
    mov.b !zTrackWait+x,a
.has_length:
    cmp !zParam,#$A8
    bcc .note
    cmp !zParam,#$B6
    bcs .rest
    jmp .look_ahead
.rest:
    ret
.note:
    mov.b a,!zParam
    mov y,#$00
    mov x,#$0E
    div ya,x
    mov.b !zParam,a
    mov.b x,!zTrack
    mov.w a,!vOctave+x
    mov y,#$0C
    mul ya
    clrc
    adc.b a,!zParam
    clrc
    adc.w a,!vTranspose+x
    setc
    sbc a,#$0A
    mov.w !vNote+x,a
    call WorkOutPitch
    mov.b a,!zMath
    mov.w !vPitch+x,a
    mov.b a,!zMath+1
    mov.w !vPitch+1+x,a
    mov.w a,!vVibratoDepth+x
    beq .tremolo
    mov.b !zParam,a
    call RestartVibrato
.tremolo:
    mov.w a,!vTremoloDepth+x
    beq .clear_levels
    mov.b !zParam,a
    call RestartTremolo
    mov a,#$00
.clear_levels:
    mov.w !vVibratoPitch+x,a
    mov.w !vVibratoPitch+1+x,a
    mov.w !vTremoloLevel+x,a
    mov.w !vTremoloLevel+1+x,a
    mov.w !vSlideStep+x,a
    mov.w !vSlideStep+1+x,a
    cmp x,#$10
    bcs .effect_note
    or !zMusicStarted,!zVoiceBit
    mov.b a,!zEffectVoices
    or.b a,!zSystemVoices
    and.b a,!zVoiceBit
    bne .look_ahead
    mov.b a,!zVoiceBit
    and.b a,!zMusicRoll
    bne .key_on
    mov.b a,!zVoiceBit
    and.b a,!zMusicSlur
    beq .key_on
    and.b a,!zMusicSlurred
    bne .mark_changed
    or !zMusicSlurred,!zVoiceBit
    bra .key_on
.effect_note:
    mov.b a,!zVoiceBit
    and.b a,!zEffectRoll
    bne .key_on
    mov.b a,!zVoiceBit
    and.b a,!zEffectSlur
    beq .key_on
    and.b a,!zEffectSlurred
    bne .mark_changed
    or !zEffectSlurred,!zVoiceBit
.key_on:
    or !zKeyOn,!zVoiceBit
.mark_changed:
    or !zVolumeChanged,!zVoiceBit
    or !zPitchChanged,!zVoiceBit
    call WriteInstrument
    ; the note is held into a tie or slur or roll
.look_ahead:
    call FindNextNote
    mov y,a
    mov.b a,!zVoiceBit
    cmp x,#$10
    bcs .effect_ahead
    cmp y,#$B6
    bcs .before_rest
    cmp y,#$A8
    bcc .before_note
    tset !zMusicHold,a
    bra .slide
.before_rest:
    tclr !zMusicSlur,a
    tclr !zMusicRoll,a
.before_note:
    tclr !zMusicHold,a
    mov.b a,!zMusicSlur
    or.b a,!zMusicRoll
    and.b a,!zVoiceBit
    tset !zMusicHold,a
    bra .slide
    ; the same for the effects' masks
.effect_ahead:
    cmp y,#$B6
    bcs .effect_before_rest
    cmp y,#$A8
    bcc .effect_before_note
    tset !zEffectHold,a
    bra .slide
.effect_before_rest:
    tclr !zEffectSlur,a
    tclr !zEffectRoll,a
.effect_before_note:
    tclr !zEffectHold,a
    mov.b a,!zEffectSlur
    or.b a,!zEffectRoll
    and.b a,!zVoiceBit
    tset !zEffectHold,a
    ; a slide the track asked for: the way to its note
.slide:
    mov.w a,!vSlideInterval+x
    beq .done
    clrc
    adc.w a,!vNote+x
    mov.w !vNote+x,a
    call WorkOutPitch
    mov.w a,!vPitch+1+x
    mov y,a
    mov.w a,!vPitch+x
    movw !zTemp,ya
    movw ya,!zMath
    setc
    subw ya,!zTemp
    movw !zTemp,ya
    push p
    bcs .divide
    eor !zTemp,#$FF
    eor !zTemp+1,#$FF
    incw !zTemp
    ; over its ticks as a 24-bit step
.divide:
    mov.w a,!vSlideTime+x
    bne .ticks
    mov !zTemp+2,#$00
    bra .sign
.ticks:
    mov x,a
    mov.b a,!zTemp+1
    mov y,#$00
    div ya,x
    mov.b !zTemp+2,a
    mov.b a,!zTemp
    div ya,x
    mov.b !zTemp+1,a
    mov a,#$00
    div ya,x
    mov.b !zTemp,a
.sign:
    pop p
    bcs .store_step
    eor !zTemp,#$FF
    eor !zTemp+1,#$FF
    eor !zTemp+2,#$FF
    incw !zTemp
    bne .store_step
    inc.b !zTemp+2
.store_step:
    mov.b x,!zTrack
    movw ya,!zTemp+1
    mov.w !vSlideStep+x,a
    mov a,y
    mov.w !vSlideStep+1+x,a
    mov.b a,!zTemp
    mov.w !vSlideStepLow+x,a
    mov a,#$00
    mov.w !vSlideInterval+x,a
    mov.w !vSlideFraction+x,a
.done:
    ret

org !AT_RunTrackCommand

; @routine SPC:05B5 RunTrackCommand
; WHAT IT DOES: Runs a sequence command: finds its routine, reads its first parameter
; and goes there.
; HOW: The routine's address from TrackCommands is pushed for the RET that goes to it.
; A command whose length in TrackCommandLengths is not 0 has a first byte to read, so
; the code falls into ReadTrackByte and that RET goes to the routine; the others get 0.
; WAITS: no.
; Entry: A the command, $C4 up, with the carry set; X the track, also in zTrack. Exit:
; X kept; true when the track ended (the way back is dropped off the stack then).
RunTrackCommand:
    sbc a,#$C4
    asl a
    mov y,a
    mov.w a,TrackCommands+1+y
    push a
    mov.w a,TrackCommands+y
    push a
    mov a,y
    lsr a
    mov y,a
    mov.w a,TrackCommandLengths+y
    beq ReadTrackByte_done

; @routine SPC:05C9 ReadTrackByte
; WHAT IT DOES: Takes the next byte of a track's sequence.
; HOW: Reads through zTrackPos, keeps the byte in zParam and moves the position on.
; WAITS: no.
; Entry: X the track. Exit: A the byte, X and Y kept.
ReadTrackByte:
    mov a,(!zTrackPos+x)
    mov.b !zParam,a
    inc.b !zTrackPos+x
    bne .done
    inc.b !zTrackPos+1+x
    ; to the command's routine when RunTrackCommand fell in here
.done:
    ret

; @routine SPC:05D4 FindNextNote
; WHAT IT DOES: Looks ahead in a track for its next note, tie or rest without playing
; anything, so the note in hand knows how it will end.
; HOW: Walks from the track's position with zPointer. Loops and jumps are followed as
; they will go, loop slots with zPeekDepth. Commands that end a slur or a roll do so
; here, not when they are reached: their own routines do nothing. An instrument change
; ends both. Other commands are stepped over by length. The instrument change is not:
; its parameter is read as the next event, an original bug that does no harm, since
; instrument numbers read as notes, but it hides a tie that follows. The end of the
; track and a move to an effect's sequence read as an end.
; WAITS: no.
; Entry: X the track, zVoiceBit its voice. Exit: A the note, tie or rest byte, or $EB
; for the end; X kept.
FindNextNote:
    mov.b a,!zTrackPos+x
    mov.b y,!zTrackPos+1+x
    movw !zPointer,ya
    mov.b a,!zLoopDepth+x
    mov.b !zPeekDepth,a
.next_event:
    mov y,#$00
.read_event:
    mov a,(!zPointer)+y
    cmp a,#$C4
    bcc .found
    incw !zPointer
    cmp a,#$EB
    beq .found
    cmp a,#$F6
    bne .not_jump
    call PeekJump
    bra .next_event
.not_jump:
    cmp a,#$E3
    bne .not_loop_end
    call PeekEndLoop
    bra .next_event
.not_loop_end:
    cmp a,#$F5
    bne .not_jump_on_pass
    call PeekJumpOnPass
    bra .next_event
.not_jump_on_pass:
    cmp a,#$E5
    bne .not_slur_off
    call SlurOff
    bra .next_event
.not_slur_off:
    cmp a,#$E7
    bne .not_roll_off
    call RollOff
    bra .next_event
.not_roll_off:
    cmp a,#$E9
    bne .not_effect_1
    call PeekEffectTrack1
    bra .next_event
.not_effect_1:
    cmp a,#$EA
    bne .not_effect_2
    call PeekEffectTrack2
    bra .next_event
.not_effect_2:
    cmp a,#$DC
    bne .step_over
    call SlurOff
    call RollOff
    bra .next_event
.step_over:
    setc
    sbc a,#$C4
    mov y,a
    mov.w a,TrackCommandLengths+y
    beq .next_event
    mov y,a
.next_byte:
    incw !zPointer
    dbnz y,.next_byte
    bra .read_event
.found:
    ret

org !AT_EndTrack

; @routine SPC:1770 EndTrack
; WHAT IT DOES: Ends a track: the sequence command $EB, which every unused command
; number also runs.
; HOW: Pulls the return address, so that the RET leaves StepTrack and not just the
; command, and falls into StopTrack.
; WAITS: no.
; Entry: X the track, zVoiceBit its voice; called from StepTrack's loop. Exit: X kept;
; returns to StepTrack's caller.
EndTrack:
    pop a
    pop a

; @routine SPC:1772 StopTrack
; WHAT IT DOES: Takes a voice away from a track and switches off what the track had on
; it: noise, pitch modulation and echo.
; HOW: The voice leaves zMusicVoices, or for an effect track both effect masks. The
; effect case also clears zMusicSlurred; its own mask is zEffectSlurred, an original
; slip. Then NoiseOff, PitchModOff, EchoOff.
; WAITS: no.
; Entry: X the track, zVoiceBit its voice. Exit: X kept.
StopTrack:
    mov.b a,!zVoiceBit
    cmp x,#$10
    bcs .effect
    tclr !zMusicVoices,a
    bra .switches
.effect:
    tclr !zEffectVoices,a
    tclr !zSystemVoices,a
    tclr !zMusicSlurred,a
.switches:
    call NoiseOff
    call PitchModOff
    jmp EchoOff
