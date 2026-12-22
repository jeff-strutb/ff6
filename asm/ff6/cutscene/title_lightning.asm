; The lightning in the title's clouds: rows of colours that flash at odd times, and the bolts.

; @routine F0:55C8 CutsceneLightningTask
; WHAT IT DOES: The task that lets one row of the clouds' colours flash now and then.
; HOW: Jumps by its state: start, flash, choose the next time. The row's address is at $3701 of the task.
; WAITS: no.
; Entry: twice the task's state. Exit: true: it never ends by itself.
    %cut_at($F055C8, $F0557C)
CutsceneLightningTask:
    tax
    jmp.w (CutsceneLightningStateTable,x)

; @routine F0:55D2 CutsceneLightningStart
; WHAT IT DOES: First frame of the lightning: 128 frames until the first flash.
; HOW: Goes to the flash state and runs on into the preparation of the flash.
; WAITS: no.
; Entry: the task in $1D. Exit: true, to go on.
    %cut_at($F055D2, $F05586)
CutsceneLightningStart:
    ldx.b cutscene_task_now
    inc.w cutscene_task_state,x
    lda.b #$80
    sta.w cutscene_task_wait,x

; @routine F0:55DC CutsceneLightningReady
; WHAT IT DOES: Sets the flash's list of colours back to its first entry.
; HOW: The list has an address and a number of frames for each entry, $FE at its end.
; WAITS: no.
; Entry: the task. Exit: true, to go on.
    %cut_at($F055DC, $F05590)
CutsceneLightningReady:
    rep #$20
    lda.w #ver($563E,$55F2)
    sta.w cutscene_task_list,x
    sep #$20
    jsr.w CutscenePicturesBegin
    sec
    rts

; @routine F0:55EB CutsceneLightningStep
; WHAT IT DOES: Waits for the flash's time, then plays it on the task's row of colours.
; HOW: The frame before the flash the task of a bolt is started, and the flashes are counted in $36. Once
; the list is at its end the next state is due, while the last entry is still put in.
; WAITS: no.
; Entry: the task in $1D. Exit: true, to go on.
    %cut_at($F055EB, $F0559F)
CutsceneLightningStep:
    ldx.b cutscene_task_now
    lda.w cutscene_task_wait,x
    beq .L3
    cmp.b #$01
    beq .L2
.L1:
    ldx.b cutscene_task_now
    dec.w cutscene_task_wait,x
    sec
    rts
.L2:
    lda.b #$02
    ldy.w #lo16(CutsceneBoltTask)
    jsr.w CutsceneTaskStart
    inc.b title_flash_count
    bra .L1
.L3:
    lda.w task_list_frames,x
    cmp.b #$FE
    bne .L4
    inc.w cutscene_task_state,x
.L4:
    rep #$20
    lda.w cutscene_task_speed_x+1,x
    tax
    sep #$20
    jsr.w CutscenePaletteFromList
    sec
    rts

; @routine F0:5620 CutsceneLightningAgain
; WHAT IT DOES: Picks the time until the next flash, up to 255 frames, and goes back to waiting.
; HOW: A byte of the random table as the count, and state 1.
; WAITS: no.
; Entry: the task in $1D. Exit: true, to go on.
    %cut_at($F05620, $F055D4)
CutsceneLightningAgain:
    jsr.w CutsceneRandom
    ldx.b cutscene_task_now
    sta.w cutscene_task_wait,x
    lda.b #$01
    sta.w cutscene_task_state,x
    jmp.w CutsceneLightningReady

; @routine F0:5630 CutsceneRandom
; WHAT IT DOES: A random byte.
; HOW: The random table in bank C0, at the frame count plus a number that goes up with each call.
; WAITS: no.
; Entry: nothing. Exit: the byte; the carry of that sum.
    %cut_at($F05630, $F055E4)
CutsceneRandom:
    tdc
    inc.b cutscene_random_count
    lda.b cutscene_frame_count
    clc
    adc.b cutscene_random_count
    tax
    lda.l random_table,x
    rts

; @routine F0:56F9 CutsceneBoltTask
; WHAT IT DOES: The task of one bolt of lightning, drawn with sprites in front of the clouds.
; HOW: Jumps by its state: start, show.
; WAITS: no.
; Entry: twice the task's state. Exit: true while it goes on, false when it is over.
    %cut_at($F056F9, $F056AD)
CutsceneBoltTask:
    tax
    jmp.w (TitleLightningStateTable,x)

; @routine F0:5701 CutsceneBoltStart
; WHAT IT DOES: First frame of a bolt: picks its shape and its place. One time in four there is none.
; HOW: Three random bytes. The first chooses among three lists of pictures, of which two are the same; the
; second is the place across, the third gives 16 to 143 lines down, and one more with the carry of the
; random routine's sum. Runs on into the state that shows it.
; WAITS: no.
; Entry: the task in $1D. Exit: true while it goes on, false when it is over.
    %cut_at($F05701, $F056B5)
CutsceneBoltStart:
    ldx.b cutscene_task_now
    inc.w cutscene_task_state,x
    jsr.w CutsceneRandom
    and.b #$03
    beq CutsceneBoltEnd
    asl a
    tax
    rep #$20
    lda.w lightning_shapes,x
    ldx.b cutscene_task_now
    sta.w cutscene_task_list,x
    sep #$20
    sep #$20
    phx
    jsr.w CutsceneRandom
    plx
    sta.w cutscene_task_x+1,x
    phx
    jsr.w CutsceneRandom
    plx
    and.b #$7F
    adc.b #$10
    sta.w cutscene_task_y+1,x
    ldx.b cutscene_task_now
    jsr.w CutscenePicturesBegin

; @routine F0:5736 CutsceneBoltShow
; WHAT IT DOES: Draws the bolt for this frame; at the end of its pictures it is over.
; HOW: The frame counter $FE is the mark at the end of the list.
; WAITS: no.
; Entry: the task in $1D. Exit: true while it goes on, false when it is over.
    %cut_at($F05736, $F056EA)
CutsceneBoltShow:
    ldx.b cutscene_task_now
    lda.w task_list_frames,x
    cmp.b #$FE
    beq CutsceneBoltEnd
    jsr.w CutsceneTaskDraw
    sec
    rts

; @routine F0:5744 CutsceneBoltEnd
; WHAT IT DOES: The end of a bolt: its task is over.
; HOW: Hands false to the task list, which frees the slot.
; WAITS: no.
; Entry: nothing. Exit: false.
    %cut_at($F05744, $F056F8)
CutsceneBoltEnd:
    clc
    rts

; The jump table of CutsceneLightningTask.
    %cut_at($F055CC, $F05580)
CutsceneLightningStateTable:
    dw lo16(CutsceneLightningStart)
    dw lo16(CutsceneLightningStep)
    dw lo16(CutsceneLightningAgain)

; The jump table of CutsceneBoltTask.
    %cut_at($F056FD, $F056B1)
TitleLightningStateTable:
    dw lo16(CutsceneBoltStart)
    dw lo16(CutsceneBoltShow)
