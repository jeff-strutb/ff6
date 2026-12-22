; The ending's scenes that fly over a landscape laid flat.

; @routine C3:C5E1 EndingSceneTwoBands
; WHAT IT DOES: Step 5: sets up the scene whose picture has two bands that move by themselves.
; HOW: Sets the video registers, the pictures and the table channels up. The second band's
; place and middle, eight words at $7E:B68D, go to the screen by a table channel and are moved by the
; task EndingBandsTask. Tasks for the credits and for a flicker are started as well. 540 frames.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3C5E1, $C3D550)
EndingSceneTwoBands:
    jsr.w EndingOtherLetterColours
    jsl EndingGroundSceneRegisters
    jsr.w EndingGroundProducer
    jsr.w EndingCameraReset
    jsl EndingGroundHorizonChannels
    ldy.w #$0010
    sty.b menu_list_place_kept
    rep #$20
    lda.w #$FFF1
    sta.l menu_unpacked
    lda.w #$002E
    sta.l menu_unpacked+2
    lda.w #$0071
    sta.l menu_unpacked+8
    lda.w #$008D
    sta.l menu_unpacked+10
    sep #$20
    ldy.w #$005E
    sty.b ending_ground_step
    ldy.w #$2F00
    sty.b ending_ground_distance
    ldy.w #$0100
    sty.b ending_ground_centre_x
    ldy.w #$0311
    sty.b ending_ground_centre_y
    ldy.w #$0080
    sty.b menu_layer1_across
    ldy.w #$0291
    sty.b menu_layer1_down
    jsr.w EndingGroundTables
if !JP
    jsr.w EndingMatrixFirstLine
endif
    ldy.b zero_word
    sty.b ending_scene_frame
    jsr.w EndingTextsProducer
    lda.b #$02
    ldy.w #lo16(EndingCreditsProducer)
    jsr.w MenuTaskStart
    lda.b #$02
    ldy.w #lo16(EndingBandsTask)
    jsr.w MenuTaskStart
    lda.b #$00
    ldy.w #lo16(EndingFlickerTask)
    jsr.w MenuTaskStart
    jsr.w EndingCreditColoursBlack
    jsr.w EndingGroundColours
    jsr.w EndingColoursAlike
    lda.b #$03
    sta.b menu_step
    ldy.w #$021C
    sty.b menu_wait_frames
    jmp.w EndingLightenStart

; @routine C3:C681 EndingBandsTask
; WHAT IT DOES: Task: moves the two bands of the scene of step 5.
; HOW: Jump table of three states. The scene's setting up starts it; it is in the ending's
; table of steps too, as step 6, which no scene asks for.
; WAITS: no.
; Entry: A is twice the state. Exit: true: the task goes on.
    %at($C3C681, $C3D5F3)
EndingBandsTask:
    tax
    jmp.w (EndingBandsStateTable,x)

; @routine C3:C68B EndingBandsBegin
; WHAT IT DOES: First state of the bands: moves on to the next one and does it.
; HOW: Sets a count of 590 frames in the slot, which nothing here looks at.
; WAITS: no.
; Entry: the task at $2D. Exit: true: the task goes on.
    %at($C3C68B, $C3D5FD)
EndingBandsBegin:
    ldx.b menu_task_slot
    inc.w menu_task_state,x
    rep #$20
    lda.w #$024E
    sta.w menu_task_counter,x
    sep #$20

; @routine C3:C69A EndingBandsGrow
; WHAT IT DOES: Second state of the bands: changes the size of the first band's picture and moves the
; second band.
; HOW: Every other frame the value at $8E goes up by one. It is the first word of the turning table at
; $0600; the first words of the two tables after it are 0, so that nothing turns there.
; WAITS: no.
; Entry: nothing. Exit: true: the task goes on.
    %at($C3C69A, $C3D60C)
EndingBandsGrow:
    ldx.b menu_task_slot
    lda.b menu_blank_count
    and.b #$01
    bne .L1
    rep #$20
    inc.b menu_list_place_kept
.L1:
    rep #$20
    lda.b menu_list_place_kept
    sta.w ending_ground_cosine_first
    stz.w ending_ground_cosines+448
    stz.w the_end_star_colours+4
    jsr.w EndingBandMoveOn
    sep #$20
    sec
    rts

; @routine C3:C6BA EndingBandsMove
; WHAT IT DOES: Third state of the bands: only moves the second one.
; HOW: Nothing in the first two states leads here.
; WAITS: no.
; Entry: nothing. Exit: true: the task goes on.
    %at($C3C6BA, $C3D62C)
EndingBandsMove:
    jsr.w EndingBandMoveOn
    sec
    rts

; @routine C3:C6BF EndingBandMoveOn
; WHAT IT DOES: Moves the second band a dot sideways, and the middle of its turning with it.
; HOW: Writes the words that the table channels read: place across and down at $7E:B691, middle
; across and down at $7E:B699. As part of a task it runs with data bank $7E.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3C6BF, $C3D631)
EndingBandMoveOn:
    rep #$20
    dec.b menu_layer1_across
    dec.b ending_ground_centre_x
    lda.b menu_layer1_across
    sta.w menu_unpacked+4
    lda.b menu_layer1_down
    sta.w menu_unpacked+6
    lda.b ending_ground_centre_x
    sta.w menu_unpacked+12
    lda.b ending_ground_centre_y
    sta.w menu_unpacked+14
    sep #$20
    rts

; @routine C3:C794 EndingSceneCredits
; WHAT IT DOES: Step 9: sets up the long flight with credits. Most numbers of the ending's
; table without a scene of their own lead here too.
; HOW: Sets the video registers, the pictures, the table channels and the palettes up; starts the
; tasks that steer by a list and that show the credits, and goes on to the next step. 960 frames.
; WAITS: no.
; Entry: the step at $26. Exit: nothing.
    %at($C3C794, $C3D706)
EndingSceneCredits:
    jsr.w EndingOtherLetterColours
    jsl EndingGroundSceneRegisters
    jsr.w EndingGroundDirector
    jsr.w EndingCameraReset
    jsl EndingGroundWholeChannels
    jsr.w EndingSceneColours
    jsr.w EndingCreditColoursBlack
    jsr.w EndingGroundColours
    ldy.w #ver($8A70,$8A60)
    lda.b #$C2
    jsr.w EndingMovesStart
    jsr.w EndingTextsDirector
    ldy.b zero_word
    sty.b ending_scene_frame
    lda.b #$02
    ldy.w #lo16(EndingCreditsDirector)
    jsr.w MenuTaskStart
    jsr.w EndingCameraStart
    inc.b menu_step
    ldy.w #$03C0
    sty.b menu_wait_frames
    jmp.w EndingLightenStart

; @routine C3:C7D2 EndingStepCreditsPiece
; WHAT IT DOES: Step 10: after the first part of the flight, lets a thing of two pieces cross the
; picture.
; HOW: Waits for the count at $20, starts the pieces and goes on for 2160 frames more.
; WAITS: no; it is run once a frame.
; Entry: nothing. Exit: nothing.
    %at($C3C7D2, $C3D744)
EndingStepCreditsPiece:
    ldy.b menu_wait_frames
    bne .L1
    inc.b menu_step
    ldy.w #$0870
    sty.b menu_wait_frames
    jsr.w EndingCrossingStart
.L1:
    rts

; @routine C3:C7E1 EndingStepCreditsLast
; WHAT IT DOES: Step 11: at the end of the flight changes a palette for the last 120 frames.
; HOW: Waits for the count at $20, then starts a fade of the sixteen colours at $7E:30A9, a step
; every two frames.
; WAITS: no; it is run once a frame.
; Entry: nothing. Exit: nothing.
    %at($C3C7E1, $C3D753)
EndingStepCreditsLast:
    ldy.b menu_wait_frames
    bne .L1
    lda.b #$03
    sta.b menu_step
    ldy.w #$0078
    sty.b menu_wait_frames
    lda.b #$C3
    sta.b menu_scratch_bank_2
    lda.b #$02
    ldy.w #$30A9
    sty.b menu_scratch_address_1
    ldx.w #ver($10D4,$113F)
    stx.b menu_scratch_address_2
    jsr.w MenuPaletteFadeStart
.L1:
    rts

; @routine C3:C802 EndingCrossingStart
; WHAT IT DOES: Starts the two pieces that cross the picture together from its right edge.
; HOW: Two tasks in groups 1 and 3, sixteen lines apart, with the same speed.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3C802, $C3D774)
EndingCrossingStart:
    jsr.w EndingMoverStart
    rep #$20
    lda.w #ver($8CDC,$8CCC)
    jsr.w EndingCrossingSet
    sep #$20
    lda.b #$C2
    sta.l menu_task_animation_bank,x
    lda.b #$F8
    sta.l menu_task_across,x
    lda.b #$A0
    sta.l menu_task_down,x
    lda.b #$03
    ldy.w #lo16(EndingDriftTimedTask)
    jsr.w MenuTaskStart
    rep #$20
    lda.w #ver($8CF0,$8CE0)
    jsr.w EndingCrossingSet
    sep #$20
    lda.b #$C2
    sta.l menu_task_animation_bank,x
    lda.b #$F8
    sta.l menu_task_across,x
    lda.b #$B0
    sta.l menu_task_down,x
    rts

; @routine C3:C846 EndingMoverStart
; WHAT IT DOES: Starts a task that moves a sprite for a number of frames.
; HOW: Task routine C3:DE84, in group 1. The caller sets the slot.
; WAITS: no.
; Entry: nothing. Exit: X is the task's slot.
    %at($C3C846, $C3D7B8)
EndingMoverStart:
    lda.b #$01
    ldy.w #lo16(EndingDriftTimedTask)
    jsr.w MenuTaskStart
    rts

; @routine C3:C84F EndingCrossingSet
; WHAT IT DOES: Sets the pictures, the speed and the time of a piece that crosses the picture.
; HOW: A quarter of a dot to the left and an eighth up each frame, for 1024 frames.
; WAITS: no.
; Entry: A is the list of pictures, X the task's slot. Exit: nothing.
    %at($C3C84F, $C3D7C1)
EndingCrossingSet:
    sta.l menu_task_animation,x
    lda.w #$FFC0
    sta.l menu_task_speed_across,x
    lda.w #$FFE0
    sta.l menu_task_speed_down,x
    lda.w #$0400
    sta.l menu_task_counter,x
    rts

; @routine C3:C869 EndingFlightFourSeconds
; WHAT IT DOES: Step 2: sets up a flight of 240 frames.
; HOW: The common setting up, then a list for the steering; goes on to step 3.
; WAITS: no.
; Entry: the step at $26. Exit: nothing.
    %at($C3C869, $C3D7DB)
EndingFlightFourSeconds:
    jsr.w EndingShortSetup
    ldy.w #$00F0
    sty.b menu_wait_frames
    ldy.w #ver($8B3C,$8B2C)
    lda.b #$C2
    jsr.w EndingMovesStart
    inc.b menu_step
    jmp.w EndingLightenStart

; @routine C3:C87E EndingShortSetup
; WHAT IT DOES: What the two short flights set up alike.
; HOW: Video registers, pictures, table channels, palettes, the depth, and the task that steers by
; the held buttons.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3C87E, $C3D7F0)
EndingShortSetup:
    jsl EndingGroundSceneRegisters
    jsr.w EndingGroundDirector
    jsr.w EndingCameraReset
    jsl EndingGroundWholeChannels
    jsr.w EndingSceneColours
    jsr.w EndingCreditColoursBlack
    ldy.w #$0200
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
    jsr.w EndingCameraStart
else
    jsr.w EndingGroundColours
    jsr.w EndingCameraStart
endif
    rts

; @routine C3:C8AD EndingFlightTwoSeconds
; WHAT IT DOES: Step 4: sets up a flight of 120 frames.
; HOW: The common setting up with another depth, reckoned anew, and a list for the steering;
; goes on to step 3.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3C8AD, $C3D822)
EndingFlightTwoSeconds:
    jsr.w EndingShortSetup
    ldy.w #$8000
    sty.b ending_ground_step
    ldy.w #$8000
    sty.b ending_ground_distance
    jsr.w EndingGroundTables
if !JP
    jsr.w EndingMatrixFirstLine
endif
    ldy.w #$0078
    sty.b menu_wait_frames
    ldy.w #ver($8B42,$8B32)
    lda.b #$C2
    jsr.w EndingMovesStart
    lda.b #$03
    sta.b menu_step
    jmp.w EndingLightenStart

; @routine C3:C8D1 EndingScenePieces
; WHAT IT DOES: Step 12: sets up the flight in which pieces drift across the picture.
; HOW: As the long flight, with other pictures, colour added to the first layer alone, six pieces
; and other credits. 1080 frames; goes on to the next step.
; WAITS: no.
; Entry: the step at $26. Exit: nothing.
    %at($C3C8D1, $C3D849)
EndingScenePieces:
    jsl EndingGroundSceneRegisters
    jsr.w EndingAddToLayer1
    jsr.w EndingGroundField
    jsr.w EndingCameraReset
    jsl EndingGroundWholeChannels
    ldy.w #$1000
    sty.b ending_ground_distance
    jsr.w EndingCreditColoursBlack
    jsr.w EndingGroundColours
    jsr.w EndingSceneColours
    ldy.w #ver($8AD9,$8AC9)
    lda.b #$C2
    jsr.w EndingMovesStart
    jsr.w EndingSwayersFirstSet
    jsr.w EndingTextsPlanners
    ldy.b zero_word
    sty.b ending_scene_frame
    lda.b #$02
    ldy.w #lo16(EndingCreditsPlanners)
    jsr.w MenuTaskStart
    jsr.w EndingCameraStart
    ldy.w #$0438
    sty.b menu_wait_frames
    inc.b menu_step
    jmp.w EndingLightenStart

; @routine C3:C917 EndingStepPiecesLast
; WHAT IT DOES: Step 13: after the first part of that flight, starts two more sprites.
; HOW: Waits for the count at $20, then goes on to step 0 with 720 frames left.
; WAITS: no; it is run once a frame.
; Entry: nothing. Exit: nothing.
    %at($C3C917, $C3D88F)
EndingStepPiecesLast:
    ldy.b menu_wait_frames
    bne .L1
    jsr.w EndingLastSpritesStart
    stz.b menu_step
    ldy.w #$02D0
    sty.b menu_wait_frames
.L1:
    rts

; @routine C3:C926 EndingSpriteUnused
; WHAT IT DOES: Starts one of the sprites of EndingLastSpritesStart by itself, 32 lines lower. Nothing
; calls it.
; HOW: A task that moves a sprite without end; a quarter of a dot to the left each frame.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3C926, $C3D89E)
EndingSpriteUnused:
    jsr.w EndingFigureStart
    rep #$20
    lda.w #ver($F7FD,$F7AD)
    sta.l menu_task_animation,x
    lda.w #$FFC0
    sta.l menu_task_speed_across,x
    sep #$20
    lda.b #$CF
    sta.l menu_task_animation_bank,x
    lda.b #$F8
    sta.l menu_task_across,x
    lda.b #$70
    sta.l menu_task_down,x
    rts

; @routine C3:C94E EndingLastSpritesStart
; WHAT IT DOES: Starts two sprites that come in from the right edge at the same height, the
; second 64 frames after the first.
; HOW: The first is a task that moves a sprite without end; the second waits before it does so.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3C94E, $C3D8C6)
EndingLastSpritesStart:
    jsr.w EndingFigureStart
    rep #$20
    lda.w #ver($F809,$F7B9)
    sta.l menu_task_animation,x
    lda.w #$FFC0
    sta.l menu_task_speed_across,x
    sep #$20
    lda.b #$CF
    sta.l menu_task_animation_bank,x
    lda.b #$F8
    sta.l menu_task_across,x
    lda.b #$50
    sta.l menu_task_down,x
    lda.b #$01
    ldy.w #lo16(EndingLateSpriteTask)
    jsr.w MenuTaskStart
    rep #$20
    lda.w #ver($F7FD,$F7AD)
    sta.l menu_task_animation,x
    lda.w #$FFC0
    sta.l menu_task_speed_across,x
    sep #$20
    lda.b #$CF
    sta.l menu_task_animation_bank,x
    lda.b #$F8
    sta.l menu_task_across,x
    lda.b #$50
    sta.l menu_task_down,x
    rts

; @routine C3:C9A2 EndingLateSpriteTask
; WHAT IT DOES: Task: a sprite that waits before it moves.
; HOW: Jump table of two states.
; WAITS: no.
; Entry: A is twice the state. Exit: true, which keeps the task.
    %at($C3C9A2, $C3D91A)
EndingLateSpriteTask:
    tax
    jmp.w (EndingLateSpriteStateTable,x)

; @routine C3:C9AA EndingLateSpriteBegin
; WHAT IT DOES: First state of the late sprite: sets its wait and its first picture.
; HOW: 64 frames; moves on to the next state.
; WAITS: no.
; Entry: the task at $2D. Exit: as EndingLateSpriteMove.
    %at($C3C9AA, $C3D922)
EndingLateSpriteBegin:
    ldx.b menu_task_slot
    inc.w menu_task_state,x
    rep #$20
    lda.w #$0040
    sta.w menu_task_counter,x
    sep #$20
    jsr.w MenuPicturesBegin

; @routine C3:C9BC EndingLateSpriteMove
; WHAT IT DOES: Second state of the late sprite: counts its wait down, then moves and draws it.
; HOW: It is not drawn while it waits.
; WAITS: no.
; Entry: the task at $2D. Exit: true, which keeps the task.
    %at($C3C9BC, $C3D934)
EndingLateSpriteMove:
    ldx.b menu_task_slot
    ldy.w menu_task_counter,x
    bne .L1
    jsr.w EndingDriftStep
    sec
    rts
.L1:
    jsr.w EndingTaskCountDown
    sec
    rts

; The jump table of EndingBandsTask.
    %at($C3C685, $C3D5F7)
EndingBandsStateTable:
    dw lo16(EndingBandsBegin)
    dw lo16(EndingBandsGrow)
    dw lo16(EndingBandsMove)

; The jump table of EndingLateSpriteTask.
    %at($C3C9A6, $C3D91E)
EndingLateSpriteStateTable:
    dw lo16(EndingLateSpriteBegin)
    dw lo16(EndingLateSpriteMove)
