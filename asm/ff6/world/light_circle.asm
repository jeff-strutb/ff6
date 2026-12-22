; Circles of light on the world map, drawn with the windows line by line.

; @routine EE:AC18 WorldCircleWidths
; WHAT IT DOES: Works out how wide a circle is at each distance from its centre line.
; HOW: Walks a quarter of the circle by adding a small part of each coordinate to the
; other, and notes at $7E:BC62, by the whole part of one, the whole part of the
; other. Small circles take bigger steps: 1/256 from radius 128, 1/128 from 64,
; 1/64 below. A radius under 1 does nothing.
; WAITS: no.
; Entry: $58 the radius, with eight bits of fraction. Exit: nothing.
    %at($EEAC18, $EEAC0F)
WorldCircleWidths:
    php
    phb
    sep #$30
    lda.b world_scratch_1+1
    beq .L4
    lda.b #$7E
    pha
    plb
    rep #$20
    stz.b world_scratch_long_1+2
    stz.b world_scratch_long_2+2
    lda.b world_scratch_1
    sta.b world_scratch_long_1
    stz.b world_scratch_long_2
    cmp.w #$8000
    bcs .L1
    cmp.w #$4000
    bcs .L2
    bra .L3
.L1:
    rep #$21
    lda.b world_scratch_long_2
    adc.b world_scratch_long_1+1
    sta.b world_scratch_long_2
    lda.b world_scratch_long_1
    sec
    sbc.b world_scratch_long_2+1
    bcc .L4
    sta.b world_scratch_long_1
    ldx.b world_scratch_long_1+1
    sep #$21
    lda.b world_scratch_long_2+1
    sta.w world_circle_half_widths,x
    bra .L1
.L2:
    rep #$21
    lda.b world_scratch_long_1+1
    asl a
    adc.b world_scratch_long_2
    sta.b world_scratch_long_2
    lda.b world_scratch_long_2+1
    asl a
    sta.b world_scratch_2
    lda.b world_scratch_long_1
    sec
    sbc.b world_scratch_2
    bcc .L4
    sta.b world_scratch_long_1
    ldx.b world_scratch_long_1+1
    sep #$21
    lda.b world_scratch_long_2+1
    sta.w world_circle_half_widths,x
    bra .L2
.L3:
    rep #$21
    lda.b world_scratch_long_1+1
    asl a
    asl a
    adc.b world_scratch_long_2
    sta.b world_scratch_long_2
    lda.b world_scratch_long_2+1
    asl a
    asl a
    sta.b world_scratch_2
    lda.b world_scratch_long_1
    sec
    sbc.b world_scratch_2
    bcc .L4
    sta.b world_scratch_long_1
    ldx.b world_scratch_long_1+1
    sep #$21
    lda.b world_scratch_long_2+1
    sta.w world_circle_half_widths,x
    bra .L3
.L4:
    plb
    plp
    rts

; @routine EE:ACA1 WorldCircleWindow
; WHAT IT DOES: Writes a circle into the table that gives the windows for every line
; of the screen.
; HOW: From the centre line up, one line for each step of distance, as far as the
; radius or the top of the screen. Then from the centre line down, two steps
; of distance to a line, so that the lower half is only half as high, as far as the
; radius or line 224. The half widths are those of WorldCircleWidths. The first
; loop is not made for a centre on line 0: it would go round 65536 times.
; WAITS: no.
; Entry: $58 the centre across, $5A its line, $5C offset of the table (its buffer
; and which of the two windows), $5E the radius. Exit: nothing.
    %at($EEACA1, $EEAC98)
WorldCircleWindow:
    php
    phb
    sep #$20
    lda.b #$7E
    pha
    plb
    rep #$30
    lda.b world_scratch_4
    bne .L1
    jmp.w .L10
.L1:
    lda.b world_scratch_2
    asl a
    asl a
    clc
    adc.b world_scratch_3
    tay
    ldx.w #$0000
    lda.b world_scratch_4
    cmp.b world_scratch_2
    bcs .L2
    lda.b world_scratch_4
    sta.b world_scratch_5
    bra .L3
.L2:
    lda.b world_scratch_2
    sta.b world_scratch_5
.L3:
    sep #$20
    lda.b world_scratch_1
    sec
    sbc.w world_circle_half_widths,x
    bcs .L4
    lda.b #$00
.L4:
    sta.w world_window_edges,y
    lda.b world_scratch_1
    clc
    adc.w world_circle_half_widths,x
    bcc .L5
    lda.b #$FF
.L5:
    sta.w world_window_edges+1,y
    dey
    dey
    dey
    dey
    inx
    cpx.b world_scratch_5
    bne .L3
    rep #$20
    lda.b world_scratch_2
    asl a
    asl a
    clc
    adc.b world_scratch_3
    tay
    ldx.w #$0000
    lda.w #$00E0
    sec
    sbc.b world_scratch_2
    sta.b world_scratch_6
    lda.b world_scratch_4
    lsr a
    cmp.b world_scratch_6
    bcs .L6
    lda.b world_scratch_4
    sta.b world_scratch_5
    bra .L7
.L6:
    lda.b world_scratch_6
    asl a
    sta.b world_scratch_5
.L7:
    sep #$20
    lda.b world_scratch_1
    sec
    sbc.w world_circle_half_widths,x
    bcs .L8
    lda.b #$00
.L8:
    sta.w world_window_edges,y
    lda.b world_scratch_1
    clc
    adc.w world_circle_half_widths,x
    bcc .L9
    lda.b #$FF
.L9:
    sta.w world_window_edges+1,y
    iny
    iny
    iny
    iny
    inx
    inx
    cpx.b world_scratch_5
    bcc .L7
.L10:
    plb
    plp
    rts
