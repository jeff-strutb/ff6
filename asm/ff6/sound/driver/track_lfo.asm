; track_lfo.asm: the sequence commands for vibrato, tremolo and pan loop.

org !AT_SetVibrato

; @routine SPC:12E3 SetVibrato
; WHAT IT DOES: Sequence command $C9: gives a track's notes a vibrato.
; HOW: Three bytes: the ticks before it sets in, the ticks from turn to turn, and depth
; with shape. WorkOutLfoStep makes the step; falls into RestartVibrato.
; WAITS: no.
; Entry: X the track, also in zTrack; A the delay. Exit: X kept.
SetVibrato:
    mov.w !vVibratoDelay+x,a
    call ReadTrackByte
    mov.w !vVibratoRate+x,a
    mov.b !zTemp,a
    call ReadTrackByte
    mov.w !vVibratoDepth+x,a
    call WorkOutLfoStep
    mov.b x,!zTrack
    movw ya,!zTemp
    mov.w !vVibratoStep+x,a
    mov a,y
    mov.w !vVibratoStep+1+x,a

; @routine SPC:1302 RestartVibrato
; WHAT IT DOES: Starts a track's vibrato from the note, as every new note does.
; HOW: Level and pitch change to 0, the timer full, the delay counted from its start,
; and StartLfo's first step and growth. The tremolo's growth is kept.
; WAITS: no.
; Entry: X the track, zParam depth and shape. Exit: X kept.
RestartVibrato:
    mov a,#$00
    mov.w !vVibratoPitch+x,a
    mov.w !vVibratoPitch+1+x,a
    mov.w !vVibratoLevel+x,a
    mov.w !vVibratoLevel+1+x,a
    mov.w a,!vVibratoRate+x
    mov.w !vVibratoTimer+x,a
    mov.w a,!vVibratoStep+1+x
    mov y,a
    mov.w a,!vVibratoStep+x
    movw !zTemp,ya
    mov.w a,!vLfoGrowth+x
    and a,#$70
    mov y,a
    mov.w a,!vVibratoDelay+x
    mov.w !vVibratoDelayLeft+x,a
    call StartLfo
    mov.w !vLfoGrowth+x,a
    mov.b a,!zTemp
    mov.w !vVibratoStepNow+x,a
    mov.b a,!zTemp+1
    mov.w !vVibratoStepNow+1+x,a
    ret

; @routine SPC:133C WorkOutLfoStep
; WHAT IT DOES: Works out what a vibrato or tremolo moves by each tick.
; HOW: The depth's low six bits plus one, over the rate, as 8 and 8 bits; rate 0 is
; 256. The low two bits are cleared, so the step can be quartered, but the result is
; never 0.
; WAITS: no.
; Entry: A the depth, zTemp the rate. Exit: zTemp the step.
WorkOutLfoStep:
    and a,#$3F
    inc a
    mov y,#$00
    mov.b !zTemp+1,y
    mov.b x,!zTemp
    beq .quarter
    div ya,x
    mov.b !zTemp+1,a
    mov a,#$00
    div ya,x
.quarter:
    mov.b !zTemp,a
    lsr.b !zTemp+1
    ror.b !zTemp
    lsr.b !zTemp+1
    ror.b !zTemp
    movw ya,!zTemp
    bne .times_four
    inc.b !zTemp
.times_four:
    asl.b !zTemp
    rol.b !zTemp+1
    asl.b !zTemp
    rol.b !zTemp+1
    ret

; @routine SPC:1366 StartLfo
; WHAT IT DOES: Gives a vibrato or tremolo its first step, and its growth when it is
; delayed.
; HOW: With a delay it starts at a quarter of the step with seven turns to grow;
; TurnLfo adds the rest. The shape that goes down first starts negated. The growth
; always goes into bits 0 to 2, the vibrato's; for a tremolo that is the wrong nibble,
; so a delayed tremolo restarts the vibrato's growth and leaves its own as it was, an
; original bug. Without a delay a jump into a MOV's operand keeps the other nibble
; alone.
; WAITS: no.
; Entry: A the delay, with Z set for 0; Y the growth to keep; zTemp the step, zParam
; the shape. Exit: A the growth, zTemp the first step, X kept.
StartLfo:
    push p
    beq .shape
    lsr.b !zTemp+1
    ror.b !zTemp
    lsr.b !zTemp+1
    ror.b !zTemp
.shape:
    cmp !zParam,#$80
    bcc .no_delay_test
    cmp !zParam,#$C0
    bcs .no_delay_test
    eor !zTemp,#$FF
    eor !zTemp+1,#$FF
    incw !zTemp
.no_delay_test:
    pop p
    beq .keep_growth
    mov a,y
    or a,#$07
    db !MOV_Y_IMMEDIATE
    ; (hidden in the operand above)
.keep_growth:
    mov a,y
    ret

; @routine SPC:138C StopVibrato
; WHAT IT DOES: Sequence command $CA: ends a track's vibrato.
; HOW: Depth 0, and nothing more added to the pitch.
; WAITS: no.
; Entry: X the track, A 0. Exit: X kept.
StopVibrato:
    mov.w !vVibratoDepth+x,a
    mov.w !vVibratoPitch+x,a
    mov.w !vVibratoPitch+1+x,a
    ret

; @routine SPC:1396 SetTremolo
; WHAT IT DOES: Sequence command $CB: gives a track's notes a tremolo.
; HOW: Its three bytes are SetVibrato's; falls into RestartTremolo.
; WAITS: no.
; Entry: X the track, also in zTrack; A the delay. Exit: X kept.
SetTremolo:
    mov.w !vTremoloDelay+x,a
    call ReadTrackByte
    mov.w !vTremoloRate+x,a
    mov.b !zTemp,a
    call ReadTrackByte
    mov.w !vTremoloDepth+x,a
    call WorkOutLfoStep
    mov.b x,!zTrack
    mov.b a,!zTemp
    mov.w !vTremoloStep+x,a
    mov.b a,!zTemp+1
    mov.w !vTremoloStep+1+x,a

; @routine SPC:13B6 RestartTremolo
; WHAT IT DOES: Starts a track's tremolo from the full volume, as every new note does.
; HOW: As RestartVibrato. It keeps the tremolo's own old growth and not the vibrato's:
; see StartLfo.
; WAITS: no.
; Entry: X the track, zParam depth and shape. Exit: X kept.
RestartTremolo:
    mov a,#$00
    mov.w !vTremoloLevel+x,a
    mov.w !vTremoloLevel+1+x,a
    mov.w a,!vTremoloRate+x
    mov.w !vTremoloTimer+x,a
    mov.w a,!vTremoloStep+1+x
    mov y,a
    mov.w a,!vTremoloStep+x
    movw !zTemp,ya
    mov.w a,!vLfoGrowth+x
    and a,#$70
    mov y,a
    mov.w a,!vTremoloDelay+x
    mov.w !vTremoloDelayLeft+x,a
    call StartLfo
    mov.w !vLfoGrowth+x,a
    mov.b a,!zTemp
    mov.w !vTremoloStepNow+x,a
    mov.b a,!zTemp+1
    mov.w !vTremoloStepNow+1+x,a
    ret

; @routine SPC:13EA StopTremolo
; WHAT IT DOES: Sequence command $CC: ends a track's tremolo.
; HOW: Depth and level 0.
; WAITS: no.
; Entry: X the track, A 0. Exit: X kept.
StopTremolo:
    mov.w !vTremoloDepth+x,a
    mov.w !vTremoloLevel+x,a
    mov.w !vTremoloLevel+1+x,a
    ret

; @routine SPC:13F4 SetPanLoop
; WHAT IT DOES: Sequence command $CD: makes a track wander from side to side.
; HOW: Two bytes, the ticks for a swing, made even and at least 2 ($FF gives 256), and
; the depth, whose top bit starts it the other way. The step is depth over half a
; swing, since the first runs from the middle; the timer starts at that half. The way
; back is taken by StepTrackFades. Falls into StopPanLoop's code with the depth, which
; starts the level at 0.
; WAITS: no.
; Entry: X the track, also in zTrack; A the ticks. Exit: X kept.
SetPanLoop:
    clrc
    inc a
    beq .longest
    and a,#$FE
    bne .store_ticks
    mov a,#$02
    bra .store_ticks
.longest:
    setc
.store_ticks:
    mov.w !vPanLoopRate+x,a
    ror a
    mov.w !vPanLoopTimer+x,a
    mov y,a
    call ReadTrackByte
    asl a
    mov.b a,!zParam
    and a,#$7F
    bcc .store_depth
    eor a,#$7F
.store_depth:
    mov.b !zTemp,a
    mov a,y
    bpl .divide
    mov !zTemp+1,#$00
    bra .direction
.divide:
    mov x,a
    mov y,#$00
    mov.b a,!zTemp
    div ya,x
    mov.b !zTemp+1,a
    mov a,#$00
    div ya,x
    mov.b !zTemp,a
    movw ya,!zTemp
    bne .direction
    inc.b !zTemp
.direction:
    bcc .store_step
    eor !zTemp,#$FF
    eor !zTemp+1,#$FF
    incw !zTemp
.store_step:
    mov.b x,!zTrack
    mov.b a,!zTemp
    mov.w !vPanLoopStep+x,a
    mov.b a,!zTemp+1
    mov.w !vPanLoopStep+1+x,a
    mov.b a,!zParam

; @routine SPC:144A StopPanLoop
; WHAT IT DOES: Sequence command $CE: brings a wandering track back to its place. Also
; SetPanLoop's end.
; HOW: Stores the depth, 0 to stop, and puts the level to 0. The volume is not marked,
; so it is heard with the next change.
; WAITS: no.
; Entry: X the track, A the depth, 0 as a command. Exit: X kept.
StopPanLoop:
    mov.w !vPanLoopDepth+x,a
    mov a,#$00
    mov.w !vPanLoopLevel+x,a
    mov.w !vPanLoopLevel+1+x,a
    ret
