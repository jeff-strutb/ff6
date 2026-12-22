; The flashes and the running crack of the scene in which a body breaks in two.

; @routine F0:6E8A CutsceneCrackTask
; WHAT IT DOES: The task that lets a crack run across the body, as a row of flashes.
; HOW: Goes to the part for the task's state.
; WAITS: no.
; Entry: A is twice the task's state. Exit: true to go on, false when it is over.
    %cut_at($F06E8A, $F06E16)
CutsceneCrackTask:
    tax
    jmp.w (CutsceneCrackStateTable,x)

; @routine F0:6E92 CutsceneCrackBegin
; WHAT IT DOES: The crack task's first call: takes the next state and does that state's work at once.
; HOW: Counts the state up and runs on into the next part.
; WAITS: no.
; Entry: the task at $1D. Exit: as CutsceneCrackRun.
    %cut_at($F06E92, $F06E1E)
CutsceneCrackBegin:
    ldx.b cutscene_task_now
    inc.w cutscene_task_state,x

; @routine F0:6E97 CutsceneCrackRun
; WHAT IT DOES: Puts up a new flash each 16 frames, one after the other along the crack. After the
; tenth the halves take on their glowing colours and the task is over.
; HOW: $3600 counts the frames, $3900 is the place in the table of x and y pairs at F0:6EE9. Each
; flash is a task that only shows its pictures, in the front group. The tenth is put up too
; before the end is seen.
; WAITS: no.
; Entry: the task at $1D. Exit: true to go on, false when the task is over.
    %cut_at($F06E97, $F06E23)
CutsceneCrackRun:
    ldx.b cutscene_task_now
    lda.w cutscene_task_wait,x
    bne .L1
    ldy.w cutscene_task_work,x
    phy
    lda.b #$00
    ldy.w #lo16(CutscenePictureTask)
    jsr.w CutsceneTaskStart
    ply
    rep #$20
    lda.w #ver($7119,$70A5)
    sta.w cutscene_task_list,x
    sep #$20
    lda.w cutscene_crack_places,y
    sta.w cutscene_task_x+1,x
    iny
    lda.w cutscene_crack_places,y
    sta.w cutscene_task_y+1,x
    iny
    cpy.w #$0014
    beq .L2
    ldx.b cutscene_task_now
    rep #$20
    tya
    sta.w cutscene_task_work,x
    sep #$20
    lda.b #$10
    sta.w cutscene_task_wait,x
.L1:
    ldx.b cutscene_task_now
    dec.w cutscene_task_wait,x
    sec
    rts
.L2:
    ldx.w #$3180
    ldy.w #ver($719D,$7129)
    jsr.w CutscenePaletteCopy
    clc
    rts

; @routine F0:6F4C CutsceneBurstOnCrack
; WHAT IT DOES: One time in 32 puts a large flash at one of four places on the line of the crack.
; HOW: Two random numbers: whether, and which pair of x and y at F0:6F7B.
; WAITS: no.
; Entry: carry goes into the first random number. Exit: nothing.
    %cut_at($F06F4C, $F06ED8)
CutsceneBurstOnCrack:
    jsr.w CutsceneSplitRandom
    and.b #$1F
    bne .L1
    lda.b #$00
    ldy.w #lo16(CutsceneFlashTask)
    jsr.w CutsceneTaskStart
    rep #$20
    lda.w #ver($70F6,$7082)
    sta.w cutscene_task_list,x
    sep #$20
    phx
    jsr.w CutsceneSplitRandom
    and.b #$03
    asl a
    tay
    plx
    lda.w cutscene_burst_places,y
    sta.w cutscene_task_x+1,x
    lda.w cutscene_burst_places+1,y
    sta.w cutscene_task_y+1,x
.L1:
    rts

; @routine F0:6F83 CutsceneSplitRandom
; WHAT IT DOES: Gives a random byte.
; HOW: Counts $34 up as the place in the ROM's table of 256 random bytes. The byte there goes to $35
; and is the place of a second one; both are added, with whatever carry came in.
; WAITS: no.
; Entry: carry is added in. Exit: A is the byte, high byte 0; carry from the sum.
    %cut_at($F06F83, $F06F0F)
CutsceneSplitRandom:
    tdc
    inc.b cutscene_random_count
    lda.b cutscene_random_count
    tax
    lda.l random_table,x
    sta.b cutscene_random_first
    tax
    lda.l random_table,x
    adc.b cutscene_random_first
    rts

; @routine F0:6F97 CutsceneBurstAnywhere
; WHAT IT DOES: One time in 8 puts a small flash somewhere on the body.
; HOW: A random place in a square of 64 dots whose corner is at $68, $98; the random numbers'
; carry can add one more.
; WAITS: no.
; Entry: carry goes into the first random number. Exit: carry as the last sum leaves it.
    %cut_at($F06F97, $F06F23)
CutsceneBurstAnywhere:
    jsr.w CutsceneSplitRandom
    and.b #$07
    bne .L1
    lda.b #$00
    ldy.w #lo16(CutsceneFlashTask)
    jsr.w CutsceneTaskStart
    rep #$20
    lda.w #ver($70DA,$7066)
    sta.w cutscene_task_list,x
    sep #$20
    phx
    jsr.w CutsceneSplitRandom
    plx
    and.b #$3F
    adc.b #$68
    sta.w cutscene_task_x+1,x
    phx
    jsr.w CutsceneSplitRandom
    plx
    and.b #$3F
    adc.b #$98
    sta.w cutscene_task_y+1,x
.L1:
    rts

; @routine F0:6FC9 CutsceneBurstMiddle
; WHAT IT DOES: One time in 16 puts a flash of a third kind in a smaller square. Nothing calls it.
; HOW: As CutsceneBurstAnywhere, with a square of 32 dots.
; WAITS: no.
; Entry: carry goes into the first random number. Exit: nothing.
    %cut_at($F06FC9, $F06F55)
CutsceneBurstMiddle:
    jsr.w CutsceneSplitRandom
    and.b #$0F
    bne .L1
    lda.b #$00
    ldy.w #lo16(CutsceneFlashTask)
    jsr.w CutsceneTaskStart
    rep #$20
    lda.w #ver($7142,$70CE)
    sta.w cutscene_task_list,x
    sep #$20
    phx
    jsr.w CutsceneSplitRandom
    plx
    and.b #$1F
    adc.b #$68
    sta.w cutscene_task_x+1,x
    phx
    jsr.w CutsceneSplitRandom
    plx
    and.b #$1F
    adc.b #$98
    sta.w cutscene_task_y+1,x
.L1:
    rts

; @routine F0:705A CutsceneFlashTask
; WHAT IT DOES: The task of a flash that goes through its pictures once.
; HOW: Goes to the part for the task's state.
; WAITS: no.
; Entry: A is twice the task's state. Exit: true to go on, false when it is over.
    %cut_at($F0705A, $F06FE6)
CutsceneFlashTask:
    tax
    jmp.w (CutsceneFlashStateTable,x)

; @routine F0:7062 CutsceneFlashBegin
; WHAT IT DOES: A flash's first call: starts its pictures and shows the first.
; HOW: Counts the state up, then runs on into the next part.
; WAITS: no.
; Entry: the task at $1D. Exit: as CutsceneFlashShow.
    %cut_at($F07062, $F06FEE)
CutsceneFlashBegin:
    ldx.b cutscene_task_now
    inc.w cutscene_task_state,x
    jsr.w CutscenePicturesBegin

; @routine F0:706A CutsceneFlashShow
; WHAT IT DOES: Draws the flash for this frame; at the end of its pictures it is over.
; HOW: The frame counter $FE is the mark at the end of the list.
; WAITS: no.
; Entry: the task at $1D. Exit: true to go on, false when the task is over.
    %cut_at($F0706A, $F06FF6)
CutsceneFlashShow:
    ldx.b cutscene_task_now
    lda.w task_list_frames,x
    cmp.b #$FE
    beq .L1
    jsr.w CutsceneTaskDraw
    sec
    rts
.L1:
    clc
    rts

; The jump table of CutsceneCrackTask.
    %cut_at($F06E8E, $F06E1A)
CutsceneCrackStateTable:
    dw lo16(CutsceneCrackBegin)
    dw lo16(CutsceneCrackRun)

; The jump table of CutsceneFlashTask.
    %cut_at($F0705E, $F06FEA)
CutsceneFlashStateTable:
    dw lo16(CutsceneFlashBegin)
    dw lo16(CutsceneFlashShow)
