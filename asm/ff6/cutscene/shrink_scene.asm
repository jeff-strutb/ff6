; The scene of one mode 7 picture that shrinks away, first slowly, then fast, while a glow comes over it.

; @routine F0:69E1 CutsceneShrinkSetUp
; WHAT IT DOES: Prepares the scene with the shrinking picture.
; HOW: Registers, the picture mode, the program's variables, empty video memory, empty task list, then the
; picture.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %cut_at($F069E1, $F0696D)
CutsceneShrinkSetUp:
    jsr.w CutsceneScreenSetup
    jsr.w CutsceneShrinkPicture
    jsr.w CutsceneVariablesClear
    jsr.w CutsceneVideoClear
    jsr.w CutsceneTasksClear
    jsr.w CutsceneShrinkLoad
    rts

; @routine F0:69F4 CutsceneShrinkPicture
; WHAT IT DOES: Sets the picture registers for the scene.
; HOW: Mode 7, with nothing shown outside the picture's own area.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %cut_at($F069F4, $F06980)
CutsceneShrinkPicture:
    phb
    lda.b #$00
    pha
    plb
    lda.b #$03
    sta.w OBSEL
    ldx.b zero_word
    stx.w OAMADDL
    lda.b #$07
    sta.w BGMODE
    tdc
    lda.b #$80
    sta.w M7SEL
    plb
    rts

; @routine F0:6A48 CutsceneShrinkStart
; WHAT IT DOES: First step: the picture's colours come up out of the dark and it starts to shrink.
; HOW: Two rows of colours go black and are faded in, a shade every three frames; a task does the
; shrinking. 16 frames.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %cut_at($F06A48, $F069D4)
CutsceneShrinkStart:
    jsr.w CutsceneShrinkVariables
    ldx.w #$3100
    ldy.w #ver($7465,$73F1)
    jsr.w CutscenePaletteCopy
    ldx.w #$3000
    ldy.w #ver($7465,$73F1)
    jsr.w CutscenePaletteCopy
    ldx.w #$3100
    ldy.w #ver($6CD2,$6C5E)
    lda.b #$02
    jsr.w CutsceneFadeStart
    ldx.w #$3000
    ldy.w #ver($6CD2,$6C5E)
    lda.b #$02
    jsr.w CutsceneFadeStart
    lda.b #$00
    ldy.w #lo16(CutsceneShrinkTask)
    jsr.w CutsceneTaskStart
    inc.b cutscene_step
    lda.b #$0F
    sta.b cutscene_brightness
    ldy.w #$0010
    sty.b cutscene_countdown
    rts

; @routine F0:6A87 CutsceneShrinkGlow
; WHAT IT DOES: Second step: starts the glow and gives it ten seconds.
; HOW: 600 frames. The scale goes to the picture chip each frame, waiting or not.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %cut_at($F06A87, $F06A13)
CutsceneShrinkGlow:
    ldy.b cutscene_countdown
    bne .L1
    inc.b cutscene_step
    ldy.w #$0258
    sty.b cutscene_countdown
    lda.b #$00
    ldy.w #lo16(CutsceneGlowTask)
    jsr.w CutsceneTaskStart
.L1:
    jsr.w CutsceneShrinkShow
    rts

; @routine F0:6A9E CutsceneShrinkFaster
; WHAT IT DOES: Third step: once the ten seconds are over, a second at twice the speed.
; HOW: 60 frames; the task that shrinks the picture goes by the step's number.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %cut_at($F06A9E, $F06A2A)
CutsceneShrinkFaster:
    ldy.b cutscene_countdown
    bne .L1
    inc.b cutscene_step
    ldy.w #$003C
    sty.b cutscene_countdown
.L1:
    jsr.w CutsceneShrinkShow
    rts

; @routine F0:6AAD CutsceneShrinkFastest
; WHAT IT DOES: Fourth step: once the second is over, twice as fast again, for one frame.
; HOW: As the step before.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %cut_at($F06AAD, $F06A39)
CutsceneShrinkFastest:
    ldy.b cutscene_countdown
    bne .L1
    inc.b cutscene_step
    ldy.w #$0001
    sty.b cutscene_countdown
.L1:
    jsr.w CutsceneShrinkShow
    rts

; @routine F0:6ABC CutsceneShrinkLastWait
; WHAT IT DOES: Fifth step: waits for the countdown.
; HOW: Goes to the last step when it is 0.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %cut_at($F06ABC, $F06A48)
CutsceneShrinkLastWait:
    ldy.b cutscene_countdown
    bne .L1
    inc.b cutscene_step
.L1:
    jsr.w CutsceneShrinkShow
    rts

; @routine F0:6AC6 CutsceneShrinkEnd
; WHAT IT DOES: Last step: ends the scene.
; HOW: $FF as the step ends the loop; $0200 becomes 0.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %cut_at($F06AC6, $F06A52)
CutsceneShrinkEnd:
    lda.b #$FF
    sta.b cutscene_step
    tdc
    sta.w menu_request
    rts

; @routine F0:6ACF CutsceneShrinkShow
; WHAT IT DOES: Gives the picture chip the picture's centre and scale.
; HOW: Six words from $3F and $44, each as two bytes to one register.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %cut_at($F06ACF, $F06A5B)
CutsceneShrinkShow:
    lda.b mode7_centre_x
    sta.l M7X
    lda.b mode7_centre_x+1
    sta.l M7X
    lda.b mode7_centre_y
    sta.l M7Y
    lda.b mode7_centre_y+1
    sta.l M7Y
    lda.b mode7_scale_x
    sta.l M7A
    lda.b mode7_scale_x+1
    sta.l M7A
    lda.b mode7_matrix_b
    sta.l M7B
    lda.b mode7_matrix_b+1
    sta.l M7B
    lda.b mode7_matrix_c
    sta.l M7C
    lda.b mode7_matrix_c+1
    sta.l M7C
    lda.b mode7_scale_y
    sta.l M7D
    lda.b mode7_scale_y+1
    sta.l M7D
    rts

; @routine F0:6B18 CutsceneGlowTask
; WHAT IT DOES: The task that lets a coloured glow come over the picture.
; HOW: Jumps by its state.
; WAITS: no.
; Entry: twice the task's state. Exit: true: it never ends by itself.
    %cut_at($F06B18, $F06AA4)
CutsceneGlowTask:
    tax
    jmp.w (CutsceneGlowStateTable,x)

; @routine F0:6B20 CutsceneGlowStart
; WHAT IT DOES: First frame of the glow: colour mathematics on, and the first strength of each colour.
; HOW: Half of the sum of the screen and the fixed colour. The three strengths are kept as the fixed colour
; register wants them, with the bit that names the colour: blue 8, red 0, green 2. Goes to the next
; state and runs on into it.
; WAITS: no.
; Entry: the task in $1D. Exit: true, to go on.
    %cut_at($F06B20, $F06AAC)
CutsceneGlowStart:
    ldx.b cutscene_task_now
    inc.w cutscene_task_state,x
    lda.b #$80
    sta.l CGWSEL
    lda.b #$57
    sta.l CGADSUB
    lda.b #$17
    sta.l TM
    lda.b #$17
    sta.l TS
    lda.b #$88
    sta.w cutscene_task_x+1,x
    lda.b #$20
    sta.w cutscene_task_x+2,x
    lda.b #$42
    sta.w cutscene_task_y+1,x
    lda.b #$20
    sta.w cutscene_task_wait,x

; @routine F0:6B51 CutsceneGlowStep
; WHAT IT DOES: Makes the glow a shade stronger every 32 frames.
; HOW: Blue up to 22. The limits of red and green, $8F and $91, have the bit of blue in them, so they never
; stop those two; the scene is over before they would run out of their range.
; WAITS: no.
; Entry: the task in $1D. Exit: true, to go on.
    %cut_at($F06B51, $F06ADD)
CutsceneGlowStep:
    ldx.b cutscene_task_now
    lda.w cutscene_task_wait,x
    bne .L4
    lda.w cutscene_task_x+1,x
    cmp.b #$97
    bcs .L1
    sta.l COLDATA
    inc.w cutscene_task_x+1,x
.L1:
    lda.w cutscene_task_x+2,x
    cmp.b #$8F
    bcs .L2
    sta.l COLDATA
    inc.w cutscene_task_x+2,x
.L2:
    lda.w cutscene_task_y+1,x
    cmp.b #$91
    bcs .L3
    sta.l COLDATA
    inc.w cutscene_task_y+1,x
.L3:
    lda.b #$20
    sta.w cutscene_task_wait,x
.L4:
    dec.w cutscene_task_wait,x
    sec
    rts

; @routine F0:6B8C CutsceneShrinkTask
; WHAT IT DOES: The task that shrinks the picture and lets it drift.
; HOW: The scale every frame by the scene's step; the scroll down goes on a line every eighth frame.
; WAITS: no.
; Entry: nothing. Exit: true: it never ends by itself.
    %cut_at($F06B8C, $F06B18)
CutsceneShrinkTask:
    jsr.w CutsceneShrinkStep
    lda.b cutscene_frame_count
    and.b #$07
    bne .L1
    rep #$20
    inc.b cutscene_layer1_scroll_y
    sep #$20
.L1:
    sec
    rts

; @routine F0:6B9D CutsceneShrinkStep
; WHAT IT DOES: Makes the picture smaller by one step of the scale.
; HOW: Every other frame at first, every frame in the scene's step 3, two at once in step 4. Across and
; down get the same.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %cut_at($F06B9D, $F06B29)
CutsceneShrinkStep:
    lda.b cutscene_step
    cmp.b #$03
    beq .L1
    cmp.b #$04
    beq .L3
    lda.b cutscene_frame_count
    and.b #$01
    bne .L2
.L1:
    rep #$20
    inc.b mode7_scale_x
    inc.b mode7_scale_y
    sep #$20
.L2:
    rts
.L3:
    rep #$20
    inc.b mode7_scale_x
    inc.b mode7_scale_x
    inc.b mode7_scale_y
    inc.b mode7_scale_y
    sep #$20
    rts

; @routine F0:6BC3 CutsceneShrinkVariables
; WHAT IT DOES: Sets the picture's starting place and scale.
; HOW: Centre at 64 across and 32 down, scrolled 96 dots left and 64 up, scale 1 in both directions and no
; slant.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %cut_at($F06BC3, $F06B4F)
CutsceneShrinkVariables:
    ldy.w #$0040
    sty.b mode7_centre_x
    ldy.w #$0020
    sty.b mode7_centre_y
    ldy.w #$FFA0
    sty.b cutscene_layer1_scroll_x
    ldy.w #$FFC0
    sty.b cutscene_layer1_scroll_y
    tdc
    tay
    sty.b mode7_matrix_b
    sty.b mode7_matrix_c
    ldy.w #$0001
    sty.b mode7_scale_x
    sty.b mode7_scale_y
    rts

; The jump table of CutsceneGlowTask.
    %cut_at($F06B1C, $F06AA8)
CutsceneGlowStateTable:
    dw lo16(CutsceneGlowStart)
    dw lo16(CutsceneGlowStep)
