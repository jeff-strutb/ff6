; The Mode 7 matrix, line by line, for a ground that is seen without being turned.

; @routine EE:3E51 WorldGroundMatrixLevel
; WHAT IT DOES: Works out the Mode 7 matrix of every line of the ground for scenes in which the
; picture is not turned: each line has a scale and no rotation.
; HOW: $87 is the number of ground lines. Past 224 the count is folded back ($1C0 less the
; number) while the tables stay as for 224. The HDMA pointers of the four numbers, two halves
; each, are set so that the ground's first line reads the first value of its table; the tables
; are A at $0300, B at $04C0, C at $0680, D at $0840. The distance goes from $8D (first line) to
; $8F (last) in even steps of their difference divided by the lines, and each line's scale is $8B
; divided by the high byte of the distance. The division of one line runs while the distance of
; the next is added up. The lines are done in two runs of up to 126. The sine and cosine of the
; angle $73 (half a turn at most) are left in $9B and $9D for others. A count of 0 would do 256
; lines. The divisor is written as a word, so the sine also goes to HTIMEL each line.
; WAITS: no.
; Entry: $87 lines, $8B scale, $8D and $8F first and last distance, $73 angle. Exit: nothing.
    %at($EE3E51, $EE3E4B)
WorldGroundMatrixLevel:
    rep #$20
    rep #$10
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
    adc.w #$00F8
    sta.b world_matrix_a_table+4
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
    txa
    adc.w #$0680
    sta.b world_matrix_d_table+1
    adc.w #$00F8
    sta.b world_matrix_d_table+4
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
    ldx.b #$7E
    stx.b world_loop_count_1
    sbc.w #$007E
    sta.b world_loop_count_2
.L7:
    lda.b world_scale
    sta.b world_line_dividend
    lda.b world_distance_first
    sta.b world_line_distance
    stz.w WRDIVH
    ldy.b #$00
    ldx.b world_loop_count_1
.L8:
    lda.b world_line_dividend
    sta.w WRDIVL
    lda.b world_line_distance+1
    sta.w WRDIVB
    lda.b world_line_distance
    clc
    adc.b world_distance_step
    sta.b world_line_distance
    lda.w #$0000
    sta.w world_matrix_b,y
    sta.w world_matrix_c,y
    lda.w RDDIVL
    sta.w world_matrix_a,y
    sta.w world_matrix_d,y
    iny
    iny
    dex
    bne .L8
    ldy.b #$00
    ldx.b world_loop_count_2
.L9:
    dex
    bmi .L10
    lda.b world_line_dividend
    sta.w WRDIVL
    lda.b world_line_distance+1
    sta.w WRDIVB
    lda.b world_line_distance
    clc
    adc.b world_distance_step
    sta.b world_line_distance
    lda.w #$0000
    sta.w world_matrix_b+252,y
    sta.w world_matrix_c+252,y
    lda.w RDDIVL
    sta.w world_matrix_a+252,y
    sta.w world_matrix_d+252,y
    iny
    iny
    bra .L9
.L10:
    rts
