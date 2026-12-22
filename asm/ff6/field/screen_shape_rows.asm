; The field screen's rows of window shape: the spotlight's outline, line by line.

; @routine C0:3B9B FieldShapeShowCopy
; WHAT IT DOES: Shows the copy of the window outline that was drawn last. It
; runs every vertical blank.
; HOW: The drawing code counts $0566 up and draws into the copy its bit 0
; picks, $8CB3 or $8E53; the same bit is read here. Rows 1 to 26 get
; pointers to its sets one after the other, but a row that points at $8CA3,
; full width, is under the dialogue window and is left alone. Row 0 gets the
; empty shape at $8FF3.
; WAITS: no.
; Entry: nothing. Exit: 0.
    %at($C03B9B, $C03B9B)
FieldShapeShowCopy:
    lda.w light_table_turn
    lsr a
    bcs .L3
    lda.b #$7E
    pha
    plb
    rep #$20
    ldx.b zero_word
    lda.w #$8CB3
.L1:
    ldy.w window_shape_table+4,x
    cpy.w #$8CA3
    beq .L2
    sta.w window_shape_table+4,x
.L2:
    clc
    adc.w #$0010
    inx
    inx
    inx
    cpx.w #$004E
    bne .L1
    lda.w #$8FF3
    sta.w window_shape_table+1
    tdc
    sep #$20
    tdc
    pha
    plb
    rts
.L3:
    lda.b #$7E
    pha
    plb
    rep #$20
    ldx.b zero_word
    lda.w #$8E53
.L4:
    ldy.w window_shape_table+4,x
    cpy.w #$8CA3
    beq .L5
    sta.w window_shape_table+4,x
.L5:
    clc
    adc.w #$0010
    inx
    inx
    inx
    cpx.w #$004E
    bne .L4
    lda.w #$8FF3
    sta.w window_shape_table+1
    tdc
    sep #$20
    tdc
    pha
    plb
    rts

; @routine C0:3BFF FieldShapeSetsInit
; WHAT IT DOES: Makes the window outlines ready: the empty one, the full width
; one, and both copies of the drawn one at full width.
; HOW: A left edge of 255 with a right edge of 0 has nothing between them, 0
; and 255 have the whole line.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C03BFF, $C03BFF)
FieldShapeSetsInit:
    lda.b #$7E
    pha
    plb
    rep #$20
    ldx.b zero_word
.L1:
    lda.w #$00FF
    sta.w shape_set_empty,x
    lda.w #$FF00
    sta.w shape_set_full,x
    inx
    inx
    cpx.w #$0010
    bne .L1
    ldx.b zero_word
.L2:
    lda.w #$FF00
    sta.w shape_copy_even,x
    sta.w shape_copy_odd,x
    inx
    inx
    cpx.w #$01A0
    bne .L2
    tdc
    sep #$20
    tdc
    pha
    plb
    rts
