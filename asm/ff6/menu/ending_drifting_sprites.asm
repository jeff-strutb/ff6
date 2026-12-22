; Tasks of the ending whose sprites drift at a steady speed, and the full cast names that rise.

; @routine C3:DE84 EndingDriftTimedTask
; WHAT IT DOES: Task: a picture that drifts and ends after a set time.
; HOW: Jump table of two states.
; WAITS: no.
; Entry: A is twice the state. Exit: true while the task goes on, false when it is over.
    %at($C3DE84, $C3EDD4)
EndingDriftTimedTask:
    tax
    jmp.w (EndingDriftTimedStateTable,x)

; @routine C3:DE8C EndingDriftTimedBegin
; WHAT IT DOES: First state: starts the task's list of pictures.
; HOW: Next state, and on into it at once.
; WAITS: no.
; Entry: the task at $2D. Exit: as the second state.
    %at($C3DE8C, $C3EDDC)
EndingDriftTimedBegin:
    ldx.b menu_task_slot
    inc.w menu_task_state,x
    jsr.w MenuPicturesBegin

; @routine C3:DE94 EndingDriftTimedRun
; WHAT IT DOES: Second state: moves and draws until the frames at $3349 are used up.
; HOW: The count goes down by one a frame.
; WAITS: no.
; Entry: the task at $2D. Exit: true while the task goes on, false when it is over.
    %at($C3DE94, $C3EDE4)
EndingDriftTimedRun:
    ldx.b menu_task_slot
    ldy.w menu_task_counter,x
    beq .L1
    jsr.w EndingDriftStep
    ldx.b menu_task_slot
    rep #$20
    dec.w menu_task_counter,x
    sep #$20
    sec
    rts
.L1:
    clc
    rts

; @routine C3:DEAB EndingDriftTask
; WHAT IT DOES: Task: a picture that drifts for as long as the scene lasts.
; HOW: Jump table of two states.
; WAITS: no.
; Entry: A is twice the state. Exit: true while the task goes on, false when it is over.
    %at($C3DEAB, $C3EDFB)
EndingDriftTask:
    tax
    jmp.w (EndingDriftStateTable,x)

; @routine C3:DEB3 EndingDriftBegin
; WHAT IT DOES: First state: starts the task's list of pictures.
; HOW: Next state, and on into it at once.
; WAITS: no.
; Entry: the task at $2D. Exit: as the second state.
    %at($C3DEB3, $C3EE03)
EndingDriftBegin:
    ldx.b menu_task_slot
    inc.w menu_task_state,x
    jsr.w MenuPicturesBegin

; @routine C3:DEBB EndingDriftRun
; WHAT IT DOES: Second state: moves and draws the picture.
; HOW: Nothing but the common step.
; WAITS: no.
; Entry: the task at $2D. Exit: true: the task goes on.
    %at($C3DEBB, $C3EE0B)
EndingDriftRun:
    jsr.w EndingDriftStep
    sec
    rts

; @routine C3:DEC0 EndingDriftStep
; WHAT IT DOES: Moves a task's picture by its speed and draws it.
; HOW: Places at $33C9 (across) and $3449 (down) and speeds at $34C9 and $3549 are in 256ths of a
; dot.
; WAITS: no.
; Entry: the task at $2D. Exit: X as the drawing leaves it.
    %at($C3DEC0, $C3EE10)
EndingDriftStep:
    ldx.b menu_task_slot
    rep #$21
    lda.w menu_task_across_fine,x
    adc.w menu_task_speed_across,x
    sta.w menu_task_across_fine,x
    lda.w menu_task_down_fine,x
    clc
    adc.w menu_task_speed_down,x
    sta.w menu_task_down_fine,x
    sep #$20
    jsr.w MenuTaskDraw
    rts

; @routine C3:DEDD EndingFullNameTask
; WHAT IT DOES: Task: one word of a cast member's full name.
; HOW: Jump table of nine states, by turns moving and standing. A value at $47 ends the task
; whatever its state.
; WAITS: no.
; Entry: A is twice the state. Exit: true while the task goes on, false when it is over.
    %at($C3DEDD, $C3EE2D)
EndingFullNameTask:
    sta.b menu_scratch_byte_1
    lda.b ending_names_end
    bne .L1
    lda.b menu_scratch_byte_1
    tax
    jmp.w (EndingFullNameStateTable,x)
.L1:
    clc
    rts

; @routine C3:DEFD EndingFullNameEnd
; WHAT IT DOES: Last state of a name: the task ends.
; HOW: Nothing but the answer that it is over.
; WAITS: no.
; Entry: nothing. Exit: true: the task goes on.
    %at($C3DEFD, $C3EE4D)
EndingFullNameEnd:
    clc
    rts

; @routine C3:DEFF EndingFullNameBegin
; WHAT IT DOES: First state of a name: it waits below for the time at $85.
; HOW: Speed down 0, the frames to wait at $3349; starts the picture and goes on as the next
; state.
; WAITS: no.
; Entry: the task at $2D. Exit: as the next state.
    %at($C3DEFF, $C3EE4F)
EndingFullNameBegin:
    ldx.b menu_task_slot
    inc.w menu_task_state,x
    rep #$20
    stz.w menu_task_speed_down,x
    lda.b menu_all_hands_places
    sta.w menu_task_counter,x
    sep #$20
    jsr.w MenuPicturesBegin

; @routine C3:DF13 EndingFullNameRun
; WHAT IT DOES: The states between: counts the frames of this part and draws the name.
; HOW: The count, then the common step.
; WAITS: no.
; Entry: the task at $2D. Exit: true: the task goes on.
    %at($C3DF13, $C3EE63)
EndingFullNameRun:
    jsr.w EndingFullNameCount
    jsr.w EndingDriftStep
    sec
    rts

; @routine C3:DF1B EndingFullNameRise
; WHAT IT DOES: The name begins to rise, a quarter of a dot a frame for 150 frames.
; HOW: Speed down -$40.
; WAITS: no.
; Entry: the task at $2D. Exit: as the state between.
    %at($C3DF1B, $C3EE6B)
EndingFullNameRise:
    ldy.w #$FFC0
    ldx.w #$0096
    bra EndingFullNameSetPart

; @routine C3:DF23 EndingFullNameStand
; WHAT IT DOES: The name stands still for 240 frames.
; HOW: Speed 0, from the word that is always zero.
; WAITS: no.
; Entry: the task at $2D. Exit: as the state between.
    %at($C3DF23, $C3EE73)
EndingFullNameStand:
    ldy.b zero_word
    ldx.w #$00F0
    bra EndingFullNameSetPart

; @routine C3:DF2A EndingFullNameLeave
; WHAT IT DOES: The name rises again, a quarter of a dot a frame for 300 frames.
; HOW: Speed down -$40.
; WAITS: no.
; Entry: the task at $2D. Exit: as the state between.
    %at($C3DF2A, $C3EE7A)
EndingFullNameLeave:
    ldy.w #$FFC0
    ldx.w #$012C
    bra EndingFullNameSetPart

; @routine C3:DF32 EndingFullNameSetPart
; WHAT IT DOES: Sets the speed and the length of a name's next part and goes to the next state.
; HOW: Both pass through $E7 and $E9.
; WAITS: no.
; Entry: X is the number of frames, Y the speed down; the task at $2D. Exit: as the state between.
    %at($C3DF32, $C3EE82)
EndingFullNameSetPart:
    sty.b menu_scratch_address_1
    stx.b menu_scratch_bank_1
    ldx.b menu_task_slot
    rep #$20
    lda.b menu_scratch_address_1
    sta.w menu_task_speed_down,x
    lda.b menu_scratch_bank_1
    sta.w menu_task_counter,x
    sep #$20
    inc.w menu_task_state,x
    bra EndingFullNameRun

; @routine C3:DF4B EndingFullNameCount
; WHAT IT DOES: Counts a frame of a name's part; when none are left the next state follows.
; HOW: The state is counted up as a word here.
; WAITS: no.
; Entry: the task at $2D. Exit: nothing.
    %at($C3DF4B, $C3EE9B)
EndingFullNameCount:
    ldx.b menu_task_slot
    rep #$20
    lda.w menu_task_counter,x
    bne .L1
    inc.w menu_task_state,x
    bra .L2
.L1:
    dec.w menu_task_counter,x
.L2:
    sep #$20
    rts

; The jump table of EndingDriftTimedTask.
    %at($C3DE88, $C3EDD8)
EndingDriftTimedStateTable:
    dw lo16(EndingDriftTimedBegin)
    dw lo16(EndingDriftTimedRun)

; The jump table of EndingDriftTask.
    %at($C3DEAF, $C3EDFF)
EndingDriftStateTable:
    dw lo16(EndingDriftBegin)
    dw lo16(EndingDriftRun)

; The jump table of EndingFullNameTask.
    %at($C3DEEB, $C3EE3B)
EndingFullNameStateTable:
    dw lo16(EndingFullNameBegin)
    dw lo16(EndingFullNameRun)
    dw lo16(EndingFullNameRise)
    dw lo16(EndingFullNameRun)
    dw lo16(EndingFullNameStand)
    dw lo16(EndingFullNameRun)
    dw lo16(EndingFullNameLeave)
    dw lo16(EndingFullNameRun)
    dw lo16(EndingFullNameEnd)
