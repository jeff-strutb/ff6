; The ending's camera over the turning ground: recorded pad moves, the matrix, and the slides of the
; backdrop.

; @routine C3:CAA2 EndingBackdropSlideBack
; WHAT IT DOES: The task that slides the backdrop to the right, a dot every other frame.
; HOW: Takes one from the second layer's place across when the frame count is even.
; WAITS: no.
; Entry: nothing. Exit: true: the task goes on.
    %at($C3CAA2, $C3DA1D)
EndingBackdropSlideBack:
    lda.b menu_blank_count
    and.b #$01
    bne .L1
    rep #$20
    dec.b menu_layer2_across
    sep #$20
.L1:
    sec
    rts

; @routine C3:CAB0 EndingBackdropSlideOn
; WHAT IT DOES: The task that slides the backdrop to the left, a dot every other frame.
; HOW: Adds one to the second layer's place across when the frame count is even.
; WAITS: no.
; Entry: nothing. Exit: true: the task goes on.
    %at($C3CAB0, $C3DA2B)
EndingBackdropSlideOn:
    lda.b menu_blank_count
    and.b #$01
    bne .L1
    rep #$20
    inc.b menu_layer2_across
    sep #$20
.L1:
    sec
    rts

; @routine C3:CF9A EndingCreepForward
; WHAT IT DOES: The task that moves the camera slowly forward in the last names' scene.
; HOW: Every other frame the ground's centre and scrolling go a dot up; every 128 frames the backdrop goes a
; dot up too.
; WAITS: no.
; Entry: nothing. Exit: true: the task goes on.
    %at($C3CF9A, $C3DF1E)
EndingCreepForward:
    lda.b menu_blank_count
    and.b #$7F
    bne .L1
    inc.b menu_layer2_down
.L1:
    lda.b menu_blank_count
    and.b #$01
    bne .L2
    rep #$20
    dec.b ending_ground_centre_y
    dec.b menu_layer1_down
    sep #$20
.L2:
    sec
    rts

; @routine C3:D122 EndingDrawAwayTask
; WHAT IT DOES: The task that lets the ground draw away in the receding scene.
; HOW: Calls the step below.
; WAITS: no.
; Entry: nothing. Exit: true: the task goes on.
    %at($C3D122, $C3E0A6)
EndingDrawAwayTask:
    jsr.w EndingDrawAwayStep
    sec
    rts

; @routine C3:D127 EndingDrawAwayStep
; WHAT IT DOES: Makes the ground a little smaller.
; HOW: Both sizes in the matrix grow by two of 256 a frame, so that more of the ground fits in the picture.
; Every eighth frame the centre goes a dot up and a dot to the right.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3D127, $C3E0AB)
EndingDrawAwayStep:
    lda.b menu_blank_count
    and.b #$07
    bne .L1
    ldy.b ending_ground_centre_y
    dey
    sty.b ending_ground_centre_y
    ldy.b ending_ground_centre_x
    iny
    sty.b ending_ground_centre_x
.L1:
    rep #$20
    inc.b ground_matrix_a
    inc.b ground_matrix_a
    inc.b ground_matrix_d
    inc.b ground_matrix_d
    sep #$20
    rts

; @routine C3:D1B6 EndingThirdLayerSlide
; WHAT IT DOES: A task that slides the third layer down, a dot every fourth frame, until a given time.
; HOW: The time is the word at $64, compared with the scene's frame count at $CF; once they are the same the
; task is over.
; WAITS: no.
; Entry: nothing. Exit: true while the task goes on, false when it is over.
    %at($C3D1B6, $C3E13A)
EndingThirdLayerSlide:
    ldy.b ending_scene_frame
    cpy.b menu_number_kept
    beq .L2
    lda.b menu_blank_count
    and.b #$03
    bne .L1
    rep #$20
    dec.b menu_layer3_down
    sep #$20
.L1:
    sec
    rts
.L2:
    clc
    rts

; @routine C3:D225 EndingMovesStart
; WHAT IT DOES: Starts the task that plays the camera's recorded moves.
; HOW: The moves are kept as a list of pictures is: a word and the frames it stays. The word is a state of
; the pads.
; WAITS: no.
; Entry: A is the list's bank, Y its address. Exit: nothing.
    %at($C3D225, $C3E1A9)
EndingMovesStart:
    pha
    phy
    lda.b #$01
    ldy.w #lo16(EndingMovesTask)
    jsr.w MenuTaskStart
    rep #$20
    ply
    tya
    sta.l menu_task_animation,x
    sep #$20
    pla
    sta.l menu_task_animation_bank,x
    rts

; @routine C3:D23F EndingMovesTask
; WHAT IT DOES: The task that plays the camera's recorded moves.
; HOW: Goes by its state: the first call sets it up, the others play.
; WAITS: no.
; Entry: A is twice the state. Exit: true while the task goes on, false when it is over.
    %at($C3D23F, $C3E1C3)
EndingMovesTask:
    tax
    jmp.w (EndingMovesStateTable,x)

; @routine C3:D247 EndingMovesBegin
; WHAT IT DOES: Sets the list of recorded moves to its first entry and plays the first frame.
; HOW: With the routines that step through lists of pictures.
; WAITS: no.
; Entry: the task at $2D. Exit: as the state it goes on in.
    %at($C3D247, $C3E1CB)
EndingMovesBegin:
    ldx.b menu_task_slot
    inc.w menu_task_state,x
    jsr.w MenuPicturesBegin

; @routine C3:D24F EndingMovesPlay
; WHAT IT DOES: Puts the recorded state of the pads for this frame at $04, where EndingCameraTask reads it.
; HOW: Moves the list on by a frame, then takes the word at the place in it.
; WAITS: no.
; Entry: the task at $2D. Exit: true: the task goes on.
    %at($C3D24F, $C3E1D3)
EndingMovesPlay:
    ldx.b menu_task_slot
    jsr.w MenuPicturesStep
    tdc
    lda.w menu_task_animation_step,x
    tay
    rep #$20
    lda.b [menu_scratch_address_2],y
    sta.b pads_bare_buttons
    sep #$20
    sec
    rts

; @routine C3:D263 EndingMatrixSend
; WHAT IT DOES: Sends the matrix of the turning ground and its centre to the screen.
; HOW: Six registers, each written twice, low byte first, from $BB to $C2 and $B7 to $BA.
; WAITS: no; called in the vertical blank or with the screen off.
; Entry: nothing. Exit: nothing.
    %at($C3D263, $C3E1E7)
EndingMatrixSend:
    lda.b ground_matrix_a
    sta.w M7A
    lda.b ground_matrix_a+1
    sta.w M7A
    lda.b ground_matrix_b
    sta.w M7B
    lda.b ground_matrix_b+1
    sta.w M7B
    lda.b ground_matrix_c
    sta.w M7C
    lda.b ground_matrix_c+1
    sta.w M7C
    lda.b ground_matrix_d
    sta.w M7D
    lda.b ground_matrix_d+1
    sta.w M7D
    lda.b ending_ground_centre_x
    sta.w M7X
    lda.b ending_ground_centre_x+1
    sta.w M7X
    lda.b ending_ground_centre_y
    sta.w M7Y
    lda.b ending_ground_centre_y+1
    sta.w M7Y
    rts

; @routine C3:D2A0 EndingCameraStart
; WHAT IT DOES: Starts the task that moves the camera by the pads.
; HOW: In the first group of tasks, so it runs before the task that plays the recorded moves.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3D2A0, $C3E224)
EndingCameraStart:
    lda.b #$00
    ldy.w #lo16(EndingCameraTask)
    jsr.w MenuTaskStart
    rts

; @routine C3:D2A9 EndingCameraTask
; WHAT IT DOES: The task that moves the camera by the pads' state at $04, usually a recorded one.
; HOW: R and L turn it, X and Y change how fast the ground nears, A and B raise and lower it by $100, the
; cross moves the ground's centre and scrolling a dot. Then the centre is kept in its range, and if
; anything but the cross was held, the matrix for each line is worked out anew.
; WAITS: no.
; Entry: nothing. Exit: true: the task goes on.
    %at($C3D2A9, $C3E22D)
EndingCameraTask:
    lda.b pads_bare_buttons
    bit.b #$10
    beq .L1
    rep #$20
    inc.b ending_ground_angle
    sep #$20
    inc.b menu_hand_stops
.L1:
    lda.b pads_bare_buttons
    bit.b #$20
    beq .L2
    rep #$20
    dec.b ending_ground_angle
    sep #$20
    dec.b menu_hand_stops
.L2:
    lda.b pads_bare_buttons
    bit.b #$40
    beq .L3
    rep #$20
    inc.b ending_ground_step
    sep #$20
.L3:
    lda.b pads_bare_buttons+1
    bit.b #$40
    beq .L4
    rep #$20
    dec.b ending_ground_step
    sep #$20
.L4:
    lda.b pads_bare_buttons
    bit.b #$80
    beq .L5
    inc.b ending_ground_distance+1
.L5:
    lda.b pads_bare_buttons+1
    bit.b #$80
    beq .L6
    dec.b ending_ground_distance+1
.L6:
    lda.b pads_bare_buttons+1
    bit.b #$08
    beq .L7
    rep #$20
    dec.b ending_ground_centre_y
    dec.b menu_layer1_down
    sep #$20
.L7:
    lda.b pads_bare_buttons+1
    bit.b #$04
    beq .L8
    rep #$20
    inc.b ending_ground_centre_y
    inc.b menu_layer1_down
    sep #$20
.L8:
    lda.b pads_bare_buttons+1
    bit.b #$02
    beq .L9
    rep #$20
    dec.b ending_ground_centre_x
    dec.b menu_layer1_across
    sep #$20
.L9:
    lda.b pads_bare_buttons+1
    bit.b #$01
    beq .L10
    rep #$20
    inc.b ending_ground_centre_x
    inc.b menu_layer1_across
    sep #$20
.L10:
    jsr.w EndingCentreWrap
    rep #$20
    lda.b pads_bare_buttons
    and.w #$F0FF
    sep #$20
    beq .L11
    jsr.w EndingGroundTables
if !JP
    jsr.w EndingMatrixFirstLine
endif
.L11:
    sec
if !JP == 0
    rts
else
    rts
endif

if !JP
; @routine_jp C3:E2BF EndingMatrixFirstLine
; WHAT IT DOES: Makes the first line of the tables for the matrix good, and gives the registers' own copy the
; same values.
; HOW: The first entry of the tables at $07C2, $0984 and $0B46 is copied over the second. Then the second
; entry of the table at $0600 goes to $BB and $C1, those of the next two tables to $BD and $BF. The US
; version does without.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3E2BF, $C3E2BF)
EndingMatrixFirstLine:
    ldy.w ending_ground_cosines+448
    sty.w ending_ground_sines
    ldy.w the_end_star_colours+4
    sty.w ending_ground_sines_negative
    ldy.w ending_ground_sines_negative+448
    sty.w ending_ground_fourth_second
    ldy.w ending_ground_cosines
    sty.b ground_matrix_a
    sty.b ground_matrix_d
    ldy.w ending_ground_sines
    sty.b ground_matrix_b
    ldy.w ending_ground_sines_negative
    sty.b ground_matrix_c
    rts
endif

; @routine C3:D338 EndingCentreWrap
; WHAT IT DOES: Keeps the ground's centre in the range the registers take.
; HOW: Thirteen bits each across and down.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3D338, $C3E2E3)
EndingCentreWrap:
    rep #$20
    lda.b ending_ground_centre_x
    and.w #$1FFF
    sta.b ending_ground_centre_x
    lda.b ending_ground_centre_y
    and.w #$1FFF
    sta.b ending_ground_centre_y
    sep #$20
    rts

; @routine C3:D3E6 EndingCameraReset
; WHAT IT DOES: Puts the camera at rest over the middle of the ground.
; HOW: Centre at $100 across and $80 down, scrolling $80 across, looking straight on from a height of $100,
; every line alike.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3D3E6, $C3E376)
EndingCameraReset:
    ldy.w #$0100
    sty.b ending_ground_centre_x
    ldy.w #$0080
    sty.b ending_ground_centre_y
    sty.b menu_layer1_across
    tdc
    tay
    sty.b menu_layer1_down
    stz.b menu_hand_place_y+1
    lda.b #$40
    sta.b menu_hand_stops
    ldy.w #$0000
    sty.b ending_ground_step
    ldy.w #$0100
    sty.b ending_ground_distance
    ldy.w #$0000
    sty.b ending_ground_angle
    rts

; The jump table of EndingMovesTask.
    %at($C3D243, $C3E1C7)
EndingMovesStateTable:
    dw lo16(EndingMovesBegin)
    dw lo16(EndingMovesPlay)
