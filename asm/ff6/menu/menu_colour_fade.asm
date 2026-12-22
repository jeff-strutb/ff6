; Palettes of sixteen colours, copied at once or faded into others by a task.

; @routine C3:0F8E MenuPaletteCopy
; WHAT IT DOES: Copies sixteen colours into bank $7E at once.
; HOW: Word by word, by the pointers at $EB and $E7.
; WAITS: no.
; Entry: A is the source's bank, X its address, Y the address in bank $7E. Exit: nothing.
    %at($C30F8E, $C30FF9)
MenuPaletteCopy:
    sta.b menu_scratch_bank_2
    sty.b menu_scratch_address_1
    stx.b menu_scratch_address_2
    lda.b #$7E
    sta.b menu_scratch_bank_1
    ldy.b zero_word
    rep #$20
.L1:
    lda.b [menu_scratch_address_2],y
    sta.b [menu_scratch_address_1],y
    iny
    iny
    cpy.w #$0020
    bne .L1
    sep #$20
    rts

; @routine C3:0FAA MenuPaletteFadeStart
; WHAT IT DOES: Starts a task that fades sixteen colours in bank $7E into sixteen others.
; HOW: The task's slot keeps the two addresses and banks and the frames from step to step.
; WAITS: no.
; Entry: A is the number of frames between steps, X the address of the colours to
; reach with their bank at $ED, Y that of the colours to change. Exit: nothing.
    %at($C30FAA, $C31015)
MenuPaletteFadeStart:
    pha
    sty.b menu_scratch_address_1
    stx.b menu_scratch_address_2
    lda.b #$7E
    sta.b menu_scratch_bank_1
    lda.b #$00
    ldy.w #lo16(MenuPaletteFadeTask)
    jsr.w MenuTaskStart
    pla
    sta.l menu_task_fade_frames,x
    lda.b menu_scratch_bank_1
    sta.l menu_task_animation_step,x
    lda.b menu_scratch_bank_2
    sta.l menu_task_step_frames,x
    rep #$20
    lda.b menu_scratch_address_1
    sta.l menu_task_across_fine,x
    lda.b menu_scratch_address_2
    sta.l menu_task_down_fine,x
    sep #$20
    rts

; @routine C3:0FDD MenuPaletteFadeTask
; WHAT IT DOES: Task: fades one palette into another.
; HOW: Jump table of two states.
; WAITS: no.
; Entry: A is twice the state. Exit: true keeps the task, false ends it.
    %at($C30FDD, $C31048)
MenuPaletteFadeTask:
    tax
    jmp.w (MenuPaletteFadeStateTable,x)

; @routine C3:0FE5 MenuPaletteFadeBegin
; WHAT IT DOES: First state of a fade: 31 steps are to come.
; HOW: The count goes to $3349, its high byte is 0; next state.
; WAITS: no.
; Entry: the task at $2D. Exit: true, which keeps the task.
    %at($C30FE5, $C31050)
MenuPaletteFadeBegin:
    ldx.b menu_task_slot
    lda.b #$1F
    sta.w menu_task_counter,x
    lda.b zero_word
    sta.w menu_task_counter+1,x
    inc.w menu_task_state,x
    sec
    rts

; @routine C3:0FF6 MenuPaletteFadeRun
; WHAT IT DOES: Second state of a fade: takes one step each time its pause is over.
; HOW: The pause is counted at $35C9 and begins again from $37CA. A step moves all sixteen
; colours; the number of steps left at $3349 tells each part of a colour if it is time to
; move. The task ends when no steps are left.
; WAITS: no.
; Entry: the task at $2D. Exit: true keeps the task, false ends it.
    %at($C30FF6, $C31061)
MenuPaletteFadeRun:
    ldx.b menu_task_slot
    lda.w menu_task_own,x
    bne .L2
    lda.w menu_task_fade_frames,x
    sta.w menu_task_own,x
    lda.w menu_task_animation_step,x
    sta.b menu_scratch_byte_3
    lda.w menu_task_step_frames,x
    sta.b menu_scratch_entry
    rep #$20
    lda.w menu_task_across_fine,x
    sta.b menu_scratch_byte_1
    lda.w menu_task_down_fine,x
    sta.b menu_scratch_byte_4
    lda.w menu_task_counter,x
    sta.b menu_scratch_word_1
    jsr.w MenuPaletteFadeStep
    sep #$20
    ldx.w menu_task_slot
    lda.w menu_task_counter,x
    beq .L1
    dec.w menu_task_counter,x
    bne .L2
.L1:
    clc
    rts
.L2:
    dec.w menu_task_own,x
    sec
    rts

; @routine C3:1037 MenuPaletteFadeStep
; WHAT IT DOES: Moves sixteen colours one step towards sixteen others.
; HOW: Each pair goes to $E7 and $E9, and the changed colour comes back at $E7.
; WAITS: no.
; Entry: pointers at $E0 (to change) and $E3 (to reach), steps left at $F1. Exit: nothing.
    %at($C31037, $C310A2)
MenuPaletteFadeStep:
    ldx.w #$0010
    ldy.b zero_word
.L1:
    lda.b [menu_scratch_byte_1],y
    sta.b menu_scratch_address_1
    lda.b [menu_scratch_byte_4],y
    sta.b menu_scratch_bank_1
    jsr.w MenuColourStep
    lda.b menu_scratch_address_1
    sta.b [menu_scratch_byte_1],y
    iny
    iny
    dex
    bne .L1
    rts

; @routine C3:1051 MenuColourStep
; WHAT IT DOES: Moves one colour a step towards another, red, green and blue each by itself.
; HOW: A part that has to go down does so at each step until it is there. One that has to go up
; waits until the steps left are no more than its distance, so all risers arrive together.
; WAITS: no.
; Entry: the colour at $E7, the goal at $E9, steps left at $F1. Exit: the colour at $E7.
    %at($C31051, $C310BC)
MenuColourStep:
    lda.b menu_scratch_address_1
    and.w #$001F
    sta.b menu_scratch_address_2
    lda.b menu_scratch_bank_1
    and.w #$001F
    sec
    sbc.b menu_scratch_address_2
    beq .L2
    bcc .L1
    cmp.b menu_scratch_word_1
    bcc .L2
    inc.b menu_scratch_address_2
    bra .L2
.L1:
    dec.b menu_scratch_address_2
.L2:
    lda.b menu_scratch_address_1
    and.w #$03E0
    sta.b menu_scratch_bank_2
    lda.b menu_scratch_bank_1
    and.w #$03E0
    sec
    sbc.b menu_scratch_bank_2
    beq .L4
    bcc .L3
    asl a
    asl a
    asl a
    xba
    cmp.b menu_scratch_word_1
    bcc .L4
    clc
    lda.b menu_scratch_bank_2
    adc.w #$0020
    sta.b menu_scratch_bank_2
    bra .L4
.L3:
    lda.b menu_scratch_bank_2
    sec
    sbc.w #$0020
    sta.b menu_scratch_bank_2
.L4:
    lda.b menu_scratch_address_1
    and.w #$7C00
    sta.b menu_scratch_address_3
    lda.b menu_scratch_bank_1
    and.w #$7C00
    sec
    sbc.b menu_scratch_address_3
    beq .L6
    bcc .L5
    sep #$20
    xba
    lsr a
    lsr a
    rep #$20
    cmp.b menu_scratch_word_1
    bcc .L6
    clc
    lda.b menu_scratch_address_3
    adc.w #$0400
    sta.b menu_scratch_address_3
    bra .L6
.L5:
    lda.b menu_scratch_address_3
    sec
    sbc.w #$0400
    sta.b menu_scratch_address_3
.L6:
    lda.b menu_scratch_address_2
    ora.b menu_scratch_bank_2
    ora.b menu_scratch_address_3
    sta.b menu_scratch_address_1
    rts

; The jump table of MenuPaletteFadeTask.
    %at($C30FE1, $C3104C)
MenuPaletteFadeStateTable:
    dw lo16(MenuPaletteFadeBegin)
    dw lo16(MenuPaletteFadeRun)
