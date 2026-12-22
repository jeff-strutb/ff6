; A small mark at the left edge of the pages that tell about an item.

; @routine C3:7A19 MenuPageMarkTask
; WHAT IT DOES: Task: the mark, which has two pictures.
; HOW: Jump table of two states. The item screen starts it with $99 at 1.
; WAITS: no.
; Entry: A is twice the state. Exit: false when the task is finished.
    %at($C37A19, $C381AD)
MenuPageMarkTask:
    tax
    jmp.w (MenuPageMarkStateTable,x)

; @routine C3:7A21 MenuPageMarkBegin
; WHAT IT DOES: First state of the mark: its pictures and its place, eight dots from the left; then
; draws.
; HOW: The height was set by who started it. The next state draws.
; WAITS: no.
; Entry: the task at $2D. Exit: as MenuPageMarkDraw.
    %at($C37A21, $C381B5)
MenuPageMarkBegin:
    ldx.b menu_task_slot
    rep #$20
    lda.w #ver($EC6F,$ECF9)
    sta.w menu_task_animation,x
    lda.w #$0008
    sta.w menu_task_across,x
    sep #$20
    lda.b #$D8
    sta.w menu_task_animation_bank,x
    inc.w menu_task_state,x
    jsr.w MenuPicturesBegin

; @routine C3:7A3E MenuPageMarkDraw
; WHAT IT DOES: Second state of the mark: draws one of two pictures, or ends.
; HOW: $99 is 0 for the first picture and above 0 for the second; with its top bit set the task ends.
; WAITS: no.
; Entry: the task at $2D. Exit: false when the task is finished.
    %at($C37A3E, $C381D2)
MenuPageMarkDraw:
    ldy.b menu_task_slot
    lda.b menu_screen_value_1
    beq .L1
    bmi .L3
    tdc
    lda.b #$02
    bra .L2
.L1:
    tdc
.L2:
    tax
    rep #$20
    lda.l page_mark_pictures,x
    sta.w menu_task_animation,y
    sep #$20
    jsr.w MenuTaskDraw
    sec
    rts
.L3:
    clc
    rts

; The jump table of MenuPageMarkTask.
    %at($C37A1D, $C381B1)
MenuPageMarkStateTable:
    dw lo16(MenuPageMarkBegin)
    dw lo16(MenuPageMarkDraw)
