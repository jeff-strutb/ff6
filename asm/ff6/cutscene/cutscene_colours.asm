; Palettes of the cutscenes: copying one, and fading one into another as a task.

; @routine F0:7324 CutscenePaletteCopy
; WHAT IT DOES: Copies a palette of 16 colours inside bank $7E.
; HOW: Through the pointers at $EB (from) and $E7 (to).
; WAITS: no.
; Entry: X is where it goes, Y where it is. Exit: nothing.
    %cut_at($F07324, $F072B0)
CutscenePaletteCopy:
    stx.b cutscene_source
    sty.b cutscene_target
    ldy.b zero_word
    rep #$20
.L1:
    lda.b (cutscene_target),y
    sta.b (cutscene_source),y
    iny
    iny
    cpy.w #$0020
    bne .L1
    sep #$20
    rts

; @routine F0:733A CutsceneFadeStart
; WHAT IT DOES: Starts a task that fades a palette into another.
; HOW: The task keeps the palette's address at $3300, that of the colours to reach at $3400 and the
; rate at $3901.
; WAITS: no, unless every task slot is taken: see CutsceneTaskFindSlot.
; Entry: A is the frames for each step, X the palette, Y the colours to reach. Exit: carry as the start
; of the task leaves it.
    %cut_at($F0733A, $F072C6)
CutsceneFadeStart:
    pha
    stx.b cutscene_source
    sty.b cutscene_target
    lda.b #$00
    ldy.w #lo16(CutsceneFadeTask)
    jsr.w CutsceneTaskStart
    pla
    sta.w cutscene_task_work+1,x
    rep #$20
    lda.b cutscene_source
    sta.w cutscene_task_x,x
    lda.b cutscene_target
    sta.w cutscene_task_y,x
    sep #$20
    rts

; @routine F0:735A CutsceneFadeTask
; WHAT IT DOES: The task that fades a palette.
; HOW: Goes to the part for the task's state.
; WAITS: no.
; Entry: A is twice the task's state. Exit: true to go on, false when it is over.
    %cut_at($F0735A, $F072E6)
CutsceneFadeTask:
    tax
    jmp.w (CutsceneFadeStateTable,x)

; @routine F0:7362 CutsceneFadeBegin
; WHAT IT DOES: The fade's first call: 31 steps are to be done.
; HOW: Sets the count at $3600 as a word and counts the state up.
; WAITS: no.
; Entry: the task at $1D. Exit: true, to go on.
    %cut_at($F07362, $F072EE)
CutsceneFadeBegin:
    ldx.b cutscene_task_now
    lda.b #$1F
    sta.w cutscene_task_wait,x
    stz.w cutscene_task_wait+1,x
    inc.w cutscene_task_state,x
    sec
    rts

; @routine F0:7371 CutsceneFadeRun
; WHAT IT DOES: Takes the palette one step nearer each time the rate's frames are over; after the last
; step the task is over.
; HOW: $3900 counts the frames. The addresses go to $E0 and $E3, the steps left to $F1. A rate
; of 0 would mean 256 frames.
; WAITS: no.
; Entry: the task at $1D. Exit: true to go on, false when the task is over.
    %cut_at($F07371, $F072FD)
CutsceneFadeRun:
    ldx.b cutscene_task_now
    lda.w cutscene_task_work,x
    bne .L2
    lda.w cutscene_task_work+1,x
    sta.w cutscene_task_work,x
    rep #$20
    lda.w cutscene_task_x,x
    sta.b cutscene_scratch_1
    lda.w cutscene_task_y,x
    sta.b cutscene_scratch_3
    lda.w cutscene_task_wait,x
    sta.b cutscene_scratch_6
    jsr.w CutsceneFadePalette
    sep #$20
    ldx.w cutscene_task_now
    lda.w cutscene_task_wait,x
    beq .L1
    dec.w cutscene_task_wait,x
    bne .L2
.L1:
    clc
    rts
.L2:
    dec.w cutscene_task_work,x
    sec
    rts

; @routine F0:73A8 CutsceneFadePalette
; WHAT IT DOES: Takes 16 colours one step nearer to their goal.
; HOW: Each colour and its goal go through $E7 and $E9.
; WAITS: no.
; Entry: $E0 points to the palette, $E3 to the colours to reach, $F1 is the steps left. Exit: nothing.
    %cut_at($F073A8, $F07334)
CutsceneFadePalette:
    ldx.w #$0010
    ldy.b zero_word
.L1:
    lda.b (cutscene_scratch_1),y
    sta.b cutscene_source
    lda.b (cutscene_scratch_3),y
    sta.b cutscene_source+2
    jsr.w CutsceneFadeColour
    lda.b cutscene_source
    sta.b (cutscene_scratch_1),y
    iny
    iny
    dex
    bne .L1
    rts

; @routine F0:73C2 CutsceneFadeColour
; WHAT IT DOES: Takes one colour a step nearer to its goal.
; HOW: Red, green and blue go into $EB, $ED and $EF by themselves. A part that must fall falls by one
; at once; one that must rise waits until the way left is as long as the steps left, so that it
; arrives with the last step.
; WAITS: no.
; Entry: the colour at $E7, its goal at $E9, the steps left at $F1. Exit: the new colour at $E7.
    %cut_at($F073C2, $F0734E)
CutsceneFadeColour:
    lda.b cutscene_source
    and.w #$001F
    sta.b cutscene_target
    lda.b cutscene_source+2
    and.w #$001F
    sec
    sbc.b cutscene_target
    beq .L2
    bcc .L1
    cmp.b cutscene_scratch_6
    bcc .L2
    inc.b cutscene_target
    bra .L2
.L1:
    dec.b cutscene_target
.L2:
    lda.b cutscene_source
    and.w #$03E0
    sta.b cutscene_scratch_4
    lda.b cutscene_source+2
    and.w #$03E0
    sec
    sbc.b cutscene_scratch_4
    beq .L4
    bcc .L3
    asl a
    asl a
    asl a
    xba
    cmp.b cutscene_scratch_6
    bcc .L4
    clc
    lda.b cutscene_scratch_4
    adc.w #$0020
    sta.b cutscene_scratch_4
    bra .L4
.L3:
    lda.b cutscene_scratch_4
    sec
    sbc.w #$0020
    sta.b cutscene_scratch_4
.L4:
    lda.b cutscene_source
    and.w #$7C00
    sta.b cutscene_scratch_5
    lda.b cutscene_source+2
    and.w #$7C00
    sec
    sbc.b cutscene_scratch_5
    beq .L6
    bcc .L5
    sep #$20
    xba
    lsr a
    lsr a
    rep #$20
    cmp.b cutscene_scratch_6
    bcc .L6
    clc
    lda.b cutscene_scratch_5
    adc.w #$0400
    sta.b cutscene_scratch_5
    bra .L6
.L5:
    lda.b cutscene_scratch_5
    sec
    sbc.w #$0400
    sta.b cutscene_scratch_5
.L6:
    lda.b cutscene_target
    ora.b cutscene_scratch_4
    ora.b cutscene_scratch_5
    sta.b cutscene_source
    rts

; @routine F0:7575 CutscenePaletteFromList
; WHAT IT DOES: Copies the palette that a task's list names for this frame.
; HOW: A list as for pictures, each entry a palette's address and the frames it stays; moves it
; on by a frame first.
; WAITS: no.
; Entry: X is where the palette goes; the task at $1D. Exit: nothing.
    %cut_at($F07575, $F07501)
CutscenePaletteFromList:
    phx
    jsr.w CutscenePicturesStep
    sep #$10
    lda.w cutscene_task_list_place,x
    tay
    rep #$20
    lda.b (cutscene_target),y
    rep #$10
    tay
    sep #$20
    plx
    jsr.w CutscenePaletteCopy
    rts

; The jump table of CutsceneFadeTask.
    %cut_at($F0735E, $F072EA)
CutsceneFadeStateTable:
    dw lo16(CutsceneFadeBegin)
    dw lo16(CutsceneFadeRun)
