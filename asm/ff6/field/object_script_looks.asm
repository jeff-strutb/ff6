; Object script commands for how an object looks and is shown.

; @routine C0:787B ObjectCmdWalkPicturesOn
; WHAT IT DOES: Script command $C6: sets bit 0 of the object's $0868, moving pictures while it walks.
; HOW: Sets the bit, then the next command.
; WAITS: no.
; Entry: the object. Exit: A.
    %at($C0787B, $C0787B)
ObjectCmdWalkPicturesOn:
    lda.w object_look,y
    ora.b #$01
    sta.w object_look,y
    jmp.w ObjectScriptNext

; @routine C0:7886 ObjectCmdWalkPicturesOff
; WHAT IT DOES: Script command $C7: clears bit 0 of the object's $0868 again.
; HOW: Clears the bit, then the next command.
; WAITS: no.
; Entry: the object. Exit: A.
    %at($C07886, $C07886)
ObjectCmdWalkPicturesOff:
    lda.w object_look,y
    and.b #$FE
    sta.w object_look,y
    jmp.w ObjectScriptNext

; @routine C0:7891 ObjectCmdSetLayer
; WHAT IT DOES: Script command $C8: fixes the layer the object is drawn in, whatever the ground.
; HOW: The byte after the command goes to bits 1 and 2 of $0868; 0 lets the ground decide.
; It is not cut to two bits.
; WAITS: no.
; Entry: the object at $DA. Exit: A.
    %at($C07891, $C07891)
ObjectCmdSetLayer:
    ldy.w #$0001
    lda.b [field_scratch_pointer],y
    asl a
    sta.b field_scratch_1
    ldy.b current_object
    lda.w object_look,y
    and.b #$F9
    ora.b field_scratch_1
    sta.w object_look,y
    jsr.w ObjectScriptStep
    jmp.w ObjectScriptNext

; @routine C0:78AB ObjectCmdFaceUp
; WHAT IT DOES: Script command $CC: the object turns up.
; HOW: Direction 0 and its standing picture.
; WAITS: no.
; Entry: the object. Exit: A.
    %at($C078AB, $C078AB)
ObjectCmdFaceUp:
    tdc
    sta.w object_facing,y
    lda.b #$04
    sta.w object_pose,y
    jmp.w ObjectScriptNext

; @routine C0:78B7 ObjectCmdFaceRight
; WHAT IT DOES: Script command $CD: the object turns right.
; HOW: Direction 1; the picture is the left one with bit 6 set, which mirrors it.
; WAITS: no.
; Entry: the object. Exit: A.
    %at($C078B7, $C078B7)
ObjectCmdFaceRight:
    lda.b #$01
    sta.w object_facing,y
    lda.b #$47
    sta.w object_pose,y
    jmp.w ObjectScriptNext

; @routine C0:78C4 ObjectCmdFaceDown
; WHAT IT DOES: Script command $CE: the object turns down.
; HOW: Direction 2 and its standing picture.
; WAITS: no.
; Entry: the object. Exit: A.
    %at($C078C4, $C078C4)
ObjectCmdFaceDown:
    lda.b #$02
    sta.w object_facing,y
    lda.b #$01
    sta.w object_pose,y
    jmp.w ObjectScriptNext

; @routine C0:78D1 ObjectCmdFaceLeft
; WHAT IT DOES: Script command $CF: the object turns left.
; HOW: Direction 3 and its standing picture.
; WAITS: no.
; Entry: the object. Exit: A.
    %at($C078D1, $C078D1)
ObjectCmdFaceLeft:
    lda.b #$03
    sta.w object_facing,y
    lda.b #$07
    sta.w object_pose,y
    jmp.w ObjectScriptNext

; @routine C0:78DE ObjectCmdShow
; WHAT IT DOES: Script command $D0: shows the object.
; HOW: Sets bit 7 of $0867, lets the ground decide the layer again and puts both halves in
; the middle one. A character's flags in the party data are changed too. Original bug: if
; the object is shown already, the way out pulls a register that was never pushed, and the
; return address is lost; here the script simply goes on.
; WAITS: no.
; Entry: the object. Exit: A.
    %at($C078DE, $C078DE)
ObjectCmdShow:
    lda.w object_flags,y
    bmi .L1
    ora.b #$80
    sta.w object_flags,y
    lda.w object_look,y
    and.b #$F9
    sta.w object_look,y
    lda.w object_upper_attributes,y
    and.b #$CF
    ora.b #$20
    sta.w object_upper_attributes,y
    lda.w object_lower_attributes,y
    and.b #$CF
    ora.b #$20
    sta.w object_lower_attributes,y
    phy
    sty.w WRDIVL
    lda.b #$29
    sta.w WRDIVB
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    ldy.w RDDIVL
    cpy.w #$0010
    bcs .L1
    lda.w character_flags,y
    ora.b #$80
    sta.w character_flags,y
.L1:
    ply
    jmp.w ObjectScriptNext

; @routine C0:7928 ObjectCmdHide
; WHAT IT DOES: Script command $D1: hides the object.
; HOW: Clears bit 7 of $0867, both its present and its kept way of moving, and its mark in the map
; of who stands where. A character's flags in the party data are changed too.
; WAITS: no.
; Entry: the object. Exit: A.
    %at($C07928, $C07928)
ObjectCmdHide:
    lda.w object_flags,y
    and.b #$7F
    sta.w object_flags,y
    tdc
    sta.w object_movement_kept,y
    lda.w object_movement,y
    and.b #$F0
    sta.w object_movement,y
    ldx.w object_tile_x,y
    lda.b #$FF
    sta.l object_on_tile,x
    phy
    sty.w WRDIVL
    lda.b #$29
    sta.w WRDIVB
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    ldy.w RDDIVL
    cpy.w #$0010
    bcs .L1
    lda.w character_flags,y
    and.b #$7F
    sta.w character_flags,y
.L1:
    ply
    jmp.w ObjectScriptNext

; @routine C0:7A05 ObjectCmdSetVehicle
; WHAT IT DOES: Script command $C9: sets the top three bits of the object's $0868, what it rides.
; HOW: Takes them from the byte after the command and only adds them; none is cleared.
; WAITS: no.
; Entry: the object at $DA. Exit: A.
    %at($C07A05, $C07A05)
ObjectCmdSetVehicle:
    ldy.w #$0001
    lda.b [field_scratch_pointer],y
    and.b #$E0
    sta.b field_scratch_1
    ldy.b current_object
    lda.w object_look,y
    ora.b field_scratch_1
    sta.w object_look,y
    jsr.w ObjectScriptStep
    jmp.w ObjectScriptNext
