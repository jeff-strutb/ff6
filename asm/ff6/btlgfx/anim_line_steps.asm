; Battle animations: going along a straight line between two places, dot by dot.

; @routine C1:DF11 BattleGfxAnimLineBack
; WHAT IT DOES: Takes a place some steps back along the slot's line, away from the target.
; HOW: Goes against both of the line's directions, first along its longer side. The sum for
; the shorter side is kept at $74D6 from frame to frame.
; WAITS: no.
; Entry: the slot; $10 and $12, the place; $26, the steps. Exit: $10 and $12, the new place.
    %at($C1DF11, $C1DEAC)
BattleGfxAnimLineBack:
    lda.w slot_distance,x
    sta.b display_scratch_10
    lda.w slot_distance+1,x
    sta.b display_scratch_11
    stz.b display_scratch_10+1
    stz.b display_scratch_11+1
    stz.b display_scratch_13+1
    lda.b display_scratch_10
    cmp.b display_scratch_11
    bcc .L4
    ldy.b display_scratch_2
    lda.w slot_distance_gone+1,x
    bmi .L1
    rep #$20
    lda.b display_scratch_1
    sec
    sbc.b display_scratch_12
    sta.b display_scratch_1
    tdc
    sep #$20
    bra .L2
.L1:
    rep #$20
    lda.b display_scratch_1
    clc
    adc.b display_scratch_12
    sta.b display_scratch_1
    tdc
    sep #$20
.L2:
    lda.w slot_direction,x
    bmi .L3
    lda.w slot_line_remainder,x
    sta.b display_scratch_13
    jsr.w BattleGfxAnimLineUp
    lda.b display_scratch_13
    sta.w slot_line_remainder,x
    sty.b display_scratch_2
    rts
.L3:
    lda.w slot_line_remainder,x
    sta.b display_scratch_13
    jsr.w BattleGfxAnimLineDown
    lda.b display_scratch_13
    sta.w slot_line_remainder,x
    sty.b display_scratch_2
    rts
.L4:
    ldy.b display_scratch_1
    lda.w slot_direction,x
    bmi .L5
    rep #$20
    lda.b display_scratch_2
    sec
    sbc.b display_scratch_12
    sta.b display_scratch_2
    tdc
    sep #$20
    bra .L6
.L5:
    rep #$20
    lda.b display_scratch_2
    clc
    adc.b display_scratch_12
    sta.b display_scratch_2
    tdc
    sep #$20
.L6:
    lda.w slot_distance_gone+1,x
    bmi .L7
    lda.w slot_line_remainder,x
    sta.b display_scratch_13
    jsr.w BattleGfxAnimLineLeft
    lda.b display_scratch_13
    sta.w slot_line_remainder,x
    sty.b display_scratch_1
    rts
.L7:
    lda.w slot_line_remainder,x
    sta.b display_scratch_13
    jsr.w BattleGfxAnimLineRight
    lda.b display_scratch_13
    sta.w slot_line_remainder,x
    sty.b display_scratch_1
    rts

; @routine C1:DFB3 BattleGfxAnimLineAhead
; WHAT IT DOES: Takes a place some steps on along the slot's line, toward the target.
; HOW: As C1:DF11, with both directions.
; WAITS: no.
; Entry: the slot; $10 and $12, the place; $26, the steps. Exit: $10 and $12, the new place.
    %at($C1DFB3, $C1DF4E)
BattleGfxAnimLineAhead:
    lda.w slot_distance,x
    sta.b display_scratch_10
    lda.w slot_distance+1,x
    sta.b display_scratch_11
    stz.b display_scratch_10+1
    stz.b display_scratch_11+1
    stz.b display_scratch_13+1
    lda.b display_scratch_10
    cmp.b display_scratch_11
    bcc .L4
    ldy.b display_scratch_2
    lda.w slot_distance_gone+1,x
    bmi .L1
    rep #$20
    lda.b display_scratch_1
    clc
    adc.b display_scratch_12
    sta.b display_scratch_1
    tdc
    sep #$20
    bra .L2
.L1:
    rep #$20
    lda.b display_scratch_1
    sec
    sbc.b display_scratch_12
    sta.b display_scratch_1
    tdc
    sep #$20
.L2:
    lda.w slot_direction,x
    bmi .L3
    lda.w slot_line_remainder,x
    sta.b display_scratch_13
    jsr.w BattleGfxAnimLineDown
    lda.b display_scratch_13
    sta.w slot_line_remainder,x
    sty.b display_scratch_2
    rts
.L3:
    lda.w slot_line_remainder,x
    sta.b display_scratch_13
    jsr.w BattleGfxAnimLineUp
    lda.b display_scratch_13
    sta.w slot_line_remainder,x
    sty.b display_scratch_2
    rts
.L4:
    ldy.b display_scratch_1
    lda.w slot_direction,x
    bmi .L5
    rep #$20
    lda.b display_scratch_2
    clc
    adc.b display_scratch_12
    sta.b display_scratch_2
    tdc
    sep #$20
    bra .L6
.L5:
    rep #$20
    lda.b display_scratch_2
    sec
    sbc.b display_scratch_12
    sta.b display_scratch_2
    tdc
    sep #$20
.L6:
    lda.w slot_distance_gone+1,x
    bmi .L7
    lda.w slot_line_remainder,x
    sta.b display_scratch_13
    jsr.w BattleGfxAnimLineRight
    lda.b display_scratch_13
    sta.w slot_line_remainder,x
    sty.b display_scratch_1
    rts
.L7:
    lda.w slot_line_remainder,x
    sta.b display_scratch_13
    jsr.w BattleGfxAnimLineLeft
    lda.b display_scratch_13
    sta.w slot_line_remainder,x
    sty.b display_scratch_1
    rts

; @routine C1:E055 BattleGfxAnimLineLeft
; WHAT IT DOES: Goes left on a line that is higher than it is wide.
; HOW: For each step $22 is added to the sum at $28; whenever that comes to $24 or more, $24
; is taken off and the place goes back by one. No steps at $26 would count as 65536.
; WAITS: no.
; Entry: the place across; $22, the width; $24, the height; $26, the steps; $28, the sum so
; far. Exit: the new place; $28, the sum; $26 is 0 unless the width was.
    %at($C1E055, $C1DFF0)
BattleGfxAnimLineLeft:
    lda.b display_scratch_10
    beq .L3
    rep #$20
.L1:
    lda.b display_scratch_13
    clc
    adc.b display_scratch_10
    cmp.b display_scratch_11
    bcc .L2
    sec
    sbc.b display_scratch_11
    dey
.L2:
    sta.b display_scratch_13
    dec.b display_scratch_12
    bne .L1
    tdc
    sep #$20
.L3:
    rts

; @routine C1:E072 BattleGfxAnimLineRight
; WHAT IT DOES: Goes right on a line that is higher than it is wide.
; HOW: As C1:E055, the other way.
; WAITS: no.
; Entry: as for C1:E055. Exit: the same.
    %at($C1E072, $C1E00D)
BattleGfxAnimLineRight:
    lda.b display_scratch_10
    beq .L3
    rep #$20
.L1:
    lda.b display_scratch_13
    clc
    adc.b display_scratch_10
    cmp.b display_scratch_11
    bcc .L2
    sec
    sbc.b display_scratch_11
    iny
.L2:
    sta.b display_scratch_13
    dec.b display_scratch_12
    bne .L1
    tdc
    sep #$20
.L3:
    rts

; @routine C1:E08F BattleGfxAnimLineUp
; WHAT IT DOES: Goes up on a line that is at least as wide as it is high.
; HOW: As C1:E055, with width and height changed about.
; WAITS: no.
; Entry: the place down; $22, the width; $24, the height; $26, the steps; $28, the sum so
; far. Exit: the new place; $28, the sum; $26 is 0 unless the height was.
    %at($C1E08F, $C1E02A)
BattleGfxAnimLineUp:
    lda.b display_scratch_11
    beq .L3
    rep #$20
.L1:
    lda.b display_scratch_13
    clc
    adc.b display_scratch_11
    cmp.b display_scratch_10
    bcc .L2
    sec
    sbc.b display_scratch_10
    dey
.L2:
    sta.b display_scratch_13
    dec.b display_scratch_12
    bne .L1
    tdc
    sep #$20
.L3:
    rts

; @routine C1:E0AC BattleGfxAnimLineDown
; WHAT IT DOES: Goes down on a line that is at least as wide as it is high.
; HOW: As C1:E08F, the other way.
; WAITS: no.
; Entry: as for C1:E08F. Exit: the same.
    %at($C1E0AC, $C1E047)
BattleGfxAnimLineDown:
    lda.b display_scratch_11
    beq .L3
    rep #$20
.L1:
    lda.b display_scratch_13
    clc
    adc.b display_scratch_11
    cmp.b display_scratch_10
    bcc .L2
    sec
    sbc.b display_scratch_10
    iny
.L2:
    sta.b display_scratch_13
    dec.b display_scratch_12
    bne .L1
    tdc
    sep #$20
.L3:
    rts
