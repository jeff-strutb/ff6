; Shapes of light on the field's screen, drawn with window 2: the lamp round the party,
; the beam over an object, and the two searchlights. Each shape is a table of the window's
; left and right edge for every line, which is sent to the picture chip line by line.

; @routine C0:063C FieldLightWindows
; WHAT IT DOES: Sets which layers the windows cut, by whether one of the lights is on.
; HOW: With the lamp, the beam or the searchlights on, the three registers come from one of
; four rows in ROM, picked by the map. Otherwise they are the plain ones, where window 1 cuts
; the edges of the picture.
; WAITS: no.
; Entry: what the accumulator holds; its high byte should be 0. Exit: nothing.
    %at($C0063C, $C0063C)
FieldLightWindows:
    lda.w lamp_order
    bne .L1
    lda.w beam_on
    bne .L1
    lda.w map_flags
    and.b #$20
    bne .L1
    bra .L2
.L1:
    lda.w map_properties+6
    and.b #$03
    asl a
    asl a
    tax
    lda.l light_window_rows,x
    sta.w W12SEL
    lda.l light_window_rows+1,x
    sta.w W34SEL
    lda.l light_window_rows+2,x
    sta.w WOBJSEL
    rts
.L2:
    lda.b #$33
    sta.w W12SEL
    lda.b #$03
    sta.w W34SEL
    lda.b #$F3
    sta.w WOBJSEL
    rts

; @routine C0:068D FieldLightClear
; WHAT IT DOES: Takes the light away: an empty window on every line.
; HOW: Fills the table that is not shown, which the next frame shows. The original counts the
; lines with the whole accumulator, so it counts on a high byte of 0 from its caller.
; WAITS: no.
; Entry: what the accumulator holds; its high byte should be 0. Exit: nothing.
    %at($C0068D, $C0068D)
FieldLightClear:
    inc.w light_table_turn
    lda.w light_table_turn
    lsr a
    bcs .L1
    ldx.w #$8CB3
    stx.w WMADDL
    bra .L2
.L1:
    ldx.w #$8E53
    stx.w WMADDL
.L2:
    lda.b #$7E
    sta.w WMADDH
    lda.b #$D0
    jsr.w FieldLightEmptyLines
    rts

; @routine C0:06AF FieldLampFrame
; WHAT IT DOES: Draws the round light the party carries in the dark, and lets it grow or shrink.
; HOW: The order at $077B has bit 7 for on, and half the radius to reach in its low five bits; the
; radius at $077C goes towards that by 2 a frame. At radius 0 the table is emptied and the lamp is off.
; Else the half width for each distance from the middle is worked out by going round the
; circle in small steps with the multiplier: the width w (from the radius down) and the
; distance d (up from 0), both 8.8 fixed point, each move by the other over the
; radius until w is negative. The width goes into the list the wrong way round so that its whole
; dots land at d; the byte after it is written over by the next step. The lines then are
; empty ones down to the circle, its upper half, its lower half from the middle, and empty ones to the end.
; If the party stands at the very top of the screen the upper half counts through 256 lines.
; WAITS: no.
; Entry: what the accumulator holds. Exit: the accumulator: the order if the lamp is off, else
; the last value written.
    %at($C006AF, $C006AF)
FieldLampFrame:
    lda.w lamp_order
    bmi .L1
    rts
.L1:
    and.b #$1F
    asl a
    cmp.w lamp_radius
    beq .L3
    bcs .L2
    dec.w lamp_radius
    dec.w lamp_radius
    bra .L3
.L2:
    inc.w lamp_radius
    inc.w lamp_radius
.L3:
    ldy.w leader_object
    lda.w object_x,y
    sec
    sbc.b layer1_scroll_x
    clc
    adc.b #$10
    sta.w light_middle_x
    lda.w object_y,y
    sec
    sbc.b layer1_scroll_y
    sec
    sbc.b #$08
    sta.w light_middle_y
    inc.w light_table_turn
    lda.w light_table_turn
    lsr a
    bcs .L4
    ldx.w #$8CB3
    stx.w WMADDL
    bra .L5
.L4:
    ldx.w #$8E53
    stx.w WMADDL
.L5:
    lda.b #$7E
    sta.w WMADDH
    lda.w lamp_radius
    sta.b field_scratch_1
    bne .L6
    lda.b #$D0
    jsr.w FieldLightEmptyLines
    stz.w lamp_order
    rts
.L6:
    ldx.w #$0100
    stx.w WRDIVL
    lda.b field_scratch_1
    sta.w WRDIVB
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    lda.w RDDIVL
    sta.w WRMPYA
    lda.b field_scratch_1
    sta.b field_scratch_7+1
    lda.b #$80
    sta.b field_scratch_7
    stz.b field_scratch_8
    stz.b field_scratch_8+1
    sep #$10
    rep #$20
.L7:
    ldx.b field_scratch_8+1
    stx.w WRMPYB
    lda.b field_scratch_7
    sec
    sbc.w RDMPYL
    sta.b field_scratch_7
    bmi .L8
    xba
if !JP == 0
    sta.l lamp_widths,x
else
    sta.l lamp_widths+48,x
endif
    ldy.b field_scratch_7+1
    sty.w WRMPYB
    lda.b field_scratch_8
    clc
    adc.w RDMPYL
    sta.b field_scratch_8
    bra .L7
.L8:
    tdc
    sep #$20
    lda.w light_middle_y
    sec
    sbc.b field_scratch_1
    bcc .L9
    jsr.w FieldLightEmptyLines
.L9:
    ldy.w light_middle_x
    ldx.b field_scratch_1
    cpx.w light_middle_y
    bcc .L10
    ldx.w light_middle_y
.L10:
    dex
.L11:
    tya
    sec
if !JP == 0
    sbc.l lamp_widths,x
else
    sbc.l lamp_widths+48,x
endif
    bcs .L12
    tdc
.L12:
    sta.w WMDATA
    tya
    clc
if !JP == 0
    adc.l lamp_widths,x
else
    adc.l lamp_widths+48,x
endif
    bcc .L13
    lda.b #$FF
.L13:
    sta.w WMDATA
    dex
    bne .L11
    ldy.w light_middle_x
    ldx.b field_scratch_1
    lda.w light_middle_y
    cmp.b #$D0
    bcs .L18
    clc
    adc.b field_scratch_1
    cmp.b #$D0
    bcc .L14
    lda.b #$D0
    sec
    sbc.w light_middle_y
    tax
.L14:
    stx.b field_scratch_pointer
    ldx.b zero_word
.L15:
    tya
    sec
if !JP == 0
    sbc.l lamp_widths,x
else
    sbc.l lamp_widths+48,x
endif
    bcs .L16
    tdc
.L16:
    sta.w WMDATA
    tya
    clc
if !JP == 0
    adc.l lamp_widths,x
else
    adc.l lamp_widths+48,x
endif
    bcc .L17
    lda.b #$FF
.L17:
    sta.w WMDATA
    inx
    cpx.b field_scratch_pointer
    bne .L15
    lda.b #$D1
    sec
    sbc.b field_scratch_1
    sec
    sbc.w light_middle_y
    jsr.w FieldLightEmptyLines
.L18:
    rep #$10
    rts

; @routine C0:07E2 FieldBeamSine
; WHAT IT DOES: How far down from the middle a point going round a circle is.
; HOW: The circle's size times the sine (made positive), less half the size. The size is halved in place.
; WAITS: no.
; Entry: the circle's size at $1A, the angle at $1B (256 to a turn); of the parameter only the
; high byte counts, and should be 0. Exit: the distance, signed.
    %at($C007E2, $C007E2)
FieldBeamSine:
    lda.b field_scratch_1
    sta.w WRMPYA
    lsr a
    sta.b field_scratch_1
    lda.b field_scratch_1+1
    tax
    lda.l sine_table,x
    clc
    adc.b #$80
    sta.w WRMPYB
    nop
    nop
    nop
    lda.w RDMPYH
    sec
    sbc.b field_scratch_1
    rts

; @routine C0:0801 FieldBeamCosine
; WHAT IT DOES: How far right of the middle a point going round a circle is.
; HOW: As the sine, a quarter of a turn on.
; WAITS: no.
; Entry: the circle's size at $1A, the angle at $1B; of the parameter only the high byte counts, and
; should be 0. Exit: the distance, signed.
    %at($C00801, $C00801)
FieldBeamCosine:
    lda.b field_scratch_1
    sta.w WRMPYA
    lsr a
    sta.b field_scratch_1
    lda.b field_scratch_1+1
    clc
    adc.b #$40
    tax
    lda.l sine_table,x
    clc
    adc.b #$80
    sta.w WRMPYB
    nop
    nop
    nop
    lda.w RDMPYH
    sec
    sbc.b field_scratch_1
    rts

; @routine C0:0823 FieldBeamFrame
; WHAT IT DOES: Draws a three cornered beam of light over an object, whose foot turns round it.
; HOW: One corner is 48 lines above the object, the other two are on a flat circle round it, an
; eighth of a turn to either side of the angle. The angle is made of the count at $0790, which
; grows by 64 a frame: its two lowest moving bits are taken as quarter turns, so the beam also
; jumps a quarter turn each frame and looks like several. The corners are put in order from the
; top down, then
; the shape is drawn as lines between a left and a right edge that move by their slopes. A
; level top or foot needs one stretch of lines, any other shape two: where the middle corner is,
; the side it is on changes its slope. At $2A is the left slope, at $2D the right, at $30 the one after
; the bend; at $2C is the first line, at $32 the bend and at $2F the end.
; When the lower two corners have been set left to right they need not be top to bottom
; any more, which is why the last slope is worked out for either order.
; WAITS: no.
; Entry: what the accumulator holds. Exit: the accumulator: low byte 0 if the beam is off, else
; the last value written.
    %at($C00823, $C00823)
FieldBeamFrame:
    lda.w beam_on
    bne .L1
    rts
.L1:
    ldy.w beam_object
    lda.w object_x,y
    sec
    sbc.b layer1_scroll_x
    clc
    adc.b #$10
    sta.w light_middle_x
    lda.w object_y,y
    sec
    sbc.b layer1_scroll_y
    sta.w light_middle_y
    rep #$21
    lda.w light_angle
    clc
    adc.w #$0040
    sta.w light_angle
    tdc
    sep #$20
    lda.w light_angle
    and.b #$C0
    sta.b field_scratch_1+1
    lda.w light_angle+1
    asl a
    clc
    adc.b field_scratch_1+1
    sta.b field_scratch_1+1
    stz.b field_scratch_1
    jsr.w FieldBeamSine
    clc
    adc.w light_middle_y
    sec
    sbc.b #$30
    sta.w beam_corners+1
    stz.b field_scratch_1
    jsr.w FieldBeamCosine
    clc
    adc.w light_middle_x
    sta.w beam_corners
    lda.w light_angle
    and.b #$C0
    sta.b field_scratch_1+1
    lda.w light_angle+1
    asl a
    clc
    adc.b field_scratch_1+1
    sec
    sbc.b #$20
    sta.b field_scratch_1+1
    lda.b #$20
    sta.b field_scratch_1
    jsr.w FieldBeamSine
    clc
    adc.w light_middle_y
    sta.w beam_corners+3
    lda.b #$40
    sta.b field_scratch_1
    jsr.w FieldBeamCosine
    clc
    adc.w light_middle_x
    sta.w beam_corners+2
    lda.w light_angle
    and.b #$C0
    sta.b field_scratch_1+1
    lda.w light_angle+1
    asl a
    clc
    adc.b field_scratch_1+1
    clc
    adc.b #$20
    sta.b field_scratch_1+1
    lda.b #$20
    sta.b field_scratch_1
    jsr.w FieldBeamSine
    clc
    adc.w light_middle_y
    sta.w beam_corners+5
    lda.b #$40
    sta.b field_scratch_1
    jsr.w FieldBeamCosine
    clc
    adc.w light_middle_x
    sta.w beam_corners+4
    inc.w light_table_turn
    lda.w light_table_turn
    lsr a
    bcs .L2
    ldx.w #$8CB3
    stx.w WMADDL
    bra .L3
.L2:
    ldx.w #$8E53
    stx.w WMADDL
.L3:
    lda.b #$7E
    sta.w WMADDH
    lda.w beam_corners+1
    cmp.w beam_corners+3
    bcc .L4
    ldx.w beam_corners
    ldy.w beam_corners+2
    stx.w beam_corners+2
    sty.w beam_corners
.L4:
    lda.w beam_corners+3
    cmp.w beam_corners+5
    bcc .L5
    ldx.w beam_corners+2
    ldy.w beam_corners+4
    stx.w beam_corners+4
    sty.w beam_corners+2
.L5:
    lda.w beam_corners+1
    cmp.w beam_corners+3
    bcc .L6
    ldx.w beam_corners
    ldy.w beam_corners+2
    stx.w beam_corners+2
    sty.w beam_corners
.L6:
    lda.w beam_corners+1
    cmp.w beam_corners+3
    bne .L8
    lda.w beam_corners
    cmp.w beam_corners+2
    bcc .L7
    ldx.w beam_corners
    ldy.w beam_corners+2
    stx.w beam_corners+2
    sty.w beam_corners
.L7:
    jmp.w .L13
.L8:
    lda.w beam_corners+2
    cmp.w beam_corners+4
    bcc .L9
    ldx.w beam_corners+2
    ldy.w beam_corners+4
    stx.w beam_corners+4
    sty.w beam_corners+2
.L9:
    lda.w beam_corners+3
    cmp.w beam_corners+5
    bne .L10
    jmp.w .L14
.L10:
    lda.w beam_corners+1
    sta.b field_scratch_pointer+2
    lda.w beam_corners+3
    sec
    sbc.w beam_corners+1
    sta.b field_scratch_8
    lda.w beam_corners+2
    sta.b field_scratch_7
    lda.w beam_corners
    sta.b field_scratch_7+1
    jsr.w FieldBeamSlope
    sta.b field_scratch_1
    sty.b field_scratch_pointer
    lda.w beam_corners+5
    sec
    sbc.w beam_corners+1
    sta.b field_scratch_8
    lda.w beam_corners+4
    sta.b field_scratch_7
    lda.w beam_corners
    sta.b field_scratch_7+1
    jsr.w FieldBeamSlope
    sty.b field_scratch_pointer_2
    cmp.b field_scratch_1
    bne .L11
    ldy.b field_scratch_pointer
    cpy.b field_scratch_pointer_2
    bcc .L11
    ldx.w beam_corners+2
    ldy.w beam_corners+4
    stx.w beam_corners+4
    sty.w beam_corners+2
    ldx.b field_scratch_pointer
    ldy.b field_scratch_pointer_2
    stx.b field_scratch_pointer_2
    sty.b field_scratch_pointer
.L11:
    lda.w beam_corners+5
    sec
    sbc.w beam_corners+3
    bcc .L12
    sta.b field_scratch_8
    lda.w beam_corners+4
    sta.b field_scratch_7
    sec
    lda.w beam_corners+2
    sta.b field_scratch_7+1
    jsr.w FieldBeamSlope
    sty.b beam_third_slope
    lda.w beam_corners+3
    sta.b beam_middle_line
    lda.w beam_corners+5
    sta.b field_scratch_pointer_2+2
    lda.w beam_corners
    rep #$20
    xba
    tax
    tay
    tdc
    sep #$20
    jmp.w .L15
.L12:
    eor.b #$FF
    inc a
    sta.b field_scratch_8
    lda.w beam_corners+2
    sta.b field_scratch_7
    sec
    lda.w beam_corners+4
    sta.b field_scratch_7+1
    jsr.w FieldBeamSlope
    sty.b beam_third_slope
    lda.w beam_corners+5
    sta.b beam_middle_line
    lda.w beam_corners+3
    sta.b field_scratch_pointer_2+2
    lda.w beam_corners
    rep #$20
    xba
    tax
    tay
    tdc
    sep #$20
    jmp.w .L20
.L13:
    lda.w beam_corners+5
    sec
    sbc.w beam_corners+1
    sta.b field_scratch_8
    lda.w beam_corners+4
    sta.b field_scratch_7
    lda.w beam_corners
    sta.b field_scratch_7+1
    jsr.w FieldBeamSlope
    sty.b field_scratch_pointer
    lda.w beam_corners+5
    sec
    sbc.w beam_corners+3
    sta.b field_scratch_8
    lda.w beam_corners+4
    sta.b field_scratch_7
    lda.w beam_corners+2
    sta.b field_scratch_7+1
    jsr.w FieldBeamSlope
    sty.b field_scratch_pointer_2
    lda.w beam_corners+1
    sta.b field_scratch_pointer+2
    lda.w beam_corners+5
    sta.b beam_middle_line
    sta.b field_scratch_pointer_2+2
    rep #$20
    lda.w beam_corners
    and.w #$00FF
    xba
    tax
    lda.w beam_corners+2
    and.w #$00FF
    xba
    tay
    tdc
    sep #$20
    jmp.w .L15
.L14:
    lda.w beam_corners+3
    sec
    sbc.w beam_corners+1
    sta.b field_scratch_8
    lda.w beam_corners+2
    sta.b field_scratch_7
    lda.w beam_corners
    sta.b field_scratch_7+1
    jsr.w FieldBeamSlope
    sty.b field_scratch_pointer
    lda.w beam_corners+5
    sec
    sbc.w beam_corners+1
    sta.b field_scratch_8
    lda.w beam_corners+4
    sta.b field_scratch_7
    lda.w beam_corners
    sta.b field_scratch_7+1
    jsr.w FieldBeamSlope
    sty.b field_scratch_pointer_2
    lda.w beam_corners+1
    sta.b field_scratch_pointer+2
    lda.w beam_corners+5
    sta.b field_scratch_pointer_2+2
    sta.b beam_middle_line
    lda.w beam_corners
    rep #$20
    xba
    tax
    tay
    tdc
    sep #$20
    jmp.w .L15
.L15:
    lda.b field_scratch_pointer+2
    jsr.w FieldLightEmptyLines
    lda.b beam_middle_line
    sec
    sbc.b field_scratch_pointer+2
    beq .L17
    sta.b field_scratch_5
    stz.b field_scratch_5+1
    rep #$21
.L16:
    txa
    clc
    adc.b field_scratch_pointer
    tax
    sta.w WMDATA-1
    tya
    clc
    adc.b field_scratch_pointer_2
    tay
    sta.w WMDATA-1
    dec.b field_scratch_5
    bne .L16
    tdc
    sep #$20
.L17:
    lda.b field_scratch_pointer_2+2
    sec
    sbc.b beam_middle_line
    beq .L19
    sta.b field_scratch_5
    stz.b field_scratch_5+1
    rep #$21
.L18:
    txa
    clc
    adc.b beam_third_slope
    tax
    sta.w WMDATA-1
    tya
    clc
    adc.b field_scratch_pointer_2
    tay
    sta.w WMDATA-1
    dec.b field_scratch_5
    bne .L18
    tdc
    sep #$20
.L19:
    lda.b #$D0
    sec
    sbc.b field_scratch_pointer_2+2
    jsr.w FieldLightEmptyLines
    rts
.L20:
    lda.b field_scratch_pointer+2
    jsr.w FieldLightEmptyLines
    lda.b beam_middle_line
    sec
    sbc.b field_scratch_pointer+2
    beq .L22
    sta.b field_scratch_5
    stz.b field_scratch_5+1
    rep #$21
.L21:
    txa
    clc
    adc.b field_scratch_pointer
    tax
    sta.w WMDATA-1
    tya
    clc
    adc.b field_scratch_pointer_2
    tay
    sta.w WMDATA-1
    dec.b field_scratch_5
    bne .L21
    tdc
    sep #$20
.L22:
    lda.b field_scratch_pointer_2+2
    sec
    sbc.b beam_middle_line
    beq .L24
    sta.b field_scratch_5
    stz.b field_scratch_5+1
    rep #$21
.L23:
    txa
    clc
    adc.b field_scratch_pointer
    tax
    sta.w WMDATA-1
    tya
    clc
    adc.b beam_third_slope
    tay
    sta.w WMDATA-1
    dec.b field_scratch_5
    bne .L23
    tdc
    sep #$20
.L24:
    lda.b #$D0
    sec
    sbc.b field_scratch_pointer_2+2
    jsr.w FieldLightEmptyLines
    rts

; @routine C0:0B6E FieldLightEmptyLines
; WHAT IT DOES: Writes lines with an empty window into the edge table.
; HOW: Left edge 255, right edge 0. No lines are asked for with 0. With 16-bit index registers the
; count is the whole accumulator, high byte too.
; WAITS: no.
; Entry: how many lines. Exit: nothing.
    %at($C00B6E, $C00B6E)
FieldLightEmptyLines:
    phx
    tax
    beq .L2
    lda.b #$FF
.L1:
    sta.w WMDATA
    stz.w WMDATA
    dex
    bne .L1
.L2:
    plx
    rts

; @routine C0:0B7F FieldBeamSlope
; WHAT IT DOES: Works out how far a side of the beam moves from one line to the next.
; HOW: The way across, times 256, over the lines, with the dividing register. A side that goes to
; the left is divided as if to the right, and the result made negative.
; WAITS: no.
; Entry: where the side goes to at $26, where it comes from at $27, its lines at $28; the high byte of
; the parameter adds a fraction to the way across and should be 0. Exit: the slope in
; 1/256 dots, and 1 if it goes to the left, 0 if not.
    %at($C00B7F, $C00B7F)
FieldBeamSlope:
    lda.b field_scratch_7
    sec
    sbc.b field_scratch_7+1
    bcc .L1
    xba
    tay
    sty.w WRDIVL
    lda.b field_scratch_8
    sta.w WRDIVB
    tdc
    nop
    nop
    nop
    nop
    nop
    nop
    ldy.w RDDIVL
    rts
.L1:
    eor.b #$FF
    inc a
    xba
    tay
    sty.w WRDIVL
    lda.b field_scratch_8
    sta.w WRDIVB
    tdc
    nop
    nop
    nop
    nop
    nop
    rep #$20
    lda.w RDDIVL
    eor.b all_ones_word
    inc a
    tay
    tdc
    sep #$20
    lda.b #$01
    rts

; @routine C0:0BBD FieldSearchlightFrame
; WHAT IT DOES: Draws the two searchlights that sweep a map from the top of the picture.
; HOW: By turns, one light a frame, so that both seem to shine. Each has a count of its own that
; moves its place at the top along the sine table; the direction swings with the frame count.
; The direction is the slope of the left edge; the right edge starts 12 dots further on and
; spreads by 48/256 of a dot more each line. The edges are drawn for 104 pairs of lines, with
; one step a pair; one that reaches the side of the screen stays there. Three cases, by whether
; each edge goes left or right (a left edge that goes right has a right edge that does too).
; WAITS: no.
; Entry: what the accumulator holds. Exit: 0; with the lights off the high byte is as it came.
    %at($C00BBD, $C00BBD)
FieldSearchlightFrame:
    lda.w map_flags
    and.b #$20
    bne .L1
    rts
.L1:
    inc.w light_table_turn
    lda.w light_table_turn
    lsr a
    bcs .L2
    ldx.w #$8CB3
    stx.w WMADDL
    bra .L3
.L2:
    ldx.w #$8E53
    stx.w WMADDL
.L3:
    lda.b #$7E
    sta.w WMADDH
    stz.b field_scratch_7
    lda.w light_angle
    lsr a
    bcs .L4
    rep #$20
    lda.w searchlight_place_1
    clc
    adc.w #$0032
    sta.w searchlight_place_1
    tdc
    sep #$20
    lda.w searchlight_place_1+1
    tax
    lda.l sine_table,x
    clc
    adc.b #$80
    lsr a
    sta.b field_scratch_7+1
    rep #$20
    inc.w light_angle
    lda.w light_angle
    lsr a
    and.w #$00FF
    sep #$20
    bra .L5
.L4:
    rep #$20
    lda.w searchlight_place_2
    clc
    adc.w #$001E
    sta.w searchlight_place_2
    tdc
    sep #$20
    lda.w searchlight_place_2+1
    clc
    adc.b #$40
    tax
    lda.l sine_table,x
    clc
    adc.b #$80
    lsr a
    clc
    adc.b #$70
    sta.b field_scratch_7+1
    rep #$20
    inc.w light_angle
    lda.w light_angle
    lsr a
    clc
    adc.w #$0040
    and.w #$00FF
    sep #$20
.L5:
    tax
    lda.l sine_table,x
    bmi .L6
    rep #$20
    asl a
    sec
    sbc.w #$0018
    sta.b field_scratch_4
    clc
    adc.w #$0030
    sta.b field_scratch_6
    tdc
    sep #$20
    bra .L7
.L6:
    rep #$20
    eor.b all_ones_word
    inc a
    asl a
    eor.b all_ones_word
    inc a
    ora.w #$FE00
    sec
    sbc.w #$0018
    sta.b field_scratch_4
    clc
    adc.w #$0030
    sta.b field_scratch_6
    tdc
    sep #$20
.L7:
    rep #$21
    lda.b field_scratch_7
    tax
    adc.w #$0C00
    tay
    tdc
    sep #$20
    lda.b field_scratch_4+1
    bmi .L8
    bra .L10
.L8:
    lda.b field_scratch_6+1
    bmi .L9
    bra .L16
.L9:
    bra .L22
.L10:
    lda.b #$68
    sta.b field_scratch_5
    stz.b field_scratch_5+1
    rep #$21
.L11:
    txa
    adc.b field_scratch_4
    tax
    bcs .L14
.L12:
    sta.w WMDATA-1
    tya
    adc.b field_scratch_6
    tay
    bcs .L15
.L13:
    sta.w WMDATA-1
    stx.w WMDATA-1
    sty.w WMDATA-1
    dec.b field_scratch_5
    bne .L11
    tdc
    sep #$20
    rts
.L14:
    lda.b all_ones_word
    tax
    stz.b field_scratch_4
    clc
    bra .L12
.L15:
    lda.b all_ones_word
    tay
    stz.b field_scratch_6
    stz.b field_scratch_6+1
    clc
    bra .L13
.L16:
    lda.b #$68
    sta.b field_scratch_5
    stz.b field_scratch_5+1
    rep #$20
    lda.b field_scratch_4
    eor.b all_ones_word
    inc a
    sta.b field_scratch_4
.L17:
    txa
    sec
    sbc.b field_scratch_4
    tax
    bcc .L20
.L18:
    sta.w WMDATA-1
    tya
    clc
    adc.b field_scratch_6
    tay
    bcs .L21
.L19:
    sta.w WMDATA-1
    stx.w WMDATA-1
    sty.w WMDATA-1
    dec.b field_scratch_5
    bne .L17
    tdc
    sep #$20
    rts
.L20:
    ldx.b zero_word
    stx.b field_scratch_4
    tdc
    bra .L18
.L21:
    lda.b all_ones_word
    tay
    stz.b field_scratch_6
    stz.b field_scratch_6+1
    clc
    bra .L19
.L22:
    lda.b #$68
    sta.b field_scratch_5
    stz.b field_scratch_5+1
    rep #$20
    lda.b field_scratch_4
    eor.b all_ones_word
    inc a
    sta.b field_scratch_4
    lda.b field_scratch_6
    eor.b all_ones_word
    inc a
    sta.b field_scratch_6
.L23:
    txa
    sec
    sbc.b field_scratch_4
    tax
    bcc .L26
.L24:
    sta.w WMDATA-1
    tya
    sec
    sbc.b field_scratch_6
    tay
    bcc .L27
.L25:
    sta.w WMDATA-1
    stx.w WMDATA-1
    sty.w WMDATA-1
    dec.b field_scratch_5
    bne .L23
    tdc
    sep #$20
    rts
.L26:
    ldx.b zero_word
    stx.b field_scratch_4
    tdc
    bra .L24
.L27:
    ldy.b zero_word
    sty.b field_scratch_6
    tdc
    bra .L25

; @routine C0:0D5D FieldColourRowsPatch
; WHAT IT DOES: The end of an unused effect on the fixed colour: gives the plain rows of the table that
; is sent line by line rows of the effect's own. Nothing calls it.
; HOW: Of the table's thirty entries (a count and a pointer), those that point to the plain
; colours at $8753 get one of four pointers from ROM instead, in turn. The routine begins by setting
; the data bank to $7E, with a push; read at the wrong width that push looks like part of a number,
; and the bank like something its caller pushed. The C takes the bank for $7E, which
; the pointers and the table show it to be.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C00D5D, $C00D5D)
FieldColourRowsPatch:
    lda.b #$7E
    pha
    plb
    rep #$20
    ldy.b zero_word
    tyx
.L1:
    lda.w fixed_colour_table+1,y
    cmp.w #$8753
    bne .L2
    lda.l effect_colour_rows,x
    sta.w fixed_colour_table+1,y
.L2:
    txa
    clc
    adc.w #$0002
    and.w #$0007
    tax
    iny
    iny
    iny
    cpy.w #$005A
    bne .L1
    tdc
    sep #$20
    tdc
    pha
    plb
    rts
