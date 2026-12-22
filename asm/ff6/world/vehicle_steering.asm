; Steering the airship and the chocobo on the world map, by the pad or by a script.

; @routine EE:6BEC WorldVehiclePadSteer
; WHAT IT DOES: One frame of the player's steering on the world map: the airship or, when $20 is 2,
; the chocobo. Turns, speeds up, climbs, gets off, puts the small map away; on the airship also
; slides sideways, opens the airship's own script and meets the enemy that roams the sky.
; HOW: Only speeds are changed here; the frame's work adds them to the place, the heading and the
; altitude. With Y held the heading stays: the cross's way from the table at EE:6D2F, in degrees, is
; added to the heading, and the place moves by twice the sine and cosine of it. X keeps heading and
; altitude at $11F2 and $11F4 and starts the script whose place is at EE:B269. In the World of Ruin,
; with A held and bit 0 of $1DD2 clear, a place of 64 dots square that matches one of the two at
; $0B00 stops the airship and asks for the battle at entry $174 of the group table. The pad's word is
; kept at $31 so that Start counts once.
; WAITS: no.
; Entry: the pad at $04, newly pressed buttons at $08. Exit: nothing.
    %at($EE6BEC, $EE6BE6)
WorldVehiclePadSteer:
    php
    sep #$20
    lda.b world_view_mode
    cmp.b #$02
    bne .L1
    jmp.w .L45
.L1:
    sep #$20
    rep #$10
    lda.b world_pad_held+1
    bit.b #$40
    beq .L2
    jmp.w .L19
.L2:
    sep #$20
    rep #$10
    lda.b world_pad_held+1
    bit.b #$01
    beq .L3
    rep #$20
    lda.b world_turn_speed
    sec
    sbc.w #$0020
    sta.b world_turn_speed
    lda.b world_turn_speed+2
    sbc.w #$0000
    sta.b world_turn_speed+2
    lda.w #$FE00
    cmp.b world_turn_speed
    bmi .L6
    lda.w #$FE00
    sta.b world_turn_speed
    bra .L6
.L3:
    sep #$20
    lda.b world_pad_held+1
    bit.b #$02
    beq .L4
    rep #$20
    rep #$21
    lda.b world_turn_speed
    adc.w #$0020
    sta.b world_turn_speed
    lda.b world_turn_speed+2
    adc.w #$0000
    sta.b world_turn_speed+2
    lda.w #$0201
    cmp.b world_turn_speed
    bpl .L6
    lda.w #$0200
    sta.b world_turn_speed
    bra .L6
.L4:
    rep #$20
    lda.b world_turn_speed
    beq .L6
    bmi .L5
    sec
    sbc.w #$0010
    sta.b world_turn_speed
    lda.b world_turn_speed+2
    sbc.w #$0000
    sta.b world_turn_speed+2
    bra .L6
.L5:
    clc
    adc.w #$0010
    sta.b world_turn_speed
    lda.b world_turn_speed+2
    adc.w #$0000
    sta.b world_turn_speed+2
.L6:
    rep #$20
    lda.b world_pad_held
    bit.w #$0080
    beq .L7
    lda.b world_speed
    clc
    adc.w #$0040
    cmp.w #$0801
    bpl .L9
    sta.b world_speed
    bra .L9
.L7:
    lda.b world_speed
    sec
    sbc.w #$0080
    cmp.w #$0000
    bpl .L8
    lda.w #$0000
.L8:
    sta.b world_speed
.L9:
    sep #$20
    lda.b world_pad_held+1
    bit.b #$08
    beq .L10
    rep #$20
    lda.b world_climb_speed
    sec
    sbc.w #$0020
    cmp.w #$FE00
    bmi .L13
    sta.b world_climb_speed
    bra .L13
.L10:
    sep #$20
    lda.b world_pad_held+1
    bit.b #$04
    beq .L11
    rep #$20
    lda.b world_climb_speed
    clc
    adc.w #$0020
    cmp.w #$0201
    bpl .L13
    sta.b world_climb_speed
    bra .L13
.L11:
    rep #$20
    lda.b world_climb_speed
    bmi .L12
    sec
    sbc.w #$0010
    bcc .L13
    sta.b world_climb_speed
    bra .L13
.L12:
    clc
    adc.w #$0010
    sta.b world_climb_speed
.L13:
    rep #$20
    lda.b world_pad_held
    and.w #$0220
    cmp.w #$0220
    bne .L15
    lda.w world_heading
    inc a
    inc a
    cmp.w #$0168
    bmi .L14
    sec
    sbc.w #$0168
.L14:
    sta.w world_heading
.L15:
    lda.b world_pad_held
    and.w #$0110
    cmp.w #$0110
    bne .L17
    lda.w world_heading
    dec a
    dec a
    cmp.w #$0000
    bpl .L16
    clc
    adc.w #$0168
.L16:
    sta.w world_heading
.L17:
    lda.b world_pad_held+1
    bit.w #$0080
    beq .L18
    jsr.w WorldLand
.L18:
    jmp.w .L37
    %at($EE6D45, $EE6D3F)
.L19:
    rep #$20
    lda.b world_pad_held+1
    and.w #$000F
    bne .L20
    jmp.w .L31
.L20:
    asl a
    tax
    lda.l pad_cross_degrees,x
    clc
    adc.b world_heading
    cmp.w #$0168
    bcc .L21
    sbc.w #$0168
.L21:
    sta.b world_scratch_1
    cmp.w #$00B4
    bcc .L22
    sbc.w #$00B4
.L22:
    tax
    lda.l world_sine_table,x
    sta.b world_scratch_4
    lda.l world_cosine_table,x
    sta.b world_scratch_5
    rep #$20
    sep #$10
    lda.b world_scratch_1
    cmp.w #$00B4
    bcc .L25
    ldx.b #$00
    stx.b world_scratch_2+1
    cmp.w #$010E
    bcc .L24
.L23:
    ldx.b #$01
    stx.b world_scratch_2
    bra .L26
.L24:
    ldx.b #$00
    stx.b world_scratch_2
    bra .L26
.L25:
    ldx.b #$01
    stx.b world_scratch_2+1
    cmp.w #$005A
    bcc .L23
    bra .L24
.L26:
    stz.b world_scratch_long_1+1
    ldx.b world_scratch_5
    stx.w WRMPYA
    ldx.b #$02
    stx.w WRMPYB
    nop
    nop
    nop
    lda.w RDMPYL
    sta.b world_scratch_long_1
    ldx.b world_scratch_2
    bne .L27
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
    bra .L28
.L27:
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
.L28:
    ldx.b world_scratch_4
    stx.w WRMPYA
    ldx.b #$02
    stx.w WRMPYB
    nop
    nop
    nop
    lda.w RDMPYL
    sta.b world_scratch_long_1
    ldx.b world_scratch_2+1
    bne .L29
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
    bra .L30
.L29:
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
.L30:
    lda.b world_place_x
    and.w #$0FFF
    sta.b world_place_x
    lda.b world_place_y
    and.w #$0FFF
    sta.b world_place_y
.L31:
    lda.b world_turn_speed
    beq .L33
    bmi .L32
    sec
    sbc.w #$0010
    sta.b world_turn_speed
    lda.b world_turn_speed+2
    sbc.w #$0000
    sta.b world_turn_speed+2
    bra .L33
.L32:
    clc
    adc.w #$0010
    sta.b world_turn_speed
    lda.b world_turn_speed+2
    adc.w #$0000
    sta.b world_turn_speed+2
.L33:
    lda.b world_climb_speed
    bmi .L34
    sec
    sbc.w #$0010
    bcc .L35
    sta.b world_climb_speed
    bra .L35
.L34:
    clc
    adc.w #$0010
    sta.b world_climb_speed
.L35:
    lda.b world_speed
    sec
    sbc.w #$0080
    cmp.w #$0000
    bpl .L36
    lda.w #$0000
.L36:
    sta.b world_speed
.L37:
    rep #$20
    lda.b world_pad_before+1
    bit.w #$0010
    bne .L39
    lda.b world_pad_held+1
    bit.w #$0010
    beq .L39
    lda.w world_flags
    bit.w #$0001
    bne .L38
    ora.w #$0001
    sta.w world_flags
    jsr.w WorldSmallMapHide
    jsr.w WorldSmallMapMarksHide
    bra .L39
.L38:
    and.w #$FFFE
    sta.w world_flags
    jsr.w WorldSmallMapShow
.L39:
    lda.b world_pad_held
    sta.b world_pad_before
    lda.b world_leave_asked
    bne .L40
    lda.b world_buttons_new
    bit.w #$0040
    beq .L40
    stz.b world_script_place
    lda.b world_height
    sta.w world_start_height
    lda.b world_heading
    ora.w #$8000
    sta.w world_start_heading
    sep #$20
    lda.l airship_deck_script
    sta.b world_script_pointer
    lda.l airship_deck_script+1
    sta.b world_script_pointer+1
    lda.l airship_deck_script+2
    clc
    adc.b #$CA
    sta.b world_script_pointer+2
    lda.b world_party_state
    ora.b #$41
    sta.b world_party_state
.L40:
    sep #$20
    lda.w map_number_with_flags
    cmp.b #$01
    bne .L44
    lda.b world_pad_held
    bit.b #$80
    beq .L44
    lda.w battle_flags+9
    bit.b #$01
    bne .L44
    rep #$30
    lda.b world_place_x
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    and.w #$00FF
    sta.b world_scratch_1
    lda.b world_place_y
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    and.w #$00FF
    sta.b world_scratch_2
    ldx.w #$0000
.L41:
    lda.l bank0(sky_enemy_places),x
    cmp.b world_scratch_1
    bne .L42
    lda.l bank0(sky_enemy_places)+2,x
    cmp.b world_scratch_2
    bne .L42
    bra .L43
.L42:
    inx
    inx
    inx
    inx
    cpx.w #$0008
    bne .L41
    bra .L44
.L43:
    stz.b world_speed
    stz.b world_speed+2
    stz.b world_turn_speed+1
    stz.b world_turn_speed+3
    stz.b world_climb_speed
    rep #$10
    ldx.w #$0174
    lda.l event_battle_groups,x
    sta.w battle_formation
    lda.w #$0029
    sta.w battle_background
    sep #$20
    stz.w battle_request_flags
    lda.w world_flags
    ora.b #$22
    sta.w world_flags
    lda.w world_transport
    ora.b #$01
    sta.w world_transport
.L44:
    plp
    rts
.L45:
    sep #$20
    rep #$10
    lda.b world_pad_held+1
    bit.b #$01
    beq .L46
    rep #$20
    lda.b world_turn_speed
    sec
    sbc.w #$0020
    sta.b world_turn_speed
    lda.b world_turn_speed+2
    sbc.w #$0000
    sta.b world_turn_speed+2
    lda.w #$FE00
    cmp.b world_turn_speed
    bmi .L49
    lda.w #$FE00
    sta.b world_turn_speed
    bra .L49
.L46:
    sep #$20
    lda.b world_pad_held+1
    bit.b #$02
    beq .L47
    rep #$21
    lda.b world_turn_speed
    adc.w #$0020
    sta.b world_turn_speed
    lda.b world_turn_speed+2
    adc.w #$0000
    sta.b world_turn_speed+2
    lda.w #$0201
    cmp.b world_turn_speed
    bpl .L49
    lda.w #$0200
    sta.b world_turn_speed
    bra .L49
.L47:
    rep #$20
    lda.b world_turn_speed
    beq .L49
    bmi .L48
    sec
    sbc.w #$0020
    sta.b world_turn_speed
    lda.b world_turn_speed+2
    sbc.w #$0000
    sta.b world_turn_speed+2
    bra .L49
.L48:
    clc
    adc.w #$0020
    sta.b world_turn_speed
    lda.b world_turn_speed+2
    adc.w #$0000
    sta.b world_turn_speed+2
.L49:
    rep #$20
    lda.b world_pad_held
    bit.w #$0800
    bne .L50
    bit.w #$0080
    beq .L51
.L50:
    lda.b world_speed
    clc
    adc.w #$0040
    cmp.w #$0101
    bpl .L53
    sta.b world_speed
    bra .L53
.L51:
    lda.b world_speed
    sec
    sbc.w #$0080
    cmp.w #$0000
    bpl .L52
    lda.w #$0000
.L52:
    sta.b world_speed
.L53:
    rep #$20
    lda.b world_pad_held
    and.w #$0220
    cmp.w #$0220
    bne .L55
    lda.w world_heading
    inc a
    inc a
    cmp.w #$0168
    bmi .L54
    sec
    sbc.w #$0168
.L54:
    sta.w world_heading
.L55:
    lda.b world_pad_held
    and.w #$0110
    cmp.w #$0110
    bne .L57
    lda.w world_heading
    dec a
    dec a
    cmp.w #$0000
    bpl .L56
    clc
    adc.w #$0168
.L56:
    sta.w world_heading
.L57:
    lda.b world_pad_held+1
    bit.w #$0080
    beq .L58
    jsr.w WorldLand
.L58:
    rep #$20
    lda.b world_pad_before+1
    bit.w #$0010
    bne .L60
    lda.b world_pad_held+1
    bit.w #$0010
    beq .L60
    lda.w world_flags
    bit.w #$0001
    bne .L59
    ora.w #$0001
    sta.w world_flags
    jsr.w WorldSmallMapHide
    jsr.w WorldSmallMapMarksHide
    bra .L60
.L59:
    and.w #$FFFE
    sta.w world_flags
    jsr.w WorldSmallMapShow
.L60:
    lda.b world_pad_held
    sta.b world_pad_before
    plp
    rts

; @routine EE:75D3 WorldVehicleScriptSteer
; WHAT IT DOES: One frame of steering by a script: does with the buttons a script has pressed what
; the player's steering does with the pad's.
; HOW: The buttons come from $60, where the script's movement command puts them. Letting go of A
; does not slow the vehicle down here; only the B bit does.
; WAITS: no.
; Entry: $60 the buttons. Exit: nothing.
    %at($EE75D3, $EE75CD)
WorldVehicleScriptSteer:
    sep #$20
    lda.b world_scratch_5+1
    bit.b #$01
    beq .L1
    rep #$20
    lda.b world_turn_speed
    sec
    sbc.w #$0020
    sta.b world_turn_speed
    lda.b world_turn_speed+2
    sbc.w #$0000
    sta.b world_turn_speed+2
    lda.w #$FE00
    cmp.b world_turn_speed
    bmi .L4
    lda.w #$FE00
    sta.b world_turn_speed
    bra .L4
.L1:
    sep #$20
    lda.b world_scratch_5+1
    bit.b #$02
    beq .L2
    rep #$20
    rep #$21
    lda.b world_turn_speed
    adc.w #$0020
    sta.b world_turn_speed
    lda.b world_turn_speed+2
    adc.w #$0000
    sta.b world_turn_speed+2
    lda.w #$0201
    cmp.b world_turn_speed
    bpl .L4
    lda.w #$0200
    sta.b world_turn_speed
    bra .L4
.L2:
    rep #$20
    lda.b world_turn_speed
    beq .L4
    bmi .L3
    sec
    sbc.w #$0010
    sta.b world_turn_speed
    lda.b world_turn_speed+2
    sbc.w #$0000
    sta.b world_turn_speed+2
    bra .L4
.L3:
    clc
    adc.w #$0010
    sta.b world_turn_speed
    lda.b world_turn_speed+2
    adc.w #$0000
    sta.b world_turn_speed+2
.L4:
    rep #$20
    lda.b world_scratch_5
    bit.w #$0080
    beq .L5
    lda.b world_speed
    clc
    adc.w #$0040
    cmp.w #$0801
    bpl .L5
    sta.b world_speed
    bra .L5
.L5:
    sep #$20
    lda.b world_scratch_5+1
    bit.b #$80
    beq .L7
    rep #$20
    lda.b world_speed
    sec
    sbc.w #$0080
    cmp.w #$0000
    bpl .L6
    lda.w #$0000
.L6:
    sta.b world_speed
.L7:
    sep #$20
    lda.b world_scratch_5+1
    bit.b #$08
    beq .L8
    rep #$20
    lda.b world_climb_speed
    sec
    sbc.w #$0020
    cmp.w #$FE00
    bmi .L11
    sta.b world_climb_speed
    bra .L11
.L8:
    sep #$20
    lda.b world_scratch_5+1
    bit.b #$04
    beq .L9
    rep #$20
    lda.b world_climb_speed
    clc
    adc.w #$0020
    cmp.w #$0201
    bpl .L11
    sta.b world_climb_speed
    bra .L11
.L9:
    rep #$20
    lda.b world_climb_speed
    bmi .L10
    sec
    sbc.w #$0010
    bcc .L11
    sta.b world_climb_speed
    bra .L11
.L10:
    clc
    adc.w #$0010
    sta.b world_climb_speed
.L11:
    rep #$20
    lda.b world_scratch_5
    and.w #$0220
    cmp.w #$0220
    bne .L13
    lda.w world_heading
    inc a
    inc a
    cmp.w #$0168
    bmi .L12
    sec
    sbc.w #$0168
.L12:
    sta.w world_heading
.L13:
    lda.b world_scratch_5
    and.w #$0110
    cmp.w #$0110
    bne .L15
    lda.w world_heading
    dec a
    dec a
    cmp.w #$0000
    bpl .L14
    clc
    adc.w #$0168
.L14:
    sta.w world_heading
.L15:
    sep #$20
    rts
