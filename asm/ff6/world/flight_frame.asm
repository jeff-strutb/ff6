; One frame of travel by airship or on a mount: turning, tilting, moving and climbing.

; @routine EE:1998 WorldFlightStep
; WHAT IT DOES: One frame of travel by airship or on a mount: the pad or a running script steers,
; then direction, backdrop, the horizon's lean and height, the place and the height above the
; ground follow.
; HOW: First the tile below is taken down at $C2 to $C9. Bit 0 of $E7 says that a script runs; it
; then steers instead of the pad. While bit 2 of $E8 is on, right and left on the pad clear and
; set bit 7 of the event byte $1EB6. Bits of $1E switch single parts off. Vehicle 2, a mount that
; keeps to the ground, is taken back when the new tile bars it, and tries to slide aside. A height
; that goes below 0 or above $7E00 is not taken. The lean is worked out with a 16-bit store to the
; multiplier, whose high byte falls into the divider's register and does nothing.
; WAITS: no.
; Entry: speeds in $26 (forward), $29 (turning) and $2D (climbing). Exit: nothing.
    %at($EE1998, $EE1998)
WorldFlightStep:
    rep #$20
    rep #$10
    lda.w map_number_with_flags
    and.w #$01FF
    cmp.w #$0001
    beq .L1
    stz.b world_scratch_7
    bra .L2
.L1:
    lda.w #$0200
    sta.b world_scratch_7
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
    clc
    adc.b world_scratch_1
    tax
    lda.l world_map,x
    and.w #$00FF
    sta.b world_tile_number
    asl a
    clc
    adc.b world_scratch_7
    tax
    lda.l world_tile_kinds,x
    sta.b world_tile_properties
    lda.b world_place_x
    sta.b world_tile_x
    lda.b world_place_y
    sta.b world_tile_y
    lda.b world_party_state
    bit.w #$0001
    beq .L3
    stz.b world_scratch_5
    jsr.w WorldRideScriptStep
    jsr.w WorldVehicleScriptSteer
    bra .L4
.L3:
    lda.b world_party_state
    bit.w #$0001
    bne .L4
    lda.b world_flight_off
    bit.w #$0001
    bne .L4
    jsr.w WorldVehiclePadSteer
.L4:
    sep #$20
    lda.b world_request_flags
    bit.b #$04
    beq .L6
    lda.b world_pad_held+1
    bit.b #$01
    beq .L5
    lda.w event_flags+54
    and.b #$7F
    sta.w event_flags+54
    bra .L6
.L5:
    bit.b #$02
    beq .L6
    lda.w event_flags+54
    ora.b #$80
    sta.w event_flags+54
.L6:
    rep #$20
    lda.b world_flight_off
    bit.w #$0002
    bne .L9
    sep #$20
    lda.b world_direction_fraction
    clc
    adc.b world_turn_speed
    sta.b world_direction_fraction
    rep #$20
    lda.b world_heading
    adc.b world_turn_speed+1
    bpl .L7
    clc
    adc.w #$0168
    bra .L8
.L7:
    cmp.w #$0168
    bcc .L8
    sec
    sbc.w #$0168
.L8:
    sta.b world_heading
.L9:
    rep #$20
    lda.b world_flight_off
    bit.w #$0004
    bne .L10
    sep #$20
    lda.b #$6C
    sta.w WRMPYA
    lda.b world_heading
    sta.w WRMPYB
    nop
    nop
    nop
    nop
    lda.w RDMPYH
    sta.b world_scratch_long_1
    stz.b world_scratch_long_1+1
    lda.b world_heading+1
    sta.w WRMPYB
    nop
    nop
    nop
    nop
    rep #$20
    lda.w RDMPYL
    clc
    adc.b world_scratch_long_1
    adc.b world_heading
    asl a
    and.w #$01FF
    sta.b world_scratch_1
    lda.w #$01FF
    sec
    sbc.b world_scratch_1
    sta.b world_backdrop_x
.L10:
    rep #$20
    lda.b world_flight_off
    bit.w #$0008
    bne .L14
    sep #$10
    lda.b world_turn_speed
    bpl .L11
    eor.w #$FFFF
.L11:
    lsr a
    lsr a
    lsr a
    tax
    stx.w WRMPYA
    lda.b world_speed
    lsr a
    lsr a
    lsr a
    lsr a
    tax
    sta.w WRMPYB
    nop
    nop
    nop
    ldx.w RDMPYH
    stx.w WRMPYA
    ldx.b #$F0
    stx.w WRMPYB
    lda.b world_turn_speed
    bpl .L12
    ldx.w RDMPYH
    txa
    bra .L13
.L12:
    ldx.w RDMPYH
    txa
    sta.b world_scratch_1
    tdc
    sec
    sbc.b world_scratch_1
.L13:
    sta.b world_lean
.L14:
    rep #$20
    sep #$10
    lda.b world_flight_off
    bit.w #$0010
    bne .L18
    lda.b world_climb_speed
    bpl .L15
    eor.w #$FFFF
.L15:
    lsr a
    lsr a
    lsr a
    sta.b world_scratch_1
    lda.b world_speed
    lsr a
    lsr a
    lsr a
    lsr a
    sep #$20
    sta.w WRMPYA
    lda.b world_scratch_1
    sta.w WRMPYB
    nop
    nop
    nop
    lda.w RDMPYH
    sta.w WRMPYA
    lda.b #$F0
    sta.w WRMPYB
    lda.b world_climb_speed+1
    bpl .L16
    lda.b #$92
    clc
    adc.w RDMPYH
    bra .L17
.L16:
    lda.b #$92
    sec
    sbc.w RDMPYH
.L17:
    sta.b world_ground_lines_level
.L18:
    rep #$20
    lda.b world_place_x_fraction
    sta.b world_place_before
    lda.b world_place_x+1
    sta.b world_place_before+2
    lda.b world_place_y_fraction
    sta.b world_place_before+4
    lda.b world_place_y+1
    sta.b world_place_before+6
    lda.b world_gone_x
    sta.b world_place_before+8
    lda.b trench_matrix_a+1
    sta.b world_place_before+10
    lda.b world_gone_y
    sta.b world_place_before+12
    lda.b trench_matrix_c+1
    sta.b world_place_before+14
    jsr.w WorldMoveAhead
    rep #$20
    lda.b world_view_mode
    cmp.w #$0002
    bne .L19
    rep #$10
    jsr.w WorldTileUnderView
    bit.w #$0001
    beq .L19
    jsr.w WorldMoveUndo
    jsr.w WorldSlideAside
.L19:
    sep #$10
    lda.b world_flight_off
    bit.w #$0040
    bne .L21
    lda.b world_climb_speed
    clc
    adc.b world_height
    cmp.w #$0000
    bmi .L20
    cmp.w #$7E01
    bpl .L20
    sta.b world_height
.L20:
    lda.b world_height
    clc
    adc.w #$3000
    sta.b world_scale
    ldx.b world_height+1
    stx.w WRMPYA
    ldx.b #$4F
    stx.w WRMPYB
    nop
    nop
    nop
    lda.w RDMPYL
    clc
    adc.w #$1800
    sta.b world_distance_first
.L21:
    rts
