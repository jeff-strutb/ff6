; A map object's tile, the tile ahead of it, its speed, and the screen that follows it.

; @routine C0:7CE1 ObjectFindTile
; WHAT IT DOES: Works out the tile an object is on.
; HOW: Its place in dots, across and down, divided by sixteen and cut to the map's size by
; the masks at $86 and $87.
; WAITS: no.
; Entry: the object. Exit: A is 0.
    %at($C07CE1, $C07CE1)
ObjectFindTile:
    rep #$20
    lda.w object_x,y
    lsr a
    lsr a
    lsr a
    lsr a
    sep #$20
    and.b layer1_mask_x
    sta.w object_tile_x,y
    rep #$20
    lda.w object_y,y
    lsr a
    lsr a
    lsr a
    lsr a
    sep #$20
    and.b layer1_mask_y
    sta.w object_tile_y,y
    tdc
    rts

; @routine C0:7D03 ObjectTileAhead
; WHAT IT DOES: Finds the tile next to an object in a direction.
; HOW: Works out the object's own tile, then adds the direction's step from two tables
; and cuts the sum to the map's size. The tile goes to $1E (across) and $1F (down),
; together an index into the map.
; WAITS: no.
; Entry: the direction (0 none, 1 up, 2 right, 3 down, 4 left), all 16 bits of it, and the object.
; Exit: A is the tile down.
    %at($C07D03, $C07D03)
ObjectTileAhead:
    tax
    jsr.w ObjectFindTile
    lda.w object_tile_x,y
    clc
    adc.l direction_step_x,x
    and.b layer1_mask_x
    sta.b field_scratch_3
    lda.w object_tile_y,y
    clc
    adc.l direction_step_y,x
    and.b layer1_mask_y
    sta.b field_scratch_3+1
    rts

; @routine C0:7D2A ScrollLayerSpeeds
; WHAT IT DOES: Sets the speed of the second and third layer from that of the first.
; HOW: Each speed's size, divided by sixteen, times the layer's share at $0553 to $0556, and
; the sign put back; the first layer's speeds are at $73 and $75, the others at $77 to $7D.
; WAITS: no.
; Entry: nothing. Exit: A is 0.
    %at($C07D2A, $C07D2A)
ScrollLayerSpeeds:
    ldx.b scroll_speed_1_x
    bmi .L1
    rep #$20
    txa
    lsr a
    lsr a
    lsr a
    lsr a
    sep #$20
    sta.w WRMPYA
    lda.w scroll_share_2_x
    sta.w WRMPYB
    nop
    nop
    rep #$20
    lda.w RDMPYL
    sta.b scroll_speed_2_x
    tdc
    sep #$20
    lda.w scroll_share_3_x
    sta.w WRMPYB
    nop
    nop
    rep #$20
    lda.w RDMPYL
    sta.b scroll_speed_3_x
    tdc
    sep #$20
    bra .L2
.L1:
    rep #$20
    txa
    eor.b all_ones_word
    inc a
    lsr a
    lsr a
    lsr a
    lsr a
    sep #$20
    sta.w WRMPYA
    lda.w scroll_share_2_x
    sta.w WRMPYB
    nop
    nop
    rep #$20
    lda.w RDMPYL
    eor.b all_ones_word
    inc a
    sta.b scroll_speed_2_x
    tdc
    sep #$20
    lda.w scroll_share_3_x
    sta.w WRMPYB
    nop
    nop
    rep #$20
    lda.w RDMPYL
    eor.b all_ones_word
    inc a
    sta.b scroll_speed_3_x
    tdc
    sep #$20
.L2:
    ldx.b scroll_speed_1_y
    bmi .L3
    rep #$20
    txa
    lsr a
    lsr a
    lsr a
    lsr a
    sep #$20
    sta.w WRMPYA
    lda.w scroll_share_2_y
    sta.w WRMPYB
    nop
    nop
    rep #$20
    lda.w RDMPYL
    sta.b scroll_speed_2_y
    tdc
    sep #$20
    lda.w scroll_share_3_y
    sta.w WRMPYB
    nop
    nop
    rep #$20
    lda.w RDMPYL
    sta.b scroll_speed_3_y
    tdc
    sep #$20
    rts
.L3:
    rep #$20
    txa
    eor.b all_ones_word
    inc a
    lsr a
    lsr a
    lsr a
    lsr a
    sep #$20
    sta.w WRMPYA
    lda.w scroll_share_2_y
    sta.w WRMPYB
    nop
    nop
    rep #$20
    lda.w RDMPYL
    eor.b all_ones_word
    inc a
    sta.b scroll_speed_2_y
    tdc
    sep #$20
    lda.w scroll_share_3_y
    sta.w WRMPYB
    nop
    nop
    rep #$20
    lda.w RDMPYL
    eor.b all_ones_word
    inc a
    sta.b scroll_speed_3_y
    tdc
    sep #$20
    rts

; @routine C0:7E08 ScrollFollowObject
; WHAT IT DOES: Sets the screen's speed for this step, so that it goes with the party or the camera.
; HOW: While $0559 is set only the camera object moves the screen, at its own speed. Else
; the screen takes the speed of the party's first object, each axis by itself, and stands
; where the first object's tile (at $AF and $B0) is outside the map's limits at $062C to
; $062F; a limit of $FF is none. Going up or left the tile counts as one less. Layers 2
; and 3 follow by their shares.
; WAITS: no.
; Entry: A, of which only the high byte lives on, and the object. Exit: A, and the object:
; the party's first one when the screen follows the party, whichever was given.
    %at($C07E08, $C07E08)
ScrollFollowObject:
    lda.w camera_held
    beq .L2
    cpy.w #$07B0
    bne .L1
    ldx.w camera_speed_x
    stx.b scroll_speed_1_x
    ldx.w camera_speed_y
    stx.b scroll_speed_1_y
    jsr.w ScrollLayerSpeeds
.L1:
    rts
.L2:
    ldy.w leader_object
    lda.w scroll_limit_right
    cmp.b #$FF
    beq .L4
    lda.b leader_tile_x
    ldx.w object_speed_x,y
    bpl .L3
    dec a
.L3:
    cmp.w scroll_limit_left
    bcc .L5
    cmp.w scroll_limit_right
    bcs .L5
.L4:
    ldx.w object_speed_x,y
    stx.b scroll_speed_1_x
    bra .L6
.L5:
    ldx.b zero_word
    stx.b scroll_speed_1_x
    stx.b scroll_speed_2_x
    stx.b scroll_speed_3_x
.L6:
    lda.w scroll_limit_bottom
    cmp.b #$FF
    beq .L8
    lda.b leader_tile_y
    ldx.w object_speed_y,y
    bpl .L7
    dec a
.L7:
    cmp.w scroll_limit_top
    bcc .L9
    cmp.w scroll_limit_bottom
    bcs .L9
.L8:
    ldx.w object_speed_y,y
    stx.b scroll_speed_1_y
    bra .L10
.L9:
    ldx.b zero_word
    stx.b scroll_speed_1_y
    stx.b scroll_speed_2_y
    stx.b scroll_speed_3_y
.L10:
    jsr.w ScrollLayerSpeeds
    rts

; @routine C0:7E77 ObjectSetSpeed
; WHAT IT DOES: Sets an object's speed across and down for its direction.
; HOW: The speed number at $0875 gives a factor (1, 2, 4, 8, 16, 32), the direction at
; $087E (1 to 4 straight, 5 to 16 slanting) a share of $40, $20 or 0 for each axis. Their
; product is a sixteenth of a dot and less a frame; tables of 0 and $FFFF words give the sign.
; WAITS: no.
; Entry: A, whose high byte is part of the tables' indexes (0 in the game), and the object.
; Exit: A is 0.
    %at($C07E77, $C07E77)
ObjectSetSpeed:
    lda.w object_speed,y
    tax
    lda.l object_speed_factors,x
    sta.b field_scratch_1+1
    lda.w object_direction,y
    dec a
    asl a
    tax
    lda.l direction_share_x,x
    sta.w WRMPYA
    lda.b field_scratch_1+1
    sta.w WRMPYB
    nop
    nop
    nop
    rep #$20
    lda.w RDMPYL
    eor.l direction_sign_x,x
    bpl .L1
    inc a
.L1:
    sta.w object_speed_x,y
    tdc
    sep #$20
    lda.l direction_share_y,x
    sta.w WRMPYA
    lda.b field_scratch_1+1
    sta.w WRMPYB
    nop
    nop
    nop
    rep #$20
    lda.w RDMPYL
    eor.l direction_sign_y,x
    bpl .L2
    inc a
.L2:
    sta.w object_speed_y,y
    tdc
    sep #$20
    rts
