; The cutscene program's four entries, the loop each scene runs in, and the fade out that ends them.

; @routine F0:5000 CutsceneEntryFirst
; WHAT IT DOES: Door to the title scene.
; HOW: A jump, so that the address does not depend on what follows.
; WAITS: as the scene does.
; Entry: nothing. Exit: nothing.
    %cut_at($F05000, $F05000)
CutsceneEntryFirst:
    jmp.w CutsceneTitleRun

; @routine F0:5003 CutsceneEntrySecond
; WHAT IT DOES: Door to the march with the credits.
; HOW: A jump.
; WAITS: as the scene does.
; Entry: nothing. Exit: nothing.
    %cut_at($F05003, $F05003)
CutsceneEntrySecond:
    jmp.w CutsceneMarchRun

; @routine F0:5006 CutsceneEntryThird
; WHAT IT DOES: Door to the scene with the shrinking picture.
; HOW: A jump.
; WAITS: as the scene does.
; Entry: nothing. Exit: nothing.
    %cut_at($F05006, $F05006)
CutsceneEntryThird:
    jmp.w CutsceneShrinkRun

; @routine F0:5009 CutsceneEntryFourth
; WHAT IT DOES: Door to the program's fourth scene.
; HOW: A jump.
; WAITS: as the scene does.
; Entry: nothing. Exit: nothing.
    %cut_at($F05009, $F05009)
CutsceneEntryFourth:
    jmp.w CutsceneSplitScene

; @routine F0:500C CutsceneTitleRun
; WHAT IT DOES: The whole title scene, from the empty screen to the sound's stop.
; HOW: Puts the machine in order, runs the steps, stops the sound and leaves the screen off. The US
; version shows a page of its own before the title. The registers, the data bank and the direct page are
; saved and put back.
; WAITS: as the steps do.
; Entry: nothing. Exit: $0200 is $FF if the A button ended the scene, 0 if it ran to its end.
    %cut_at($F0500C, $F0500C)
CutsceneTitleRun:
    php
    rep #$30
    pha
    phx
    phy
    phb
    phd
    jsr.w CutsceneSetUpMachine
    jsr.w CutsceneTitleSetUp
if !JP == 0
    jsr.w CutsceneNoticeLoop
else
    jsr.w CutsceneTitleLoop
endif
if !JP == 0
    jsr.w CutsceneTitleLoop
else
    jsr.w CutsceneStopSound
endif
if !JP == 0
    jsr.w CutsceneStopSound
endif
    jsr.w CutsceneScreenOff
    rep #$30
    pld
    plb
    ply
    plx
    pla
    plp
    rtl

; @routine F0:502F CutsceneSetUpMachine
; WHAT IT DOES: Puts the machine in the state the cutscene program counts on.
; HOW: Data bank $7E, direct page 0, the zero word at $00 and the interrupt jumps.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %cut_at($F0502F, $F0502C)
CutsceneSetUpMachine:
    sep #$20
    lda.b #$7E
    pha
    plb
    ldx.w #$0000
    phx
    pld
    ldx.w #$0000
    stx.b zero_word
    jsr.w CutsceneSetInterrupts
    rts

; @routine F0:5043 CutsceneStopSound
; WHAT IT DOES: Stops the music and the effects.
; HOW: Command $F0 to the sound program.
; WAITS: as the sound request does.
; Entry: nothing. Exit: nothing.
    %cut_at($F05043, $F05040)
CutsceneStopSound:
    lda.b #$F0
    sta.l bank0(sound_command)
    jsl SoundDoorRequest
    rts

; @routine F0:504E CutsceneScreenOff
; WHAT IT DOES: Turns the screen, the interrupts and all block transfers off.
; HOW: Forced blank first, then the three enable registers.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %cut_at($F0504E, $F0504B)
CutsceneScreenOff:
    lda.b #$8F
    sta.l INIDISP
    tdc
    sta.l NMITIMEN
    sta.l MDMAEN
    sta.l HDMAEN
    rts

; @routine F0:5062 CutsceneSetInterrupts
; WHAT IT DOES: Leads the two interrupts to the cutscene program's own handlers.
; HOW: Writes a long jump for each into work RAM, where the cartridge's vectors point: the vertical
; blank at $1500, the other at $1504.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %cut_at($F05062, $F0505F)
CutsceneSetInterrupts:
    lda.b #$5C
    sta.w vblank_jump
    sta.w timer_jump
    ldx.w #lo16(CutsceneVblankInterrupt)
    stx.w vblank_jump+1
    ldx.w #lo16(CutsceneEmptyInterrupt)
    stx.w timer_jump+1
    lda.b #$7E
    sta.w vblank_jump+3
    sta.w timer_jump+3
    rts

; @routine F0:50A8 CutsceneTitleLoop
; WHAT IT DOES: Runs the title scene's steps, a step's routine each frame, and fades out after them.
; HOW: The step routine comes from a table by $19. The A button leaves the loop at once and is noted in
; $0200. The fade out is a task that runs for 15 frames.
; WAITS: for the vertical blank, each frame.
; Entry: nothing. Exit: nothing.
    %cut_at($F050A8, $F050A5)
CutsceneTitleLoop:
    tdc
    lda.b cutscene_step
    bmi .L2
    asl a
    tax
    jsr.w (CutsceneTitleStepTable,x)
    lda.b cutscene_pad_pressed
    bit.b #$80
    bne .L1
    jsr.w CutsceneTasksRun
    jsr.w CutsceneFrameWait
    bra CutsceneTitleLoop
.L1:
    lda.b #$FF
    sta.w menu_request
.L2:
    ldy.w #$000F
    sty.b cutscene_countdown
    lda.b #$00
    ldy.w #lo16(CutsceneFadeOutTask)
    jsr.w CutsceneTaskStart
.L3:
    ldy.b cutscene_countdown
if !JP == 0
    beq .L4
else
    beq .J1
endif
    jsr.w CutsceneTasksRun
    jsr.w CutsceneFrameWait
    bra .L3
if !JP == 0
.L4:
    rts
else
.J1:
    rts
endif

if !JP == 0
; @routine F0:50F7 CutsceneNoticeLoop
; WHAT IT DOES: Shows the page the US version has before its title, fades it out and starts over for the
; title.
; HOW: The same kind of loop as the title's, with a table of its own and no button to leave it. Then the
; step and the scroll go back to 0, the tasks are cleared and the screen goes off.
; WAITS: for the vertical blank, each frame.
; Entry: nothing. Exit: nothing.
    %cut_at($F050F7, $F050F7)
CutsceneNoticeLoop:
    tdc
    lda.b cutscene_step
    bmi .L1
    asl a
    tax
    jsr.w (CutsceneNoticeStepTable,x)
    jsr.w CutsceneTasksRun
    jsr.w CutsceneFrameWait
    bra CutsceneNoticeLoop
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
    tdc
    tay
    sta.b cutscene_step
    sty.b cutscene_layer1_scroll_x
    sty.b cutscene_layer1_scroll_y
    jsr.w CutsceneTasksClear
    jsr.w CutsceneScreenOff
    rts
endif

; @routine F0:55A0 CutsceneFadeOutTask
; WHAT IT DOES: The task that darkens the screen at a scene's end.
; HOW: Jumps by its state.
; WAITS: no.
; Entry: twice the task's state. Exit: true while it goes on, false when it is over.
    %cut_at($F055A0, $F05554)
CutsceneFadeOutTask:
    tax
    jmp.w (CutsceneFadeOutStateTable,x)

; @routine F0:55A8 CutsceneFadeOutStart
; WHAT IT DOES: First frame of the fade out: starts from full brightness.
; HOW: Goes to the next state and runs on into it.
; WAITS: no.
; Entry: the task in $1D. Exit: as the next state.
    %cut_at($F055A8, $F0555C)
CutsceneFadeOutStart:
    ldx.b cutscene_task_now
    inc.w cutscene_task_state,x
    lda.b #$0F
    sta.w cutscene_task_x+1,x

; @routine F0:55B2 CutsceneFadeOutStep
; WHAT IT DOES: Lowers the brightness by one each frame, and blanks the screen when the time is up.
; HOW: $32 is what the vertical blank gives the brightness register; $80 there is forced blank. The task
; ends when the scene's countdown reaches 0.
; WAITS: no.
; Entry: the task in $1D. Exit: true while it goes on, false when it is over.
    %cut_at($F055B2, $F05566)
CutsceneFadeOutStep:
    ldy.b cutscene_countdown
    beq .L1
    ldx.b cutscene_task_now
    lda.w cutscene_task_x+1,x
    sta.b cutscene_brightness
    dec.w cutscene_task_x+1,x
    sec
    rts
.L1:
    lda.b #$80
    sta.b cutscene_brightness
    clc
    rts

; @routine F0:57F3 CutsceneMarchRun
; WHAT IT DOES: The whole march with the credits, from the empty screen to the sound's stop.
; HOW: As the title scene, with its own preparation and steps.
; WAITS: as the steps do.
; Entry: nothing. Exit: $0200 is $FF if the A button ended the scene, 0 if it ran to its end.
    %cut_at($F057F3, $F057A7)
CutsceneMarchRun:
    php
    rep #$30
    pha
    phx
    phy
    phb
    phd
    jsr.w CutsceneSetUpMachine
    jsr.w CutsceneMarchSetUp
    jsr.w CutsceneMarchLoop
    jsr.w CutsceneStopSound
    jsr.w CutsceneScreenOff
    rep #$30
    pld
    plb
    ply
    plx
    pla
    plp
    rtl

; @routine F0:5872 CutsceneMarchLoop
; WHAT IT DOES: Runs the march's steps, a step's routine each frame, and fades out after them.
; HOW: As the title's loop; the last thing is a call to the world map code in bank EE, which drew the
; ground, to close down.
; WAITS: for the vertical blank, each frame.
; Entry: nothing. Exit: nothing.
    %cut_at($F05872, $F05826)
CutsceneMarchLoop:
    tdc
    lda.b cutscene_step
    bmi .L2
    asl a
    tax
    jsr.w (CutsceneMarchStepTable,x)
    lda.b cutscene_pad_pressed
    bit.b #$80
    bne .L1
    jsr.w CutsceneTasksRun
    jsr.w CutsceneFrameWait
    bra CutsceneMarchLoop
.L1:
    lda.b #$FF
    sta.w menu_request
.L2:
    ldy.w #$000F
    sty.b cutscene_countdown
    lda.b #$00
    ldy.w #lo16(CutsceneFadeOutTask)
    jsr.w CutsceneTaskStart
.L3:
    ldy.b cutscene_countdown
    beq .L4
    jsr.w CutsceneTasksRun
    jsr.w CutsceneFrameWait
    bra .L3
.L4:
    jsl WorldDoorLowMemoryBack
    rts

; @routine F0:69C4 CutsceneShrinkRun
; WHAT IT DOES: The whole scene with the shrinking picture.
; HOW: As the title scene, but the sound is left as it is.
; WAITS: as the steps do.
; Entry: nothing. Exit: nothing.
    %cut_at($F069C4, $F06950)
CutsceneShrinkRun:
    php
    rep #$30
    pha
    phx
    phy
    phb
    phd
    jsr.w CutsceneSetUpMachine
    jsr.w CutsceneShrinkSetUp
    jsr.w CutsceneShrinkLoop
    jsr.w CutsceneScreenOff
    rep #$30
    pld
    plb
    ply
    plx
    pla
    plp
    rtl

; @routine F0:6A10 CutsceneShrinkLoop
; WHAT IT DOES: Runs the steps of the scene with the shrinking picture and fades out after them.
; HOW: As the title's loop, but no button leaves it.
; WAITS: for the vertical blank, each frame.
; Entry: nothing. Exit: nothing.
    %cut_at($F06A10, $F0699C)
CutsceneShrinkLoop:
    tdc
    lda.b cutscene_step
    bmi .L1
    asl a
    tax
    jsr.w (CutsceneShrinkStepTable,x)
    jsr.w CutsceneTasksRun
    jsr.w CutsceneFrameWait
    bra CutsceneShrinkLoop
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

; The jump table of CutsceneTitleLoop.
    %cut_at($F050DF, $F050DC)
CutsceneTitleStepTable:
if !JP
    dw lo16(CutsceneTitleClouds)
    dw lo16(CutsceneTitleMusic)
    dw lo16(CutsceneTitleWavesOn)
    dw lo16(CutsceneTitleLogo)
    dw lo16(CutsceneTitleRest)
    dw lo16(CutsceneTitleTextJp)
    dw lo16(CutsceneTitleFadeLogo)
    dw lo16(CutsceneTitleTextsOff)
    dw lo16(CutsceneTitleWavesOff)
    dw lo16(CutsceneTitleScrollOn)
    dw lo16(CutsceneTitleLastWait)
    dw lo16(CutsceneTitleEnd)
else
    dw lo16(CutsceneTitleClouds)
    dw lo16(CutsceneTitleMusic)
    dw lo16(CutsceneTitleWavesOn)
    dw lo16(CutsceneTitleLogo)
    dw lo16(CutsceneTitleRest)
    dw lo16(CutsceneTitleTexts)
    dw lo16(CutsceneTitleFadeLogo)
    dw lo16(CutsceneTitleTextsOff)
    dw lo16(CutsceneTitleWavesOff)
    dw lo16(CutsceneTitleScrollOn)
    dw lo16(CutsceneTitleLastWait)
    dw lo16(CutsceneTitleEnd)
endif

; The jump table of CutsceneNoticeLoop.
if !JP == 0
    %cut_at($F05131, $F05131)
CutsceneNoticeStepTable:
    dw lo16(CutsceneNoticeStart)
    dw lo16(CutsceneNoticeWait)
endif

; The jump table of CutsceneFadeOutTask.
    %cut_at($F055A4, $F05558)
CutsceneFadeOutStateTable:
    dw lo16(CutsceneFadeOutStart)
    dw lo16(CutsceneFadeOutStep)

; The jump table of CutsceneMarchLoop.
    %cut_at($F058AD, $F05861)
CutsceneMarchStepTable:
    dw lo16(CutsceneMarchStart)
    dw lo16(CutsceneMarchCredits)
    dw lo16(CutsceneMarchWait)
    dw lo16(CutsceneMarchEnd)

; The jump table of CutsceneShrinkLoop.
    %cut_at($F06A3C, $F069C8)
CutsceneShrinkStepTable:
    dw lo16(CutsceneShrinkStart)
    dw lo16(CutsceneShrinkGlow)
    dw lo16(CutsceneShrinkFaster)
    dw lo16(CutsceneShrinkFastest)
    dw lo16(CutsceneShrinkLastWait)
    dw lo16(CutsceneShrinkEnd)
