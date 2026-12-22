; Event commands that steer the script: loops, calls, jumps on event flags, choices and waits.

; @routine C0:B138 EventLoopBegin
; WHAT IT DOES: Event command $B0: begins a stretch of script that is run several times.
; HOW: Opens a level that begins after this command and sets its count.
; WAITS: no.
; Entry: acc goes on; the count in $EB. Exit: what the event loop hands back.
    %at($C0B138, $C0B06D)
EventLoopBegin:
    lda.b #$02
    jsr.w EventBeginLoop
    lda.b event_parameters
    sta.w event_stack_repeats,x
    jmp.w EventRun

; @routine C0:B145 EventLoopEnd
; WHAT IT DOES: Event command $B1: ends a stretch that is run several times.
; HOW: Counts the level down; while there is some left the script goes back to its
; beginning, and after that the level is dropped and the script goes on.
; WAITS: no.
; Entry: acc goes on. Exit: what the event loop hands back.
    %at($C0B145, $C0B07A)
EventLoopEnd:
    ldx.b event_stack_depth
    lda.w event_stack_repeats,x
    dec a
    sta.w event_stack_repeats,x
    beq .L1
    lda.w event_level_begin,x
    sta.b event_pointer
    lda.w event_level_begin+1,x
    sta.b event_pointer+1
    lda.w event_level_begin+2,x
    sta.b event_pointer+2
    jmp.w EventRun
.L1:
    ldx.b event_stack_depth
    dex
    dex
    dex
    stx.b event_stack_depth
    lda.b #$01
    jmp.w EventNextCommand

; @routine C0:B16F EventLoopEndIfFlag
; WHAT IT DOES: Event command $BC: ends a stretch that is run until an event flag is set.
; HOW: With the flag clear the script goes back to the level's beginning; with it set the
; level is dropped.
; WAITS: no.
; Entry: the flag's number in $EB and $EC.
; Exit: what the event loop hands back.
    %at($C0B16F, $C0B0A4)
EventLoopEndIfFlag:
    lda.b event_parameters+1
    xba
    lda.b event_parameters
    jsr.w FieldSplitFlagNumber
    lda.w event_flags,y
    and.l bit_table,x
    bne .L1
    ldx.b event_stack_depth
    lda.w event_level_begin,x
    sta.b event_pointer
    lda.w event_level_begin+1,x
    sta.b event_pointer+1
    lda.w event_level_begin+2,x
    sta.b event_pointer+2
    jmp.w EventRun
.L1:
    ldx.b event_stack_depth
    dex
    dex
    dex
    stx.b event_stack_depth
    lda.b #$03
    jmp.w EventNextCommand

; @routine C0:B1A1 EventCall
; WHAT IT DOES: Event command $B2: calls another piece of script.
; HOW: The command is four bytes long; the rest is the common part.
; WAITS: no.
; Entry: acc goes on; the address at $EB. Exit: what the event loop hands back.
    %at($C0B1A1, $C0B0D6)
EventCall:
    lda.b #$04

; @routine C0:B1A3 EventCallAfter
; WHAT IT DOES: Calls a piece of script that is to return a given number of bytes further on.
; HOW: Opens a level with that return address, the called address as its beginning and a
; count of one.
; WAITS: no.
; Entry: acc, its low byte the length of the calling command, its high byte going on;
; the address at $EB, its bank counted from $CA.
; Exit: what the event loop hands back.
    %at($C0B1A3, $C0B0D8)
EventCallAfter:
    ldx.b event_stack_depth
    clc
    adc.b event_pointer
    sta.w event_stack_return,x
    lda.b event_pointer+1
    adc.b #$00
    sta.w event_stack_return+1,x
    lda.b event_pointer+2
    adc.b #$00
    sta.w event_stack_return+2,x
    lda.b event_parameters
    sta.b event_pointer
    sta.w event_stack_begin,x
    lda.b event_parameters+1
    sta.b event_pointer+1
    sta.w event_stack_begin+1,x
    lda.b event_parameters+2
    clc
    adc.b #$CA
    sta.b event_pointer+2
    sta.l bank0(event_stack_begin)+2,x
    inx
    inx
    inx
    stx.b event_stack_depth
    lda.b #$01
    sta.w event_stack_repeats,x
    jmp.w EventRun

; @routine C0:B1DF EventCallTimes
; WHAT IT DOES: Event command $B3: calls another piece of script and has it run several times.
; HOW: As a call, with the count from the command.
; WAITS: no.
; Entry: acc goes on; the count in $EB, the address at $EC.
; Exit: what the event loop hands back.
    %at($C0B1DF, $C0B114)
EventCallTimes:
    ldx.b event_stack_depth
    lda.b event_pointer
    clc
    adc.b #$05
    sta.w event_stack_return,x
    lda.b event_pointer+1
    adc.b #$00
    sta.w event_stack_return+1,x
    lda.b event_pointer+2
    adc.b #$00
    sta.w event_stack_return+2,x
    lda.b event_parameters+1
    sta.b event_pointer
    sta.w event_stack_begin,x
    lda.b event_parameters+2
    sta.b event_pointer+1
    sta.w event_stack_begin+1,x
    lda.b event_parameters+3
    clc
    adc.b #$CA
    sta.b event_pointer+2
    sta.l bank0(event_stack_begin)+2,x
    inx
    inx
    inx
    stx.b event_stack_depth
    lda.b event_parameters
    sta.w event_stack_repeats,x
    jmp.w EventRun

; @routine C0:B21D EventWaitFrames
; WHAT IT DOES: Event command $B4: the script rests for a number of frames.
; HOW: Sets the count at $E3, which the event loop takes down by one each frame.
; WAITS: no.
; Entry: acc goes on; the frames in $EB. Exit: what the event loop hands back.
    %at($C0B21D, $C0B152)
EventWaitFrames:
    lda.b event_parameters
    tax
    stx.b event_pause
    lda.b #$02
    jmp.w EventNextCommand

; @routine C0:B227 EventWaitQuarters
; WHAT IT DOES: Event command $B5: the script rests for a number of quarter seconds.
; HOW: Fifteen frames for each, by the hardware multiplier.
; WAITS: no.
; Entry: acc goes on; the quarters in $EB. Exit: what the event loop hands back.
    %at($C0B227, $C0B15C)
EventWaitQuarters:
    lda.b event_parameters
    sta.w WRMPYA
    lda.b #$0F
    sta.w WRMPYB
    nop
    nop
    nop
    nop
    ldx.w RDMPYL
    stx.b event_pause
    lda.b #$02
    jmp.w EventNextCommand

; @routine C0:B23F EventWait15
; WHAT IT DOES: Event command $91: the script rests for 15 frames.
; HOW: Sets the count at $E3.
; WAITS: no.
; Entry: acc goes on. Exit: what the event loop hands back.
    %at($C0B23F, $C0B174)
EventWait15:
    ldx.w #$000F
    stx.b event_pause
    lda.b #$01
    jmp.w EventNextCommand

; @routine C0:B249 EventWait30
; WHAT IT DOES: Event command $92: the script rests for 30 frames.
; HOW: Sets the count at $E3.
; WAITS: no.
; Entry: acc goes on. Exit: what the event loop hands back.
    %at($C0B249, $C0B17E)
EventWait30:
    ldx.w #$001E
    stx.b event_pause
    lda.b #$01
    jmp.w EventNextCommand

; @routine C0:B253 EventWait45
; WHAT IT DOES: Event command $93: the script rests for 45 frames.
; HOW: Sets the count at $E3.
; WAITS: no.
; Entry: acc goes on. Exit: what the event loop hands back.
    %at($C0B253, $C0B188)
EventWait45:
    ldx.w #$002D
    stx.b event_pause
    lda.b #$01
    jmp.w EventNextCommand

; @routine C0:B25D EventWait60
; WHAT IT DOES: Event command $94: the script rests for 60 frames.
; HOW: Sets the count at $E3.
; WAITS: no.
; Entry: acc goes on. Exit: what the event loop hands back.
    %at($C0B25D, $C0B192)
EventWait60:
    ldx.w #$003C
    stx.b event_pause
    lda.b #$01
    jmp.w EventNextCommand

; @routine C0:B267 EventWait120
; WHAT IT DOES: Event command $95: the script rests for 120 frames.
; HOW: Sets the count at $E3.
; WAITS: no.
; Entry: acc goes on. Exit: what the event loop hands back.
    %at($C0B267, $C0B19C)
EventWait120:
    ldx.w #$0078
    stx.b event_pause
    lda.b #$01
    jmp.w EventNextCommand

; @routine C0:B271 EventJumpByChance
; WHAT IT DOES: Event command $BD: jumps half of the time.
; HOW: A random byte under $80 passes the command by; the rest jump.
; WAITS: no.
; Entry: acc goes on; the address at $EB. Exit: what the event loop hands back.
    %at($C0B271, $C0B1A6)
EventJumpByChance:
    jsr.w FieldRandom
    cmp.b #$80
    bcs .L1
    rep #$21
    lda.b event_pointer
    adc.w #$0004
    sta.b event_pointer
    tdc
    sep #$20
    adc.b event_pointer+2
    sta.b event_pointer+2
    jmp.w EventRun
.L1:
    ldx.b event_parameters
    stx.b event_pointer
    lda.b event_parameters+2
    clc
    adc.b #$CA
    sta.b event_pointer+2
    jmp.w EventRun

; @routine C0:B299 EventJumpIfBattleFlagClear
; WHAT IT DOES: Event command $B7: jumps if one of the flags that battles keep is clear.
; HOW: The flags are bits at $1DC9.
; WAITS: no.
; Entry: acc, whose high byte goes on; the flag in $EB, the address at $EC.
; Exit: what the event loop hands back.
    %at($C0B299, $C0B1CE)
EventJumpIfBattleFlagClear:
    lda.b event_parameters
    jsr.w FieldSplitFlagNumber
    lda.w battle_flags,y
    and.l bit_table,x
    beq .L1
    rep #$21
    lda.b event_pointer
    adc.w #$0005
    sta.b event_pointer
    tdc
    sep #$20
    adc.b event_pointer+2
    sta.b event_pointer+2
    jmp.w EventRun
.L1:
    ldx.b event_parameters+1
    stx.b event_pointer
    lda.b event_parameters+3
    clc
    adc.b #$CA
    sta.b event_pointer+2
    jmp.w EventRun

; @routine C0:B2C8 EventJumpIfAny
; WHAT IT DOES: Event commands $C0 to $C7: jump if any of one to eight event flags is as asked.
; HOW: The number of conditions is in the command's own number. Goes through them until
; one holds. $1E is the offset of the condition, $20 that of the address behind them.
; WAITS: no.
; Entry: acc, whose high byte goes on; the command in $EA. Exit: what the event loop hands back.
    %at($C0B2C8, $C0B1FD)
EventJumpIfAny:
    lda.b event_command
    sec
    sbc.b #$BF
    asl a
    inc a
    tay
    sty.b field_scratch_4
    ldy.w #$0001
    sty.b field_scratch_3
.L1:
    ldy.b field_scratch_3
    rep #$20
    lda.b [event_pointer],y
    bmi .L2
    sep #$20
    jsr.w FieldTestEventFlag
    beq .L4
    bra .L3
.L2:
    and.w #$7FFF
    sep #$20
    jsr.w FieldTestEventFlag
    bne .L4
.L3:
    ldy.b field_scratch_3
    iny
    iny
    sty.b field_scratch_3
    cpy.b field_scratch_4
    bne .L1
    iny
    iny
    iny
    rep #$21
    tya
    adc.b event_pointer
    sta.b event_pointer
    sep #$20
    lda.b event_pointer+2
    adc.b #$00
    sta.b event_pointer+2
    tdc
    jmp.w EventRun
.L4:
    ldy.b field_scratch_4
    rep #$20
    lda.b [event_pointer],y
    sta.b field_scratch_pointer
    tdc
    sep #$20
    iny
    iny
    lda.b [event_pointer],y
    clc
    adc.b #$CA
    sta.b event_pointer+2
    ldy.b field_scratch_pointer
    sty.b event_pointer
    jmp.w EventRun

; @routine C0:B32D EventJumpIfAll
; WHAT IT DOES: Event commands $C8 to $CF: jump if all of one to eight event flags are as asked.
; HOW: As the commands before them, but the first condition that does not hold passes the
; command by.
; WAITS: no.
; Entry: acc, whose high byte goes on; the command in $EA. Exit: what the event loop hands back.
    %at($C0B32D, $C0B262)
EventJumpIfAll:
    lda.b event_command
    sec
    sbc.b #$C7
    asl a
    inc a
    tay
    sty.b field_scratch_4
    ldy.w #$0001
    sty.b field_scratch_3
.L1:
    ldy.b field_scratch_3
    rep #$20
    lda.b [event_pointer],y
    bmi .L2
    sep #$20
    jsr.w FieldTestEventFlag
    bne .L4
    bra .L3
.L2:
    and.w #$7FFF
    sep #$20
    jsr.w FieldTestEventFlag
    beq .L4
.L3:
    ldy.b field_scratch_3
    iny
    iny
    sty.b field_scratch_3
    cpy.b field_scratch_4
    bne .L1
    ldy.b field_scratch_4
    rep #$20
    lda.b [event_pointer],y
    sta.b field_scratch_pointer
    tdc
    sep #$20
    iny
    iny
    lda.b [event_pointer],y
    clc
    adc.b #$CA
    sta.b event_pointer+2
    ldy.b field_scratch_pointer
    sty.b event_pointer
    jmp.w EventRun
.L4:
    ldy.b field_scratch_4
    iny
    iny
    iny
    rep #$21
    tya
    adc.b event_pointer
    sta.b event_pointer
    sep #$20
    lda.b event_pointer+2
    adc.b #$00
    sta.b event_pointer+2
    tdc
    jmp.w EventRun

; @routine C0:B6D3 EventJumpByAnswer
; WHAT IT DOES: Event command $B6: jumps to a place that depends on what the player answered.
; HOW: Behind the command stands one three-byte address for each answer; $056E is the
; answer, which is then forgotten.
; WAITS: no.
; Entry: acc, whose high byte goes on. Exit: what the event loop hands back.
    %at($C0B6D3, $C0B608)
EventJumpByAnswer:
    lda.w dialog_answer
    asl a
    sec
    adc.w dialog_answer
    tay
    lda.b [event_pointer],y
    sta.b field_scratch_3
    iny
    lda.b [event_pointer],y
    sta.b field_scratch_3+1
    iny
    lda.b [event_pointer],y
    clc
    adc.b #$CA
    sta.b event_pointer+2
    ldy.b field_scratch_3
    sty.b event_pointer
    stz.w dialog_answer
    jmp.w EventRun

; @routine C0:B6F7 EventCallByCase
; WHAT IT DOES: Event command $BE: calls the first of several pieces of script whose case is met.
; HOW: Behind the count stand three bytes for each case: a script address whose top four
; bits are the case, 0 to 15. The cases are event flags $1A0 to $1AF, the word at $1EB4
; that the commands which ask about the party fill in. If none is set the script goes on
; behind the list; if one is, that is where the call returns to. A count of 0 is not
; meant to happen: the list is read before its end is looked for.
; WAITS: no.
; Entry: acc, whose high byte goes on; the count in $EB. Exit: what the event loop hands back.
    %at($C0B6F7, $C0B62C)
EventCallByCase:
    lda.b event_parameters
    asl a
    sec
    adc.b event_parameters
    inc a
    sta.b field_scratch_3
    stz.b field_scratch_3+1
    ldy.w #$0002
.L1:
    lda.b [event_pointer],y
    sta.b field_scratch_pointer
    iny
    lda.b [event_pointer],y
    sta.b field_scratch_pointer+1
    iny
    lda.b [event_pointer],y
    sta.b field_scratch_pointer+2
    iny
    lsr a
    lsr a
    lsr a
    lsr a
    rep #$21
    adc.w #$01A0
    phy
    jsr.w FieldTestEventFlag
    ply
    sep #$20
    cmp.b #$00
    bne .L2
    cpy.b field_scratch_3
    bne .L1
    rep #$21
    lda.b event_pointer
    adc.b field_scratch_3
    sta.b event_pointer
    sep #$20
    lda.b event_pointer+2
    adc.b #$00
    sta.b event_pointer+2
    tdc
    jmp.w EventRun
.L2:
    ldx.b event_stack_depth
    lda.b field_scratch_3
    clc
    adc.b event_pointer
    sta.w event_stack_return,x
    lda.b event_pointer+1
    adc.b field_scratch_3+1
    sta.w event_stack_return+1,x
    lda.b event_pointer+2
    adc.b #$00
    sta.w event_stack_return+2,x
    lda.b field_scratch_pointer
    sta.b event_pointer
    sta.w event_stack_begin,x
    lda.b field_scratch_pointer+1
    sta.b event_pointer+1
    sta.w event_stack_begin+1,x
    lda.b field_scratch_pointer+2
    and.b #$03
    clc
    adc.b #$CA
    sta.b event_pointer+2
    sta.l bank0(event_stack_begin)+2,x
    inx
    inx
    inx
    stx.b event_stack_depth
    lda.b #$01
    sta.w event_stack_repeats,x
    jmp.w EventRun

; @routine C0:B8D2 EventRestFrame
; WHAT IT DOES: Event commands $FB and $FD: do nothing but end the event's turn for this frame.
; HOW: Moves on by one byte and does not go back to the loop.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C0B8D2, $C0B807)
EventRestFrame:
    lda.b #$01
    jmp.w EventPassCommand

; @routine C0:B8D7 EventReturn
; WHAT IT DOES: Event command $FE: ends a piece of script.
; HOW: Counts the level down and runs it again if it is to run more often. If not, the
; script goes on where the level says. When that was the last level the event is over,
; and the party's leader is controlled again the way it was before.
; WAITS: no.
; Entry: acc goes on. Exit: what the event loop hands back.
    %at($C0B8D7, $C0B80C)
EventReturn:
    ldx.b event_stack_depth
    lda.w event_stack_repeats,x
    dec a
    sta.w event_stack_repeats,x
    beq .L1
    lda.w event_level_begin,x
    sta.b event_pointer
    lda.w event_level_begin+1,x
    sta.b event_pointer+1
    lda.w event_level_begin+2,x
    sta.b event_pointer+2
    jmp.w EventRun
.L1:
    ldx.b event_stack_depth
    dex
    dex
    dex
    stx.b event_stack_depth
    lda.w event_stack_return,x
    sta.b event_pointer
    lda.w event_stack_return+1,x
    sta.b event_pointer+1
    lda.w event_stack_return+2,x
    sta.b event_pointer+2
    cpx.b zero_word
    bne .L2
    ldy.w leader_object
    lda.w object_movement_kept,y
    sta.w object_movement,y
.L2:
    jmp.w EventRun

; @routine C0:B91A EventStay
; WHAT IT DOES: Event command $FF, and every number that has no command: ends the event's
; turn without moving on.
; HOW: Returns. The idle script at CA:0000 is where the interpreter stands when no event runs.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C0B91A, $C0B84F)
EventStay:
    rts
