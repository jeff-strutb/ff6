; The window in the shape of a triangle, for battle animations.

; @routine C2:DA6D BattleGfxTriangleWindowFar
; WHAT IT DOES: Door to C2:DA71 for other banks.
; HOW: A call.
; WAITS: no.
; Entry: nothing. Exit: A as that routine leaves it.
    %at($C2DA6D, $C2DA0F)
BattleGfxTriangleWindowFar:
    jsr.w BattleGfxTriangleWindow
    rtl

; @routine C2:DA71 BattleGfxTriangleWindow
; WHAT IT DOES: Turns three corners into a window of that shape in the window table.
; HOW: Shuts all lines, puts the corners in order, then follows three sides downwards line
; by line: from the top corner to the left one for the left edges and to the right one for
; the right edges, and last the side between those two. That one gives right edges when the
; right corner is the higher one, left edges when it is not. The shape's middle goes to the
; line at $6155.
; WAITS: no.
; Entry: nothing. Exit: 0.
    %at($C2DA71, $C2DA13)
BattleGfxTriangleWindow:
    jsr.w BattleGfxShutWindowLines
    lda.w triangle_corners+1
    cmp.w triangle_corners+3
    beq .L1
    bcc .L1
    lda.w triangle_corners+5
    cmp.w triangle_corners+3
    beq .L2
    bcc .L2
    ldx.w triangle_corners
    stx.w triangle_right_corner
    ldx.w triangle_corners+2
    stx.w triangle_top_corner
    ldx.w triangle_corners+4
    stx.w triangle_left_corner
    bra .L4
.L1:
    cmp.w triangle_corners+5
    beq .L3
    bcc .L3
.L2:
    ldx.w triangle_corners+4
    stx.w triangle_top_corner
    ldx.w triangle_corners
    stx.w triangle_left_corner
    ldx.w triangle_corners+2
    stx.w triangle_right_corner
    bra .L4
.L3:
    ldx.w triangle_corners
    stx.w triangle_top_corner
    ldx.w triangle_corners+2
    stx.w triangle_left_corner
    ldx.w triangle_corners+4
    stx.w triangle_right_corner
.L4:
    lda.w triangle_left_corner
    cmp.w triangle_right_corner
    beq .L5
    bcc .L5
    ldx.w triangle_left_corner
    phx
    ldx.w triangle_right_corner
    stx.w triangle_left_corner
    plx
    stx.w triangle_right_corner
.L5:
    ldx.w triangle_top_corner
    stx.w line_start
    ldx.w triangle_left_corner
    stx.w line_end
    jsl BattleGfxMeasureWay
    lda.w triangle_top_corner
    sta.b display_scratch_8
    lda.w triangle_top_corner+1
    sta.b display_scratch_9
    jsr.w BattleGfxTriangleLeftEdges
    ldx.w triangle_top_corner
    stx.w line_start
    ldx.w triangle_right_corner
    stx.w line_end
    jsl BattleGfxMeasureWay
    lda.w triangle_top_corner
    sta.b display_scratch_8
    lda.w triangle_top_corner+1
    sta.b display_scratch_9
    jsr.w BattleGfxTriangleRightEdges
    lda.w triangle_left_corner+1
    cmp.w triangle_right_corner+1
    beq .L6
    bcc .L6
    ldx.w triangle_right_corner
    stx.w line_start
    ldx.w triangle_left_corner
    stx.w line_end
    jsl BattleGfxMeasureWay
    lda.w triangle_right_corner
    sta.b display_scratch_8
    lda.w triangle_right_corner+1
    sta.b display_scratch_9
    jsr.w BattleGfxTriangleRightEdges
    bra .L7
.L6:
    ldx.w triangle_left_corner
    stx.w line_start
    ldx.w triangle_right_corner
    stx.w line_end
    jsl BattleGfxMeasureWay
    lda.w triangle_left_corner
    sta.b display_scratch_8
    lda.w triangle_left_corner+1
    sta.b display_scratch_9
    jsr.w BattleGfxTriangleLeftEdges
.L7:
    lda.w anim_mark_down
    sta.w round_window_down
    jmp.w BattleGfxPlaceWindowShape

; @routine C2:DB6A BattleGfxTriangleLeftEdges
; WHAT IT DOES: Follows one side of the triangle and writes its columns as left edges.
; HOW: See above; a left edge equal to the line's right edge is put one further, so that
; the line stays shut. The ways across and down are at $6152, the direction across at
; $6150. Nothing for a side that is level.
; WAITS: no.
; Entry: the high byte of A, always 0; $1E and $20, where the side begins. Exit: the last
; edge, or 0.
    %at($C2DB6A, $C2DB0C)
BattleGfxTriangleLeftEdges:
    lda.w anim_mark_across
    sta.b display_scratch_1
    bmi .L1
    lda.b #$08
    bra .L2
.L1:
    lda.b #$F7
.L2:
    sta.b display_scratch_3
    stz.b display_scratch_1+1
    stz.b display_scratch_3+1
    stz.b display_scratch_8+1
    lda.b display_scratch_9
    rep #$20
    asl a
    tay
    lda.b display_scratch_1
    sec
    sbc.w #$0080
    sta.b display_scratch_1
    tdc
    sep #$20
    ldx.w line_lengths
    stx.b display_scratch_10
    stx.b display_scratch_11
    lda.b display_scratch_10+1
    bne .L3
    rts
.L3:
    lda.w line_directions
    bmi .L10
.L4:
    lda.b display_scratch_11
.L5:
    cmp.b display_scratch_10+1
    bcc .L6
    sec
    sbc.b display_scratch_10+1
    inc.b display_scratch_8
    bra .L5
.L6:
    clc
    adc.b display_scratch_10
    sta.b display_scratch_11
    rep #$20
    lda.b display_scratch_8
    clc
    adc.b display_scratch_1
    cmp.w #$0009
    bcc .L7
    cmp.w #$00F8
    bcc .L8
.L7:
    lda.b display_scratch_3
.L8:
    sta.b display_scratch_2
    tdc
    sep #$20
    lda.b display_scratch_2
    cmp.w window_shape_edges+1,y
    bne .L9
    inc a
.L9:
    sta.w window_shape_edges,y
    iny
    iny
    dec.b display_scratch_11+1
    bne .L4
    rts
.L10:
    lda.b display_scratch_11
.L11:
    cmp.b display_scratch_10+1
    bcc .L12
    sec
    sbc.b display_scratch_10+1
    dec.b display_scratch_8
    bra .L11
.L12:
    clc
    adc.b display_scratch_10
    sta.b display_scratch_11
    rep #$20
    lda.b display_scratch_8
    clc
    adc.b display_scratch_1
    cmp.w #$0009
    bcc .L13
    cmp.w #$00F8
    bcc .L14
.L13:
    lda.b display_scratch_3
.L14:
    sta.b display_scratch_2
    tdc
    sep #$20
    lda.b display_scratch_2
    cmp.w window_shape_edges+1,y
    bne .L15
    inc a
.L15:
    sta.w window_shape_edges,y
    iny
    iny
    dec.b display_scratch_11+1
    bne .L10
    rts

; @routine C2:DC19 BattleGfxTriangleRightEdges
; WHAT IT DOES: Follows one side of the triangle and writes its columns as right edges.
; HOW: As C2:DB6A, but a right edge equal to the line's left edge is put one back.
; WAITS: no.
; Entry: the high byte of A, always 0; $1E and $20, where the side begins. Exit: the last
; edge, or 0.
    %at($C2DC19, $C2DBBB)
BattleGfxTriangleRightEdges:
    lda.w anim_mark_across
    sta.b display_scratch_1
    bmi .L1
    lda.b #$08
    bra .L2
.L1:
    lda.b #$F7
.L2:
    sta.b display_scratch_3
    stz.b display_scratch_3+1
    stz.b display_scratch_1+1
    stz.b display_scratch_8+1
    lda.b display_scratch_9
    rep #$20
    asl a
    tay
    lda.b display_scratch_1
    sec
    sbc.w #$0080
    sta.b display_scratch_1
    tdc
    sep #$20
    ldx.w line_lengths
    stx.b display_scratch_10
    stx.b display_scratch_11
    lda.b display_scratch_10+1
    bne .L3
    rts
.L3:
    lda.w line_directions
    bmi .L10
.L4:
    lda.b display_scratch_11
.L5:
    cmp.b display_scratch_10+1
    bcc .L6
    sec
    sbc.b display_scratch_10+1
    inc.b display_scratch_8
    bra .L5
.L6:
    clc
    adc.b display_scratch_10
    sta.b display_scratch_11
    rep #$20
    lda.b display_scratch_8
    clc
    adc.b display_scratch_1
    cmp.w #$0009
    bcc .L7
    cmp.w #$00F8
    bcc .L8
.L7:
    lda.b display_scratch_3
.L8:
    sta.b display_scratch_2
    tdc
    sep #$20
    lda.b display_scratch_2
    cmp.w window_shape_edges,y
    bne .L9
    dec a
.L9:
    sta.w window_shape_edges+1,y
    iny
    iny
    dec.b display_scratch_11+1
    bne .L4
    rts
.L10:
    lda.b display_scratch_11
.L11:
    cmp.b display_scratch_10+1
    bcc .L12
    sec
    sbc.b display_scratch_10+1
    dec.b display_scratch_8
    bra .L11
.L12:
    clc
    adc.b display_scratch_10
    sta.b display_scratch_11
    rep #$20
    lda.b display_scratch_8
    clc
    adc.b display_scratch_1
    cmp.w #$0009
    bcc .L13
    cmp.w #$00F8
    bcc .L14
.L13:
    lda.b display_scratch_3
.L14:
    sta.b display_scratch_2
    tdc
    sep #$20
    lda.b display_scratch_2
    cmp.w window_shape_edges,y
    bne .L15
    dec a
.L15:
    sta.w window_shape_edges+1,y
    iny
    iny
    dec.b display_scratch_11+1
    bne .L10
    rts
