; The scripts that move map objects: reading a command, and walking what it asks for.

; @routine C0:76E9 ObjectMoveScript
; WHAT IT DOES: The turn of an object that a script moves: it waits, walks on, or carries
; out the script's next command.
; HOW: A wait at $0882 is counted down. A walk with tiles left at $0886 goes one tile further:
; straight steps (directions 1 to 4) need the tile ahead empty, or the object stands and tries
; again next time; bit 4 of $087C walks through others, bit 7 leaves the marks of who stands
; where alone too. The camera and slanting steps look at nothing. Otherwise the command at the
; object's own 24-bit place ($0883) is read, with a copy of the place at $2A: a picture number,
; a walk of 1 to 8 tiles, a slanting step, a speed, or one of the commands $C6 to $FF through
; the table at C0:7807. The tables end with direction 16, so $AC to $AF would read past them,
; and $B0 to $BF would set nonsense speeds. After a step in which the screen followed the
; party's first object, the tiles left are counted for that object, even if it was the camera
; that walked.
; WAITS: no.
; Entry: A, of which only the high byte lives on, and the object. Exit: A.
    %at($C076E9, $C076E9)
ObjectMoveScript:
    lda.w object_wait,y
    beq .L2
    dec a
    sta.w object_wait,y
    jmp.w ObjectHandleNext
.L1:
    jmp.w .L9
.L2:
    lda.w object_steps_left,y
    beq .L1
    lda.w object_direction,y
    beq .L1
    cpy.w #$07B0
    beq .L6
    sta.b step_direction
    cmp.b #$05
    bcs .L6
    jsr.w ObjectTileAhead
    ldx.b field_scratch_3
    lda.w object_movement,y
    bmi .L6
    and.b #$10
    bne .L5
    lda.l object_on_tile,x
    bmi .L5
    rep #$20
    tdc
    sta.w object_speed_x,y
    sta.w object_speed_y,y
    sep #$20
    cpy.w #$07B0
    beq .L3
    cpy.w leader_object
    bne .L4
.L3:
    jsr.w ScrollFollowObject
.L4:
    jmp.w ObjectHandleNext
.L5:
    sty.w WRDIVL
    lda.b #$29
    sta.w WRDIVB
    lda.w object_movement,y
    bmi .L6
    lda.w object_look,y
    and.b #$E0
    cmp.b #$80
    beq .L6
    lda.w object_draw_flags,y
    and.b #$C0
    bne .L6
    lda.w RDDIVL
    asl a
    sta.l object_on_tile,x
    lda.l layer1_layout,x
    tax
    jsr.w ObjectLowerLayer
.L6:
    jsr.w ObjectSetSpeed
    cpy.w #$07B0
    beq .L7
    cpy.w leader_object
    bne .L8
.L7:
    jsr.w ScrollFollowObject
.L8:
    lda.w object_steps_left,y
    dec a
    sta.w object_steps_left,y
    jmp.w ObjectHandleNext
.L9:
    rep #$20
    lda.w object_script,y
    sta.b field_scratch_pointer
    tdc
    sep #$20
    lda.w object_script+2,y
    sta.b field_scratch_pointer+2
    lda.b [field_scratch_pointer]
    bmi .L10
    sta.w object_pose,y
    jmp.w ObjectScriptNext
.L10:
    cmp.b #$A0
    bcc .L11
    jmp.w .L12
.L11:
    sec
    sbc.b #$80
    sta.b field_scratch_1
    and.b #$03
    sta.w object_facing,y
    inc a
    sta.w object_direction,y
    lda.b field_scratch_1
    lsr a
    lsr a
    inc a
    sta.w object_steps_left,y
    jsr.w ObjectScriptStep
    jmp.w ObjectMoveScript
.L12:
    cmp.b #$B0
    bcs .L13
    sec
    sbc.b #$9C
    sta.b field_scratch_1
    inc a
    sta.w object_direction,y
    lda.b field_scratch_1
    tax
    lda.l direction_facing,x
    sta.w object_facing,y
    lda.b #$01
    sta.w object_steps_left,y
    jsr.w ObjectScriptStep
    jmp.w ObjectMoveScript
.L13:
    cmp.b #$C6
    bcs .L14
    sec
    sbc.b #$C0
    sta.w object_speed,y
    jmp.w ObjectScriptNext
.L14:
    sec
    sbc.b #$C6
    asl a
    tax
    rep #$20
    lda.l object_command_table,x
    sta.b field_scratch_pointer_2
    tdc
    sep #$20
    jmp.w (field_scratch_pointer_2)

; @routine C0:7801 ObjectScriptNext
; WHAT IT DOES: Goes on to the script's next command in the same turn.
; HOW: Steps the object's place in its script by one byte and reads on.
; WAITS: no.
; Entry: the object. Exit: A.
    %at($C07801, $C07801)
ObjectScriptNext:
    jsr.w ObjectScriptStep
    jmp.w ObjectMoveScript

; @routine C0:7B9A ObjectScriptStep
; WHAT IT DOES: Moves an object's place in its script one byte on.
; HOW: A 24-bit count at $0883.
; WAITS: no.
; Entry: the object. Exit: A is the bank of the place.
    %at($C07B9A, $C07B9A)
ObjectScriptStep:
    rep #$21
    lda.w object_script,y
    adc.w #$0001
    sta.w object_script,y
    tdc
    sep #$20
    lda.w object_script+2,y
    adc.b #$00
    sta.w object_script+2,y
    rts

; The jump table of ObjectMoveScript.
    %at($C07807, $C07807)
ObjectCommandTable:
    dw lo16(ObjectCmdWalkPicturesOn)
    dw lo16(ObjectCmdWalkPicturesOff)
    dw lo16(ObjectCmdSetLayer)
    dw lo16(ObjectCmdSetVehicle)
    skip 2
    skip 2
    dw lo16(ObjectCmdFaceUp)
    dw lo16(ObjectCmdFaceRight)
    dw lo16(ObjectCmdFaceDown)
    dw lo16(ObjectCmdFaceLeft)
    dw lo16(ObjectCmdShow)
    dw lo16(ObjectCmdHide)
    skip 2
    skip 2
    skip 2
    dw lo16(ObjectCmdPutAt)
    skip 2
    dw lo16(ObjectCmdPutAtParty)
    skip 2
    skip 2
    skip 2
    skip 2
    dw lo16(ObjectCmdJumpLow)
    dw lo16(ObjectCmdJumpHigh)
    skip 2
    skip 2
    dw lo16(ObjectCmdWait)
    dw lo16(ObjectCmdSetEventBit0)
    dw lo16(ObjectCmdSetEventBit1)
    dw lo16(ObjectCmdSetEventBit2)
    dw lo16(ObjectCmdClearEventBit0)
    dw lo16(ObjectCmdClearEventBit1)
    dw lo16(ObjectCmdClearEventBit2)
    skip 2
    skip 2
    skip 2
    skip 2
    skip 2
    skip 2
    skip 2
    skip 2
    skip 2
    skip 2
    skip 2
    skip 2
    skip 2
    skip 2
    skip 2
    skip 2
    skip 2
    skip 2
    dw lo16(ObjectCmdStartEvent)
    dw lo16(ObjectCmdMaybeJumpBack)
    dw lo16(ObjectCmdMaybeJumpAhead)
    dw lo16(ObjectCmdJumpBack)
    dw lo16(ObjectCmdJumpAhead)
    skip 2
    dw lo16(ObjectCmdEnd)
