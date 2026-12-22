; The ending's flying and swaying sprites: tasks that move by a sine table or along a path in ROM.

; @routine C3:CAC7 EndingSwayersFirstSet
; WHAT IT DOES: Starts six small swaying sprites that move with the picture's first layer.
; HOW: Six entries of four bytes in ROM: the list of pictures, the middle across and the place down. Bit 0
; of $364A ties the sprite to the layer.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3CAC7, $C3DA42)
EndingSwayersFirstSet:
    ldx.b zero_word
.L1:
    phx
    jsr.w EndingSwayerStart
    txy
    plx
    phb
    lda.b #$7E
    pha
    plb
    rep #$20
    lda.l ending_swayers_1,x
    inx
    inx
    sta.w menu_task_animation,y
    sep #$20
    lda.l ending_swayers_1,x
    inx
    sta.w menu_task_bar_begin,y
    lda.l ending_swayers_1,x
    inx
    sta.w menu_task_down,y
    lda.b #$01
    sta.w menu_task_look,y
    plb
    cpx.w #$0018
    bne .L1
    rts

; @routine C3:CAFD EndingSwayersSecondSet
; WHAT IT DOES: Starts the six small swaying sprites of the designers' scene.
; HOW: Six entries of four bytes in ROM: the list of pictures, the middle across and the place down.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3CAFD, $C3DA78)
EndingSwayersSecondSet:
    ldx.b zero_word
.L1:
    phx
    jsr.w EndingSwayerStart
    txy
    plx
    phb
    lda.b #$7E
    pha
    plb
    rep #$20
    lda.l ending_swayers_2,x
    inx
    inx
    sta.w menu_task_animation,y
    sep #$20
    lda.l ending_swayers_2,x
    inx
    sta.w menu_task_bar_begin,y
    lda.l ending_swayers_2,x
    inx
    sta.w menu_task_down,y
    plb
    cpx.w #$0018
    bne .L1
    rts

; @routine C3:CB2E EndingSwayersThirdSet
; WHAT IT DOES: Starts the six small swaying sprites of the engineers' scene.
; HOW: Six entries of four bytes in ROM: the list of pictures, the middle across and the place down.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3CB2E, $C3DAA9)
EndingSwayersThirdSet:
    ldx.b zero_word
.L1:
    phx
    jsr.w EndingSwayerStart
    txy
    plx
    phb
    lda.b #$7E
    pha
    plb
    rep #$20
    lda.l ending_swayers_3,x
    inx
    inx
    sta.w menu_task_animation,y
    sep #$20
    lda.l ending_swayers_3,x
    inx
    sta.w menu_task_bar_begin,y
    lda.l ending_swayers_3,x
    inx
    sta.w menu_task_down,y
    plb
    cpx.w #$0018
    bne .L1
    rts

; @routine C3:CB5F EndingSwayerStart
; WHAT IT DOES: Starts the task of one small swaying sprite.
; HOW: In the third group of tasks.
; WAITS: no.
; Entry: nothing. Exit: X is the task's slot.
    %at($C3CB5F, $C3DADA)
EndingSwayerStart:
    lda.b #$02
    ldy.w #lo16(EndingSwayerTask)
    jsr.w MenuTaskStart
    rts

; @routine C3:CB68 EndingSwayerTask
; WHAT IT DOES: The task of a small swaying sprite.
; HOW: Goes by its state: the first call sets it up, the others move it.
; WAITS: no.
; Entry: A is twice the state. Exit: true while the task goes on, false when it is over.
    %at($C3CB68, $C3DAE3)
EndingSwayerTask:
    tax
    jmp.w (EndingSwayerStateTable,x)

; @routine C3:CB70 EndingSwayerBegin
; WHAT IT DOES: Sets up a small swaying sprite and moves it for the first time.
; HOW: So that the sprites do not sway in step, the angle to start from is a byte of this very program:
; the one at the task routine's address plus the slot. It differs between the versions with the
; addresses in the code.
; WAITS: no.
; Entry: the task at $2D. Exit: as the state it goes on in.
    %at($C3CB70, $C3DAEB)
EndingSwayerBegin:
    ldx.b menu_task_slot
    inc.w menu_task_state,x
    stz.w menu_task_counter+1,x
    lda.l ending_swayer_angles,x
    sta.w menu_task_counter,x
    lda.b #$CF
    sta.w menu_task_animation_bank,x
    jsr.w MenuPicturesBegin

; @routine C3:CB87 EndingSwayerMove
; WHAT IT DOES: Moves a small swaying sprite by a frame and draws it.
; HOW: Sets its place from the angle, turns the angle on by one of 256, then moves by the speeds. The word at
; $34C9 is the sway's middle and is added again there as a speed, so the sprite stands about twice that
; place across.
; WAITS: no.
; Entry: the task at $2D. Exit: true: the task goes on.
    %at($C3CB87, $C3DB02)
EndingSwayerMove:
    ldx.b menu_task_slot
    jsr.w EndingSwayAcross
    inc.w menu_task_counter,x
    jsr.w EndingDriftStep
    sec
    rts

; @routine C3:CB94 EndingSwayAcross
; WHAT IT DOES: Sets a sprite's place across by a cosine about its middle.
; HOW: The cosine of the angle at $3349, a sixteenth of it, is added to the middle at $34C9. $EB keeps the
; wave, $E0 its size.
; WAITS: no.
; Entry: X is the task's slot. Exit: X is the slot at $2D.
    %at($C3CB94, $C3DB0F)
EndingSwayAcross:
    rep #$20
    lda.w menu_task_counter,x
    jsr.w EndingCosine
    sta.b menu_scratch_address_2
    sta.b menu_scratch_byte_1
    lda.b menu_scratch_byte_1
    bpl .L1
    eor.w #$FFFF
    inc a
.L1:
    sta.b menu_scratch_byte_1
    lda.b menu_scratch_address_2
    bpl .L2
    jsr.w EndingWaveSixteenth
    eor.w #$FFFF
    inc a
    bra .L3
.L2:
    jsr.w EndingWaveSixteenth
.L3:
    ldx.b menu_task_slot
    clc
    adc.w menu_task_speed_across,x
    sta.w menu_task_across_fine,x
    sep #$20
    rts

; @routine C3:CBC6 EndingBobberTask
; WHAT IT DOES: The task of the designers' scene's large sprite, which bobs up and down.
; HOW: Goes by its state: the first call sets it up, the others move it.
; WAITS: no.
; Entry: A is twice the state. Exit: true while the task goes on, false when it is over.
    %at($C3CBC6, $C3DB41)
EndingBobberTask:
    tax
    jmp.w (EndingBobberStateTable,x)

; @routine C3:CBCE EndingBobberBegin
; WHAT IT DOES: Sets up the large bobbing sprite and moves it for the first time.
; HOW: Angle 0, $78 dots across, the sway's middle at $20.
; WAITS: no.
; Entry: the task at $2D. Exit: as the state it goes on in.
    %at($C3CBCE, $C3DB49)
EndingBobberBegin:
    ldx.b menu_task_slot
    inc.w menu_task_state,x
    stz.w menu_task_counter+1,x
    stz.w menu_task_counter,x
    lda.b #$78
    sta.w menu_task_across,x
    lda.b #$20
    sta.w menu_task_bar_step,x
    jsr.w MenuPicturesBegin

; @routine C3:CBE6 EndingBobberMove
; WHAT IT DOES: Moves the large bobbing sprite by a frame and draws it; for part of each turn it gives off
; puffs.
; HOW: Sets its place down from the angle and turns the angle on by one of 256; below $38 the puffs come.
; The middle at $3549 is added once more as a speed when the sprite is moved, so it bobs about line $40.
; WAITS: no.
; Entry: the task at $2D. Exit: true: the task goes on.
    %at($C3CBE6, $C3DB61)
EndingBobberMove:
    ldx.b menu_task_slot
    jsr.w EndingSwayDown
    ldx.b menu_task_slot
    inc.w menu_task_counter,x
    lda.w menu_task_counter,x
    cmp.b #$38
    bcs .L1
    jsr.w EndingPuffStart
.L1:
    jsr.w EndingDriftStep
    sec
    rts

; @routine C3:CBFF EndingSwayDown
; WHAT IT DOES: Sets a sprite's place down by a sine about its middle.
; HOW: The sine of the angle at $3349, a sixteenth of it, is added to the middle at $3549. $EB keeps the
; wave, $E0 its size.
; WAITS: no.
; Entry: X is the task's slot. Exit: X is the slot at $2D.
    %at($C3CBFF, $C3DB7A)
EndingSwayDown:
    rep #$20
    lda.w menu_task_counter,x
    jsr.w EndingSine
    sta.b menu_scratch_address_2
    sta.b menu_scratch_byte_1
    lda.b menu_scratch_byte_1
    bpl .L1
    eor.w #$FFFF
    inc a
.L1:
    sta.b menu_scratch_byte_1
    lda.b menu_scratch_address_2
    bpl .L2
    jsr.w EndingWaveSixteenth
    eor.w #$FFFF
    inc a
    bra .L3
.L2:
    jsr.w EndingWaveSixteenth
.L3:
    ldx.b menu_task_slot
    clc
    adc.w menu_task_speed_down,x
    sta.w menu_task_down_fine,x
    sep #$20
    rts

; @routine C3:CC31 EndingWaveSixteenth
; WHAT IT DOES: Gives a sixteenth of the size at $E0.
; HOW: Four shifts.
; WAITS: no.
; Entry: nothing. Exit: A is the result.
    %at($C3CC31, $C3DBAC)
EndingWaveSixteenth:
    lda.b menu_scratch_byte_1
    lsr a
    lsr a
    lsr a
    lsr a
    rts

; @routine C3:CC38 EndingPuffStart
; WHAT IT DOES: Every fourth frame starts a small sprite that drifts away from the bobbing one.
; HOW: It begins at $7E across and $7C down and moves a dot to the right and half a dot up each frame; $18
; goes to its count at $3349.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3CC38, $C3DBB3)
EndingPuffStart:
    lda.b menu_blank_count
    and.b #$03
    bne .L1
    phb
    lda.b #$00
    pha
    plb
    jsr.w EndingMoverStart
    rep #$20
    lda.w #ver($8D0B,$8CFB)
    sta.l menu_task_animation,x
    lda.w #$0100
    sta.l menu_task_speed_across,x
    lda.w #$FF80
    sta.l menu_task_speed_down,x
    sep #$20
    lda.b #$18
    sta.l menu_task_counter,x
    lda.b #$C2
    sta.l menu_task_animation_bank,x
    lda.b #$7E
    sta.l menu_task_across,x
    lda.b #$7C
    sta.l menu_task_down,x
    plb
.L1:
    rts

; @routine C3:CC79 EndingArcTask
; WHAT IT DOES: The task of a sprite that flies a great arc across the picture.
; HOW: Goes by its state: the first call sets it up, the others move it.
; WAITS: no.
; Entry: A is twice the state. Exit: true while the task goes on, false when it is over.
    %at($C3CC79, $C3DBF4)
EndingArcTask:
    tax
    jmp.w (EndingArcStateTable,x)

; @routine C3:CC81 EndingArcBegin
; WHAT IT DOES: Sets up the sprite that flies the arc and moves it for the first time.
; HOW: Angle $10, the arc's middle at the picture's corner. Its place across is not set: it is what the
; slot's last task left, and if that is less than 8 dots the first move already ends the task.
; WAITS: no.
; Entry: the task at $2D. Exit: as the state it goes on in.
    %at($C3CC81, $C3DBFC)
EndingArcBegin:
    ldx.b menu_task_slot
    inc.w menu_task_state,x
    lda.b #$CF
    sta.w menu_task_animation_bank,x
    rep #$20
    lda.w #ver($F772,$F722)
    sta.w menu_task_animation,x
    lda.w #$0010
    sta.w menu_task_counter,x
    sep #$20
    lda.b #$00
    sta.w menu_task_bar_begin,x
    lda.b #$00
    sta.w menu_task_bar_step,x
    jsr.w MenuPicturesBegin

; @routine C3:CCA8 EndingArcMove
; WHAT IT DOES: Moves the sprite that flies the arc by a frame and draws it, until it nears the left edge.
; HOW: Its place is the middle plus twice the cosine across and the sine down, kept to 16 bits; the angle
; goes on by one of 256. With less than 8 dots across the task is over.
; WAITS: no.
; Entry: the task at $2D. Exit: true while the task goes on, false when it is over.
    %at($C3CCA8, $C3DC23)
EndingArcMove:
    ldx.b menu_task_slot
    lda.w menu_task_across,x
    cmp.b #$08
    bcs .L1
    clc
    rts
.L1:
    rep #$20
    lda.w menu_task_counter,x
    jsr.w EndingCosine
    sta.b menu_scratch_address_2
    sta.b menu_scratch_byte_1
    lda.b menu_scratch_byte_1
    bpl .L2
    eor.w #$FFFF
    inc a
.L2:
    sta.b menu_scratch_byte_1
    lda.b menu_scratch_address_2
    bpl .L3
    lda.b menu_scratch_byte_1
    asl a
    eor.w #$FFFF
    inc a
    bra .L4
.L3:
    lda.b menu_scratch_byte_1
    asl a
.L4:
    ldx.b menu_task_slot
    clc
    adc.w menu_task_speed_across,x
    sta.w menu_task_across_fine,x
    lda.w menu_task_counter,x
    jsr.w EndingSine
    sta.b menu_scratch_address_2
    sta.b menu_scratch_byte_1
    lda.b menu_scratch_byte_1
    bpl .L5
    eor.w #$FFFF
    inc a
.L5:
    sta.b menu_scratch_byte_1
    lda.b menu_scratch_address_2
    bpl .L6
    lda.b menu_scratch_byte_1
    eor.w #$FFFF
    inc a
    bra .L7
.L6:
    lda.b menu_scratch_byte_1
.L7:
    ldx.b menu_task_slot
    clc
    adc.w menu_task_speed_down,x
    sta.w menu_task_down_fine,x
    inc.w menu_task_counter,x
    sep #$20
    jsr.w MenuTaskDraw
    sec
    rts

; @routine C3:CD97 EndingFlyerStart
; WHAT IT DOES: Starts the task of one of the four flying sprites of the engineers' scene.
; HOW: In the third group of tasks.
; WAITS: no.
; Entry: nothing. Exit: X is the task's slot.
    %at($C3CD97, $C3DD15)
EndingFlyerStart:
    lda.b #$02
    ldy.w #lo16(EndingFlyerTask)
    jsr.w MenuTaskStart
    rts

; @routine C3:CDEA EndingFlyerTask
; WHAT IT DOES: The task of a sprite that flies a path of seven legs.
; HOW: Goes by its state: 0 sets it up, 1 to 7 fly the legs, 8 flies on until the left edge.
; WAITS: no.
; Entry: A is twice the state. Exit: true while the task goes on, false when it is over.
    %at($C3CDEA, $C3DD68)
EndingFlyerTask:
    tax
    jmp.w (EndingFlyerStateTable,x)

; @routine C3:CE00 EndingFlyerBegin
; WHAT IT DOES: Sets up a flying sprite, gives it the first leg and moves it for the first time.
; HOW: $35C9 is the number of the next leg.
; WAITS: no.
; Entry: the task at $2D. Exit: true: the task goes on.
    %at($C3CE00, $C3DD7E)
EndingFlyerBegin:
    ldx.b menu_task_slot
    inc.w menu_task_state,x
    rep #$20
    lda.w #ver($F74F,$F6FF)
    sta.w menu_task_animation,x
    sep #$20
    lda.b #$CF
    sta.w menu_task_animation_bank,x
    stz.w menu_task_own,x
    jsr.w EndingFlyerNextLeg
    ldx.b menu_task_slot
    jsr.w MenuPicturesBegin

; @routine C3:CE1F EndingFlyerMove
; WHAT IT DOES: Moves a flying sprite by a frame and draws it, taking the next leg when one is flown.
; HOW: $3349 counts the leg's frames down; at 0 the next leg is read first.
; WAITS: no.
; Entry: the task at $2D. Exit: true: the task goes on.
    %at($C3CE1F, $C3DD9D)
EndingFlyerMove:
    ldx.b menu_task_slot
    ldy.w menu_task_counter,x
    bne .L1
    jsr.w EndingFlyerNextLeg
    ldx.b menu_task_slot
.L1:
    jsr.w EndingTaskCountDown
    jsr.w EndingDriftStep
    sec
    rts

; @routine C3:CE33 EndingFlyerLeave
; WHAT IT DOES: Moves a flying sprite on its last leg until it has left the picture.
; HOW: Moves and draws it, then looks at its place across: at 0 the task is over.
; WAITS: no.
; Entry: the task at $2D. Exit: true while the task goes on, false when it is over.
    %at($C3CE33, $C3DDB1)
EndingFlyerLeave:
    jsr.w EndingDriftStep
    ldx.b menu_task_slot
    lda.w menu_task_across,x
    cmp.b #$01
    bcs .L1
    clc
    rts
.L1:
    sec
    rts

; @routine C3:CE43 EndingFlyerNextLeg
; WHAT IT DOES: Gives a flying sprite its next leg.
; HOW: Counts the leg and the state up. A leg is eight bytes in ROM: the speeds across and down in 1/256
; dots and the frames it lasts; the last two bytes are not used.
; WAITS: no.
; Entry: the task at $2D. Exit: nothing.
    %at($C3CE43, $C3DDC1)
EndingFlyerNextLeg:
    ldy.b menu_task_slot
    tyx
    tdc
    lda.w menu_task_own,y
    inc.w menu_task_own,x
    inc.w menu_task_state,x
    asl a
    asl a
    asl a
    rep #$20
    tax
    lda.l ending_flyer_legs,x
    sta.w menu_task_speed_across,y
    lda.l ending_flyer_legs+2,x
    sta.w menu_task_speed_down,y
    lda.l ending_flyer_legs+4,x
    sta.w menu_task_counter,y
    sep #$20
    rts

; @routine C3:CFB2 EndingPairLeftStart
; WHAT IT DOES: Starts the left sprite of a pair in the last names' scene.
; HOW: A sprite that sways up and down, with its own list of pictures.
; WAITS: no.
; Entry: nothing. Exit: X is the task's slot.
    %at($C3CFB2, $C3DF36)
EndingPairLeftStart:
    jsr.w EndingFloaterStart
    lda.b #$C2
    sta.l menu_task_animation_bank,x
    rep #$20
    lda.w #ver($8D3E,$8D2E)
    sta.l menu_task_animation,x
    sep #$20
    rts

; @routine C3:CFC7 EndingPairRightStart
; WHAT IT DOES: Starts the right sprite of a pair in the last names' scene.
; HOW: A sprite that sways up and down, with its own list of pictures.
; WAITS: no.
; Entry: nothing. Exit: X is the task's slot.
    %at($C3CFC7, $C3DF4B)
EndingPairRightStart:
    jsr.w EndingFloaterStart
    lda.b #$C2
    sta.l menu_task_animation_bank,x
    rep #$20
    lda.w #ver($8D91,$8D81)
    sta.l menu_task_animation,x
    sep #$20
    rts

; @routine C3:CFDC EndingFloaterStart
; WHAT IT DOES: Starts the task of a sprite that sways up and down.
; HOW: In the third group of tasks; the caller sets the pictures, the place across and the middle at $354A.
; WAITS: no.
; Entry: nothing. Exit: X is the task's slot.
    %at($C3CFDC, $C3DF60)
EndingFloaterStart:
    lda.b #$02
    ldy.w #lo16(EndingFloaterTask)
    jsr.w MenuTaskStart
    rts

; @routine C3:CFE5 EndingTaskCountDown
; WHAT IT DOES: Takes one from the running task's count of frames.
; HOW: The word at $3349.
; WAITS: no.
; Entry: the task at $2D. Exit: nothing.
    %at($C3CFE5, $C3DF69)
EndingTaskCountDown:
    ldx.b menu_task_slot
    rep #$20
    dec.w menu_task_counter,x
    sep #$20
    rts

; @routine C3:CFEF EndingTaskSetCount
; WHAT IT DOES: Sets a task's count of frames. Nothing found calls it.
; HOW: The word at $3349.
; WAITS: no.
; Entry: X is the task's slot, Y the count. Exit: nothing.
    %at($C3CFEF, $C3DF73)
EndingTaskSetCount:
    rep #$20
    tya
    sta.w menu_task_counter,x
    sep #$20
    rts

; @routine C3:CFF8 EndingFloaterTask
; WHAT IT DOES: The task of a sprite that sways up and down.
; HOW: Goes by its state: the first call sets it up, the others move it. EndingFloaterStart starts it.
; WAITS: no.
; Entry: A is twice the state. Exit: true: the task goes on.
    %at($C3CFF8, $C3DF7C)
EndingFloaterTask:
    tax
    jmp.w (EndingFloaterStateTable,x)

; @routine C3:D000 EndingFloaterBegin
; WHAT IT DOES: Sets up a sprite that sways up and down and moves it for the first time.
; HOW: The angle begins at 0.
; WAITS: no.
; Entry: the task at $2D. Exit: true: the task goes on.
    %at($C3D000, $C3DF84)
EndingFloaterBegin:
    ldx.b menu_task_slot
    inc.w menu_task_state,x
    stz.w menu_task_counter,x
    jsr.w MenuPicturesBegin

; @routine C3:D00B EndingFloaterMove
; WHAT IT DOES: Moves a sprite that sways up and down by a frame and draws it.
; HOW: Sets its place down from the angle and turns the angle on by one of 256.
; WAITS: no.
; Entry: the task at $2D. Exit: true: the task goes on.
    %at($C3D00B, $C3DF8F)
EndingFloaterMove:
    ldx.b menu_task_slot
    jsr.w EndingSwayDown
    inc.w menu_task_counter,x
    jsr.w MenuTaskDraw
    sec
    rts

; The jump table of EndingSwayerTask.
    %at($C3CB6C, $C3DAE7)
EndingSwayerStateTable:
    dw lo16(EndingSwayerBegin)
    dw lo16(EndingSwayerMove)

; The jump table of EndingBobberTask.
    %at($C3CBCA, $C3DB45)
EndingBobberStateTable:
    dw lo16(EndingBobberBegin)
    dw lo16(EndingBobberMove)

; The jump table of EndingArcTask.
    %at($C3CC7D, $C3DBF8)
EndingArcStateTable:
    dw lo16(EndingArcBegin)
    dw lo16(EndingArcMove)

; The jump table of EndingFlyerTask.
    %at($C3CDEE, $C3DD6C)
EndingFlyerStateTable:
    dw lo16(EndingFlyerBegin)
    dw lo16(EndingFlyerMove)
    dw lo16(EndingFlyerMove)
    dw lo16(EndingFlyerMove)
    dw lo16(EndingFlyerMove)
    dw lo16(EndingFlyerMove)
    dw lo16(EndingFlyerMove)
    dw lo16(EndingFlyerMove)
    dw lo16(EndingFlyerLeave)

; The jump table of EndingFloaterTask.
    %at($C3CFFC, $C3DF80)
EndingFloaterStateTable:
    dw lo16(EndingFloaterBegin)
    dw lo16(EndingFloaterMove)
