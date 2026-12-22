; Drawing somebody who rides: the walking armor, the raft and the chocobo.

; @routine C0:5D57 ObjectDrawWalkingArmor
; WHAT IT DOES: Draws an object that rides in a suit of walking armor: the
; rider's upper half and the four quarters of the machine.
; HOW: Leaves the object out if it is off the screen. The machine's tiles come
; from four tables, eight bytes to a facing, two to a step; the step is the
; place along the way it walks, in units of 8 pixels, so the legs keep time with
; the ground. The rider bobs one pixel on every other 8. The rider is sent below
; the picture if bit 7 of the object's second flag byte is clear. The sixth
; sprite of the slot is not used and is hidden.
; WAITS: no.
; Entry: a, only its high byte counts (it is the high byte of a table index);
; the object's offset. Exit: as the next object's drawing leaves it.
    %at($C05D57, $C05D57)
ObjectDrawWalkingArmor:
    lda.w object_tile_slot,y
    tax
    lda.l tile_slot_tiles,x
    sta.b field_scratch_1
    rep #$20
    lda.w object_x,y
    sec
    sbc.b layer1_scroll_x
    sta.b field_scratch_3
    clc
    adc.w #$0010
    sta.b field_scratch_4
    lda.w object_y,y
    clc
    sbc.b layer1_scroll_y
    sec
    sbc.b shake_objects
    sec
    sbc.w #$0008
    sta.b field_scratch_7
    sbc.w #$0010
    sta.b field_scratch_6
    sbc.w #$0006
    sta.b field_scratch_5
    clc
    adc.w #$001E
    sep #$20
    xba
    beq .L1
    jmp.w SpriteBuildLoopEnd
.L1:
    tdc
    ldy.b field_scratch_3
    cpy.w #$0120
    bcc .L2
    cpy.w #$FFE0
    bcs .L2
    jmp.w SpriteBuildLoopEnd
.L2:
    rep #$20
    lda.b middle_sprite_slot
    sec
    sbc.w #$000C
    sta.b middle_sprite_slot
    tdc
    sep #$20
    ldy.b middle_sprite_slot
    rep #$20
    lda.b field_scratch_3
    clc
    adc.w #$0008
    sta.b field_scratch_pointer
    tdc
    sep #$20
    lda.b field_scratch_pointer
    sta.w sprite_table+64,y
    jsr.w ObjectSetNinthBitUpper
    iny
    iny
    iny
    iny
    rep #$20
    lda.b field_scratch_3
    sta.b field_scratch_pointer
    tdc
    sep #$20
    lda.b field_scratch_pointer
    sta.w sprite_table+64,y
    jsr.w ObjectSetNinthBitUpper
    iny
    iny
    iny
    iny
    rep #$20
    lda.b field_scratch_4
    sta.b field_scratch_pointer
    tdc
    sep #$20
    lda.b field_scratch_pointer
    sta.w sprite_table+64,y
    jsr.w ObjectSetNinthBitUpper
    ldy.b middle_sprite_slot
    rep #$20
    lda.b field_scratch_3
    sta.b field_scratch_pointer
    tdc
    sep #$20
    lda.b field_scratch_pointer
    sta.w sprite_table+256,y
    jsr.w ObjectSetNinthBitLower
    iny
    iny
    iny
    iny
    rep #$20
    lda.b field_scratch_4
    sta.b field_scratch_pointer
    tdc
    sep #$20
    lda.b field_scratch_pointer
    sta.w sprite_table+256,y
    jsr.w ObjectSetNinthBitLower
    ldy.b middle_sprite_slot
    lda.b field_scratch_6
    sta.w sprite_table+69,y
    sta.w sprite_table+73,y
    lda.b field_scratch_7
    sta.w sprite_table+257,y
    sta.w sprite_table+261,y
    ldy.b current_object
    lda.w object_facing,y
    cmp.b #$01
    beq .L3
    lda.w object_lower_attributes,y
    and.b #$0E
    ora.b #$20
    bra .L4
.L3:
    lda.w object_lower_attributes,y
    and.b #$0E
    ora.b #$60
.L4:
    ldy.b middle_sprite_slot
    sta.w sprite_table+67,y
    lda.b field_scratch_1
    sta.w sprite_table+66,y
    ldy.b current_object
    lda.w object_facing,y
    asl a
    asl a
    asl a
    sta.b field_scratch_1
    ldx.w object_speed_x,y
    beq .L5
    lda.w object_x,y
    bra .L6
.L5:
    lda.w object_y,y
.L6:
    lsr a
    lsr a
    sta.b field_scratch_1+1
    and.b #$06
    clc
    adc.b field_scratch_1
    tax
    ldy.b middle_sprite_slot
    lda.b field_scratch_1+1
    lsr a
    and.b #$01
    clc
    adc.b field_scratch_5
    sta.w sprite_table+65,y
    rep #$20
    lda.l armor_upper_left_tiles,x
    sta.w sprite_table+70,y
    lda.l armor_upper_right_tiles,x
    sta.w sprite_table+74,y
    lda.l armor_lower_left_tiles,x
    sta.w sprite_table+258,y
    lda.l armor_lower_right_tiles,x
    sta.w sprite_table+262,y
    tdc
    sep #$20
    lda.b #$EF
    sta.w sprite_table+265,y
    ldy.b current_object
    lda.w object_look,y
    bmi .L7
    ldy.b middle_sprite_slot
    lda.b #$EF
    sta.w sprite_table+65,y
.L7:
    jmp.w SpriteBuildLoopEnd

; @routine C0:5F36 ObjectDrawRaft
; WHAT IT DOES: Draws an object that rides on the raft: the rider's two halves
; and the four quarters of the raft.
; HOW: As the walking armor, but the whole rider stands on the raft and
; the four tables have one picture to a facing; nothing moves with the way gone.
; The rider's halves are sent below the picture if bit 7 of the object's second
; flag byte is clear.
; WAITS: no.
; Entry: a, only its high byte counts; the object's offset. Exit: as the next
; object's drawing leaves it.
    %at($C05F36, $C05F36)
ObjectDrawRaft:
    lda.w object_tile_slot,y
    tax
    lda.l tile_slot_tiles,x
    sta.b field_scratch_1
    rep #$20
    lda.w object_x,y
    sec
    sbc.b layer1_scroll_x
    sta.b field_scratch_3
    clc
    adc.w #$0010
    sta.b field_scratch_4
    lda.w object_y,y
    clc
    sbc.b layer1_scroll_y
    sec
    sbc.b shake_objects
    sec
    sbc.w #$0008
    sta.b field_scratch_7
    sbc.w #$0010
    sta.b field_scratch_6
    sbc.w #$0008
    sta.b field_scratch_5
    clc
    adc.w #$001E
    sep #$20
    xba
    beq .L1
    jmp.w SpriteBuildLoopEnd
.L1:
    tdc
    ldy.b field_scratch_3
    cpy.w #$0120
    bcc .L2
    cpy.w #$FFE0
    bcs .L2
    jmp.w SpriteBuildLoopEnd
.L2:
    rep #$20
    lda.b middle_sprite_slot
    sec
    sbc.w #$000C
    sta.b middle_sprite_slot
    tdc
    sep #$20
    ldy.b middle_sprite_slot
    rep #$20
    lda.b field_scratch_3
    clc
    adc.w #$0008
    sta.b field_scratch_pointer
    tdc
    sep #$20
    lda.b field_scratch_pointer
    sta.w sprite_table+64,y
    jsr.w ObjectSetNinthBitUpper
    iny
    iny
    iny
    iny
    rep #$20
    lda.b field_scratch_3
    clc
    adc.w #$0008
    sta.b field_scratch_pointer
    tdc
    sep #$20
    lda.b field_scratch_pointer
    sta.w sprite_table+64,y
    jsr.w ObjectSetNinthBitUpper
    iny
    iny
    iny
    iny
    rep #$20
    lda.b field_scratch_3
    sta.b field_scratch_pointer
    tdc
    sep #$20
    lda.b field_scratch_pointer
    sta.w sprite_table+64,y
    jsr.w ObjectSetNinthBitUpper
    ldy.b middle_sprite_slot
    rep #$20
    lda.b field_scratch_4
    sta.b field_scratch_pointer
    tdc
    sep #$20
    lda.b field_scratch_pointer
    sta.w sprite_table+256,y
    jsr.w ObjectSetNinthBitLower
    iny
    iny
    iny
    iny
    rep #$20
    lda.b field_scratch_3
    sta.b field_scratch_pointer
    tdc
    sep #$20
    lda.b field_scratch_pointer
    sta.w sprite_table+256,y
    jsr.w ObjectSetNinthBitLower
    iny
    iny
    iny
    iny
    rep #$20
    lda.b field_scratch_4
    sta.b field_scratch_pointer
    tdc
    sep #$20
    lda.b field_scratch_pointer
    sta.w sprite_table+256,y
    jsr.w ObjectSetNinthBitLower
    ldy.b middle_sprite_slot
    lda.b field_scratch_6
    sta.w sprite_table+73,y
    sta.w sprite_table+257,y
    lda.b field_scratch_7
    sta.w sprite_table+261,y
    sta.w sprite_table+265,y
    ldy.b current_object
    lda.w object_facing,y
    cmp.b #$01
    beq .L3
    lda.w object_lower_attributes,y
    and.b #$0E
    ora.b #$20
    bra .L4
.L3:
    lda.w object_lower_attributes,y
    and.b #$0E
    ora.b #$60
.L4:
    ldy.b middle_sprite_slot
    sta.w sprite_table+67,y
    sta.w sprite_table+71,y
    lda.b field_scratch_1
    sta.w sprite_table+66,y
    inc a
    inc a
    sta.w sprite_table+70,y
    ldy.b current_object
    lda.w object_facing,y
    asl a
    tax
    ldy.b middle_sprite_slot
    lda.b field_scratch_5
    sta.w sprite_table+65,y
    clc
    adc.b #$10
    sta.w sprite_table+69,y
    rep #$20
    lda.l raft_upper_left_tiles,x
    sta.w sprite_table+74,y
    lda.l raft_upper_right_tiles,x
    sta.w sprite_table+258,y
    lda.l raft_lower_left_tiles,x
    sta.w sprite_table+262,y
    lda.l raft_lower_right_tiles,x
    sta.w sprite_table+266,y
    tdc
    sep #$20
    ldy.b current_object
    lda.w object_look,y
    bmi .L5
    ldy.b middle_sprite_slot
    lda.b #$EF
    sta.w sprite_table+65,y
    sta.w sprite_table+69,y
.L5:
    jmp.w SpriteBuildLoopEnd

; @routine C0:60BA ObjectDrawChocobo
; WHAT IT DOES: Draws an object that rides a chocobo.
; HOW: Leaves the object out if it is off the screen. One of four steps is
; picked by the place along the way it goes, in units of 8 pixels. Going up or
; down the bird is one column wide and has a small piece that sways; going left
; or right it is two wide, and the rider sits 3 pixels back from the middle and
; shows both halves. The step tables of the rider's bob are shared by left and
; right. The rider is sent below the picture if bit 7 of the object's second flag
; byte is clear.
; WAITS: no.
; Entry: a, only its high byte counts; the object's offset. Exit: as the next
; object's drawing leaves it.
    %at($C060BA, $C060BA)
ObjectDrawChocobo:
    lda.w object_tile_slot,y
    tax
    lda.l tile_slot_tiles,x
    sta.b field_scratch_1
    inc a
    inc a
    sta.b field_scratch_2
    ldx.w object_speed_x,y
    beq .L1
    lda.w object_x,y
    bra .L2
.L1:
    lda.w object_y,y
.L2:
    lsr a
    lsr a
    and.b #$06
    tax
    rep #$20
    lda.w object_x,y
    sec
    sbc.b layer1_scroll_x
    sta.b field_scratch_4
    clc
    adc.w #$0008
    sta.b field_scratch_3
    lda.w object_y,y
    clc
    sbc.b layer1_scroll_y
    sec
    sbc.b shake_objects
    sec
    sbc.w #$0008
    sta.b field_scratch_7
    sbc.w #$0010
    sta.b field_scratch_6
    sbc.w #$0004
    sta.b field_scratch_5
    clc
    adc.w #$001C
    sep #$20
    xba
    beq .L3
    jmp.w SpriteBuildLoopEnd
.L3:
    tdc
    ldy.b field_scratch_3
    cpy.w #$0120
    bcc .L4
    cpy.w #$FFE0
    bcs .L4
    jmp.w SpriteBuildLoopEnd
.L4:
    rep #$20
    lda.b middle_sprite_slot
    sec
    sbc.w #$000C
    sta.b middle_sprite_slot
    tdc
    sep #$20
    ldy.b current_object
    lda.w object_facing,y
    beq .L7
    dec a
    bne .L5
    jmp.w .L11
.L5:
    dec a
    bne .L6
    jmp.w .L9
.L6:
    jmp.w .L13
.L7:
    ldy.b field_scratch_3
    sty.b field_scratch_pointer
    ldy.b middle_sprite_slot
    jsr.w ObjectSetNinthBitLower
    iny
    iny
    iny
    iny
    jsr.w ObjectSetNinthBitUpper
    iny
    iny
    iny
    iny
    jsr.w ObjectSetNinthBitUpper
    ldy.b middle_sprite_slot
    rep #$20
    lda.b field_scratch_3
    clc
    adc.l chocobo_behind_sway_x,x
    sta.b field_scratch_pointer
    sep #$20
    sta.w sprite_table+64,y
    tdc
    jsr.w ObjectSetNinthBitUpper
    lda.b field_scratch_6
    clc
    adc.l chocobo_behind_sway_y,x
    sta.w sprite_table+65,y
    rep #$20
    lda.l chocobo_behind_sway_tiles,x
    sta.w sprite_table+66,y
    lda.l chocobo_behind_upper_tiles,x
    sta.w sprite_table+74,y
    lda.l chocobo_behind_lower_tiles,x
    sta.w sprite_table+258,y
    tdc
    sep #$20
    ldy.b current_object
    lda.w object_lower_attributes,y
    and.b #$0E
    ora.l chocobo_behind_rider_attributes,x
    ldy.b middle_sprite_slot
    sta.w sprite_table+71,y
    lda.b field_scratch_1
    sta.w sprite_table+70,y
    lda.b field_scratch_3
    sta.w sprite_table+68,y
    sta.w sprite_table+72,y
    sta.w sprite_table+256,y
    lda.b field_scratch_5
    clc
    adc.l chocobo_behind_bob,x
    sta.w sprite_table+69,y
    lda.b field_scratch_6
    sta.w sprite_table+73,y
    lda.b field_scratch_7
    sta.w sprite_table+257,y
    lda.b #$EF
    sta.w sprite_table+261,y
    sta.w sprite_table+265,y
    ldy.b current_object
    lda.w object_look,y
    bmi .L8
    ldy.b middle_sprite_slot
    lda.b #$EF
    sta.w sprite_table+69,y
.L8:
    jmp.w .L14
    %at($C06218, $C06218)
.L9:
    ldy.b field_scratch_3
    sty.b field_scratch_pointer
    ldy.b middle_sprite_slot
    jsr.w ObjectSetNinthBitUpper
    jsr.w ObjectSetNinthBitLower
    iny
    iny
    iny
    iny
    jsr.w ObjectSetNinthBitUpper
    iny
    iny
    iny
    iny
    jsr.w ObjectSetNinthBitUpper
    ldy.b middle_sprite_slot
    rep #$20
    lda.b field_scratch_3
    clc
    adc.l chocobo_front_sway_x,x
    sta.b field_scratch_pointer
    sep #$20
    sta.w sprite_table+64,y
    tdc
    jsr.w ObjectSetNinthBitUpper
    lda.b field_scratch_6
    clc
    adc.l chocobo_front_sway_y,x
    sta.w sprite_table+65,y
    rep #$20
    lda.l chocobo_front_sway_tiles,x
    sta.w sprite_table+66,y
    lda.l chocobo_front_upper_tiles,x
    sta.w sprite_table+74,y
    lda.l chocobo_front_lower_tiles,x
    sta.w sprite_table+258,y
    tdc
    sep #$20
    ldy.b current_object
    lda.w object_lower_attributes,y
    and.b #$0E
    ora.l chocobo_front_rider_attributes,x
    ldy.b middle_sprite_slot
    sta.w sprite_table+71,y
    lda.b field_scratch_1
    sta.w sprite_table+70,y
    lda.b field_scratch_3
    sta.w sprite_table+68,y
    sta.w sprite_table+72,y
    sta.w sprite_table+256,y
    lda.b field_scratch_5
    clc
    adc.l chocobo_front_bob,x
    sta.w sprite_table+69,y
    lda.b field_scratch_6
    sta.w sprite_table+73,y
    lda.b field_scratch_7
    sta.w sprite_table+257,y
    lda.b #$EF
    sta.w sprite_table+261,y
    sta.w sprite_table+265,y
    ldy.b current_object
    lda.w object_look,y
    bmi .L10
    ldy.b middle_sprite_slot
    lda.b #$EF
    sta.w sprite_table+69,y
.L10:
    jmp.w .L14
    %at($C062F1, $C062F1)
.L11:
    ldy.b middle_sprite_slot
    rep #$20
    lda.b field_scratch_3
    sec
    sbc.w #$0003
    sta.b field_scratch_pointer
    tdc
    sep #$20
    lda.b field_scratch_pointer
    sta.w sprite_table+64,y
    jsr.w ObjectSetNinthBitUpper
    iny
    iny
    iny
    iny
    sta.w sprite_table+64,y
    jsr.w ObjectSetNinthBitUpper
    iny
    iny
    iny
    iny
    rep #$20
    lda.b field_scratch_4
    clc
    adc.w #$0010
    sta.b field_scratch_pointer
    tdc
    sep #$20
    lda.b field_scratch_pointer
    sta.w sprite_table+64,y
    jsr.w ObjectSetNinthBitUpper
    ldy.b middle_sprite_slot
    sta.w sprite_table+256,y
    jsr.w ObjectSetNinthBitLower
    iny
    iny
    iny
    iny
    rep #$20
    lda.b field_scratch_4
    sta.b field_scratch_pointer
    tdc
    sep #$20
    lda.b field_scratch_pointer
    sta.w sprite_table+256,y
    jsr.w ObjectSetNinthBitLower
    iny
    iny
    iny
    iny
    sta.w sprite_table+256,y
    jsr.w ObjectSetNinthBitLower
    ldy.b middle_sprite_slot
    lda.b field_scratch_5
    clc
    adc.l chocobo_side_bob,x
    sta.w sprite_table+65,y
    clc
    adc.b #$10
    sta.w sprite_table+69,y
    ldy.b current_object
    lda.w object_lower_attributes,y
    and.b #$0E
    ora.b #$60
    ldy.b middle_sprite_slot
    sta.w sprite_table+67,y
    sta.w sprite_table+71,y
    lda.b field_scratch_1
    sta.w sprite_table+66,y
    lda.b field_scratch_2
    sta.w sprite_table+70,y
    lda.b field_scratch_6
    sta.w sprite_table+73,y
    sta.w sprite_table+265,y
    clc
    adc.b #$10
    sta.w sprite_table+257,y
    sta.w sprite_table+261,y
    rep #$20
    lda.l chocobo_right_upper_right_tiles,x
    sta.w sprite_table+74,y
    lda.l chocobo_right_upper_left_tiles,x
    sta.w sprite_table+266,y
    lda.l chocobo_right_lower_right_tiles,x
    sta.w sprite_table+258,y
    lda.l chocobo_right_lower_left_tiles,x
    sta.w sprite_table+262,y
    tdc
    sep #$20
    ldy.b current_object
    lda.w object_look,y
    bmi .L12
    ldy.b middle_sprite_slot
    lda.b #$EF
    sta.w sprite_table+65,y
    sta.w sprite_table+69,y
.L12:
    jmp.w .L14
    %at($C063ED, $C063ED)
.L13:
    ldy.b middle_sprite_slot
    rep #$20
    lda.b field_scratch_3
    clc
    adc.w #$0003
    sta.b field_scratch_pointer
    clc
    adc.w #$0008
    tdc
    sep #$20
    lda.b field_scratch_pointer
    sta.w sprite_table+64,y
    jsr.w ObjectSetNinthBitUpper
    iny
    iny
    iny
    iny
    sta.w sprite_table+64,y
    jsr.w ObjectSetNinthBitUpper
    iny
    iny
    iny
    iny
    rep #$20
    lda.b field_scratch_4
    clc
    adc.w #$0010
    sta.b field_scratch_pointer
    clc
    adc.w #$0008
    tdc
    sep #$20
    lda.b field_scratch_pointer
    sta.w sprite_table+64,y
    jsr.w ObjectSetNinthBitUpper
    ldy.b middle_sprite_slot
    sta.w sprite_table+256,y
    jsr.w ObjectSetNinthBitLower
    iny
    iny
    iny
    iny
    rep #$20
    lda.b field_scratch_4
    sta.b field_scratch_pointer
    clc
    adc.w #$0008
    tdc
    sep #$20
    lda.b field_scratch_pointer
    sta.w sprite_table+256,y
    jsr.w ObjectSetNinthBitLower
    iny
    iny
    iny
    iny
    sta.w sprite_table+256,y
    jsr.w ObjectSetNinthBitLower
    ldy.b middle_sprite_slot
    lda.b field_scratch_5
    clc
    adc.l chocobo_side_bob,x
    sta.w sprite_table+65,y
    clc
    adc.b #$10
    sta.w sprite_table+69,y
    ldy.b current_object
    lda.w object_lower_attributes,y
    and.b #$0E
    ora.b #$20
    ldy.b middle_sprite_slot
    sta.w sprite_table+67,y
    sta.w sprite_table+71,y
    lda.b field_scratch_1
    sta.w sprite_table+66,y
    lda.b field_scratch_2
    sta.w sprite_table+70,y
    lda.b field_scratch_6
    sta.w sprite_table+73,y
    sta.w sprite_table+265,y
    clc
    adc.b #$10
    sta.w sprite_table+257,y
    sta.w sprite_table+261,y
    rep #$20
    lda.l chocobo_left_upper_right_tiles,x
    sta.w sprite_table+74,y
    lda.l chocobo_left_upper_left_tiles,x
    sta.w sprite_table+266,y
    lda.l chocobo_left_lower_right_tiles,x
    sta.w sprite_table+258,y
    lda.l chocobo_left_lower_left_tiles,x
    sta.w sprite_table+262,y
    tdc
    sep #$20
    ldy.b current_object
    lda.w object_look,y
    bmi .L14
    ldy.b middle_sprite_slot
    lda.b #$EF
    sta.w sprite_table+65,y
    sta.w sprite_table+69,y
.L14:
    jmp.w SpriteBuildLoopEnd

; @routine C0:6721 ObjectSetNinthBitUpper
; WHAT IT DOES: Sets the ninth bit of the column of a sprite in the group at
; $0340.
; HOW: The hardware keeps two extra bits of each sprite, four sprites to a byte.
; Three tables made beforehand give, for a sprite's offset, which byte it is in, the
; mask that clears its two bits, and its ninth bit alone. The registers are saved
; and put back.
; WAITS: no.
; Entry: a, only its high byte counts (high byte of the index into the bits); the
; sprite's offset; the column at $2A. Exit: nothing.
    %at($C06721, $C06721)
ObjectSetNinthBitUpper:
    pha
    phx
    phy
    lda.b field_scratch_pointer+1
    lsr a
    bcs .L1
    lda.w sprite_high_byte,y
    tax
    lda.w sprite_high_bits+4,x
    and.w sprite_high_clear,y
    sta.w sprite_high_bits+4,x
    bra .L2
.L1:
    lda.w sprite_high_byte,y
    tax
    lda.w sprite_high_bits+4,x
    and.w sprite_high_clear,y
    ora.w sprite_ninth_bit,y
    sta.w sprite_high_bits+4,x
.L2:
    ply
    plx
    pla
    rts

; @routine C0:674C ObjectSetNinthBitLower
; WHAT IT DOES: Sets the ninth bit of the column of a sprite in the group at
; $0400.
; HOW: The same as for the group at $0340, with that group's part of the
; table of high bits.
; WAITS: no.
; Entry: a, only its high byte counts; the sprite's offset; the column at $2A.
; Exit: nothing.
    %at($C0674C, $C0674C)
ObjectSetNinthBitLower:
    pha
    phx
    phy
    lda.b field_scratch_pointer+1
    lsr a
    bcs .L1
    lda.w sprite_high_byte,y
    tax
    lda.w sprite_high_bits+16,x
    and.w sprite_high_clear,y
    sta.w sprite_high_bits+16,x
    bra .L2
.L1:
    lda.w sprite_high_byte,y
    tax
    lda.w sprite_high_bits+16,x
    and.w sprite_high_clear,y
    ora.w sprite_ninth_bit,y
    sta.w sprite_high_bits+16,x
.L2:
    ply
    plx
    pla
    rts
