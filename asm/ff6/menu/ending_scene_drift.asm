; What moves a whole scene of the ending: the slow drift of the first layer, and the mosaic.

; @routine C3:DFED EndingSceneDriftStart
; WHAT IT DOES: Starts the task that lets the first layer drift for a time.
; HOW: A task in group 0; the time goes to its slot by way of $F3.
; WAITS: no.
; Entry: Y is the number of frames. Exit: nothing.
    %at($C3DFED, $C3EF27)
EndingSceneDriftStart:
    sty.b menu_scratch_word_2
    lda.b #$00
    ldy.w #lo16(EndingSceneDriftTask)
    jsr.w MenuTaskStart
    rep #$20
    lda.b menu_scratch_word_2
    sta.l menu_task_counter,x
    sep #$20
    rts

; @routine C3:E002 EndingSceneDriftTask
; WHAT IT DOES: Task: moves the first layer by one dot every fourth frame.
; HOW: Counts the place across at $35 up when the low two bits of the blank count are 0.
; WAITS: no.
; Entry: the task at $2D. Exit: true while the task goes on, false when it is over.
    %at($C3E002, $C3EF3C)
EndingSceneDriftTask:
    ldx.b menu_task_slot
    rep #$20
    lda.w menu_task_counter,x
    beq .L2
    dec.w menu_task_counter,x
    sep #$20
    lda.b menu_blank_count
    and.b #$03
    bne .L1
    rep #$20
    inc.b menu_layer1_across
    sep #$20
.L1:
    sec
    rts
.L2:
    sep #$20
    clc
    rts

; @routine C3:E839 EndingSceneDriftWhole
; WHAT IT DOES: Lets the first layer drift for 1,200 frames: through the whole scene.
; HOW: 300 dots in all.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3E839, $C3F773)
EndingSceneDriftWhole:
    ldy.w #$04B0
    jmp.w EndingSceneDriftStart

; @routine C3:E83F EndingSceneDriftIn
; WHAT IT DOES: Lets the first layer drift for 312 frames, at the opening of a scene.
; HOW: 78 dots in all.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3E83F, $C3F779)
EndingSceneDriftIn:
    ldy.w #$0138
    jmp.w EndingSceneDriftStart

; @routine C3:E845 EndingSceneDriftOut
; WHAT IT DOES: Lets the first layer drift for 180 frames, while a scene fades out.
; HOW: 45 dots in all.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3E845, $C3F77F)
EndingSceneDriftOut:
    ldy.w #$00B4
    jmp.w EndingSceneDriftStart

; @routine C3:E84B EndingMosaicStart
; WHAT IT DOES: Starts the task that turns the picture into ever larger blocks.
; HOW: A task in group 0.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3E84B, $C3F785)
EndingMosaicStart:
    tdc
    ldy.w #lo16(EndingMosaicTask)
    jmp.w MenuTaskStart

; @routine C3:E852 EndingMosaicTask
; WHAT IT DOES: Task: the growing mosaic.
; HOW: Jump table of two states.
; WAITS: no.
; Entry: A is twice the state. Exit: true: the task goes on.
    %at($C3E852, $C3F78C)
EndingMosaicTask:
    tax
    jmp.w (EndingMosaicStateTable,x)

; @routine C3:E85A EndingMosaicBegin
; WHAT IT DOES: First state: blocks of one dot, and the first step at once.
; HOW: The size, in the upper half of a byte, is kept at $33CA, the pause at $3349.
; WAITS: no.
; Entry: the task at $2D. Exit: true: the task goes on.
    %at($C3E85A, $C3F794)
EndingMosaicBegin:
    ldx.b menu_task_slot
    inc.w menu_task_state,x
    stz.w menu_task_across,x
    stz.w menu_task_counter,x

; @routine C3:E865 EndingMosaicRun
; WHAT IT DOES: Second state: makes the blocks one dot larger every 17 frames.
; HOW: $B5 is what the vertical blank gives the mosaic register: the size with all four layers.
; WAITS: no.
; Entry: the task at $2D. Exit: true: the task goes on.
    %at($C3E865, $C3F79F)
EndingMosaicRun:
    ldx.b menu_task_slot
    lda.w menu_task_counter,x
    beq .L1
    dec.w menu_task_counter,x
    sec
    rts
.L1:
    lda.w menu_task_across,x
    ora.b #$0F
    sta.b menu_mosaic
    ldx.b menu_task_slot
    lda.w menu_task_across,x
    clc
    adc.b #$10
    sta.w menu_task_across,x
    lda.b #$10
    sta.w menu_task_counter,x
    sec
    rts

; @routine C3:E88A EndingSceneDriftStep
; WHAT IT DOES: Moves the first layer by one dot every fourth frame; nothing calls it.
; HOW: The same step as in the drifting task.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3E88A, $C3F7C4)
EndingSceneDriftStep:
    lda.b menu_blank_count
    and.b #$03
    bne .L1
    rep #$20
    inc.b menu_layer1_across
    sep #$20
.L1:
    rts

; The jump table of EndingMosaicTask.
    %at($C3E856, $C3F790)
EndingMosaicStateTable:
    dw lo16(EndingMosaicBegin)
    dw lo16(EndingMosaicRun)
