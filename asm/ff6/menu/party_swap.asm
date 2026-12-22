; Two party members change places on the main menu: their boxes close and open again.

; @routine C3:3582 MenuPartySwapStart
; WHAT IT DOES: Starts the effect for two party members who change places: the lines of their
; two boxes go dark and light up again, one box from the top down and one from the bottom up.
; HOW: Two tasks of group 3 work on the table of lines at $7E:9A09. The first is always given
; the member who stands higher up, the second the lower one; which of the two choices that is
; comes from comparing them. The tasks are MenuPartySwapUpperTask and MenuPartySwapLowerTask.
; WAITS: no.
; Entry: the first choice at $28, the second at $4B. Exit: nothing.
    %at($C33582, $C3364A)
MenuPartySwapStart:
    lda.b menu_chosen_number
    cmp.b menu_hand_number
    bcc .L1
    lda.b #$03
    ldy.w #lo16(MenuPartySwapUpperTask)
    jsr.w MenuTaskStart
    jsr.w MenuPartySwapLineSecond
    lda.b #$03
    ldy.w #lo16(MenuPartySwapLowerTask)
    jsr.w MenuTaskStart
    bra MenuPartySwapLineFirst
.L1:
    lda.b #$03
    ldy.w #lo16(MenuPartySwapUpperTask)
    jsr.w MenuTaskStart
    jsr.w MenuPartySwapLineFirst
    lda.b #$03
    ldy.w #lo16(MenuPartySwapLowerTask)
    jsr.w MenuTaskStart
    bra MenuPartySwapLineSecond

; @routine C3:35B2 MenuPartySwapLineFirst
; WHAT IT DOES: Gives a task the first line of the box of the member chosen first.
; HOW: Table of the four boxes' first lines, 48 apart.
; WAITS: no.
; Entry: X the task, twice its number; the member at $28. Exit: nothing.
    %at($C335B2, $C3367A)
MenuPartySwapLineFirst:
    txy
    tdc
    lda.b menu_chosen_number
    tax
    lda.l menu_member_first_lines,x
    tyx
    sta.l menu_task_across,x
    rts

; @routine C3:35C1 MenuPartySwapLineSecond
; WHAT IT DOES: Gives a task the first line of the box of the member chosen second.
; HOW: The same table, with the member under the hand.
; WAITS: no.
; Entry: X the task, twice its number; the member at $4B. Exit: nothing.
    %at($C335C1, $C33689)
MenuPartySwapLineSecond:
    txy
    tdc
    lda.b menu_hand_number
    tax
    lda.l menu_member_first_lines,x
    tyx
    sta.l menu_task_across,x
    rts

; @routine C3:35D4 MenuPartySwapUpperTask
; WHAT IT DOES: Task: takes the box of the member who stands higher up off the screen, and puts it
; back when the two have changed places.
; HOW: Jump table of three states: begin, dark, light. MenuPartySwapStart starts it.
; WAITS: no.
; Entry: A is twice the state. Exit: true keeps the task, false ends it.
    %at($C335D4, $C3369C)
MenuPartySwapUpperTask:
    tax
    jmp.w (MenuPartySwapUpperStateTable,x)

; @routine C3:35DE MenuPartySwapUpperBegin
; WHAT IT DOES: First state of the upper box: nothing to prepare, it begins at the box's first line.
; HOW: The next state runs at once.
; WAITS: no.
; Entry: the task at $2D. Exit: as MenuPartySwapUpperDark.
    %at($C335DE, $C336A6)
MenuPartySwapUpperBegin:
    ldx.b menu_task_slot
    inc.w menu_task_state,x

; @routine C3:35E3 MenuPartySwapUpperDark
; WHAT IT DOES: Second state of the upper box: four more of its lines go dark each frame, from the
; top down.
; HOW: The task's place at $33CA is a line in the table at $7E:9A09. At the middle of the change,
; when $22 is 12, all 48 lines are done: the place goes back to the box's last line and the next
; state runs at once.
; WAITS: no.
; Entry: the task at $2D, frames left at $22. Exit: true keeps the task, false ends it.
    %at($C335E3, $C336AB)
MenuPartySwapUpperDark:
    ldy.b menu_task_slot
    lda.b menu_swap_wait
    cmp.b #$0C
    beq .L1
    tdc
    lda.w menu_task_across,y
    tax
    lda.b #$06
    jsr.w MenuPartySwapLinesDown
    sta.w menu_task_across,y
    sec
    rts
.L1:
    ldx.b menu_task_slot
    inc.w menu_task_state,x
    dec.w menu_task_across,x

; @routine C3:3602 MenuPartySwapUpperLight
; WHAT IT DOES: Third state of the upper box: four more of its lines light up each frame, from the
; bottom up, until the time is over.
; HOW: Stands still until bit 3 of $45 says that the panels are drawn in their new order.
; The lower box's task counts $22 down for both.
; WAITS: no; it is called once a frame.
; Entry: the task at $2D, frames left at $22. Exit: true keeps the task, false ends it.
    %at($C33602, $C336CA)
MenuPartySwapUpperLight:
    lda.b menu_mode_flags
    bit.b #$08
    beq .L1
    ldy.b menu_task_slot
    lda.b menu_swap_wait
    beq .L2
    tdc
    lda.w menu_task_across,y
    tax
    lda.b #$17
    jsr.w MenuPartySwapLinesUp
    sta.w menu_task_across,y
.L1:
    sec
    rts
.L2:
    clc
    rts

; @routine C3:361F MenuPartySwapLowerTask
; WHAT IT DOES: Task: the same for the box of the member who stands lower down, the other way up.
; HOW: Jump table of three states: begin, dark, light. MenuPartySwapStart starts it.
; WAITS: no.
; Entry: A is twice the state. Exit: true keeps the task, false ends it.
    %at($C3361F, $C336E7)
MenuPartySwapLowerTask:
    tax
    jmp.w (MenuPartySwapLowerStateTable,x)

; @routine C3:3629 MenuPartySwapLowerBegin
; WHAT IT DOES: First state of the lower box: goes from the box's first line to its last.
; HOW: Adds 47 to the task's place; the next state runs at once.
; WAITS: no.
; Entry: the task at $2D. Exit: as MenuPartySwapLowerDark.
    %at($C33629, $C336F1)
MenuPartySwapLowerBegin:
    ldx.b menu_task_slot
    inc.w menu_task_state,x
    lda.w menu_task_across,x
    clc
    adc.b #$2F
    sta.w menu_task_across,x

; @routine C3:3637 MenuPartySwapLowerDark
; WHAT IT DOES: Second state of the lower box: four more of its lines go dark each frame, from the
; bottom up.
; HOW: Counts $22 down, for the upper box's task and for the menu's step as well. At 12 the place
; goes back to the box's first line and the next state runs at once.
; WAITS: no.
; Entry: the task at $2D, frames left at $22. Exit: true keeps the task, false ends it.
    %at($C33637, $C336FF)
MenuPartySwapLowerDark:
    ldy.b menu_task_slot
    lda.b menu_swap_wait
    cmp.b #$0C
    beq .L1
    tdc
    lda.w menu_task_across,y
    tax
    lda.b #$06
    jsr.w MenuPartySwapLinesUp
    sta.w menu_task_across,y
    dec.b menu_swap_wait
    sec
    rts
.L1:
    ldx.b menu_task_slot
    inc.w menu_task_state,x
    inc.w menu_task_across,x

; @routine C3:3658 MenuPartySwapLowerLight
; WHAT IT DOES: Third state of the lower box: four more of its lines light up each frame, from the
; top down, until the time is over.
; HOW: Stands still until bit 3 of $45 says that the panels are drawn in their new order, then
; counts $22 down again.
; WAITS: no; it is called once a frame.
; Entry: the task at $2D, frames left at $22. Exit: true keeps the task, false ends it.
    %at($C33658, $C33720)
MenuPartySwapLowerLight:
    lda.b menu_mode_flags
    bit.b #$08
    beq .L1
    ldy.b menu_task_slot
    lda.b menu_swap_wait
    beq .L2
    tdc
    lda.w menu_task_across,y
    tax
    lda.b #$17
    jsr.w MenuPartySwapLinesDown
    sta.w menu_task_across,y
    dec.b menu_swap_wait
.L1:
    sec
    rts
.L2:
    clc
    rts

; @routine C3:3677 MenuPartySwapLinesDown
; WHAT IT DOES: Sets which layers four lines show, going down the screen.
; HOW: Four bytes in the table at $7E:9A09, which line effect 6 sends to the main screen's register.
; WAITS: no.
; Entry: A is the layers, X the first line. Exit: A is the line after the last one.
    %at($C33677, $C3373F)
MenuPartySwapLinesDown:
    sta.l menu_layer_line_table,x
    inx
    sta.l menu_layer_line_table,x
    inx
    sta.l menu_layer_line_table,x
    inx
    sta.l menu_layer_line_table,x
    inx
    txa
    rts

; @routine C3:368D MenuPartySwapLinesUp
; WHAT IT DOES: Sets which layers four lines show, going up the screen.
; HOW: As MenuPartySwapLinesDown, backwards.
; WAITS: no.
; Entry: A is the layers, X the first line. Exit: A is the line before the last one.
    %at($C3368D, $C33755)
MenuPartySwapLinesUp:
    sta.l menu_layer_line_table,x
    dex
    sta.l menu_layer_line_table,x
    dex
    sta.l menu_layer_line_table,x
    dex
    sta.l menu_layer_line_table,x
    dex
    txa
    rts

; @routine C3:36A3 MenuMainLineSpacing
; WHAT IT DOES: Sets up the line by line effect that spreads the text lines of the main menu
; and of the save screens.
; HOW: Transfer channel 5 writes the third layer's scroll down from the table at C3:36C2; the
; channel's bit is added to those the vertical blank switches on.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C336A3, $C3376B)
MenuMainLineSpacing:
    lda.b #$02
    sta.w DMAP5
    lda.b #$12
    sta.w BBAD5
    ldy.w #ver($36C2,$378A)
    sty.w A1T5L
    lda.b #$C3
    sta.w A1B5
    lda.b #$C3
    sta.w DASB5
    lda.b #$20
    tsb.b menu_table_channels
    rts

; @routine C3:36E7 MenuStepSlideAcross
; WHAT IT DOES: Step $65 of the menu loop: slides the three layers sideways, and goes on to
; the step at $27 when the time is over.
; HOW: Adds the signed speed at $9C to the first layer's place across and stores the sum for
; all three. The sum is added once more in the round that ends the slide.
; WAITS: no.
; Entry: frames left at $20. Exit: nothing.
    %at($C336E7, $C337AF)
MenuStepSlideAcross:
    lda.b menu_wait_frames
    bne .L1
    lda.b menu_step_next
    sta.b menu_step
.L1:
    rep #$20
    lda.b menu_layer1_across
    clc
    adc.b menu_slide_speed
    sta.b menu_layer1_across
    sta.b menu_layer2_across
    sta.b menu_layer3_across
    sep #$20
    rts

; The jump table of MenuPartySwapUpperTask.
    %at($C335D8, $C336A0)
MenuPartySwapUpperStateTable:
    dw lo16(MenuPartySwapUpperBegin)
    dw lo16(MenuPartySwapUpperDark)
    dw lo16(MenuPartySwapUpperLight)

; The jump table of MenuPartySwapLowerTask.
    %at($C33623, $C336EB)
MenuPartySwapLowerStateTable:
    dw lo16(MenuPartySwapLowerBegin)
    dw lo16(MenuPartySwapLowerDark)
    dw lo16(MenuPartySwapLowerLight)
