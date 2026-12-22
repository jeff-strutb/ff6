; The ending's later scenes: each one sets up its ground, colours, sprites and credits, then waits out
; its time.

; @routine C3:C9CD EndingSceneDesignersOpen
; WHAT IT DOES: Sets up the scene in which the sound programmer and the graphic designers are named.
; HOW: Builds the ground and its tables, sets the camera, starts six swaying sprites, a large one that
; bobs and one that stands, the credits, the camera's recorded moves and the backdrop's slow slide, and
; leaves the next state to wait $4B0 frames.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3C9CD, $C3D945)
EndingSceneDesignersOpen:
    jsl EndingGroundSceneRegisters
    jsr.w EndingAddToLayer1
    jsr.w EndingGroundDesigners
    jsr.w EndingBackdropOpen
    jsr.w EndingHazeTable
    jsr.w EndingHazeLayersTable
    jsr.w EndingSceneColours
    ldy.w #$0028
    sty.b menu_layer2_down
    ldy.w #$FF6D
    sty.b ending_ground_angle
    ldy.w #$034C
    sty.b ending_ground_step
    ldy.w #$FD00
    sty.b ending_ground_distance
if !JP
    jsr.w EndingGroundTables
else
    jsr.w EndingGroundTables
endif
if !JP
    jsr.w EndingMatrixFirstLine
endif
    jsr.w EndingSwayersSecondSet
    lda.b #$02
    ldy.w #lo16(EndingBobberTask)
    jsr.w MenuTaskStart
    rep #$20
    lda.w #ver($8BB1,$8BA1)
    sta.l menu_task_animation,x
    sep #$20
    lda.b #$C2
    sta.l menu_task_animation_bank,x
    lda.b #$78
    sta.l menu_task_across,x
    lda.b #$58
    sta.l menu_task_down,x
    jsr.w EndingFigureStart
    rep #$20
    lda.w #ver($8BEC,$8BDC)
    sta.l menu_task_animation,x
    sep #$20
    lda.b #$C2
    sta.l menu_task_animation_bank,x
    lda.b #$80
    sta.l menu_task_across,x
    lda.b #$80
    sta.l menu_task_down,x
    jsr.w EndingGroundColours
    jsr.w EndingTextsDesigners
    ldy.b zero_word
    sty.b ending_scene_frame
    lda.b #$02
    ldy.w #lo16(EndingCreditsDesigners)
    jsr.w MenuTaskStart
    ldy.w #ver($8B36,$8B26)
    lda.b #$C2
    jsr.w EndingMovesStart
    lda.b #$03
    ldy.w #lo16(EndingBackdropSlideBack)
    jsr.w MenuTaskStart
    jsr.w EndingCameraStart
    inc.b menu_step
    ldy.w #$04B0
    sty.b menu_wait_frames
    jmp.w EndingLightenStart

; @routine C3:CA71 EndingBackdropOpen
; WHAT IT DOES: Brings in what the scenes with a backdrop above the ground share: the camera at rest, the
; backdrop, the split of the screen and the colours.
; HOW: Four routines, then the backdrop's sixteen colours into the first row at $3049.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3CA71, $C3D9EC)
EndingBackdropOpen:
    jsr.w EndingCameraReset
    jsr.w EndingSendBackdrop
    jsr.w EndingSplitTable
    jsr.w EndingCreditColoursBlack
    jmp.w .L1
.L1:
    lda.b #$C2
    ldy.w #$3049
    ldx.w #ver($953C,$9534)
    jsr.w MenuPaletteCopy
    rts

; @routine C3:CA8C EndingSceneDesignersEnd
; WHAT IT DOES: Once the designers' scene has had its time, lets a sprite fly a great arc over it and goes on
; to the scene's end.
; HOW: Does nothing until $20 is 0; then the state is 3, which waits for $708 frames more.
; WAITS: no; the wait is counted by the vertical blank.
; Entry: nothing. Exit: nothing.
    %at($C3CA8C, $C3DA07)
EndingSceneDesignersEnd:
    ldy.b menu_wait_frames
    bne .L1
    lda.b #$03
    sta.b menu_step
    ldy.w #$0708
    sty.b menu_wait_frames
    lda.b #$01
    ldy.w #lo16(EndingArcTask)
    jsr.w MenuTaskStart
.L1:
    rts

; @routine C3:CABE EndingWaitThenOver
; WHAT IT DOES: Ends the ending's loop once the time at $20 has run out.
; HOW: State $FF makes the loop return.
; WAITS: no; the wait is counted by the vertical blank.
; Entry: nothing. Exit: nothing.
    %at($C3CABE, $C3DA39)
EndingWaitThenOver:
    ldy.b menu_wait_frames
    bne .L1
    lda.b #$FF
    sta.b menu_step
.L1:
    rts

; @routine C3:CD17 EndingSceneEngineersOpen
; WHAT IT DOES: Sets up the scene in which the sound and system engineers are named.
; HOW: As the designers' scene, with another way to look, the third set of six swaying sprites, one large
; sprite that sways up and down about line $58, and the backdrop sliding the other way.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3CD17, $C3DC92)
EndingSceneEngineersOpen:
    jsl EndingGroundSceneRegisters
    jsr.w EndingAddToLayer1
    jsl EndingGroundSea
    jsr.w EndingBackdropOpen
    jsr.w EndingHazeTable
    jsr.w EndingHazeLayersTable
    jsr.w EndingSceneColours
    ldy.w #$0028
    sty.b menu_layer2_down
    ldy.w #$FFCD
    sty.b ending_ground_angle
    ldy.w #$030B
    sty.b ending_ground_step
    ldy.w #$F000
    sty.b ending_ground_distance
    jsr.w EndingGroundTables
if !JP == 0
    jsr.w EndingGroundColours
else
    jsr.w EndingMatrixFirstLine
endif
if !JP == 0
    jsr.w EndingSwayersThirdSet
else
    jsr.w EndingGroundColours
endif
if !JP == 0
    jsr.w EndingFloaterStart
else
    jsr.w EndingSwayersThirdSet
    jsr.w EndingFloaterStart
endif
    rep #$20
    lda.w #ver($8C25,$8C15)
    sta.l menu_task_animation,x
    sep #$20
    lda.b #$C2
    sta.l menu_task_animation_bank,x
    lda.b #$78
    sta.l menu_task_across,x
    lda.b #$58
    sta.l menu_task_bar_step,x
    ldy.w #ver($8B39,$8B29)
    lda.b #$C2
    jsr.w EndingMovesStart
    jsr.w EndingTextsEngineers
    ldy.b zero_word
    sty.b ending_scene_frame
    lda.b #$02
    ldy.w #lo16(EndingCreditsEngineers)
    jsr.w MenuTaskStart
    lda.b #$03
    ldy.w #lo16(EndingBackdropSlideOn)
    jsr.w MenuTaskStart
    jsr.w EndingCameraStart
    inc.b menu_step
    ldy.w #$04B0
    sty.b menu_wait_frames
    jmp.w EndingLightenStart

; @routine C3:CDA0 EndingSceneEngineersEnd
; WHAT IT DOES: Once the engineers' scene has had its time, sends four flying sprites through it and goes on
; to the scene's end.
; HOW: Does nothing until $20 is 0; then the state is 3, which waits for $708 frames more, and four tasks
; start, each from its own place.
; WAITS: no; the wait is counted by the vertical blank.
; Entry: nothing. Exit: nothing.
    %at($C3CDA0, $C3DD1E)
EndingSceneEngineersEnd:
    ldy.b menu_wait_frames
    bne .L1
    lda.b #$03
    sta.b menu_step
    ldy.w #$0708
    sty.b menu_wait_frames
    jsr.w EndingFlyerStart
    lda.b #$00
    sta.l menu_task_across,x
    lda.b #$50
    sta.l menu_task_down,x
    jsr.w EndingFlyerStart
    lda.b #$18
    sta.l menu_task_across,x
    lda.b #$40
    sta.l menu_task_down,x
    jsr.w EndingFlyerStart
    lda.b #$40
    sta.l menu_task_across,x
    lda.b #$68
    sta.l menu_task_down,x
    jsr.w EndingFlyerStart
    lda.b #$10
    sta.l menu_task_across,x
    lda.b #$48
    sta.l menu_task_down,x
.L1:
    rts

; @routine C3:CEA6 EndingSceneThanksOpen
; WHAT IT DOES: Sets up the scene with the test coordinators and the special thanks.
; HOW: The ground alone, seen from a height of $1800, with the credits and the camera's recorded moves;
; then state 3 waits for $E10 frames.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3CEA6, $C3DE24)
EndingSceneThanksOpen:
    jsl EndingGroundSceneRegisters
    jsr.w EndingAddToLayer1
    jsl EndingGroundSea
    jsr.w EndingCameraReset
    jsl EndingGroundWholeChannels
    ldy.w #$1800
    sty.b ending_ground_distance
    jsr.w EndingGroundTables
if !JP == 0
    jsr.w EndingCreditColoursBlack
else
    jsr.w EndingMatrixFirstLine
endif
if !JP == 0
    jsr.w EndingGroundColours
else
    jsr.w EndingCreditColoursBlack
    jsr.w EndingGroundColours
endif
if !JP == 0
    ldy.w #$8AFA
else
    ldy.w #$8AEA
endif
    lda.b #$C2
    jsr.w EndingMovesStart
    jsr.w EndingTextsThanks
    ldy.b zero_word
    sty.b ending_scene_frame
    lda.b #$02
    ldy.w #lo16(EndingCreditsThanks)
    jsr.w MenuTaskStart
    jsr.w EndingCameraStart
    lda.b #$03
    sta.b menu_step
    ldy.w #$0E10
    sty.b menu_wait_frames
    jmp.w EndingLightenStart

; @routine C3:CEEC EndingSceneLastNamesOpen
; WHAT IT DOES: Sets up the scene with the last names of the credits.
; HOW: The ground and the backdrop, a low camera that creeps forward, two pairs of swaying sprites, the
; nearer ones further apart, and one more at the left; then state 3 waits for $8AC frames.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3CEEC, $C3DE6D)
EndingSceneLastNamesOpen:
    jsl EndingGroundSceneRegisters
    jsl EndingGroundSea
    jsr.w EndingSendExtraSprites
    jsr.w EndingBackdropOpen
    jsr.w EndingHazeTable
    jsr.w EndingHazeLayersTable
    ldy.w #$0100
    sty.b ending_ground_distance
    ldy.w #$02DC
    sty.b ending_ground_step
    jsr.w EndingGroundTables
if !JP
    jsr.w EndingMatrixFirstLine
endif
    ldy.w #$0010
    sty.b menu_layer2_down
    jsr.w EndingCreditColoursBlack
    jsr.w EndingSceneColours
    jsr.w EndingGroundColours
    jsr.w EndingTextsLastNames
    ldy.b zero_word
    sty.b ending_scene_frame
    lda.b #$02
    ldy.w #lo16(EndingCreditsLastNames)
    jsr.w MenuTaskStart
    lda.b #$00
    ldy.w #lo16(EndingCreepForward)
    jsr.w MenuTaskStart
    jsr.w EndingPairLeftStart
    lda.b #$14
    sta.l menu_task_bar_step,x
    lda.b #$44
    sta.l menu_task_across,x
    jsr.w EndingPairRightStart
    lda.b #$14
    sta.l menu_task_bar_step,x
    lda.b #$AC
    sta.l menu_task_across,x
    jsr.w EndingPairLeftStart
    lda.b #$E8
    sta.l menu_task_bar_step,x
    lda.b #$60
    sta.l menu_task_across,x
    jsr.w EndingPairRightStart
    lda.b #$E8
    sta.l menu_task_bar_step,x
    lda.b #$90
    sta.l menu_task_across,x
    jsr.w EndingFloaterStart
    rep #$20
    lda.w #ver($8C60,$8C50)
    sta.l menu_task_animation,x
    sep #$20
    lda.b #$C2
    sta.l menu_task_animation_bank,x
    lda.b #$48
    sta.l menu_task_across,x
    lda.b #$F8
    sta.l menu_task_bar_step,x
    lda.b #$03
    sta.b menu_step
    ldy.w #$08AC
    sty.b menu_wait_frames
    jmp.w EndingLightenStart

; @routine C3:D02F EndingSceneRecedeOpen
; WHAT IT DOES: Sets up the scene in which the ground, at first seen from quite near, draws away.
; HOW: The picture outside the ground's map is left empty (bit 7 of M7SEL). The turning tables are not used:
; both sizes in the matrix start at 1 of 256, and a task lets them grow. Another task flickers two tiles.
; The next state waits $96 frames.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3D02F, $C3DFB3)
EndingSceneRecedeOpen:
    jsl EndingGroundSceneRegisters
    jsr.w EndingAddToLayer1
    lda.b #$80
    sta.w M7SEL
    jsr.w EndingGroundRecede
    jsr.w EndingCameraReset
    jsl EndingGroundAndSpritesOnly
    lda.b #$C2
    ldy.w #$31C9
    ldx.w #ver($9754,$974C)
    jsr.w MenuPaletteCopy
    lda.b #$C2
    ldy.w #$31E9
    ldx.w #ver($974C,$9744)
    jsr.w MenuPaletteCopy
    jsr.w EndingGroundColours
    jsr.w EndingColoursAlike
    ldy.w #$0001
    sty.b ground_matrix_a
    sty.b ground_matrix_d
    ldy.w #$0008
    sty.b ending_ground_centre_x
    ldy.w #$0018
    sty.b ending_ground_centre_y
    ldy.w #$FFD8
    sty.b menu_layer1_across
    ldy.w #$FFD0
    sty.b menu_layer1_down
    lda.b #$00
    ldy.w #lo16(EndingDrawAwayTask)
    jsr.w MenuTaskStart
    inc.b menu_step
    ldy.w #$0096
    sty.b menu_wait_frames
    lda.b #$00
    ldy.w #lo16(EndingFlickerPairTask)
    jsr.w MenuTaskStart
    jmp.w EndingLightenStart

; @routine C3:D096 EndingSceneRecedeEnd
; WHAT IT DOES: Once the receding scene has had its time, starts its colours fading and goes on to the fade
; of the whole picture.
; HOW: Does nothing until $20 is 0; then the state is 0, which waits for $78 frames more, and the two
; colour fades are started.
; WAITS: no; the wait is counted by the vertical blank.
; Entry: nothing. Exit: nothing.
    %at($C3D096, $C3E01A)
EndingSceneRecedeEnd:
    ldy.b menu_wait_frames
    bne .L1
    stz.b menu_step
    ldy.w #$0078
    sty.b menu_wait_frames
    jsr.w EndingSceneToBlackHalf
    jsr.w EndingOwnNameFadeOut
.L1:
    rts
