; The four timers that events set: commands, the count down, and what they set off.

; @routine C0:B0E0 EventStartTimer
; WHAT IT DOES: Event command $A0: starts one of the four timers.
; HOW: The operands are the frames (a word) and a script address whose third byte also
; holds the timer's flags and, in bits 2 and 3, its number.
; WAITS: no.
; Entry: acc, whose high byte goes on; the operands at $EB. Exit: what the event loop hands back.
    %at($C0B0E0, $C0B015)
EventStartTimer:
    lda.b event_parameters+4
    and.b #$0C
    sta.b field_scratch_1
    lsr a
    clc
    adc.b field_scratch_1
    tay
    lda.b event_parameters
    sta.w timer_1_frames,y
    lda.b event_parameters+1
    sta.w timer_1_frames+1,y
    lda.b event_parameters+2
    sta.w timer_script,y
    lda.b event_parameters+3
    sta.w timer_script+1,y
    lda.b event_parameters+4
    sta.w timer_1_flags,y
    and.b #$03
    sta.w timer_script+2,y
    lda.b #$06
    jmp.w EventNextCommand

; @routine C0:B10E EventStopTimer
; WHAT IT DOES: Event command $A1: stops a timer and forgets its script.
; HOW: Clears its six bytes.
; WAITS: no.
; Entry: acc, whose high byte goes on; the timer's number in $EB.
; Exit: what the event loop hands back.
    %at($C0B10E, $C0B043)
EventStopTimer:
    lda.b event_parameters
    asl a
    sta.b field_scratch_1
    asl a
    clc
    adc.b field_scratch_1
    tay
    tdc
    sta.w timer_1_flags,y
    sta.w timer_1_frames,y
    sta.w timer_1_frames+1,y
    sta.w timer_script,y
    sta.w timer_script+1,y
    sta.w timer_script+2,y
    lda.b #$02
    jmp.w EventNextCommand

; @routine C0:BB24 FieldTimersElsewhere
; WHAT IT DOES: Counts the timers down while a menu or a battle runs, once a frame.
; HOW: Called from those programs' interrupts, so it saves everything and sets its own
; data bank. Bit 6 of $1DD1 says that the first timer is to be shown, bit 5 that a timer
; with the flag for it has run out. A timer with its top flag set stands still here.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C0BB24, $C0BA59)
FieldTimersElsewhere:
    pha
    phx
    phy
    phb
    phd
    php
    tdc
    sep #$20
    rep #$10
    tdc
    pha
    plb
    lda.w timer_messages
    and.b #$9F
    sta.w timer_messages
    lda.w timer_1_flags
    and.b #$10
    beq .L1
    lda.w timer_messages
    ora.b #$40
    sta.w timer_messages
.L1:
    lda.w timer_1_flags
    bmi .L3
    ldx.w timer_1_frames
    beq .L2
    dex
    stx.w timer_1_frames
    bra .L3
.L2:
    lda.w timer_1_flags
    and.b #$20
    beq .L3
    lda.w timer_messages
    ora.b #$20
    sta.w timer_messages
.L3:
    lda.w timer_2_flags
    bmi .L5
    ldx.w timer_2_frames
    beq .L4
    dex
    stx.w timer_2_frames
    bra .L5
.L4:
    lda.w timer_2_flags
    and.b #$20
    beq .L5
    lda.w timer_messages
    ora.b #$20
    sta.w timer_messages
.L5:
    lda.w timer_3_flags
    bmi .L7
    ldx.w timer_3_frames
    beq .L6
    dex
    stx.w timer_3_frames
    bra .L7
.L6:
    lda.w timer_3_flags
    and.b #$20
    beq .L7
    lda.w timer_messages
    ora.b #$20
    sta.w timer_messages
.L7:
    lda.w timer_4_flags
    bmi .L9
    ldx.w timer_4_frames
    beq .L8
    dex
    stx.w timer_4_frames
    bra .L9
.L8:
    lda.w timer_4_flags
    and.b #$20
    beq .L9
    lda.w timer_messages
    ora.b #$20
    sta.w timer_messages
.L9:
    plp
    pld
    plb
    ply
    plx
    pla
    rts

; @routine C0:BBCC FieldTimersCount
; WHAT IT DOES: Counts the four timers down by a frame while the party is on a map.
; HOW: A timer at zero stays there.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C0BBCC, $C0BB01)
FieldTimersCount:
    ldx.w timer_1_frames
    beq .L1
    dex
    stx.w timer_1_frames
.L1:
    ldx.w timer_2_frames
    beq .L2
    dex
    stx.w timer_2_frames
.L2:
    ldx.w timer_3_frames
    beq .L3
    dex
    stx.w timer_3_frames
.L3:
    ldx.w timer_4_frames
    beq .L4
    dex
    stx.w timer_4_frames
.L4:
    rts

; @routine C0:BBF1 FieldTimerStartEvent
; WHAT IT DOES: Starts the script of a timer that has run out.
; HOW: Goes through the timers for the first at zero that has a script. It has to wait
; for another frame if an event is running or the leader is between two tiles. The
; interpreter's stack is set up with one level, whose return is to CA:0000, the idle
; script. The object being worked on ($DA, not the leader's offset at $0803) is put
; under the script's control, with the way it was controlled kept beside it. The timer's
; script is forgotten, so it runs once.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C0BBF1, $C0BB26)
FieldTimerStartEvent:
    ldy.b zero_word
.L1:
    ldx.w timer_1_frames,y
    bne .L3
    ldx.w timer_script,y
    bne .L2
    lda.w timer_script+2,y
    beq .L3
.L2:
    ldx.b event_pointer
    cpx.w #$0000
    bne .L3
    lda.b event_pointer+2
    cmp.b #$CA
    bne .L3
    ldx.w leader_object
    lda.w object_x,x
    and.b #$0F
    bne .L3
    lda.w object_y,x
    and.b #$0F
    bne .L3
    ldx.w timer_script,y
    stx.b event_pointer
    stx.w event_stack_begin
    lda.w timer_script+2,y
    clc
    adc.b #$CA
    sta.b event_pointer+2
    sta.w event_stack_begin+2
    ldx.w #$0000
    stx.w event_stack_return
    lda.b #$CA
    sta.w event_stack_return+2
    lda.b #$01
    sta.w event_stack_repeats+3
    ldx.w #$0003
    stx.b event_stack_depth
    ldx.b current_object
    lda.w object_movement,x
    sta.w object_movement_kept,x
    lda.b #$04
    sta.w object_movement,x
    tdc
    sta.w timer_script,y
    sta.w timer_script+1,y
    sta.w timer_script+2,y
    jsr.w MapNameCloseWindow
    rts
.L3:
    iny
    iny
    iny
    iny
    iny
    iny
    cpy.w #$0018
    bne .L1
    rts
