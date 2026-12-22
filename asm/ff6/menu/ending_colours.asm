; The ending's colours and the fades of the whole picture.

; @routine C3:D018 EndingColoursAlike
; WHAT IT DOES: Gives the first two rows of colours the same set.
; HOW: Sixteen colours from ROM into rows 0 and 1.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3D018, $C3DF9C)
EndingColoursAlike:
    lda.b #$C2
    ldy.w #$3049
    ldx.w #ver($959C,$9594)
    jsr.w MenuPaletteCopy
    lda.b #$C2
    ldy.w #$3069
    ldx.w #ver($959C,$9594)
    jsr.w MenuPaletteCopy
    rts

; @routine C3:D15C EndingCreditColoursBlack
; WHAT IT DOES: Makes the credits' colours black, so that they can be faded in.
; HOW: Sixteen black colours into rows 12 and 13, the sprites'.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3D15C, $C3E0E0)
EndingCreditColoursBlack:
    lda.b #$C3
    ldy.w #$31C9
    ldx.w #ver($10F4,$115F)
    jsr.w MenuPaletteCopy
    lda.b #$C3
    ldy.w #$31E9
    ldx.w #ver($10F4,$115F)
    jsr.w MenuPaletteCopy
    rts

; @routine C3:D173 EndingGroundColours
; WHAT IT DOES: Brings in the ground's colours.
; HOW: Six sets of sixteen from ROM, one behind the other there, into rows 1 to 4, 6 and 7.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3D173, $C3E0F7)
EndingGroundColours:
    lda.b #$C2
    ldy.w #$3069
    ldx.w #ver($95BC,$95B4)
    jsr.w MenuPaletteCopy
    lda.b #$C2
    ldy.w #$3089
    ldx.w #ver($95DC,$95D4)
    jsr.w MenuPaletteCopy
    lda.b #$C2
    ldy.w #$30A9
    ldx.w #ver($95FC,$95F4)
    jsr.w MenuPaletteCopy
    lda.b #$C2
    ldy.w #$30C9
    ldx.w #ver($961C,$9614)
    jsr.w MenuPaletteCopy
    lda.b #$C2
    ldy.w #$3109
    ldx.w #ver($963C,$9634)
    jsr.w MenuPaletteCopy
    lda.b #$C2
    ldy.w #$3129
    ldx.w #ver($965C,$9654)
    jsr.w MenuPaletteCopy
    rts

; @routine C3:D1CC EndingBrightenTask
; WHAT IT DOES: The task that lets the picture come up from black.
; HOW: Goes by its state: the first call sets it up, the others brighten.
; WAITS: no.
; Entry: A is twice the state. Exit: true while the task goes on, false when it is over.
    %at($C3D1CC, $C3E150)
EndingBrightenTask:
    tax
    jmp.w (EndingBrightenStateTable,x)

; @routine C3:D1D4 EndingBrightenBegin
; WHAT IT DOES: Sets up the brightening and does its first step.
; HOW: The brightness starts at 1, and fifteen steps are to come.
; WAITS: no.
; Entry: the task at $2D. Exit: as the state it goes on in.
    %at($C3D1D4, $C3E158)
EndingBrightenBegin:
    ldx.b menu_task_slot
    inc.w menu_task_state,x
    lda.b #$01
    sta.w menu_task_down,x
    lda.b #$0F
    sta.w menu_task_counter,x

; @routine C3:D1E3 EndingBrightenStep
; WHAT IT DOES: Makes the picture one step brighter.
; HOW: The task's own brightness at $344A goes to $44 and up by one, its steps at $3349 down by one. With no
; step left the brightness is set to full and the task is over.
; WAITS: no.
; Entry: the task at $2D. Exit: true while the task goes on, false when it is over.
    %at($C3D1E3, $C3E167)
EndingBrightenStep:
    ldx.b menu_task_slot
    lda.w menu_task_counter,x
    beq .L1
    lda.w menu_task_down,x
    sta.b menu_brightness
    inc.w menu_task_down,x
    dec.w menu_task_counter,x
    sec
    rts
.L1:
    lda.b #$0F
    sta.b menu_brightness
    clc
    rts

; @routine C3:D1FD EndingDarkenTask
; WHAT IT DOES: The task that lets the picture go down to black.
; HOW: Goes by its state: the first call sets it up, the others darken.
; WAITS: no.
; Entry: A is twice the state. Exit: true while the task goes on, false when it is over.
    %at($C3D1FD, $C3E181)
EndingDarkenTask:
    tax
    jmp.w (EndingDarkenStateTable,x)

; @routine C3:D205 EndingDarkenBegin
; WHAT IT DOES: Sets up the darkening and does its first step.
; HOW: The brightness starts at full.
; WAITS: no.
; Entry: the task at $2D. Exit: as the state it goes on in.
    %at($C3D205, $C3E189)
EndingDarkenBegin:
    ldx.b menu_task_slot
    inc.w menu_task_state,x
    lda.b #$0F
    sta.w menu_task_across,x

; @routine C3:D20F EndingDarkenStep
; WHAT IT DOES: Makes the picture one step darker, for as long as the wait at $20 lasts.
; HOW: The task's own brightness at $33CA goes to $44 and down by one. When the wait is over the screen is
; turned off and the task is over. The brightness is not held at 0; the
; wait of $F frames that goes with it is what keeps it right.
; WAITS: no.
; Entry: the task at $2D. Exit: true while the task goes on, false when it is over.
    %at($C3D20F, $C3E193)
EndingDarkenStep:
    ldy.b menu_wait_frames
    beq .L1
    ldx.b menu_task_slot
    lda.w menu_task_across,x
    sta.b menu_brightness
    dec.w menu_task_across,x
    sec
    rts
.L1:
    lda.b #$80
    sta.b menu_brightness
    clc
    rts

; The jump table of EndingBrightenTask.
    %at($C3D1D0, $C3E154)
EndingBrightenStateTable:
    dw lo16(EndingBrightenBegin)
    dw lo16(EndingBrightenStep)

; The jump table of EndingDarkenTask.
    %at($C3D201, $C3E185)
EndingDarkenStateTable:
    dw lo16(EndingDarkenBegin)
    dw lo16(EndingDarkenStep)
