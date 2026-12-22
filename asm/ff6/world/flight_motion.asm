; Moving over the world map in a direction, turning aside at what is in the way, and landing.

; @routine EE:174E WorldMoveAhead
; WHAT IT DOES: Moves the view over the world map by one frame's way, in the direction of travel.
; HOW: The direction is in degrees. Two tables of a half turn give the sine and the cosine in
; 256ths, and $5B and $5A say whether across and down count backwards. Speed times each, done with
; the hardware multiplier in two halves, goes onto the 32-bit places at $33 (across) and $37
; (down), whose lowest byte is a fraction, and onto $3C and $40, the way the map has to scroll.
; The places wrap at 4096 pixels.
; WAITS: no.
; Entry: speed in $26, direction in $73 or $75. Exit: nothing.
    %at($EE174E, $EE174E)
WorldMoveAhead:
    php
    phb
    sep #$20
    tdc
    pha
    plb
    rep #$20
    sep #$10
    lda.b world_flight_off
    bit.w #$0020
    beq .L1
    lda.b world_ground_heading
    bra .L2
.L1:
    lda.b world_heading
.L2:
    cmp.w #$00B4
    bcc .L3
    sbc.w #$00B4
.L3:
    tax
    lda.l world_sine_table,x
    sta.b world_sine
    lda.l world_cosine_table,x
    sta.b world_cosine
    lda.b world_flight_off
    bit.w #$0020
    beq .L4
    lda.b world_ground_heading
    bra .L5
.L4:
    lda.b world_heading
.L5:
    cmp.w #$00B4
    bcc .L8
    ldx.b #$00
    stx.b world_scratch_2+1
    cmp.w #$010E
    bcc .L7
.L6:
    ldx.b #$01
    stx.b world_scratch_2
    bra .L9
.L7:
    ldx.b #$00
    stx.b world_scratch_2
    bra .L9
.L8:
    ldx.b #$01
    stx.b world_scratch_2+1
    cmp.w #$005A
    bcc .L6
    bra .L7
.L9:
    stz.b world_scratch_long_1+1
    ldx.b world_cosine
    stx.w WRMPYA
    ldx.b world_speed
    stx.w WRMPYB
    nop
    nop
    nop
    lda.w RDMPYL
    sta.b world_scratch_long_1
    ldx.b world_speed+1
    stx.w WRMPYB
    nop
    nop
    nop
    lda.w RDMPYL
    clc
    adc.b world_scratch_long_1+1
    sta.b world_scratch_long_1
    ldx.b world_scratch_2
    bne .L10
    clc
    adc.b world_place_y_fraction
    sta.b world_place_y_fraction
    lda.b world_place_y+1
    adc.w #$0000
    sta.b world_place_y+1
    clc
    lda.b world_gone_y
    adc.b world_scratch_long_1
    sta.b world_gone_y
    bra .L11
.L10:
    sta.b world_scratch_long_1
    lda.b world_place_y_fraction
    sec
    sbc.b world_scratch_long_1
    sta.b world_place_y_fraction
    lda.b world_place_y+1
    sbc.w #$0000
    sta.b world_place_y+1
    sec
    lda.b world_gone_y
    sbc.b world_scratch_long_1
    sta.b world_gone_y
.L11:
    ldx.b world_sine
    stx.w WRMPYA
    ldx.b world_speed
    stx.w WRMPYB
    nop
    nop
    nop
    lda.w RDMPYL
    sta.b world_scratch_long_1
    ldx.b world_speed+1
    stx.w WRMPYB
    nop
    nop
    nop
    lda.w RDMPYL
    clc
    adc.b world_scratch_long_1+1
    sta.b world_scratch_long_1
    ldx.b world_scratch_2+1
    bne .L12
    clc
    adc.b world_place_x_fraction
    sta.b world_place_x_fraction
    lda.b world_place_x+1
    adc.w #$0000
    sta.b world_place_x+1
    clc
    lda.b world_gone_x
    adc.b world_scratch_long_1
    sta.b world_gone_x
    bra .L13
.L12:
    sta.b world_scratch_long_1
    lda.b world_place_x_fraction
    sec
    sbc.b world_scratch_long_1
    sta.b world_place_x_fraction
    lda.b world_place_x+1
    sbc.w #$0000
    sta.b world_place_x+1
    sec
    lda.b world_gone_x
    sbc.b world_scratch_long_1
    sta.b world_gone_x
.L13:
    lda.b world_place_x
    and.w #$0FFF
    sta.b world_place_x
    lda.b world_place_y
    and.w #$0FFF
    sta.b world_place_y
    plb
    plp
    rts

; @routine EE:1B9A WorldSlideAside
; WHAT IT DOES: When the way ahead is blocked, lets the mount slide along the obstacle instead of
; standing still.
; HOW: Tries to move a quarter turn to one side, and if that is blocked too a quarter turn to the
; other. In the first half of each quadrant the greater angle comes first, in the second half the
; smaller one. Straight along an axis nothing is tried. The direction is put back after.
; WAITS: no.
; Entry: the place before the move at $48 to $57. Exit: nothing.
    %at($EE1B9A, $EE1B9A)
WorldSlideAside:
    php
    rep #$30
    lda.b world_heading
    pha
    beq .L1
    cmp.w #$005A
    beq .L1
    cmp.w #$00B4
    beq .L1
    cmp.w #$010E
    bne .L2
.L1:
    jmp.w .L9
.L2:
    cmp.w #$013B
    bcs .L6
    cmp.w #$010E
    bcs .L3
    cmp.w #$00E1
    bcs .L6
    cmp.w #$00B4
    bcs .L3
    cmp.w #$0087
    bcs .L6
    cmp.w #$005A
    bcs .L3
    cmp.w #$002D
    bcs .L6
.L3:
    lda.b world_heading
    clc
    adc.w #$005A
    cmp.w #$0168
    bcc .L4
    sec
    sbc.w #$0168
.L4:
    sta.b world_heading
    jsr.w WorldMoveAhead
    jsr.w WorldTileUnderView
    bit.w #$0001
    beq .L9
    jsr.w WorldMoveUndo
    pla
    pha
    sec
    sbc.w #$005A
    bcs .L5
    clc
    adc.w #$0168
.L5:
    sta.b world_heading
    jsr.w WorldMoveAhead
    jsr.w WorldTileUnderView
    bit.w #$0001
    beq .L9
    jsr.w WorldMoveUndo
    bra .L9
.L6:
    lda.b world_heading
    sec
    sbc.w #$005A
    bcs .L7
    clc
    adc.w #$0168
.L7:
    sta.b world_heading
    jsr.w WorldMoveAhead
    jsr.w WorldTileUnderView
    bit.w #$0001
    beq .L9
    jsr.w WorldMoveUndo
    pla
    pha
    clc
    adc.w #$005A
    cmp.w #$0168
    bcc .L8
    sec
    sbc.w #$0168
.L8:
    sta.b world_heading
    jsr.w WorldMoveAhead
    jsr.w WorldTileUnderView
    bit.w #$0001
    beq .L9
    jsr.w WorldMoveUndo
.L9:
    rep #$20
    pla
    sta.b world_heading
    plp
    rts

; @routine EE:1C56 WorldAirshipSink
; WHAT IT DOES: One frame of coming down to land.
; HOW: While height plus climb is not below zero the climb loses $20, down to -$200. When it would
; go below, the climb is 0 and bit 2 of $19 says that the ground is reached.
; WAITS: no.
; Entry: height in $2F, climb in $2D. Exit: nothing.
    %at($EE1C56, $EE1C56)
WorldAirshipSink:
    php
    rep #$20
    lda.b world_height
    clc
    adc.b world_climb_speed
    cmp.w #$0000
    bmi .L1
    lda.b world_climb_speed
    sec
    sbc.w #$0020
    cmp.w #$FE00
    bmi .L2
    sta.b world_climb_speed
    bra .L2
.L1:
    stz.b world_climb_speed
    lda.b world_leave_asked
    and.w #$00FE
    ora.w #$0004
    sta.b world_leave_asked
.L2:
    plp
    rts

; @routine EE:1C80 WorldTurnToNorth
; WHAT IT DOES: One frame of turning the view back to direction 0, by the shorter way. Nothing
; calls it.
; HOW: Two degrees a frame, down in the first half turn and up in the second, always to an even
; number. At 0 bit 1 of $19 goes off and bit 3 on.
; WAITS: no.
; Entry: direction in $73. Exit: nothing.
    %at($EE1C80, $EE1C80)
WorldTurnToNorth:
    php
    rep #$20
    lda.b world_heading
    cmp.w #$0000
    beq .L3
    cmp.w #$00B4
    bcs .L1
    dec a
    dec a
    and.w #$0FFE
    sta.b world_heading
    bra .L4
.L1:
    inc a
    inc a
    and.w #$0FFE
    cmp.w #$0168
    bne .L2
    lda.w #$0000
.L2:
    sta.b world_heading
    bra .L4
.L3:
    lda.b world_leave_asked
    and.w #$00FD
    ora.w #$0008
    sta.b world_leave_asked
.L4:
    plp
    rts

; @routine EE:1CB5 WorldTileUnderView
; WHAT IT DOES: Tells what kind of tile the vehicle is over.
; HOW: A tile has 16 by 16 pixels and the map 256 by 256 tiles. The tile's number leads into a
; table of one word a tile, with 256 words for each of the two worlds.
; WAITS: no.
; Entry: the place in $34 and $38. Exit: the tile's bits; bit 0 is set where a mount cannot go.
    %at($EE1CB5, $EE1CB5)
WorldTileUnderView:
    lda.w map_number_with_flags
    and.w #$01FF
    beq .L1
    lda.w #$0200
    sta.b world_scratch_7
    bra .L2
.L1:
    stz.b world_scratch_7
.L2:
    lda.b world_place_y
    asl a
    asl a
    asl a
    asl a
    and.w #$FF00
    sta.b world_scratch_1
    lda.b world_place_x
    lsr a
    lsr a
    lsr a
    lsr a
    and.w #$00FF
    clc
    adc.b world_scratch_1
    tax
    lda.l world_map,x
    and.w #$00FF
    asl a
    clc
    adc.b world_scratch_7
    tax
    lda.l world_tile_kinds,x
    rts

; @routine EE:1CEF WorldMoveUndo
; WHAT IT DOES: Takes the vehicle back to where it was before the last move.
; HOW: Copies the places and the way to scroll from $48 to $55 back to $33 to $41. The last word,
; $56, is read but never stored, so $42 keeps its value; the move does not change it.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($EE1CEF, $EE1CEF)
WorldMoveUndo:
    lda.b world_place_before
    sta.b world_place_x_fraction
    lda.b world_place_before+2
    sta.b world_place_x+1
    lda.b world_place_before+4
    sta.b world_place_y_fraction
    lda.b world_place_before+6
    sta.b world_place_y+1
    lda.b world_place_before+8
    sta.b world_gone_x
    lda.b world_place_before+10
    sta.b trench_matrix_a+1
    lda.b world_place_before+12
    sta.b world_gone_y
    lda.b world_place_before+14
    rts
