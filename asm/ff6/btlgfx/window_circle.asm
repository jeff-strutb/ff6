; The round window: a circle worked out line by line, in several shapes.

; @routine C2:D539 BattleGfxDrawRoundShape
; WHAT IT DOES: Writes the round window in the shape asked for.
; HOW: $961B is the number of one of nine routines.
; WAITS: no.
; Entry: y, the first half width, 0. Exit: A as the routine leaves it.
    %at($C2D539, $C2D4DB)
BattleGfxDrawRoundShape:
    lda.w effect_window_shape
    asl a
    tax
    jmp.w (BattleGfxRoundShapeTable,x)

; @routine C2:D553 BattleGfxRoundLowerFlat
; WHAT IT DOES: The round window with its lower half pressed to half the height.
; HOW: Every line goes to the upper half, every second one to the lower half too.
; WAITS: no.
; Entry: y, the first half width. Exit: the last edge or half width looked at.
    %at($C2D553, $C2D4F5)
BattleGfxRoundLowerFlat:
    ldx.b #$FE
    stz.b display_scratch_10
    stz.b display_scratch_12
.L1:
    lda.b display_scratch_12
    and.b #$01
    bne .L6
    lda.b display_scratch_4
    sec
    sbc.w circle_half_widths,y
    bcc .L2
    cmp.b #$08
    bcs .L3
.L2:
    lda.b #$08
.L3:
    sta.l WMDATA
    sta.w window_shape_edges,x
    lda.w circle_half_widths,y
    clc
    adc.b display_scratch_5
    bcs .L4
    cmp.b #$F7
    bcc .L5
.L4:
    lda.b #$F7
.L5:
    sta.l WMDATA
    sta.w window_shape_edges+1,x
    dex
    dex
    bra .L11
.L6:
    lda.b display_scratch_4
    sec
    sbc.w circle_half_widths,y
    bcc .L7
    cmp.b #$08
    bcs .L8
.L7:
    lda.b #$08
.L8:
    sta.w window_shape_edges,x
    lda.w circle_half_widths,y
    clc
    adc.b display_scratch_5
    bcs .L9
    cmp.b #$F7
    bcc .L10
.L9:
    lda.b #$F7
.L10:
    sta.w window_shape_edges+1,x
    dex
    dex
.L11:
    inc.b display_scratch_12
    iny
    cpy.b display_scratch_2
    bne .L1
    tdc
    sta.w circle_half_widths,y
    dey
    lda.w circle_half_widths,y
    dec a
    sta.b display_scratch_2
.L12:
    lda.w circle_half_widths,y
    cmp.w window_table_clean+1023,y
    beq .L23
    lda.b display_scratch_12
    and.b #$01
    bne .L17
    lda.b display_scratch_4
    sec
    sbc.b display_scratch_2
    bcc .L13
    cmp.b #$08
    bcs .L14
.L13:
    lda.b #$08
.L14:
    sta.l WMDATA
    sta.w window_shape_edges,x
    lda.b display_scratch_2
    clc
    adc.b display_scratch_5
    bcs .L15
    cmp.b #$F7
    bcc .L16
.L15:
    lda.b #$F7
.L16:
    sta.l WMDATA
    sta.w window_shape_edges+1,x
    dex
    dex
    bra .L22
.L17:
    lda.b display_scratch_4
    sec
    sbc.b display_scratch_2
    bcc .L18
    cmp.b #$08
    bcs .L19
.L18:
    lda.b #$08
.L19:
    sta.w window_shape_edges,x
    lda.b display_scratch_2
    clc
    adc.b display_scratch_5
    bcs .L20
    cmp.b #$F7
    bcc .L21
.L20:
    lda.b #$F7
.L21:
    sta.w window_shape_edges+1,x
    dex
    dex
.L22:
    inc.b display_scratch_12
.L23:
    dec.b display_scratch_2
    dey
    bne .L12
    rts

; @routine C2:D627 BattleGfxRoundTall
; WHAT IT DOES: The round window drawn out to twice its height.
; HOW: Writes every line twice in both halves.
; WAITS: no.
; Entry: y, the first half width. Exit: the last edge or half width looked at.
    %at($C2D627, $C2D5C9)
BattleGfxRoundTall:
    ldx.b #$FC
.L1:
    lda.b display_scratch_4
    sec
    sbc.w circle_half_widths,y
    bcc .L2
    cmp.b #$08
    bcs .L3
.L2:
    lda.b #$08
.L3:
    sta.l WMDATA
    sta.b display_scratch_10
    sta.w window_shape_edges,x
    sta.w window_shape_edges+2,x
    lda.w circle_half_widths,y
    clc
    adc.b display_scratch_5
    bcs .L4
    cmp.b #$F7
    bcc .L5
.L4:
    lda.b #$F7
.L5:
    sta.l WMDATA
    sta.b display_scratch_10+1
    sta.w window_shape_edges+1,x
    sta.w window_shape_edges+3,x
    lda.b display_scratch_10
    sta.l WMDATA
    lda.b display_scratch_10+1
    sta.l WMDATA
    dex
    dex
    dex
    dex
    iny
    cpy.b display_scratch_2
    bne .L1
    tdc
    sta.w circle_half_widths,y
    dey
    lda.w circle_half_widths,y
    dec a
    sta.b display_scratch_2
.L6:
    lda.w circle_half_widths,y
    cmp.w window_table_clean+1023,y
    beq .L11
    lda.b display_scratch_4
    sec
    sbc.b display_scratch_2
    bcc .L7
    cmp.b #$08
    bcs .L8
.L7:
    lda.b #$08
.L8:
    sta.l WMDATA
    sta.b display_scratch_10
    sta.w window_shape_edges,x
    sta.w window_shape_edges+2,x
    lda.b display_scratch_2
    clc
    adc.b display_scratch_5
    bcs .L9
    cmp.b #$F7
    bcc .L10
.L9:
    lda.b #$F7
.L10:
    sta.l WMDATA
    sta.b display_scratch_10+1
    sta.w window_shape_edges+1,x
    sta.w window_shape_edges+3,x
    lda.b display_scratch_10
    sta.l WMDATA
    lda.b display_scratch_10+1
    sta.l WMDATA
    dex
    dex
    dex
    dex
.L11:
    dec.b display_scratch_2
    dey
    bne .L6
    rts

; @routine C2:D6CD BattleGfxRoundWithBeam
; WHAT IT DOES: The round window with a beam as wide as itself going up to the top.
; HOW: Draws the circle, then gives all lines of the upper half the edges of the first line
; of the lower one.
; WAITS: no.
; Entry: y, the first half width. Exit: 0.
    %at($C2D6CD, $C2D66F)
BattleGfxRoundWithBeam:
    jsr.w BattleGfxRoundPlain
    rep #$20
    tdc
    tax
    lda.w window_shape_edges+256
.L1:
    sta.w window_shape_edges,x
    sta.w window_shape_edges+64,x
    sta.w window_shape_edges+128,x
    sta.w window_shape_edges+192,x
    inx
    inx
    cpx.b #$40
    bne .L1
    tdc
    sep #$20
    rts

; @routine C2:D6ED BattleGfxRoundFlat
; WHAT IT DOES: The round window pressed to half its height.
; HOW: Leaves every second line out in both halves.
; WAITS: no.
; Entry: y, the first half width. Exit: the last edge or half width looked at, or 1 when
; the last line was one of those left out.
    %at($C2D6ED, $C2D68F)
BattleGfxRoundFlat:
    ldx.b #$FE
    stz.b display_scratch_10
    stz.b display_scratch_12
.L1:
    lda.b display_scratch_12
    and.b #$01
    bne .L6
    lda.b display_scratch_4
    sec
    sbc.w circle_half_widths,y
    bcc .L2
    cmp.b #$08
    bcs .L3
.L2:
    lda.b #$08
.L3:
    sta.l WMDATA
    sta.w window_shape_edges,x
    lda.w circle_half_widths,y
    clc
    adc.b display_scratch_5
    bcs .L4
    cmp.b #$F7
    bcc .L5
.L4:
    lda.b #$F7
.L5:
    sta.l WMDATA
    sta.w window_shape_edges+1,x
    dex
    dex
.L6:
    inc.b display_scratch_12
    iny
    cpy.b display_scratch_2
    bne .L1
    tdc
    sta.w circle_half_widths,y
    dey
    lda.w circle_half_widths,y
    dec a
    sta.b display_scratch_2
.L7:
    lda.w circle_half_widths,y
    cmp.w window_table_clean+1023,y
    beq .L13
    lda.b display_scratch_12
    and.b #$01
    bne .L12
    lda.b display_scratch_4
    sec
    sbc.b display_scratch_2
    bcc .L8
    cmp.b #$08
    bcs .L9
.L8:
    lda.b #$08
.L9:
    sta.l WMDATA
    sta.w window_shape_edges,x
    lda.b display_scratch_2
    clc
    adc.b display_scratch_5
    bcs .L10
    cmp.b #$F7
    bcc .L11
.L10:
    lda.b #$F7
.L11:
    sta.l WMDATA
    sta.w window_shape_edges+1,x
    dex
    dex
.L12:
    inc.b display_scratch_12
.L13:
    dec.b display_scratch_2
    dey
    bne .L7
    rts

; @routine C2:D777 BattleGfxRoundPlain
; WHAT IT DOES: The round window as a plain circle.
; HOW: Writes the first eighth in both halves and leaves the second to C2:D86E.
; WAITS: no.
; Entry: y, the first half width. Exit: A as that routine leaves it.
    %at($C2D777, $C2D719)
BattleGfxRoundPlain:
    ldx.b #$FE
.L1:
    lda.b display_scratch_4
    sec
    sbc.w circle_half_widths,y
    bcc .L2
    cmp.b #$08
    bcs .L3
.L2:
    lda.b #$08
.L3:
    sta.l WMDATA
    sta.w window_shape_edges,x
    lda.w circle_half_widths,y
    clc
    adc.b display_scratch_5
    bcs .L4
    cmp.b #$F7
    bcc .L5
.L4:
    lda.b #$F7
.L5:
    sta.l WMDATA
    sta.w window_shape_edges+1,x
    dex
    dex
    iny
    cpy.b display_scratch_2
    bne .L1
    jmp.w BattleGfxRoundSecondEighth

; @routine C2:D7AD BattleGfxRoundSwaying
; WHAT IT DOES: The round window with the lines near its middle swaying sideways.
; HOW: The angle at $961A goes on by 2 each time and by 4 more for each line; its sine
; times the size at $24 moves both edges. The lines farther out all keep the last shift.
; WAITS: no.
; Entry: y, the first half width. Exit: A as C2:D86E leaves it.
    %at($C2D7AD, $C2D74F)
BattleGfxRoundSwaying:
    ldx.b #$FE
    lda.w round_window_angle
    clc
    adc.b #$02
    sta.b display_scratch_12
    sta.w round_window_angle
.L1:
    lda.b display_scratch_12
    clc
    adc.b #$04
    sta.b display_scratch_12
    phx
    jsr.w BattleGfxScaledSine
    sta.b display_scratch_5
    sta.b display_scratch_4
    lda.b display_scratch_6
    clc
    adc.b display_scratch_5
    sta.b display_scratch_5
    lda.b display_scratch_6
    clc
    adc.b display_scratch_4
    sta.b display_scratch_4
    plx
    lda.b display_scratch_4
    sec
    sbc.w circle_half_widths,y
    bcc .L2
    cmp.b #$08
    bcs .L3
.L2:
    lda.b #$08
.L3:
    sta.l WMDATA
    sta.w window_shape_edges,x
    lda.w circle_half_widths,y
    clc
    adc.b display_scratch_5
    bcs .L4
    cmp.b #$F7
    bcc .L5
.L4:
    lda.b #$F7
.L5:
    sta.l WMDATA
    sta.w window_shape_edges+1,x
    dex
    dex
    iny
    cpy.b display_scratch_2
    bne .L1
    jmp.w BattleGfxRoundSecondEighth

; @routine C2:D86E BattleGfxRoundSecondEighth
; WHAT IT DOES: Writes the lines of the round window that are farther from its middle.
; HOW: Goes back through the half widths of the first eighth. The width at $12 goes down by
; one each time; a line is written where a half width differs from the one before it.
; WAITS: no.
; Entry: x, where in the upper half's table; y, how many half widths there are. Exit: the
; last edge or half width looked at.
    %at($C2D86E, $C2D810)
BattleGfxRoundSecondEighth:
    tdc
    sta.w circle_half_widths,y
    dey
    lda.w circle_half_widths,y
    dec a
    sta.b display_scratch_2
.L1:
    lda.w circle_half_widths,y
    cmp.w window_table_clean+1023,y
    beq .L6
    lda.b display_scratch_4
    sec
    sbc.b display_scratch_2
    bcc .L2
    cmp.b #$08
    bcs .L3
.L2:
    lda.b #$08
.L3:
    sta.l WMDATA
    sta.w window_shape_edges,x
    lda.b display_scratch_2
    clc
    adc.b display_scratch_5
    bcs .L4
    cmp.b #$F7
    bcc .L5
.L4:
    lda.b #$F7
.L5:
    sta.l WMDATA
    sta.w window_shape_edges+1,x
    dex
    dex
.L6:
    dec.b display_scratch_2
    dey
    bne .L1
    rts

; @routine C2:D8B1 BattleGfxShutWindowLines
; WHAT IT DOES: Shuts the window on all 256 lines of the shape at $961F.
; HOW: Left edge $FF, right edge 0; eight words at a time.
; WAITS: no.
; Entry: nothing. Exit: $FF.
    %at($C2D8B1, $C2D853)
BattleGfxShutWindowLines:
    tdc
    tax
    rep #$20
    sep #$10
    lda.w #$00FF
.L1:
    sta.w window_shape_edges,x
    sta.w window_shape_edges+64,x
    sta.w window_shape_edges+128,x
    sta.w window_shape_edges+192,x
    sta.w window_shape_edges+256,x
    sta.w window_shape_edges+320,x
    sta.w window_shape_edges+384,x
    sta.w window_shape_edges+448,x
    inx
    inx
    cpx.b #$40
    bne .L1
    rep #$10
    sep #$20
    rts

; @routine C2:D8DD BattleGfxRoundWindowFar
; WHAT IT DOES: Door to C2:D8E1 for other banks.
; HOW: A call.
; WAITS: no.
; Entry: nothing. Exit: A as that routine leaves it.
    %at($C2D8DD, $C2D87F)
BattleGfxRoundWindowFar:
    jsr.w BattleGfxRoundWindow
    rtl

; @routine C2:D8E1 BattleGfxRoundWindow
; WHAT IT DOES: Works out the round window and puts it into the window table.
; HOW: Size at $9613 without bit 7, middle at $9614, shape at $961B, strength of the sway at
; $9619. In the shapes 2, 5 and 8 the size breathes: the sine of the angle at $961A times
; the size is added to it. The half widths come from the usual circle by adding: the rest
; at $14 loses the next odd number for each line, and when it falls below 0 the half width
; at $1E goes down by one and twice that is given back. The lower half's lines go in
; through the work RAM port from $971F on.
; WAITS: no.
; Entry: nothing. Exit: 0; with size 0 the shape stays shut and the window table is not
; touched.
    %at($C2D8E1, $C2D883)
BattleGfxRoundWindow:
    jsr.w BattleGfxShutWindowLines
    lda.w round_window_size
    and.b #$7F
    bne .L1
    rts
.L1:
    sep #$10
    sta.b display_scratch_3
    sta.b display_scratch_8
    lda.w round_window_across
    sta.b display_scratch_6
    stz.b display_scratch_9
    lda.w round_window_second_size
    sta.b display_scratch_11
    lda.w effect_window_shape
    cmp.b #$08
    beq .L2
    cmp.b #$05
    beq .L2
    cmp.b #$02
    bne .L3
.L2:
    lda.b display_scratch_3
    sta.b display_scratch_11
    lda.w round_window_angle
    jsr.w BattleGfxScaledSine
    sta.b display_scratch_11
    lda.b display_scratch_3
    clc
    adc.b display_scratch_11
    sta.b display_scratch_3
    sta.b display_scratch_8
.L3:
    tdc
    tay
    dec a
.L4:
    sta.b display_scratch_2
    lda.b display_scratch_8
    cmp.b display_scratch_9
    bcc .L5
    sta.w circle_half_widths,y
    lda.b display_scratch_9
    asl a
    dec a
    sta.b display_scratch_1
    iny
    inc.b display_scratch_9
    lda.b display_scratch_3
    sec
    sbc.b display_scratch_1
    sta.b display_scratch_3
    cmp.b display_scratch_2
    bcc .L4
    dec.b display_scratch_8
    lda.b display_scratch_8
    asl a
    clc
    adc.b display_scratch_3
    sta.b display_scratch_3
    bra .L4
.L5:
    sty.b display_scratch_2
if !JP == 0
    lda.b #$1F
else
    lda.b #$EF
endif
    sta.l WMADDL
if !JP == 0
    lda.b #$97
else
    lda.b #$96
endif
    sta.l WMADDM
    lda.b #$7E
    sta.l WMADDH
    tdc
    tay
    lda.b display_scratch_6
    sta.b display_scratch_4
    sta.b display_scratch_5
    jsr.w BattleGfxDrawRoundShape

; @routine C2:D96F BattleGfxPlaceWindowShape
; WHAT IT DOES: Puts the shape at $961F into the clean window table, with its middle on the
; line at $9615.
; HOW: The table has four bytes for a line and starts 128 lines above the screen, so the
; shape's first line goes to entry number $9615. With a middle below line 128 the screen's
; first lines are above the shape: they are shut, or with shape 3 get the beam's edges.
; Lines below the shape are shut, and so is the shape's own last one. $6197 asks for the
; table to be taken over.
; WAITS: no.
; Entry: the high byte of A, always 0. Exit: 0.
    %at($C2D96F, $C2D911)
BattleGfxPlaceWindowShape:
    rep #$10
    lda.w round_window_down
    cmp.b #$81
    bcc .L3
    sec
    sbc.b #$80
    beq .L3
    rep #$20
    asl a
    asl a
    sta.b display_scratch_10
    tdc
    tax
    lda.w effect_window_shape
    and.w #$00FF
    cmp.w #$0003
    bne .L1
    lda.w window_shape_edges
    bra .L2
.L1:
    lda.w #$00FF
.L2:
    sta.w effect_window_lines,x
    inx
    inx
    inx
    inx
    cpx.b display_scratch_10
    bne .L2
.L3:
    lda.w round_window_down
    rep #$20
    and.w #$00FF
    asl a
    asl a
    tax
    tdc
    tay
.L4:
    lda.w window_shape_edges,y
    sta.w window_lines_above_screen,x
    iny
    iny
    cpy.w #$0200
    bne .L6
    lda.w #$00FF
.L5:
    sta.w window_lines_above_screen,x
    inx
    inx
    inx
    inx
    cpx.w #$045C
    bne .L5
    bra .L7
.L6:
    inx
    inx
    inx
    inx
    cpx.w #$045C
    bne .L4
.L7:
    tdc
    sep #$20
    inc.w window_restore_asked
    rts

; The jump table of BattleGfxDrawRoundShape.
    %at($C2D541, $C2D4E3)
BattleGfxRoundShapeTable:
    dw lo16(BattleGfxRoundPlain)
    dw lo16(BattleGfxRoundSwaying)
    dw lo16(BattleGfxRoundWavesLarge)
    dw lo16(BattleGfxRoundWithBeam)
    dw lo16(BattleGfxRoundTall)
    dw lo16(BattleGfxRoundWavesSmall)
    dw lo16(BattleGfxRoundFlat)
    dw lo16(BattleGfxRoundLowerFlat)
    dw lo16(BattleGfxRoundWavesMiddling)
