; Building the frame's sprites from the objects.

; @routine C0:56E3 SpriteMakeHighBitTables
; WHAT IT DOES: Makes three tables that find a sprite's bits in the part of
; the sprite table that has two bits for each: which byte, a mask to clear
; the ninth bit of x, and the bit to set.
; HOW: The index is the sprite's offset, four bytes to a sprite. $7800 has
; the byte, a new one every 16; $7900 and $7A00 repeat the 16 bytes at
; C0:571C and C0:572C.
; WAITS: no.
; Entry: nothing. Exit: A 0.
    %at($C056E3, $C056E3)
SpriteMakeHighBitTables:
    lda.b #$7E
    pha
    plb
    ldy.b zero_word
    tdc
.L1:
    ldx.w #$0010
.L2:
    sta.w sprite_high_byte,y
    iny
    dex
    bne .L2
    inc a
    cpy.w #$0100
    bne .L1
    ldy.b zero_word
.L3:
    ldx.b zero_word
.L4:
    lda.l sprite_high_masks,x
    sta.w sprite_high_clear,y
    lda.l sprite_high_sets,x
    sta.w sprite_ninth_bit,y
    iny
    inx
    cpx.w #$0010
    bne .L4
    cpy.w #$0100
    bne .L3
    tdc
    pha
    plb
    rts

; @routine C0:5938 SpriteOrderLeaderHalves
; WHAT IT DOES: Moves the leader's two sprites from their usual place to one
; that puts them right against a bridge.
; HOW: The leader is drawn first and has the last sprite of the middle group:
; the upper half at $03DC, the lower at $049C. The lower half always goes to
; $04BC. The upper goes to $03F8, in front, or $04B8, behind, as $B4 says.
; What is left over goes off the screen: a whole word $EFEF for x and y. When
; the leader is hidden or on a vehicle all four places go off the screen.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C05938, $C05938)
SpriteOrderLeaderHalves:
    ldy.w leader_object
    lda.w object_look,y
    and.b #$60
    bne .L3
    lda.w object_flags,y
    bpl .L3
    rep #$20
    lda.b leader_head_sprite
    cmp.w #$00F8
    bne .L1
    lda.w sprite_table+220
    sta.w sprite_table+248
    lda.w sprite_table+222
    sta.w sprite_table+250
    lda.w sprite_table+412
    sta.w sprite_table+444
    lda.w sprite_table+414
    sta.w sprite_table+446
    lda.w #$EFEF
    sta.w sprite_table+440
    sta.w sprite_table+252
    bra .L2
.L1:
    lda.w sprite_table+220
    sta.w sprite_table+440
    lda.w sprite_table+222
    sta.w sprite_table+442
    lda.w sprite_table+412
    sta.w sprite_table+444
    lda.w sprite_table+414
    sta.w sprite_table+446
    lda.w #$EFEF
    sta.w sprite_table+248
    sta.w sprite_table+252
.L2:
    sta.w sprite_table+220
    sta.w sprite_table+412
    tdc
    sep #$20
    rts
.L3:
    lda.b #$EF
    sta.w sprite_table+441
    sta.w sprite_table+445
    sta.w sprite_table+249
    sta.w sprite_table+253
    rts

; @routine C0:5A2D SpriteBuildAll
; WHAT IT DOES: Builds this frame's sprites from the objects.
; HOW: Moves all 128 sprites off the screen and clears their high bits
; through the work RAM port. Then six objects of the 24 picture places, a
; different six on each of four frames, take over the picture chosen for
; them; the same six have it copied to video RAM. The three groups of sprites
; get their upper ends: $A0 at $D4 for the usual one, $20 at $D6 and $D8 for
; those drawn over and under it. Then the loop over the objects starts.
; WAITS: no.
; Entry: A, whose high byte takes part in two indexes and is 0 in the game.
; Exit: A 0.
    %at($C05A2D, $C05A2D)
SpriteBuildAll:
    ldx.w #$2100
    phx
    pld
    ldx.w #$0300
    stx.b WMADDL
    stz.b WMADDH
    ldy.w #$0020
    lda.b #$EF
.L1:
    sta.b WMDATA
    sta.b WMDATA
    sta.b WMDATA
    sta.b WMDATA
    sta.b WMDATA
    sta.b WMDATA
    sta.b WMDATA
    sta.b WMDATA
    sta.b WMDATA
    sta.b WMDATA
    sta.b WMDATA
    sta.b WMDATA
    sta.b WMDATA
    sta.b WMDATA
    sta.b WMDATA
    sta.b WMDATA
    dey
    bne .L1
    ldx.w #$0500
    stx.b WMADDL
    stz.b WMADDH
    stz.b WMDATA
    stz.b WMDATA
    stz.b WMDATA
    stz.b WMDATA
    stz.b WMDATA
    stz.b WMDATA
    stz.b WMDATA
    stz.b WMDATA
    stz.b WMDATA
    stz.b WMDATA
    stz.b WMDATA
    stz.b WMDATA
    stz.b WMDATA
    stz.b WMDATA
    stz.b WMDATA
    stz.b WMDATA
    stz.b WMDATA
    stz.b WMDATA
    stz.b WMDATA
    stz.b WMDATA
    stz.b WMDATA
    stz.b WMDATA
    stz.b WMDATA
    stz.b WMDATA
    stz.b WMDATA
    stz.b WMDATA
    stz.b WMDATA
    stz.b WMDATA
    stz.b WMDATA
    stz.b WMDATA
    stz.b WMDATA
    stz.b WMDATA
    ldx.w #$0000
    phx
    pld
    lda.b #$7E
    pha
    plb
    lda.b #$06
    sta.b object_list_left
    lda.b object_frame_count
    and.b #$03
    tax
    lda.l frame_first_slot,x
    sta.b object_list_place
.L2:
    lda.b object_list_place
    tax
    ldy.w tile_slot_objects,x
    cpy.w #$07B0
    beq .L3
    lda.w object_pose,y
    sta.w object_pose_drawn,y
.L3:
    inc.b object_list_place
    inc.b object_list_place
    dec.b object_list_left
    bne .L2
    ldy.w #$00A0
    sty.b middle_sprite_slot
    ldy.w #$0020
    sty.b front_sprite_slot
    sty.b back_sprite_slot
    lda.b #$18
    sta.b object_list_left
    stz.b object_list_place

; @routine C0:5AEB SpriteBuildNext
; WHAT IT DOES: Takes the next object on the list and sends it to the routine
; that draws its kind.
; HOW: Goes past places after the list's end and hidden objects. The special
; kind has $80 in the top three bits of $0868. Else, unless the object goes
; by the clock, the bits $60 are the vehicle, and each of the three has a
; routine of its own.
; WAITS: no.
; Entry: A, whose high byte takes part in the index and is 0 in the game.
; Exit: A 0.
    %at($C05AEB, $C05AEB)
SpriteBuildNext:
    lda.b object_list_place
    cmp.b object_list_length
    bcc .L1
    jmp.w SpriteBuildLoopEnd
.L1:
    tax
    lda.w leader_object,x
    sta.b current_object
    lda.w leader_object+1,x
    sta.b current_object+1
    ldy.b current_object
    lda.w object_flags,y
    bmi .L2
    jmp.w SpriteBuildLoopEnd
.L2:
    lda.w object_look,y
    and.b #$E0
    cmp.b #$80
    bne .L3
    jmp.w ObjectDrawSpecial
.L3:
    lda.w object_draw_flags,y
    and.b #$20
    bne SpriteBuildPerson
    lda.w object_look,y
    and.b #$60
    beq SpriteBuildPerson
    cmp.b #$20
    bne .L4
    jmp.w ObjectDrawChocobo
.L4:
    cmp.b #$40
    bne .L5
    jmp.w ObjectDrawWalkingArmor
.L5:
    jmp.w ObjectDrawRaft

; @routine C0:5B34 SpriteBuildLoopEnd
; WHAT IT DOES: Goes on to the next object, 24 times in all, then puts the
; leader's sprites in order.
; HOW: Two bytes on at $DC, one less at $DE. Every drawing routine ends here.
; WAITS: no.
; Entry: nothing. Exit: A 0.
    %at($C05B34, $C05B34)
SpriteBuildLoopEnd:
    tdc
    sep #$20
    inc.b object_list_place
    inc.b object_list_place
    dec.b object_list_left
    beq .L1
    jmp.w SpriteBuildNext
.L1:
    jsr.w SpriteOrderLeaderHalves
    tdc
    pha
    plb
    rts

; @routine C0:5B8B SpriteBuildPerson
; WHAT IT DOES: Makes the two sprites of an ordinary object, an upper and a
; lower half of 16 by 16 each.
; HOW: The place on the screen is the object's less the scroll of its layer,
; less the shift at $7F and the height of a jump, one line up. Objects that
; are off the screen are left out. The tile comes from the object's picture
; place, the lower half's two further on; the attributes from the picture,
; with palette and priority from the object. $088C's top bits choose the
; group: the usual one, one drawn over it, or one drawn under it. A group is
; filled downwards, so who comes first on the list has the highest sprites.
; WAITS: no.
; Entry: Y the object. Exit: A 0.
    %at($C05B8B, $C05B8B)
SpriteBuildPerson:
    lda.w object_movement,y
    bmi .L1
    rep #$21
    lda.w object_y,y
    sbc.b layer1_scroll_y
    sec
    sbc.b shake_objects
    sec
    sbc.w object_height,y
    sta.b field_scratch_6
    sec
    sbc.w #$0010
    sta.b field_scratch_5
    clc
    adc.w #$0020
    sta.b field_scratch_7
    lda.w object_x,y
    sec
    sbc.b layer1_scroll_x
    clc
    adc.w #$0008
    sta.b field_scratch_3
    clc
    adc.w #$0008
    sep #$20
    bra .L2
.L1:
    rep #$21
    lda.w object_y,y
    sbc.b layer2_scroll_y
    sec
    sbc.b shake_objects
    sec
    sbc.w object_height,y
    sta.b field_scratch_6
    sec
    sbc.w #$0010
    sta.b field_scratch_5
    clc
    adc.w #$0020
    sta.b field_scratch_7
    lda.w object_x,y
    sec
    sbc.b layer2_scroll_x
    clc
    adc.w #$0008
    sta.b field_scratch_3
    clc
    adc.w #$0008
    sep #$20
.L2:
    xba
    beq .L3
    jmp.w SpriteBuildLoopEnd
.L3:
    lda.b field_scratch_7+1
    beq .L4
    jmp.w SpriteBuildLoopEnd
.L4:
    tdc
    lda.w object_pose_drawn,y
    tax
    lda.l pose_upper_attributes,x
    ora.w object_upper_attributes,y
    sta.b field_scratch_1+1
    lda.l pose_lower_attributes,x
    ora.w object_lower_attributes,y
    sta.b field_scratch_2+1
    lda.w object_tile_slot,y
    tax
    lda.l tile_slot_tiles,x
    sta.b field_scratch_1
    inc a
    inc a
    sta.b field_scratch_2
    lda.w object_draw_flags,y
    and.b #$C0
    beq .L6
    cmp.b #$40
    bne .L5
    jmp.w .L9
.L5:
    jmp.w .L12
.L6:
    rep #$20
    lda.b middle_sprite_slot
    sec
    sbc.w #$0004
    sta.b middle_sprite_slot
    tay
    lda.b field_scratch_1
    sta.w sprite_table+66,y
    lda.b field_scratch_2
    sta.w sprite_table+258,y
    tdc
    sep #$20
    lda.b field_scratch_3
    sta.w sprite_table+64,y
    sta.w sprite_table+256,y
    lda.b field_scratch_5
    sta.w sprite_table+65,y
    lda.b field_scratch_6
    sta.w sprite_table+257,y
    lda.w sprite_high_byte,y
    tax
    lda.b field_scratch_3+1
    lsr a
    bcs .L7
    lda.w sprite_high_bits+4,x
    and.w sprite_high_clear,y
    sta.w sprite_high_bits+4,x
    lda.w sprite_high_bits+16,x
    and.w sprite_high_clear,y
    sta.w sprite_high_bits+16,x
    bra .L8
.L7:
    lda.w sprite_high_bits+4,x
    and.w sprite_high_clear,y
    ora.w sprite_ninth_bit,y
    sta.w sprite_high_bits+4,x
    lda.w sprite_high_bits+16,x
    and.w sprite_high_clear,y
    ora.w sprite_ninth_bit,y
    sta.w sprite_high_bits+16,x
.L8:
    jmp.w SpriteBuildLoopEnd
.L9:
    rep #$20
    lda.b front_sprite_slot
    sec
    sbc.w #$0004
    sta.b front_sprite_slot
    tay
    lda.b field_scratch_1
    sta.w sprite_table+2,y
    lda.b field_scratch_2
    sta.w sprite_table+34,y
    tdc
    sep #$20
    lda.b field_scratch_3
    sta.w sprite_table,y
    sta.w sprite_table+32,y
    lda.b field_scratch_5
    sta.w sprite_table+1,y
    lda.b field_scratch_6
    sta.w sprite_table+33,y
    lda.w sprite_high_byte,y
    tax
    lda.b field_scratch_3+1
    lsr a
    bcs .L10
    lda.w sprite_high_bits,x
    and.w sprite_high_clear,y
    sta.w sprite_high_bits,x
    lda.w sprite_high_bits+2,x
    and.w sprite_high_clear,y
    sta.w sprite_high_bits+2,x
    bra .L11
.L10:
    lda.w sprite_high_bits,x
    and.w sprite_high_clear,y
    ora.w sprite_ninth_bit,y
    sta.w sprite_high_bits,x
    lda.w sprite_high_bits+2,x
    and.w sprite_high_clear,y
    ora.w sprite_ninth_bit,y
    sta.w sprite_high_bits+2,x
.L11:
    jmp.w SpriteBuildLoopEnd
.L12:
    rep #$20
    lda.b back_sprite_slot
    sec
    sbc.w #$0004
    sta.b back_sprite_slot
    tay
    lda.b field_scratch_1
    sta.w sprite_table+450,y
    lda.b field_scratch_2
    sta.w sprite_table+482,y
    tdc
    sep #$20
    lda.b field_scratch_3
    sta.w sprite_table+448,y
    sta.w sprite_table+480,y
    lda.b field_scratch_5
    sta.w sprite_table+449,y
    lda.b field_scratch_6
    sta.w sprite_table+481,y
    lda.w sprite_high_byte,y
    tax
    lda.b field_scratch_3+1
    lsr a
    bcs .L13
    lda.w sprite_high_bits+28,x
    and.w sprite_high_clear,y
    sta.w sprite_high_bits+28,x
    lda.w sprite_high_bits+30,x
    and.w sprite_high_clear,y
    sta.w sprite_high_bits+30,x
    bra .L14
.L13:
    lda.w sprite_high_bits+28,x
    and.w sprite_high_clear,y
    ora.w sprite_ninth_bit,y
    sta.w sprite_high_bits+28,x
    lda.w sprite_high_bits+30,x
    and.w sprite_high_clear,y
    ora.w sprite_ninth_bit,y
    sta.w sprite_high_bits+30,x
.L14:
    jmp.w SpriteBuildLoopEnd
