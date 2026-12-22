; The cutscene of the body that breaks in two: its run, its steps and its pictures.

; @routine F0:6CF2 CutsceneSplitScene
; WHAT IT DOES: Shows the scene in which a large body breaks slowly in two while flashes burst out of it.
; This is what the cutscene program's fourth entry leads to.
; HOW: Sets up the program's memory and interrupts, loads the scene, runs it to its end and
; turns the screen off. The original keeps the caller's registers, data bank and direct page.
; WAITS: for the vertical blank, once for each frame of the scene.
; Entry: nothing. Exit: nothing.
    %cut_at($F06CF2, $F06C7E)
CutsceneSplitScene:
    php
    rep #$30
    pha
    phx
    phy
    phb
    phd
    jsr.w CutsceneSetUpMachine
    jsr.w CutsceneSplitLoad
    jsr.w CutsceneSplitLoop
    jsr.w CutsceneScreenOff
    rep #$30
    pld
    plb
    ply
    plx
    pla
    plp
    rtl

; @routine F0:6D0F CutsceneSplitLoad
; WHAT IT DOES: Puts screen, variables, video memory and tasks in order and loads the scene's pictures.
; HOW: The settings all cutscenes share, then this scene's own over them.
; WAITS: no.
; Entry: the screen is off. Exit: nothing.
    %cut_at($F06D0F, $F06C9B)
CutsceneSplitLoad:
    jsr.w CutsceneScreenSetup
    jsr.w CutsceneSplitScreenSettings
    jsr.w CutsceneVariablesClear
    jsr.w CutsceneVideoClear
    jsr.w CutsceneTasksClear
    jsr.w CutsceneSplitGraphics
    rts

; @routine F0:6D22 CutsceneSplitScreenSettings
; WHAT IT DOES: This scene's own screen settings.
; HOW: Sprites of 8 and 16 dots with their tiles at $6000; three layers and the sprites on the
; main screen, the first layer on the subscreen; the sprites are mixed half and half with it.
; WAITS: no.
; Entry: the screen is off. Exit: nothing.
    %cut_at($F06D22, $F06CAE)
CutsceneSplitScreenSettings:
    phb
    lda.b #$00
    pha
    plb
    lda.b #$03
    sta.w OBSEL
    lda.b #$82
    sta.w CGWSEL
    lda.b #$50
    sta.w CGADSUB
    lda.b #$17
    sta.w TM
    lda.b #$01
    sta.w TS
    lda.b #$E0
    sta.w COLDATA
    plb
    rts

; @routine F0:6D47 CutsceneSplitLoop
; WHAT IT DOES: The scene's main loop: one step, the tasks and a frame, until the steps are over;
; then the picture fades out.
; HOW: $19 is the step; its top bit ends the scene. The fade is a task, and the wait timer at
; $15 gives it its 15 frames.
; WAITS: for the vertical blank in every round.
; Entry: the scene is loaded. Exit: nothing.
    %cut_at($F06D47, $F06CD3)
CutsceneSplitLoop:
    tdc
    lda.b cutscene_step
    bmi .L1
    asl a
    tax
    jsr.w (CutsceneSplitStepTable,x)
    jsr.w CutsceneTasksRun
    jsr.w CutsceneFrameWait
    bra CutsceneSplitLoop
.L1:
    ldy.w #$000F
    sty.b cutscene_countdown
    lda.b #$00
    ldy.w #lo16(CutsceneFadeOutTask)
    jsr.w CutsceneTaskStart
.L2:
    ldy.b cutscene_countdown
    beq .L3
    jsr.w CutsceneTasksRun
    jsr.w CutsceneFrameWait
    bra .L2
.L3:
    rts

; @routine F0:6D7D CutsceneSplitOpen
; WHAT IT DOES: The scene's first step: fades the colours in from black and puts the two halves up.
; HOW: Three palettes are blackened and then faded to their own colours at a step each 4 frames. The
; halves are tasks; after $168 frames one drifts up and to the right, the other down and to the
; left, by 2 or 4 parts in 256 of a dot each frame. The timer is set for the next step.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %cut_at($F06D7D, $F06D09)
CutsceneSplitOpen:
    stz.b cutscene_random_count
    lda.b #$80
    sta.b cutscene_random_first
    ldx.w #$3000
    ldy.w #ver($7465,$73F1)
    jsr.w CutscenePaletteCopy
    ldx.w #$3180
    ldy.w #ver($7465,$73F1)
    jsr.w CutscenePaletteCopy
    ldx.w #$31A0
    ldy.w #ver($7465,$73F1)
    jsr.w CutscenePaletteCopy
    ldx.w #$3000
    ldy.w #ver($717D,$7109)
    lda.b #$04
    jsr.w CutsceneFadeStart
    ldx.w #$3180
    ldy.w #ver($71BD,$7149)
    lda.b #$04
    jsr.w CutsceneFadeStart
    ldx.w #$31A0
    ldy.w #ver($71DD,$7169)
    lda.b #$04
    jsr.w CutsceneFadeStart
    lda.b #$02
    ldy.w #lo16(CutsceneHalfTask)
    jsr.w CutsceneTaskStart
    rep #$20
    lda.w #ver($707A,$7006)
    sta.w cutscene_task_list,x
    lda.w #$FFFC
    sta.w cutscene_task_speed_y,x
    lda.w #$0004
    sta.w cutscene_task_speed_x,x
    lda.w #$0168
    sta.w cutscene_task_wait,x
    sep #$20
    lda.b #$72
    sta.w cutscene_task_x+1,x
    lda.b #$80
    sta.w cutscene_task_y+1,x
    lda.b #$02
    ldy.w #lo16(CutsceneHalfTask)
    jsr.w CutsceneTaskStart
    rep #$20
    lda.w #ver($70A6,$7032)
    sta.w cutscene_task_list,x
    lda.w #$0004
    sta.w cutscene_task_speed_y,x
    lda.w #$FFFE
    sta.w cutscene_task_speed_x,x
    lda.w #$0168
    sta.w cutscene_task_wait,x
    sep #$20
    lda.b #$50
    sta.w cutscene_task_x+1,x
    lda.b #$A0
    sta.w cutscene_task_y+1,x
    inc.b cutscene_step
    lda.b #$0F
    sta.b cutscene_brightness
    ldy.w #$00B4
    sty.b cutscene_countdown
    rts

; @routine F0:6E27 CutsceneSplitBurstsBegin
; WHAT IT DOES: The second step: flashes burst out at random; when its time is over the crack
; begins to run.
; HOW: Once the timer is 0 it goes to the next step, gives that $438 frames and starts the
; crack's task. The carry goes on into the random numbers.
; WAITS: no.
; Entry: carry as the caller has it. Exit: nothing.
    %cut_at($F06E27, $F06DB3)
CutsceneSplitBurstsBegin:
    ldy.b cutscene_countdown
    bne .L1
    inc.b cutscene_step
    ldy.w #$0438
    sty.b cutscene_countdown
    lda.b #$00
    ldy.w #lo16(CutsceneCrackTask)
    jsr.w CutsceneTaskStart
.L1:
    jsr.w CutsceneBurstAnywhere
    jsr.w CutsceneBurstOnCrack
    rts

; @routine F0:6E41 CutsceneSplitDarken
; WHAT IT DOES: The third step: the flashes go on; when its time is over all colours begin to fade to black.
; HOW: Three fades at a step each 8 frames, and $B4 frames for the step after.
; WAITS: no.
; Entry: carry as the caller has it. Exit: nothing.
    %cut_at($F06E41, $F06DCD)
CutsceneSplitDarken:
    ldy.b cutscene_countdown
    bne .L1
    inc.b cutscene_step
    ldy.w #$00B4
    sty.b cutscene_countdown
    ldx.w #$3000
    ldy.w #ver($7465,$73F1)
    lda.b #$08
    jsr.w CutsceneFadeStart
    ldx.w #$3180
    ldy.w #ver($7465,$73F1)
    lda.b #$08
    jsr.w CutsceneFadeStart
    ldx.w #$31A0
    ldy.w #ver($7465,$73F1)
    lda.b #$08
    jsr.w CutsceneFadeStart
.L1:
    jsr.w CutsceneBurstAnywhere
    jsr.w CutsceneBurstOnCrack
    rts

; @routine F0:6E74 CutsceneSplitLastBursts
; WHAT IT DOES: The fourth step: the flashes go on while the colours fade.
; HOW: Goes to the last step once the timer is 0.
; WAITS: no.
; Entry: carry as the caller has it. Exit: nothing.
    %cut_at($F06E74, $F06E00)
CutsceneSplitLastBursts:
    ldy.b cutscene_countdown
    bne .L1
    inc.b cutscene_step
.L1:
    jsr.w CutsceneBurstAnywhere
    jsr.w CutsceneBurstOnCrack
    rts

; @routine F0:6E81 CutsceneSplitEnd
; WHAT IT DOES: The last step: ends the scene.
; HOW: Sets the step's top bit and clears the byte at $0200.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %cut_at($F06E81, $F06E0D)
CutsceneSplitEnd:
    lda.b #$FF
    sta.b cutscene_step
    tdc
    sta.w menu_request
    rts

; @routine F0:6EFD CutsceneHalfTask
; WHAT IT DOES: The task of one half of the body.
; HOW: Goes to the part for the task's state.
; WAITS: no.
; Entry: A is twice the task's state. Exit: true: it never ends by itself.
    %cut_at($F06EFD, $F06E89)
CutsceneHalfTask:
    tax
    jmp.w (SplitSceneHalfStateTable,x)

; @routine F0:6F05 CutsceneHalfBegin
; WHAT IT DOES: A half's first call: starts its pictures and shows it.
; HOW: Gives it $294 frames until it stops, the wait before the drift among them, so that it drifts for
; 300. Runs on into the next part with A still 16 bits wide.
; WAITS: no.
; Entry: the task at $1D. Exit: true, to go on.
    %cut_at($F06F05, $F06E91)
CutsceneHalfBegin:
    ldx.b cutscene_task_now
    inc.w cutscene_task_state,x
    jsr.w CutscenePicturesBegin
    rep #$20
    lda.w #$0294
    sta.w cutscene_task_work,x

; @routine F0:6F15 CutsceneHalfDrift
; WHAT IT DOES: Shows a half: it stands still, then drifts slowly away from the other, then rests.
; HOW: $3900 is the frames until it rests, $3600 those before it drifts. Places ($3300, $3400) and speeds
; ($3700, $3800) are in parts of 256 of a dot. Come to with a 16-bit A, as from the first call, it does the
; same: A is 8 bits wide again after a frame of waiting or drifting, and only a half at rest is
; drawn with the wide A.
; WAITS: no.
; Entry: the task at $1D. Exit: true, to go on.
    %cut_at($F06F15, $F06EA1)
CutsceneHalfDrift:
    ldx.b cutscene_task_now
    ldy.w cutscene_task_work,x
    beq .L3
    ldy.w cutscene_task_wait,x
    bne .L1
    rep #$21
    lda.w cutscene_task_x,x
    adc.w cutscene_task_speed_x,x
    sta.w cutscene_task_x,x
    lda.w cutscene_task_y,x
    clc
    adc.w cutscene_task_speed_y,x
    sta.w cutscene_task_y,x
    sep #$20
.L1:
    rep #$20
    dec.w cutscene_task_work,x
    lda.w cutscene_task_wait,x
    beq .L2
    dec.w cutscene_task_wait,x
.L2:
    sep #$20
.L3:
    jsr.w CutsceneTaskDraw
    sec
    rts

; @routine F0:6FFB CutsceneSplitGraphics
; WHAT IT DOES: Unpacks the scene's graphics and sends them to video memory.
; HOW: The block at EC:E900 goes to $7F:0000. It holds the background's tiles for $3000, its map
; for $0000 and the sprites' tiles for $6000.
; WAITS: no.
; Entry: the screen is off. Exit: nothing.
    %cut_at($F06FFB, $F06F87)
CutsceneSplitGraphics:
    ldy.w #$E900
    sty.b cutscene_unpack_from
    lda.b #$EC
    sta.b cutscene_unpack_from+2
    ldy.w #$0000
    sty.b cutscene_unpack_to
    lda.b #$7F
    sta.b cutscene_unpack_to+2
    jsl BattleGfxUnpack
    ldy.w #$0000
    sty.b cutscene_source
    lda.b #$7F
    sta.b cutscene_source+2
    stz.b cutscene_scratch_4
    stz.b cutscene_scratch_4+1
    ldy.w #$0FE0
    sty.b cutscene_target
    ldy.w #$3000
    jsr.w CutsceneVideoCopy
    ldy.w #$0FE0
    sty.b cutscene_source
    lda.b #$7F
    sta.b cutscene_source+2
    stz.b cutscene_scratch_4
    stz.b cutscene_scratch_4+1
    ldy.w #$0700
    sty.b cutscene_target
    ldy.w #$0000
    jsr.w CutsceneVideoCopy
    ldy.w #$16E0
    sty.b cutscene_source
    lda.b #$7F
    sta.b cutscene_source+2
    stz.b cutscene_scratch_4
    stz.b cutscene_scratch_4+1
    ldy.w #$0DE0
    sty.b cutscene_target
    ldy.w #$6000
    jsr.w CutsceneVideoCopy
    rts

; The jump table of CutsceneSplitLoop.
    %cut_at($F06D73, $F06CFF)
CutsceneSplitStepTable:
    dw lo16(CutsceneSplitOpen)
    dw lo16(CutsceneSplitBurstsBegin)
    dw lo16(CutsceneSplitDarken)
    dw lo16(CutsceneSplitLastBursts)
    dw lo16(CutsceneSplitEnd)

; The jump table of CutsceneHalfTask.
    %cut_at($F06F01, $F06E8D)
SplitSceneHalfStateTable:
    dw lo16(CutsceneHalfBegin)
    dw lo16(CutsceneHalfDrift)
