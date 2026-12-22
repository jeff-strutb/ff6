; Drawing the objects that are one sprite with a picture of their own.

; @routine C0:64F5 ObjectDrawSpecial
; WHAT IT DOES: Draws an object that is a single sprite of its own, small or
; large, with up to four pictures shown in turn.
; HOW: The object's shift byte ($088A) moves the sprite across, or down if bit 0
; of $088B is set. If bit 1 of $088B is set the sprite rides on another object,
; whose number less 16 is in the low five bits, and the top three bits shift it in
; steps of 16 pixels; otherwise it stands at its own place and they shift it in
; steps of 2. Bit 7 of $087C ties it to the second map layer instead of the
; first. The picture is the frame counter, slowed by the object's speed bits and
; masked by its number of pictures; it is doubled, twice for a large sprite, and
; added to twice the object's first tile. Bits 6 and 7 of $088C pick one of three
; sprite groups.
; WAITS: no.
; Entry: a, only its high byte counts (high byte of the other object's index);
; the object's offset. Exit: as the next object's drawing leaves it.
    %at($C064F5, $C064F5)
ObjectDrawSpecial:
    ldx.b zero_word
    stx.b field_scratch_6
    stx.b field_scratch_4
    lda.w object_movement,y
    sta.b field_scratch_1
    phy
    lda.w object_event+2,y
    and.b #$02
    beq .L3
    lda.w object_event+2,y
    and.b #$01
    bne .L1
    lda.w object_event+1,y
    and.b #$E0
    lsr a
    sta.b field_scratch_4
    bra .L2
.L1:
    lda.w object_event+1,y
    and.b #$E0
    lsr a
    sta.b field_scratch_6
.L2:
    lda.w object_event+1,y
    and.b #$1F
    clc
    adc.b #$10
    asl a
    tax
    ldy.w object_offsets,x
    bra .L5
.L3:
    lda.w object_event+2,y
    and.b #$01
    bne .L4
    lda.w object_event+1,y
    and.b #$E0
    lsr a
    lsr a
    lsr a
    lsr a
    sta.b field_scratch_4
    bra .L5
.L4:
    lda.w object_event+1,y
    and.b #$E0
    lsr a
    lsr a
    lsr a
    lsr a
    sta.b field_scratch_6
.L5:
    lda.b field_scratch_1
    bmi .L6
    rep #$21
    lda.w object_y,y
    adc.b field_scratch_6
    clc
    sbc.b layer1_scroll_y
    sec
    sbc.b shake_objects
    sec
    sbc.w object_height,y
    sec
    sbc.w #$0008
    sta.b field_scratch_5
    clc
    adc.w #$0020
    sta.b field_scratch_7
    lda.w object_x,y
    sec
    sbc.b layer1_scroll_x
    clc
    adc.b field_scratch_4
    clc
    adc.w #$0008
    sta.b field_scratch_3
    tdc
    sep #$20
    bra .L7
.L6:
    rep #$21
    lda.w object_y,y
    adc.b field_scratch_6
    clc
    sbc.b layer2_scroll_y
    sec
    sbc.b shake_objects
    sec
    sbc.w object_height,y
    sec
    sbc.w #$0008
    sta.b field_scratch_5
    clc
    adc.w #$0020
    sta.b field_scratch_7
    lda.w object_x,y
    sec
    sbc.b layer2_scroll_x
    clc
    adc.b field_scratch_4
    clc
    adc.w #$0008
    sta.b field_scratch_3
    tdc
    sep #$20
.L7:
    ply
    ldx.b field_scratch_3
    cpx.w #$FFE0
    bcs .L8
    cpx.w #$0100
    bcc .L8
    jmp.w SpriteBuildLoopEnd
.L8:
    lda.b field_scratch_7+1
    beq .L9
    jmp.w SpriteBuildLoopEnd
.L9:
    tdc
    lda.w object_look,y
    and.b #$01
    lsr a
    ror a
    ror a
    ora.b #$01
    ora.w object_upper_attributes,y
    sta.b field_scratch_1+1
    lda.w object_look,y
    and.b #$60
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    tax
    lda.b field_frame_count
    lsr a
    lsr a
.L10:
    cpx.w #$0000
    beq .L11
    lsr a
    dex
    bra .L10
.L11:
    sta.b field_scratch_1
    lda.w object_draw_flags,y
    and.b #$18
    lsr a
    lsr a
    lsr a
    tax
    lda.b field_scratch_1
    and.l special_picture_masks,x
    asl a
    sta.b field_scratch_1
    lda.w object_movement,y
    and.b #$20
    beq .L12
    asl.b field_scratch_1
.L12:
    lda.w object_event,y
    asl a
    clc
    adc.b field_scratch_1
    sta.b field_scratch_1
    tyx
    lda.w object_draw_flags,y
    and.b #$C0
    beq .L14
    cmp.b #$40
    bne .L13
    jmp.w .L18
.L13:
    jmp.w .L22
.L14:
    rep #$20
    lda.b middle_sprite_slot
    sec
    sbc.w #$0004
    sta.b middle_sprite_slot
    tay
    lda.b field_scratch_1
    sta.w sprite_table+66,y
    tdc
    sep #$20
    lda.w object_movement,x
    and.b #$20
    beq .L15
    lda.w sprite_ninth_bit,y
    asl a
.L15:
    sta.b field_scratch_2
    lda.b field_scratch_3
    sta.w sprite_table+64,y
    lda.b field_scratch_5
    sta.w sprite_table+65,y
    lda.w sprite_high_byte,y
    tax
    lda.b field_scratch_3+1
    lsr a
    bcs .L16
    lda.w sprite_high_bits+4,x
    and.w sprite_high_clear,y
    ora.b field_scratch_2
    sta.w sprite_high_bits+4,x
    bra .L17
.L16:
    lda.w sprite_high_bits+4,x
    and.w sprite_high_clear,y
    ora.w sprite_ninth_bit,y
    ora.b field_scratch_2
    sta.w sprite_high_bits+4,x
.L17:
    jmp.w SpriteBuildLoopEnd
.L18:
    rep #$20
    lda.b front_sprite_slot
    sec
    sbc.w #$0004
    sta.b front_sprite_slot
    tay
    lda.b field_scratch_1
    sta.w sprite_table+2,y
    tdc
    sep #$20
    lda.w object_movement,x
    and.b #$20
    beq .L19
    lda.w sprite_ninth_bit,y
    asl a
.L19:
    sta.b field_scratch_2
    lda.b field_scratch_3
    sta.w sprite_table,y
    lda.b field_scratch_5
    sta.w sprite_table+1,y
    lda.w sprite_high_byte,y
    tax
    lda.b field_scratch_3+1
    lsr a
    bcs .L20
    lda.w sprite_high_bits,x
    and.w sprite_high_clear,y
    ora.b field_scratch_2
    sta.w sprite_high_bits,x
    bra .L21
.L20:
    lda.w sprite_high_bits,x
    and.w sprite_high_clear,y
    ora.w sprite_ninth_bit,y
    ora.b field_scratch_2
    sta.w sprite_high_bits,x
.L21:
    jmp.w SpriteBuildLoopEnd
.L22:
    rep #$20
    lda.b back_sprite_slot
    sec
    sbc.w #$0004
    sta.b back_sprite_slot
    tay
    lda.b field_scratch_1
    sta.w sprite_table+450,y
    tdc
    sep #$20
    lda.w object_movement,x
    and.b #$20
    beq .L23
    lda.w sprite_ninth_bit,y
    asl a
.L23:
    sta.b field_scratch_2
    lda.b field_scratch_3
    sta.w sprite_table+448,y
    lda.b field_scratch_5
    sta.w sprite_table+449,y
    lda.w sprite_high_byte,y
    tax
    lda.b field_scratch_3+1
    lsr a
    bcs .L24
    lda.w sprite_high_bits+28,x
    and.w sprite_high_clear,y
    ora.b field_scratch_2
    sta.w sprite_high_bits+28,x
    bra .L25
.L24:
    lda.w sprite_high_bits+28,x
    and.w sprite_high_clear,y
    ora.w sprite_ninth_bit,y
    ora.b field_scratch_2
    sta.w sprite_high_bits+28,x
.L25:
    jmp.w SpriteBuildLoopEnd
