; Setting up a map's objects: from their records in ROM into the table of
; objects, and onto the map of who stands where.

; @routine C0:520C ObjectResetCharacterFlags
; WHAT IT DOES: Turns the walking pictures of the 16 characters' objects on
; and takes a fixed drawing priority away from them.
; HOW: Bit $01 of $0868 is set, bits $06 are cleared, the rest stays.
; WAITS: no.
; Entry: nothing. Exit: A 0.
    %at($C0520C, $C0520C)
ObjectResetCharacterFlags:
    ldy.b zero_word
.L1:
    lda.w object_look,y
    and.b #$F8
    ora.b #$01
    sta.w object_look,y
    rep #$21
    tya
    adc.w #$0029
    tay
    tdc
    sep #$20
    cpy.w #$0290
    bne .L1
    rts

; @routine C0:5228 ObjectResetShownFlags
; WHAT IT DOES: Sets the flags that say which map objects are there to what
; they are in a new game.
; HOW: Copies 128 bytes, 1024 flags, from C0:E0A0.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C05228, $C05228)
ObjectResetShownFlags:
    ldx.b zero_word
.L1:
    lda.l object_shown_flags_new_game,x
    sta.w object_shown_flags,x
    inx
    cpx.w #$0080
    bne .L1
    rts

; @routine C0:5238 ObjectMarkPlacesAll
; WHAT IT DOES: Marks on the map of who stands where every object that is in
; somebody's way.
; HOW: A place at $2000 gets the object's number times two. Left out are
; objects of another map, hidden ones, those that belong to the second layer,
; the special ones and those drawn over or under the rest. The leader comes
; last, by itself, unless it is under a bridge; its number is found with the
; divider, which has the time of the work between.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C05238, $C05238)
ObjectMarkPlacesAll:
    ldy.b zero_word
    stz.b field_scratch_1+1
.L1:
    cpy.w leader_object
    beq .L2
    ldx.w object_map,y
    cpx.w map_number
    bne .L2
    lda.w object_flags,y
    bpl .L2
    lda.w object_movement,y
    bmi .L2
    lda.w object_look,y
    and.b #$E0
    cmp.b #$80
    beq .L2
    lda.w object_draw_flags,y
    and.b #$C0
    bne .L2
    jsr.w ObjectFindTile
    ldx.w object_tile_x,y
    lda.b field_scratch_1+1
    sta.l object_on_tile,x
.L2:
    inc.b field_scratch_1+1
    inc.b field_scratch_1+1
    rep #$21
    tya
    adc.w #$0029
    tay
    tdc
    sep #$20
    cpy.w #$07B0
    bne .L1
    ldy.w leader_object
    sty.w WRDIVL
    lda.b #$29
    sta.w WRDIVB
    lda.b leader_tile_floors
    and.b #$04
    beq .L3
    lda.b party_level
    cmp.b #$02
    beq .L4
.L3:
    jsr.w ObjectFindTile
    ldx.w object_tile_x,y
    lda.w RDDIVL
    asl a
    sta.l object_on_tile,x
.L4:
    rts

; @routine C0:52A8 ObjectLoadMapObjects
; WHAT IT DOES: Fills the objects after the 16 characters from the map's
; records, and counts them at $078F.
; HOW: The records are nine bytes each at C4:1A10 plus the map's pointer in
; the table that starts there; they end where the next map's begin. Each one
; gives the event started by talking to it (or, for the special kind, how it
; is drawn), palette, flag, place, speed, graphics, way of moving, vehicle,
; priority and facing. An object whose flag is not set is loaded as absent.
; The objects that are left over lose their two top bits in $0867. At the end
; the list of objects to move and draw is made anew.
; WAITS: no.
; Entry: nothing. Exit: A twice the number of objects on that list, as the
; routine that makes it leaves it.
    %at($C052A8, $C052A8)
ObjectLoadMapObjects:
    ldx.b zero_word
.L1:
    stz.w map_object_records,x
    inx
    cpx.w #$03D8
    bne .L1
    stz.w map_object_count
    rep #$20
    lda.b map_number
    asl a
    tax
    lda.l map_object_lists+2,x
    sta.b field_scratch_3
    lda.l map_object_lists,x
    tax
    tdc
    sep #$20
    ldy.w #$0290
    cpx.b field_scratch_3
    bne .L2
    jmp.w .L5
.L2:
    lda.l map_object_lists,x
    sta.w object_event,y
    lda.l map_object_lists+1,x
    sta.w object_event+1,y
    lda.l map_object_lists+2,x
    and.b #$03
    sta.w object_event+2,y
    lda.l map_object_lists+2,x
    and.b #$1C
    lsr a
    sta.w object_upper_attributes,y
    sta.w object_lower_attributes,y
    lda.l map_object_lists+2,x
    and.b #$20
    asl a
    asl a
    sta.w object_movement,y
    rep #$20
    lda.l map_object_lists+2,x
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    sep #$20
    phx
    phy
    jsr.w FieldTestEventFlagFrom300
    ply
    plx
    cmp.b #$00
    beq .L3
    lda.b #$C0
.L3:
    sta.w object_flags,y
    lda.l map_object_lists+4,x
    and.b #$80
    sta.w object_look,y
    rep #$20
    lda.l map_object_lists+4,x
    and.w #$007F
    asl a
    asl a
    asl a
    asl a
    sta.w object_x,y
    lda.l map_object_lists+5,x
    and.w #$003F
    asl a
    asl a
    asl a
    asl a
    sta.w object_y,y
    tdc
    sep #$20
    sta.w object_x_part,y
    sta.w object_y_part,y
    sta.w object_height,y
    sta.w object_height+1,y
    sta.w object_jump_count,y
    lda.l map_object_lists+5,x
    and.b #$C0
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    sta.w object_speed,y
    lda.l map_object_lists+6,x
    sta.w object_character,y
    sta.w object_picture_set,y
    lda.l map_object_lists+7,x
    and.b #$0F
    ora.w object_movement,y
    sta.w object_movement,y
    lda.l map_object_lists+7,x
    and.b #$30
    asl a
    asl a
    sta.w object_draw_flags,y
    lda.l map_object_lists+7,x
    and.b #$C0
    lsr a
    ora.w object_look,y
    sta.w object_look,y
    lda.l map_object_lists+8,x
    and.b #$03
    sta.w object_facing,y
    phx
    tax
    lda.l standing_pictures,x
    sta.w object_pose,y
    sta.w object_pose_drawn,y
    plx
    lda.l map_object_lists+8,x
    and.b #$04
    asl a
    asl a
    asl a
    ora.w object_movement,y
    sta.w object_movement,y
    lda.l map_object_lists+8,x
    and.b #$18
    lsr a
    lsr a
    sta.b field_scratch_1
    lda.w object_look,y
    and.b #$F9
    ora.b field_scratch_1
    sta.w object_look,y
    lda.l map_object_lists+8,x
    and.b #$E0
    beq .L4
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    ora.w object_draw_flags,y
    sta.w object_draw_flags,y
    lda.l map_object_lists+8,x
    and.b #$03
    asl a
    asl a
    asl a
    ora.w object_draw_flags,y
    ora.b #$20
    sta.w object_draw_flags,y
    bra .L4
.L4:
    rep #$20
    lda.b map_number
    sta.w object_map,y
    tdc
    sep #$20
    tdc
    sta.w object_direction,y
    sta.w object_steps_left,y
    sta.w object_wait,y
    lda.w object_look,y
    ora.b #$01
    sta.w object_look,y
    phx
    jsr.w ObjectFindTile
    jsr.w ObjectPriorityFromTile
    plx
    inc.w map_object_count
    rep #$21
    tya
    adc.w #$0029
    tay
    txa
    clc
    adc.w #$0009
    tax
    tdc
    sep #$20
    cpx.b field_scratch_3
    beq .L5
    jmp.w .L2
.L5:
    cpy.w #$07B0
    beq .L7
.L6:
    lda.w object_flags,y
    and.b #$3F
    sta.w object_flags,y
    rep #$21
    tya
    adc.w #$0029
    tay
    tdc
    sep #$20
    cpy.w #$07B0
    bne .L6
.L7:
    jsr.w ObjectBuildOrder
    rts

; @routine C0:5617 ObjectPriorityFromTile
; WHAT IT DOES: Sets how an object is drawn against the map from the tile it
; stands on, when it is put there.
; HOW: The lower half always gets the normal priority. The upper half gets
; the normal one on the upper floor, the lower floor or where both meet
; (floor bits 1, 2 and 3), else the high one. The floor bits are kept at
; $0888.
; WAITS: no.
; Entry: A, whose high byte takes part in the index and is 0 in the game; Y
; the object, with its place at $087A worked out. Exit: nothing.
    %at($C05617, $C05617)
ObjectPriorityFromTile:
    lda.w object_lower_attributes,y
    and.b #$CF
    ora.b #$20
    sta.w object_lower_attributes,y
    ldx.w object_tile_x,y
    lda.l layer1_layout,x
    tax
    lda.l tile_floors,x
    and.b #$07
    sta.w object_level,y
    cmp.b #$01
    beq .L1
    cmp.b #$02
    beq .L2
    cmp.b #$03
    beq .L3
    lda.w object_upper_attributes,y
    and.b #$CF
    ora.b #$30
    sta.w object_upper_attributes,y
    rts
.L1:
    lda.w object_upper_attributes,y
    and.b #$CF
    ora.b #$20
    sta.w object_upper_attributes,y
    rts
.L2:
    lda.w object_upper_attributes,y
    and.b #$CF
    ora.b #$20
    sta.w object_upper_attributes,y
    rts
.L3:
    lda.w object_upper_attributes,y
    and.b #$CF
    ora.b #$20
    sta.w object_upper_attributes,y
    rts
