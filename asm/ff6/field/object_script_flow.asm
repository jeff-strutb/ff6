; Object script commands for places, jumps, waits, event bits and the script's end.

; @routine C0:7969 ObjectCmdSetEventBit0
; WHAT IT DOES: Script command $E1: sets one of the event bits $000 to $0FF.
; HOW: The byte after the command is the bit's number, counted from $1E80.
; WAITS: no.
; Entry: A, whose high byte is 0, and the object. Exit: A.
    %at($C07969, $C07969)
ObjectCmdSetEventBit0:
    phy
    ldy.w #$0001
    lda.b [field_scratch_pointer],y
    jsr.w FieldSplitFlagNumber
    lda.w event_flags,y
    ora.l bit_table,x
    sta.w event_flags,y
    ply
    jsr.w ObjectScriptStep
    jmp.w ObjectScriptNext

; @routine C0:7983 ObjectCmdSetEventBit1
; WHAT IT DOES: Script command $E2: sets one of the event bits $100 to $1FF.
; HOW: The byte after the command is the bit's number, counted from $1EA0.
; WAITS: no.
; Entry: A, whose high byte is 0, and the object. Exit: A.
    %at($C07983, $C07983)
ObjectCmdSetEventBit1:
    phy
    ldy.w #$0001
    lda.b [field_scratch_pointer],y
    jsr.w FieldSplitFlagNumber
    lda.w event_flags+32,y
    ora.l bit_table,x
    sta.w event_flags+32,y
    ply
    jsr.w ObjectScriptStep
    jmp.w ObjectScriptNext

; @routine C0:799D ObjectCmdSetEventBit2
; WHAT IT DOES: Script command $E3: sets one of the event bits $200 to $2FF.
; HOW: The byte after the command is the bit's number, counted from $1EC0.
; WAITS: no.
; Entry: A, whose high byte is 0, and the object. Exit: A.
    %at($C0799D, $C0799D)
ObjectCmdSetEventBit2:
    phy
    ldy.w #$0001
    lda.b [field_scratch_pointer],y
    jsr.w FieldSplitFlagNumber
    lda.w event_flags+64,y
    ora.l bit_table,x
    sta.w event_flags+64,y
    ply
    jsr.w ObjectScriptStep
    jmp.w ObjectScriptNext

; @routine C0:79B7 ObjectCmdClearEventBit0
; WHAT IT DOES: Script command $E4: clears one of the event bits $000 to $0FF.
; HOW: The byte after the command is the bit's number, counted from $1E80.
; WAITS: no.
; Entry: A, whose high byte is 0, and the object. Exit: A.
    %at($C079B7, $C079B7)
ObjectCmdClearEventBit0:
    phy
    ldy.w #$0001
    lda.b [field_scratch_pointer],y
    jsr.w FieldSplitFlagNumber
    lda.w event_flags,y
    and.l bit_clear_table,x
    sta.w event_flags,y
    ply
    jsr.w ObjectScriptStep
    jmp.w ObjectScriptNext

; @routine C0:79D1 ObjectCmdClearEventBit1
; WHAT IT DOES: Script command $E5: clears one of the event bits $100 to $1FF.
; HOW: The byte after the command is the bit's number, counted from $1EA0.
; WAITS: no.
; Entry: A, whose high byte is 0, and the object. Exit: A.
    %at($C079D1, $C079D1)
ObjectCmdClearEventBit1:
    phy
    ldy.w #$0001
    lda.b [field_scratch_pointer],y
    jsr.w FieldSplitFlagNumber
    lda.w event_flags+32,y
    and.l bit_clear_table,x
    sta.w event_flags+32,y
    ply
    jsr.w ObjectScriptStep
    jmp.w ObjectScriptNext

; @routine C0:79EB ObjectCmdClearEventBit2
; WHAT IT DOES: Script command $E6: clears one of the event bits $200 to $2FF.
; HOW: The byte after the command is the bit's number, counted from $1EC0.
; WAITS: no.
; Entry: A, whose high byte is 0, and the object. Exit: A.
    %at($C079EB, $C079EB)
ObjectCmdClearEventBit2:
    phy
    ldy.w #$0001
    lda.b [field_scratch_pointer],y
    jsr.w FieldSplitFlagNumber
    lda.w event_flags+64,y
    and.l bit_clear_table,x
    sta.w event_flags+64,y
    ply
    jsr.w ObjectScriptStep
    jmp.w ObjectScriptNext

; @routine C0:7A1E ObjectCmdPutAt
; WHAT IT DOES: Script command $D5: puts the object on a tile at once.
; HOW: The two bytes after the command are the tile across and down; times sixteen they are
; the place in dots. The old mark in the map of who stands where is taken off, the parts
; under a dot are cleared, and the layer is set for the new ground. Ends the turn.
; WAITS: no.
; Entry: A, whose high byte is 0, and the object, also at $DA. Exit: A.
    %at($C07A1E, $C07A1E)
ObjectCmdPutAt:
    ldx.w object_tile_x,y
    lda.b #$FF
    sta.l object_on_tile,x
    ldy.w #$0001
    lda.b [field_scratch_pointer],y
    rep #$20
    asl a
    asl a
    asl a
    asl a
    sta.b field_scratch_3
    tdc
    sep #$20
    iny
    lda.b [field_scratch_pointer],y
    ldy.b current_object
    rep #$20
    asl a
    asl a
    asl a
    asl a
    sta.w object_y,y
    lda.b field_scratch_3
    sta.w object_x,y
    sep #$20
    tdc
    sta.w object_y_part,y
    sta.w object_x_part,y
    jsr.w ObjectFindTile
    jsr.w ObjectPriorityFromTile
    jsr.w ObjectScriptStep
    jsr.w ObjectScriptStep
    jsr.w ObjectScriptStep
    jmp.w ObjectHandleNext

; @routine C0:7A65 ObjectCmdPutAtParty
; WHAT IT DOES: Script command $D7: puts the object where the party's first object is.
; HOW: As ObjectCmdPutAt, with the place copied. Ends the turn.
; WAITS: no.
; Entry: the object. Exit: A.
    %at($C07A65, $C07A65)
ObjectCmdPutAtParty:
    ldx.w object_tile_x,y
    lda.b #$FF
    sta.l object_on_tile,x
    rep #$20
    ldx.w leader_object
    lda.w object_x,x
    sta.w object_x,y
    lda.w object_y,x
    sta.w object_y,y
    tdc
    sep #$20
    sta.w object_y_part,y
    sta.w object_x_part,y
    jsr.w ObjectFindTile
    jsr.w ObjectPriorityFromTile
    jsr.w ObjectScriptStep
    jmp.w ObjectHandleNext

; @routine C0:7A94 ObjectCmdJumpLow
; WHAT IT DOES: Script command $DC: starts a low jump.
; HOW: Sets the jump's count at $0887 to $0F.
; WAITS: no.
; Entry: the object. Exit: A.
    %at($C07A94, $C07A94)
ObjectCmdJumpLow:
    lda.b #$0F
    sta.w object_jump_count,y
    jmp.w ObjectScriptNext

; @routine C0:7A9C ObjectCmdJumpHigh
; WHAT IT DOES: Script command $DD: starts a high jump.
; HOW: Sets the jump's count at $0887 to $5F.
; WAITS: no.
; Entry: the object. Exit: A.
    %at($C07A9C, $C07A9C)
ObjectCmdJumpHigh:
    lda.b #$5F
    sta.w object_jump_count,y
    jmp.w ObjectScriptNext

; @routine C0:7AA4 ObjectCmdWait
; WHAT IT DOES: Script command $E0: the object stands for a number of its turns.
; HOW: Stops the object, and the screen with it, and puts the byte after the command in
; $0882. The script moves past the command; the turn ends. If the camera waits while
; the screen follows the party, the wait and the step go to the party's first object.
; WAITS: no.
; Entry: the object. Exit: A.
    %at($C07AA4, $C07AA4)
ObjectCmdWait:
    rep #$20
    tdc
    sta.w object_speed_x,y
    sta.w object_speed_y,y
    sep #$20
    cpy.w #$07B0
    beq .L1
    cpy.w leader_object
    bne .L2
.L1:
    jsr.w ScrollFollowObject
.L2:
    phy
    ldy.w #$0001
    lda.b [field_scratch_pointer],y
    ply
    sta.w object_wait,y
    jsr.w ObjectScriptStep
    jsr.w ObjectScriptStep
    jmp.w ObjectHandleNext

; @routine C0:7ACF ObjectCmdStartEvent
; WHAT IT DOES: Script command $F9: starts an event.
; HOW: The three bytes after the command are its offset from CA:0000. If a touch is noted or an
; event runs, nothing happens and the same command comes up again next turn. Ends the turn.
; WAITS: no.
; Entry: A, whose high byte is 0, and the object. Exit: A.
    %at($C07ACF, $C07ACF)
ObjectCmdStartEvent:
    lda.w touch_state
    bne .L1
    ldx.b event_pointer
    cpx.w #$0000
    bne .L1
    lda.b event_pointer+2
    cmp.b #$CA
    bne .L1
    phy
    ldy.w #$0001
    lda.b [field_scratch_pointer],y
    sta.b event_pointer
    iny
    lda.b [field_scratch_pointer],y
    sta.b event_pointer+1
    iny
    lda.b [field_scratch_pointer],y
    clc
    adc.b #$CA
    sta.b event_pointer+2
    ldy.w #$0003
    sty.w event_stack_depth
    ply
    jsr.w ObjectScriptStep
    jsr.w ObjectScriptStep
    jsr.w ObjectScriptStep
    jsr.w ObjectScriptStep
.L1:
    jmp.w ObjectHandleNext

; @routine C0:7B0C ObjectCmdMaybeJumpBack
; WHAT IT DOES: Script command $FA: jumps back in the script half of the time.
; HOW: A random number of $80 or more jumps, any other steps over the operand.
; WAITS: no.
; Entry: A, whose high byte is 0, and the object, also at $DA. Exit: A.
    %at($C07B0C, $C07B0C)
ObjectCmdMaybeJumpBack:
    jsr.w FieldRandom
    cmp.b #$80
    bcs ObjectCmdJumpBack
    jsr.w ObjectScriptStep
    jmp.w ObjectScriptNext

; @routine C0:7B19 ObjectCmdMaybeJumpAhead
; WHAT IT DOES: Script command $FB: jumps ahead in the script half of the time.
; HOW: A random number of $80 or more jumps, any other steps over the operand.
; WAITS: no.
; Entry: A, whose high byte is 0, and the object, also at $DA. Exit: A.
    %at($C07B19, $C07B19)
ObjectCmdMaybeJumpAhead:
    jsr.w FieldRandom
    cmp.b #$80
    bcs ObjectCmdJumpAhead
    jsr.w ObjectScriptStep
    jmp.w ObjectScriptNext

; @routine C0:7B26 ObjectCmdJumpBack
; WHAT IT DOES: Script command $FC: jumps back in the script.
; HOW: Takes the byte after the command from the 24-bit place of the command itself, and
; reads on there in the same turn.
; WAITS: no.
; Entry: A, of which only the high byte lives on; the object at $DA. Exit: A.
    %at($C07B26, $C07B26)
ObjectCmdJumpBack:
    ldy.w #$0001
    lda.b [field_scratch_pointer],y
    sta.b field_scratch_1
    ldy.b current_object
    lda.w object_script,y
    sec
    sbc.b field_scratch_1
    sta.w object_script,y
    lda.w object_script+1,y
    sbc.b #$00
    sta.w object_script+1,y
    lda.w object_script+2,y
    sbc.b #$00
    sta.w object_script+2,y
    jmp.w ObjectMoveScript

; @routine C0:7B4B ObjectCmdJumpAhead
; WHAT IT DOES: Script command $FD: jumps ahead in the script.
; HOW: Adds the byte after the command to the 24-bit place of the command itself, and
; reads on there in the same turn.
; WAITS: no.
; Entry: A, of which only the high byte lives on; the object at $DA. Exit: A.
    %at($C07B4B, $C07B4B)
ObjectCmdJumpAhead:
    ldy.w #$0001
    lda.b [field_scratch_pointer],y
    sta.b field_scratch_1
    ldy.b current_object
    lda.w object_script,y
    clc
    adc.b field_scratch_1
    sta.w object_script,y
    lda.w object_script+1,y
    adc.b #$00
    sta.w object_script+1,y
    lda.w object_script+2,y
    adc.b #$00
    sta.w object_script+2,y
    jmp.w ObjectMoveScript

; @routine C0:7B70 ObjectCmdEnd
; WHAT IT DOES: Script command $FF: ends the script.
; HOW: Clears the object's place in its script and its way of moving, and stops it, and the
; screen with it. Ends the turn.
; WAITS: no.
; Entry: the object. Exit: A.
    %at($C07B70, $C07B70)
ObjectCmdEnd:
    tdc
    sta.w object_script+2,y
    lda.w object_movement,y
    and.b #$F0
    sta.w object_movement,y
    rep #$20
    tdc
    sta.w object_speed_x,y
    sta.w object_speed_y,y
    sta.w object_script,y
    sep #$20
    cpy.w #$07B0
    beq .L1
    cpy.w leader_object
    bne .L2
.L1:
    jsr.w ScrollFollowObject
.L2:
    jmp.w ObjectHandleNext
