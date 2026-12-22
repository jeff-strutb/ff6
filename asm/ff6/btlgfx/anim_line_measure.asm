; Sums the animation scripts ask for: the way along a line, a scaled sine, and two
; changes to the tables that shift the picture line by line.

; @routine C2:DCC8 BattleGfxMeasureWay
; WHAT IT DOES: Finds which way a line goes and how long it is, across and down.
; HOW: For each of the two, the direction is 1, 0 or $FF and the length is the
; difference without a sign.
; WAITS: no.
; Entry: the start at $614C and $614D, the end at $614E and $614F. Exit: directions at
; $6150 and $6151, lengths at $6152 and $6153; the low byte handed back is the length
; down, or the start's line if that is 0.
    %at($C2DCC8, $C2DC6A)
BattleGfxMeasureWay:
    tdc
    tax
    stx.w line_directions
    stx.w line_lengths
    lda.w line_start
    cmp.w line_end
    beq .L2
    bcc .L1
    dec.w line_directions
    lda.w line_start
    sec
    sbc.w line_end
    sta.w line_lengths
    bra .L2
.L1:
    inc.w line_directions
    lda.w line_end
    sec
    sbc.w line_start
    sta.w line_lengths
.L2:
    lda.w line_start+1
    cmp.w line_end+1
    beq .L4
    bcc .L3
    dec.w line_directions+1
    lda.w line_start+1
    sec
    sbc.w line_end+1
    sta.w line_lengths+1
    bra .L4
.L3:
    inc.w line_directions+1
    lda.w line_end+1
    sec
    sbc.w line_start+1
    sta.w line_lengths+1
.L4:
    rtl

; @routine C2:DD1D BattleGfxScaledSine
; WHAT IT DOES: The sine of an angle times a size.
; HOW: The table of signed bytes at C2:FE6D gives the sine, and the high byte of the
; hardware's product is the answer. Of a negative sine the complement is multiplied and
; the product negated. Two stores to $67 give the multiplier its time. Entered with a
; 16-bit index it does the same, but A's high byte counts in the angle, and anything but 0
; there reads past the table.
; WAITS: no.
; Entry: the angle, 256 to a turn; $24 the size. Exit: the signed product, about half the
; size at the most.
    %at($C2DD1D, $C2DCBF)
BattleGfxScaledSine:
    tax
    lda.l sine_table,x
    bpl .L1
    eor.b #$FF
    sta.l WRMPYA
    lda.b display_scratch_11
    sta.l WRMPYB
    lda.b #$FF
    sta.b multiplier_delay
    sta.b multiplier_delay
    lda.l RDMPYH
    eor.b #$FF
    inc a
    rts
.L1:
    sta.l WRMPYA
    lda.b display_scratch_11
    sta.l WRMPYB
    lda.b #$00
    sta.b multiplier_delay
    sta.b multiplier_delay
    lda.l RDMPYH
    rts

; @routine C2:DD53 BattleGfxLevelLayerBLines
; WHAT IT DOES: Gives the first 32 lines of the second layer the same shift down.
; HOW: The shift is $7B24 less $7B2B; the lines are four bytes apart from $4AF7 on.
; WAITS: no.
; Entry: nothing. Exit: 0.
    %at($C2DD53, $C2DCF5)
BattleGfxLevelLayerBLines:
    rep #$20
    tdc
    tax
    sep #$10
    lda.w layer3_middle_y
    sec
    sbc.w layer3_map_y
.L1:
    sta.w scroll_table_c+2,x
    inx
    inx
    inx
    inx
    cpx.b #$80
    bne .L1
    tdc
    sep #$20
    rep #$10
    rtl

; @routine C2:DD71 BattleGfxSlantLines
; WHAT IT DOES: Meant to shift each line of the table at $63B0 by a growing amount.
; HOW: Two bugs. The sum kept at $22 is one byte wide, so the $23 that is added to the
; lines never grows. And the loop ends only when its 16-bit index comes round to 0:
; every fourth byte from $7E:63B0 to $7F:63AF gets $23 added to it.
; WAITS: no.
; Entry: $23 what is added, $26 the step of the sum. Exit: the low byte of the sum.
    %at($C2DD71, $C2DD13)
BattleGfxSlantLines:
    tdc
    tax
    stz.b display_scratch_10
.L1:
    lda.w layer1_line_shifts,x
    clc
    adc.b display_scratch_10+1
    sta.w layer1_line_shifts,x
    lda.b display_scratch_10
    clc
    adc.b display_scratch_12
    sta.b display_scratch_10
    inx
    inx
    inx
    inx
    bne .L1
    rtl
