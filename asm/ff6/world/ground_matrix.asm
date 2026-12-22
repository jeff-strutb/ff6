; The ground's perspective: a Mode 7 matrix for every line of the picture.

; @routine EE:3A80 WorldGroundPerspective
; WHAT IT DOES: Works out the Mode 7 matrix for each line of the ground, from the direction faced in $73
; (0 to 359 degrees) and the distances of the first and the last line, so that the map lies flat to the
; horizon.
; HOW: $87 is how many lines of ground there are. Up to 224 the numbers are for that many lines; over 224
; they are for 448 less $87 while the picture is full of ground. First the pointers of the HDMA's line tables
; are set, two parts of 124 lines on from each other for each of the four numbers, starting so far before the
; numbers that these begin at the horizon; the first and the fourth number are the same table. The step in
; the distance from line to line is the difference of $8F and $8D over the lines. For each line the scale is
; $8B divided by the whole part of the distance, and is multiplied by the sine and the cosine, 8 bits each,
; in two halves. The cosines go to $0300, the sine and its opposite to $04C0 and $0680, which way round by
; the half turn faced. The lines are done in two stretches, the first of 126, as the index has 8 bits.
; Original bug: with no lines at all the first loop would run 65,536 times.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($EE3A80, $EE3A7A)
WorldGroundPerspective:
    rep #$20
    rep #$10
    stz.b world_scratch_long_1+1
    stz.b world_scratch_long_2+1
    lda.b world_ground_lines
    cmp.w #$00E1
    bcc .L1
    lda.w #$01C0
    sec
    sbc.b world_ground_lines
    sta.b world_matrix_line_count
    lda.w #$00E0
    bra .L2
.L1:
    sta.b world_matrix_line_count
.L2:
    asl a
    tax
    clc
    adc.w #$0140
    sta.b world_matrix_a_table+1
    sta.b world_matrix_d_table+1
    adc.w #$00F8
    sta.b world_matrix_a_table+4
    sta.b world_matrix_d_table+4
    txa
    adc.w #$0300
    sta.b world_matrix_b_table+1
    adc.w #$00F8
    sta.b world_matrix_b_table+4
    txa
    adc.w #$04C0
    sta.b world_matrix_c_table+1
    adc.w #$00F8
    sta.b world_matrix_c_table+4
    rep #$20
    sep #$10
    ldx.b world_matrix_line_count
    lda.b world_distance_last
    sec
    sbc.b world_distance_first
    bcs .L3
    eor.w #$FFFF
    inc a
.L3:
    php
    sta.w WRDIVL
    stx.w WRDIVB
    lda.w world_heading
    cmp.w #$00B4
    bcc .L4
    sbc.w #$00B4
.L4:
    tax
    lda.l world_sine_table,x
    sta.b world_sine
    lda.l world_cosine_table,x
    sta.b world_cosine
    plp
    lda.w RDDIVL
    bcs .L5
    eor.w #$FFFF
    inc a
.L5:
    sta.b world_distance_step
    lda.b world_matrix_line_count
    cmp.w #$007E
    bcs .L6
    sta.b world_loop_count_1
    stz.b world_loop_count_2
    bra .L7
.L6:
    stz.b world_loop_count_1
    ldx.b #$7E
    stx.b world_loop_count_1
    sbc.w #$007E
    sta.b world_loop_count_2
.L7:
    lda.b world_scale
    sta.b world_line_dividend
    lda.b world_distance_first
    sta.b world_line_distance
    lda.w world_heading
    cmp.w #$00B4
    bcc .L9
    cmp.w #$010E
    bcc .L8
    jmp.w .L22
.L8:
    jmp.w .L18
.L9:
    cmp.w #$005A
    bcc .L10
    jmp.w .L14
.L10:
    ldy.b #$00
.L11:
    lda.b world_line_dividend
    sta.w WRDIVL
    ldx.b world_line_distance+1
    stx.w WRDIVB
    lda.b world_line_distance
    clc
    adc.b world_distance_step
    sta.b world_line_distance
    iny
    ldx.b world_cosine
    stx.w WRMPYA
    lda.w RDDIVL
    sta.b world_scratch_long_2
    tax
    stx.w WRMPYB
    xba
    tax
    lda.w RDMPYL
    sta.b world_scratch_long_1
    stx.w WRMPYB
    lda.b world_scratch_long_1+1
    clc
    adc.w RDMPYL
    sta.w world_matrix_a_base,y
    ldx.b world_sine
    stx.w WRMPYA
    ldx.b world_scratch_long_2
    stx.w WRMPYB
    ldx.b world_scratch_long_2+1
    iny
    lda.w RDMPYL
    sta.b world_scratch_long_1
    stx.w WRMPYB
    lda.b world_scratch_long_1+1
    clc
    adc.w RDMPYL
    sta.w world_matrix_a+446,y
    eor.w #$FFFF
    inc a
    sta.w world_matrix_b+446,y
    dec.b world_loop_count_1
    bne .L11
    ldy.b #$00
.L12:
    dec.b world_loop_count_2
    bmi .L13
    lda.b world_line_dividend
    sta.w WRDIVL
    ldx.b world_line_distance+1
    stx.w WRDIVB
    lda.b world_line_distance
    clc
    adc.b world_distance_step
    sta.b world_line_distance
    iny
    ldx.b world_cosine
    stx.w WRMPYA
    lda.w RDDIVL
    sta.b world_scratch_long_2
    tax
    stx.w WRMPYB
    xba
    tax
    lda.w RDMPYL
    sta.b world_scratch_long_1
    stx.w WRMPYB
    lda.b world_scratch_long_1+1
    clc
    adc.w RDMPYL
    sta.w world_matrix_a+251,y
    ldx.b world_sine
    stx.w WRMPYA
    ldx.b world_scratch_long_2
    stx.w WRMPYB
    ldx.b world_scratch_long_2+1
    iny
    lda.w RDMPYL
    sta.b world_scratch_long_1
    stx.w WRMPYB
    lda.b world_scratch_long_1+1
    clc
    adc.w RDMPYL
    sta.w world_matrix_b+250,y
    eor.w #$FFFF
    inc a
    sta.w world_matrix_c+250,y
    bra .L12
.L13:
    jmp.w .L26
.L14:
    ldy.b #$00
.L15:
    lda.b world_line_dividend
    sta.w WRDIVL
    ldx.b world_line_distance+1
    stx.w WRDIVB
    lda.b world_line_distance
    clc
    adc.b world_distance_step
    sta.b world_line_distance
    iny
    ldx.b world_cosine
    stx.w WRMPYA
    lda.w RDDIVL
    sta.b world_scratch_long_2
    tax
    stx.w WRMPYB
    xba
    tax
    lda.w RDMPYL
    sta.b world_scratch_long_1
    stx.w WRMPYB
    lda.b world_scratch_long_1+1
    clc
    adc.w RDMPYL
    eor.w #$FFFF
    inc a
    sta.w world_matrix_a_base,y
    ldx.b world_sine
    stx.w WRMPYA
    ldx.b world_scratch_long_2
    stx.w WRMPYB
    ldx.b world_scratch_long_2+1
    iny
    lda.w RDMPYL
    sta.b world_scratch_long_1
    stx.w WRMPYB
    lda.b world_scratch_long_1+1
    clc
    adc.w RDMPYL
    sta.w world_matrix_a+446,y
    eor.w #$FFFF
    inc a
    sta.w world_matrix_b+446,y
    dec.b world_loop_count_1
    bne .L15
    ldy.b #$00
.L16:
    dec.b world_loop_count_2
    bmi .L17
    lda.b world_line_dividend
    sta.w WRDIVL
    ldx.b world_line_distance+1
    stx.w WRDIVB
    lda.b world_line_distance
    clc
    adc.b world_distance_step
    sta.b world_line_distance
    iny
    ldx.b world_cosine
    stx.w WRMPYA
    lda.w RDDIVL
    sta.b world_scratch_long_2
    tax
    stx.w WRMPYB
    xba
    tax
    lda.w RDMPYL
    sta.b world_scratch_long_1
    stx.w WRMPYB
    lda.b world_scratch_long_1+1
    clc
    adc.w RDMPYL
    eor.w #$FFFF
    inc a
    sta.w world_matrix_a+251,y
    ldx.b world_sine
    stx.w WRMPYA
    ldx.b world_scratch_long_2
    stx.w WRMPYB
    ldx.b world_scratch_long_2+1
    iny
    lda.w RDMPYL
    sta.b world_scratch_long_1
    stx.w WRMPYB
    lda.b world_scratch_long_1+1
    clc
    adc.w RDMPYL
    sta.w world_matrix_b+250,y
    eor.w #$FFFF
    inc a
    sta.w world_matrix_c+250,y
    bra .L16
.L17:
    jmp.w .L26
.L18:
    ldy.b #$00
.L19:
    lda.b world_line_dividend
    sta.w WRDIVL
    ldx.b world_line_distance+1
    stx.w WRDIVB
    lda.b world_line_distance
    clc
    adc.b world_distance_step
    sta.b world_line_distance
    iny
    ldx.b world_cosine
    stx.w WRMPYA
    lda.w RDDIVL
    sta.b world_scratch_long_2
    tax
    stx.w WRMPYB
    xba
    tax
    lda.w RDMPYL
    sta.b world_scratch_long_1
    stx.w WRMPYB
    lda.b world_scratch_long_1+1
    clc
    adc.w RDMPYL
    eor.w #$FFFF
    inc a
    sta.w world_matrix_a_base,y
    ldx.b world_sine
    stx.w WRMPYA
    ldx.b world_scratch_long_2
    stx.w WRMPYB
    ldx.b world_scratch_long_2+1
    iny
    lda.w RDMPYL
    sta.b world_scratch_long_1
    stx.w WRMPYB
    lda.b world_scratch_long_1+1
    clc
    adc.w RDMPYL
    sta.w world_matrix_b+446,y
    eor.w #$FFFF
    inc a
    sta.w world_matrix_a+446,y
    dec.b world_loop_count_1
    bne .L19
    ldy.b #$00
.L20:
    dec.b world_loop_count_2
    bmi .L21
    lda.b world_line_dividend
    sta.w WRDIVL
    ldx.b world_line_distance+1
    stx.w WRDIVB
    lda.b world_line_distance
    clc
    adc.b world_distance_step
    sta.b world_line_distance
    iny
    ldx.b world_cosine
    stx.w WRMPYA
    lda.w RDDIVL
    sta.b world_scratch_long_2
    tax
    stx.w WRMPYB
    xba
    tax
    lda.w RDMPYL
    sta.b world_scratch_long_1
    stx.w WRMPYB
    lda.b world_scratch_long_1+1
    clc
    adc.w RDMPYL
    eor.w #$FFFF
    inc a
    sta.w world_matrix_a+251,y
    ldx.b world_sine
    stx.w WRMPYA
    ldx.b world_scratch_long_2
    stx.w WRMPYB
    ldx.b world_scratch_long_2+1
    iny
    lda.w RDMPYL
    sta.b world_scratch_long_1
    stx.w WRMPYB
    lda.b world_scratch_long_1+1
    clc
    adc.w RDMPYL
    sta.w world_matrix_c+250,y
    eor.w #$FFFF
    inc a
    sta.w world_matrix_b+250,y
    bra .L20
.L21:
    jmp.w .L26
.L22:
    ldy.b #$00
.L23:
    lda.b world_line_dividend
    sta.w WRDIVL
    ldx.b world_line_distance+1
    stx.w WRDIVB
    lda.b world_line_distance
    clc
    adc.b world_distance_step
    sta.b world_line_distance
    iny
    ldx.b world_cosine
    stx.w WRMPYA
    lda.w RDDIVL
    sta.b world_scratch_long_2
    tax
    stx.w WRMPYB
    xba
    tax
    lda.w RDMPYL
    sta.b world_scratch_long_1
    stx.w WRMPYB
    lda.b world_scratch_long_1+1
    clc
    adc.w RDMPYL
    sta.w world_matrix_a_base,y
    ldx.b world_sine
    stx.w WRMPYA
    ldx.b world_scratch_long_2
    stx.w WRMPYB
    ldx.b world_scratch_long_2+1
    iny
    lda.w RDMPYL
    sta.b world_scratch_long_1
    stx.w WRMPYB
    lda.b world_scratch_long_1+1
    clc
    adc.w RDMPYL
    sta.w world_matrix_b+446,y
    eor.w #$FFFF
    inc a
    sta.w world_matrix_a+446,y
    dec.b world_loop_count_1
    bne .L23
    ldy.b #$00
.L24:
    dec.b world_loop_count_2
    bmi .L25
    lda.b world_line_dividend
    sta.w WRDIVL
    ldx.b world_line_distance+1
    stx.w WRDIVB
    lda.b world_line_distance
    clc
    adc.b world_distance_step
    sta.b world_line_distance
    iny
    ldx.b world_cosine
    stx.w WRMPYA
    lda.w RDDIVL
    sta.b world_scratch_long_2
    tax
    stx.w WRMPYB
    xba
    tax
    lda.w RDMPYL
    sta.b world_scratch_long_1
    stx.w WRMPYB
    lda.b world_scratch_long_1+1
    clc
    adc.w RDMPYL
    sta.w world_matrix_a+251,y
    ldx.b world_sine
    stx.w WRMPYA
    ldx.b world_scratch_long_2
    stx.w WRMPYB
    ldx.b world_scratch_long_2+1
    iny
    lda.w RDMPYL
    sta.b world_scratch_long_1
    stx.w WRMPYB
    lda.b world_scratch_long_1+1
    clc
    adc.w RDMPYL
    sta.w world_matrix_c+250,y
    eor.w #$FFFF
    inc a
    sta.w world_matrix_b+250,y
    bra .L24
.L25:
    jmp.w .L26
.L26:
    rts
