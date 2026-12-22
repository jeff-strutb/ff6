; The Serpent Trench: the tunnel of rock that bends round the party as the current carries it.

; @routine EE:235B WorldTrenchDrawTunnel
; WHAT IT DOES: One frame of the Serpent Trench: works out how the tunnel ahead bends, lists the dots its
; walls are made of, turns the picture and moves one row on.
; HOW: The bends of the rows ahead stand in rings of 64, with $36 the row the party is in. First the middle
; of 24 rows is worked out, down the screen (ring $7F:0AF8) and across it (ring $7F:0AB8), by multiplying the
; bend with a table of distances. Then 22 rows, the farthest first, each give twelve dots of the shape the
; step names; a dot is drawn in towards the middle of its row by the row's scale, and goes with its picture's
; offset to the list at $7F:01E0, zeros for a dot that is not there. If bit 7 of $11F6 is set the picture
; also sways: a speed of 24 bits that grows by 2 or falls by 2 for a random number of frames is added to the
; angle, which is kept from 0 to 359 degrees, and $36 goes on a row more. Last the sine and cosine of the
; angle, times three, become the matrix.
; Original bugs: the sign flag of the bend across is counted down once for every part below zero and never
; put back, so that later parts can come out with the wrong sign. And the high byte A came in with is taken
; into the index: a step that leaves something other than zero there has the middles across written 256 bytes
; or more too far on for that frame.
; WAITS: no.
; Entry: the high byte of A as said. Exit: nothing.
    %at($EE235B, $EE2355)
WorldTrenchDrawTunnel:
    sep #$20
    lda.b #$00
    pha
    plb
    stz.b world_scratch_5
    ldx.b trench_row
    stx.b world_place_y
    lda.l trench_depth,x
    clc
    adc.b #$28
    sta.b world_scratch_1
    lda.b #$32
    sec
    sbc.b world_scratch_1
    bpl .L1
    eor.b #$FF
    inc a
    inc.b world_scratch_5
.L1:
    sta.w WRMPYA
    lda.l trench_bend_down,x
    sta.b world_scratch_3
    ldy.w #$0018
.L2:
    tyx
    lda.l trench_bend_scales,x
    sta.w WRMPYB
    ldx.b world_place_y
    lda.l trench_bend_down,x
    sec
    sbc.b world_scratch_3
    sta.b world_scratch_4
    lda.b world_scratch_5
    beq .L3
    lda.b #$FF
    eor.w RDMPYH
    inc a
    bra .L4
.L3:
    lda.w RDMPYH
.L4:
    sec
    sbc.b world_scratch_4
    clc
    adc.b world_scratch_1
    sta.l trench_middle_y,x
    txa
    inc a
    and.b #$3F
    sta.b world_place_y
    tax
    beq .L5
    cmp.b #$20
    bne .L6
.L5:
    lda.l trench_bend_down,x
    sec
    sbc.b world_scratch_4
    sta.b world_scratch_3
.L6:
    dey
    bne .L2
    stz.b world_scratch_5
    ldx.b trench_row
    stx.b world_place_y
    lda.l trench_bend_across,x
    bpl .L7
    eor.b #$FF
    inc a
    inc.b world_scratch_5
.L7:
    sta.w WRMPYA
    ldy.w #$0000
.L8:
    tyx
    lda.l trench_bend_parts,x
    bpl .L9
    eor.b #$FF
    inc a
    dec.b world_scratch_5
.L9:
    sta.w WRMPYB
    lda.b world_place_y
    tax
    inc a
    and.b #$3F
    sta.b world_place_y
    lda.b world_scratch_5
    beq .L10
    lda.b #$FF
    eor.w RDMPYH
    inc a
    bra .L11
.L10:
    lda.w RDMPYH
.L11:
    clc
    adc.b #$40
    sta.l trench_middle_x,x
    iny
    cpy.w #$0018
    bne .L8
    ldy.w #$0016
    sty.b world_loop_count_1
    rep #$21
    lda.b trench_row
    adc.w #$0017
    and.w #$003F
    sta.b world_place_y
    sep #$20
    ldx.w #$01E0
    stx.w WMADDL
    lda.b #$7F
    sta.w WMADDH
.L12:
    sep #$30
    ldx.b world_place_y
    lda.l trench_middle_x,x
    sta.b world_scratch_1
    lda.l trench_middle_y,x
    sta.b world_scratch_2
    ldx.b world_loop_count_1
    lda.l trench_row_scales,x
    sta.w WRMPYA
    ldx.b world_place_y
    rep #$30
    lda.l trench_row_shapes,x
    and.w #$00FF
    xba
    lsr a
    lsr a
    lsr a
    sta.b world_scratch_long_1
    lsr a
    clc
    adc.b world_scratch_long_1
    tax
    ldy.w #$000C
.L13:
    rep #$20
    lda.l trench_shapes,x
    beq .L14
    lda.l trench_shapes+2,x
    bra .L15
.L14:
    sep #$20
    stz.w WMDATA
    stz.w WMDATA
    stz.w WMDATA
    stz.w WMDATA
    jmp.w .L22
.L15:
    sep #$21
    stz.b world_scratch_3
    lda.l trench_shapes,x
    sbc.b world_scratch_1
    bpl .L16
    eor.b #$FF
    inc a
    inc.b world_scratch_3
.L16:
    sta.w WRMPYB
    lda.b world_scratch_3
    beq .L17
    lda.b #$FF
    eor.w RDMPYH
    inc a
    bra .L18
.L17:
    lda.w RDMPYH
.L18:
    clc
    adc.b world_scratch_1
    sta.w WMDATA
    stz.b world_scratch_3
    lda.l trench_shapes+1,x
    sec
    sbc.b world_scratch_2
    bpl .L19
    eor.b #$FF
    inc a
    inc.b world_scratch_3
.L19:
    sta.w WRMPYB
    lda.b world_scratch_3
    beq .L20
    lda.b #$FF
    eor.w RDMPYH
    inc a
    bra .L21
.L20:
    lda.w RDMPYH
.L21:
    clc
    adc.b world_scratch_2
    sta.w WMDATA
    lda.l trench_shapes+2,x
    sta.w WMDATA
    lda.l trench_shapes+3,x
    sta.w WMDATA
.L22:
    inx
    inx
    inx
    inx
    dey
    beq .L23
    jmp.w .L13
.L23:
    lda.b world_place_y
    dec a
    and.b #$3F
    sta.b world_place_y
    dec.b world_loop_count_1
    beq .L24
    jmp.w .L12
.L24:
    lda.w world_flags
    bit.b #$80
    beq .L32
    lda.b trench_row
    inc a
    sta.b trench_row
    lda.b world_heading
    bne .L27
    tdc
    lda.w world_heading+1
    inc.w world_heading+1
    tax
    lda.l random_table,x
    bmi .L25
    lda.b #$00
    bra .L26
.L25:
    lda.b #$FF
.L26:
    sta.b world_turn_speed+3
    lda.l random_table,x
    and.b #$3F
    inc a
    sta.b world_heading
.L27:
    dec.b world_heading
    lda.b world_turn_speed+3
    beq .L28
    rep #$20
    sec
    lda.b world_turn_speed
    sbc.w #$0002
    sta.b world_turn_speed
    sep #$20
    lda.b world_turn_speed+2
    sbc.b #$00
    sta.b world_turn_speed+2
    bra .L29
.L28:
    rep #$21
    lda.b world_turn_speed
    adc.w #$0002
    sta.b world_turn_speed
    sep #$20
    lda.b world_turn_speed+2
    adc.b #$00
    sta.b world_turn_speed+2
.L29:
    lda.b trench_angle_part
    clc
    adc.b world_turn_speed
    sta.b trench_angle_part
    rep #$20
    lda.b trench_angle
    adc.b world_turn_speed+1
    bmi .L30
    cmp.w #$0168
    bcc .L31
    sec
    sbc.w #$0168
    bra .L31
.L30:
    clc
    adc.w #$0168
.L31:
    sta.b trench_angle
.L32:
    rep #$20
    lda.b trench_angle
    cmp.w #$00B4
    bcc .L33
    sec
    sbc.w #$00B4
.L33:
    tax
    lda.l world_sine_table,x
    and.w #$00FF
    sta.b world_scratch_1
    lda.l world_cosine_table,x
    and.w #$00FF
    sta.b world_scratch_2
    lda.b trench_angle
    cmp.w #$00B4
    bcs .L35
    cmp.w #$005A
    bcs .L34
    bra .L37
.L34:
    lda.b world_scratch_2
    eor.w #$FFFF
    inc a
    sta.b world_scratch_2
    bra .L37
.L35:
    cmp.w #$010E
    bcs .L36
    lda.b world_scratch_1
    eor.w #$FFFF
    inc a
    sta.b world_scratch_1
    lda.b world_scratch_2
    eor.w #$FFFF
    inc a
    sta.b world_scratch_2
    bra .L37
.L36:
    lda.b world_scratch_1
    eor.w #$FFFF
    inc a
    sta.b world_scratch_1
.L37:
    lda.b world_scratch_2
    asl a
    clc
    adc.b world_scratch_2
    sta.l bank0(trench_matrix_a)
    lda.b world_scratch_1
    asl a
    clc
    adc.b world_scratch_1
    sta.l bank0(trench_matrix_b)
    eor.w #$FFFF
    inc a
    sta.l bank0(trench_matrix_c)
    sep #$20
    lda.b trench_row
    inc a
    and.b #$3F
    sta.b trench_row
    plp
    rts

; @routine EE:25F5 WorldTrenchLoadStep
; WHAT IT DOES: Reads one step of the Serpent Trench's course: how the next 32 rows bend, how they look and
; what happens there.
; HOW: A step is five bytes at EE:2EF2 plus $64: the bend down (it picks a line from each of two tables), the
; bend across, the shapes of the rows, the parts of the bend for each row, and the order that is
; carried out next. Each of the first four picks a line of 32 bytes. Four of the lines go into the half of
; the ring that $58 names; the parts of the bend are not a ring and go to $7F:0BF8 always. The order goes to
; $F0.
; WAITS: no.
; Entry: $64 the step's offset, $58 the half of the ring, 0 or 32. Exit: nothing; $F0 the order.
    %at($EE25F5, $EE25EF)
WorldTrenchLoadStep:
    php
    rep #$20
    ldx.b world_scratch_7
    lda.l trench_course,x
    and.w #$00FF
    xba
    lsr a
    lsr a
    lsr a
    sta.b world_scratch_2
    clc
    adc.w #ver($2692,$268C)
    tax
    lda.b world_scratch_1
    clc
    adc.w #$0B38
    tay
    lda.w #$001F
    mvn $7F,$EE
    lda.b world_scratch_2
    clc
    adc.w #ver($2832,$282C)
    tax
    lda.b world_scratch_1
    clc
    adc.w #$0B78
    tay
    lda.w #$001F
    mvn $7F,$EE
    ldx.b world_scratch_7
    lda.l trench_course+1,x
    and.w #$00FF
    xba
    lsr a
    lsr a
    lsr a
    clc
    adc.w #ver($2A32,$2A2C)
    tax
    lda.b world_scratch_1
    clc
    adc.w #$0BB8
    tay
    lda.w #$001F
    mvn $7F,$EE
    ldx.b world_scratch_7
    lda.l trench_course+2,x
    and.w #$00FF
    xba
    lsr a
    lsr a
    lsr a
    clc
    adc.w #ver($2A92,$2A8C)
    tax
    lda.b world_scratch_1
    clc
    adc.w #$0C18
    tay
    lda.w #$001F
    mvn $7F,$EE
    ldx.b world_scratch_7
    lda.l trench_course+3,x
    and.w #$00FF
    xba
    lsr a
    lsr a
    lsr a
    clc
    adc.w #ver($2A12,$2A0C)
    tax
    ldy.w #$0BF8
    lda.w #$001F
    mvn $7F,$EE
    sep #$20
    ldx.b world_scratch_7
    lda.l trench_course+4,x
    sta.b world_script_command
    plp
    rts
