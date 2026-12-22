; How far apart two places on the screen are and which way the one lies from the other.

; @routine C1:6C8E BattleGfxMeasureLine
; WHAT IT DOES: Finds the distance and the angle between two places.
; HOW: Takes both differences, their sizes in steps of eight dots, and with 32 columns to
; a row looks up distance (word) and angle (byte) in two tables of 32 by 32. The tables
; hold one quarter of the circle; the signs put the angle in the right one.
; WAITS: no.
; Entry: $7D and $7E, one place across and down; $7F and $80, the other. Exit: a, 0 to $FF as
; left; $86, the distance; $85, the angle, 256 to a turn; $81 to $84, the differences.
    %at($C16C8E, $C16C32)
BattleGfxMeasureLine:
    lda.b line_to
    sec
    sbc.b line_from
    sta.b line_across
    lda.b #$00
    sbc.b #$00
    sta.b line_across+1
    lda.b line_to+1
    sec
    sbc.b line_from+1
    sta.b line_down
    lda.b #$00
    sbc.b #$00
    sta.b line_down+1
    lda.b line_across
    eor.b line_across+1
    sec
    sbc.b line_across+1
    sta.b line_across_size
    stz.b line_across_size+1
    lda.b line_down
    eor.b line_down+1
    sec
    sbc.b line_down+1
    sta.b line_down_size
    stz.b line_down_size+1
    rep #$20
    lda.b line_across_size
    lsr a
    lsr a
    lsr a
    sta.b line_length
    lda.b line_down_size
    and.w #$FFF8
    asl a
    asl a
    clc
    adc.b line_length
    sta.b line_table_entry
    asl a
    tax
    lda.w distance_table,x
    sta.b line_length
    tdc
    sep #$20
    ldx.b line_table_entry
    lda.l angle_table,x
    sta.b line_angle
    lda.b line_across+1
    bmi .L2
    lda.b line_down+1
    bmi .L1
    lda.b #$80
    clc
    adc.b line_angle
    sta.b line_angle
    rts
.L1:
    lda.b #$80
    sec
    sbc.b line_angle
    sta.b line_angle
    rts
.L2:
    lda.b line_down+1
    bmi .L3
    lda.b #$00
    sec
    sbc.b line_angle
    sta.b line_angle
.L3:
    rts

; @routine C1:6D09 BattleGfxMakeDistanceTable
; WHAT IT DOES: Makes the table of distances at $F800, 32 rows of 32 words.
; HOW: Unpacks 1024 bytes to 7F:A400. They are steps: each entry of a row is the one before
; plus its byte.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C16D09, $C16CAD)
BattleGfxMakeDistanceTable:
    ldx.w #ver($CD45,$CCE7)
    stx.b unpack_source
    lda.b #$C2
    sta.b unpack_source+2
    ldx.w #$A400
    stx.b unpack_target
    lda.b #$7F
    sta.b unpack_target+2
    jsl BattleGfxUnpack
    ldx.w #$F800
    stx.b display_scratch_1
    rep #$20
    tdc
    tax
.L1:
    tdc
    sta.b display_scratch_2
    tay
.L2:
    lda.l distance_steps,x
    and.w #$00FF
    clc
    adc.b display_scratch_2
    sta.b display_scratch_2
    sta.b (display_scratch_1),y
    iny
    iny
    inx
    cpy.w #$0040
    bne .L2
    lda.b display_scratch_1
    clc
    adc.w #$0040
    sta.b display_scratch_1
    cpx.w #$0400
    bne .L1
    tdc
    sep #$20
    rts
