; The sky and the horizon, which lean with the picture of the world map.

; @routine EE:37B6 WorldSkyLeanLines
; WHAT IT DOES: Gives every line of the sky its scroll across, so that the sky leans with the picture.
; HOW: Eight lines at a time take the sky's scroll in $70 less the slope's height, or plus it for a lean
; below zero; with no lean all lines have the same. The scrolls stand at $7E:690E, and the line table for
; the HDMA at $BB is made here too: as many lines as there is sky, a new value on each, from $690E.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($EE37B6, $EE37B0)
WorldSkyLeanLines:
    sep #$20
    phb
    lda.b #$7E
    pha
    plb
    rep #$20
    rep #$10
    lda.b world_lean
    bne .L1
    jmp.w .L5
.L1:
    bmi .L3
    xba
    lsr a
    lsr a
    lsr a
    tax
    lda.w #$00E0
    sec
    sbc.b world_ground_lines
    clc
    adc.w #$0008
    lsr a
    lsr a
    lsr a
    sta.b world_loop_count_1
    ldy.w #$0000
.L2:
    lda.l world_slopes,x
    and.w #$00FF
    sta.b world_scratch_1
    lda.b world_backdrop_x
    sec
    sbc.b world_scratch_1
    sta.w world_sky_line_scrolls,y
    sta.w world_sky_line_scrolls+2,y
    sta.w world_sky_line_scrolls+4,y
    sta.w world_sky_line_scrolls+6,y
    sta.w world_sky_line_scrolls+8,y
    sta.w world_sky_line_scrolls+10,y
    sta.w world_sky_line_scrolls+12,y
    sta.w world_sky_line_scrolls+14,y
    tya
    clc
    adc.w #$0010
    tay
    inx
    dec.b world_loop_count_1
    bne .L2
    bra .L7
.L3:
    eor.w #$FFFF
    inc a
    xba
    lsr a
    lsr a
    lsr a
    tax
    lda.w #$00E0
    sec
    sbc.b world_ground_lines
    clc
    adc.w #$0008
    lsr a
    lsr a
    lsr a
    sta.b world_loop_count_1
    ldy.w #$0000
.L4:
    lda.l world_slopes,x
    and.w #$00FF
    clc
    adc.b world_backdrop_x
    sta.w world_sky_line_scrolls,y
    sta.w world_sky_line_scrolls+2,y
    sta.w world_sky_line_scrolls+4,y
    sta.w world_sky_line_scrolls+6,y
    sta.w world_sky_line_scrolls+8,y
    sta.w world_sky_line_scrolls+10,y
    sta.w world_sky_line_scrolls+12,y
    sta.w world_sky_line_scrolls+14,y
    tya
    clc
    adc.w #$0010
    tay
    inx
    dec.b world_loop_count_1
    bne .L4
    bra .L7
.L5:
    lda.w #$00E0
    sec
    sbc.b world_ground_lines
    beq .L7
    tax
    ldy.w #$0000
    lda.b world_backdrop_x
.L6:
    sta.w world_sky_line_scrolls,y
    iny
    iny
    dex
    bne .L6
.L7:
    lda.w #$00E0
    sec
    sbc.b world_ground_lines
    ora.w #$0080
    sta.w world_sky_table
    lda.w #$690E
    sta.w world_sky_table+1
    plb
    rts

; @routine EE:3888 WorldHorizonLeanSprites
; WHAT IT DOES: Sets the heights and the tiles of the sprites that lie along the horizon, so that they follow
; it when it leans.
; HOW: There are five rows of fifteen sprites. With no lean every row is level. With one, the slope is
; followed two places for each sprite: a change at the first of them takes the sloping tile, a change at
; either moves the sprites after it one line, up for a lean above zero and down for one below. Above zero the
; sprite's own height is set before its first change, below zero after it. The sums that make the heights of
; the five rows are not cut off from each other, so a sum that passes 255 puts the rows under it one line
; lower.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($EE3888, $EE3882)
WorldHorizonLeanSprites:
    sep #$20
    rep #$10
    phb
    lda.b #$7E
    pha
    plb
    rep #$20
    lda.b world_lean
    bne .L1
    jmp.w .L14
.L1:
    bpl .L2
    jmp.w .L8
.L2:
    xba
    lsr a
    lsr a
    lsr a
    tax
    lda.w #$00C0
    sec
    sbc.b world_ground_lines
    clc
    adc.b world_lean
    sta.b world_scratch_1
    sep #$20
    lda.b #$0F
    sta.b world_loop_count_1
    ldy.w #$0000
    lda.l world_slopes,x
    inx
    sta.b world_scratch_2
.L3:
    lda.b world_scratch_1
    sta.w world_sprites+209,y
    clc
    adc.b #$10
    sta.w world_sprites+269,y
    adc.b #$10
    sta.w world_sprites+329,y
    adc.b #$10
    sta.w world_sprites+389,y
    adc.b #$10
    sta.w world_sprites+449,y
    lda.l world_slopes,x
    cmp.b world_scratch_2
    beq .L4
    sta.b world_scratch_2
    dec.b world_scratch_1
    lda.b #$01
    sta.w world_sprites+210,y
    lda.b #$05
    sta.w world_sprites+270,y
    lda.b #$09
    sta.w world_sprites+330,y
    lda.b #$0D
    sta.w world_sprites+390,y
    lda.b #$21
    sta.w world_sprites+450,y
    bra .L5
.L4:
    tdc
    sta.w world_sprites+210,y
    lda.b #$04
    sta.w world_sprites+270,y
    lda.b #$08
    sta.w world_sprites+330,y
    lda.b #$0C
    sta.w world_sprites+390,y
    lda.b #$20
    sta.w world_sprites+450,y
.L5:
    inx
    lda.l world_slopes,x
    cmp.b world_scratch_2
    beq .L6
    sta.b world_scratch_2
    dec.b world_scratch_1
.L6:
    dec.b world_loop_count_1
    beq .L7
    iny
    iny
    iny
    iny
    inx
    bra .L3
.L7:
    jmp.w .L17
.L8:
    eor.w #$FFFF
    inc a
    xba
    lsr a
    lsr a
    lsr a
    tax
    lda.w #$00C0
    sec
    sbc.b world_ground_lines
    sta.b world_scratch_1
    sep #$20
    lda.b #$0F
    sta.b world_loop_count_1
    ldy.w #$0000
    lda.l world_slopes,x
    inx
    sta.b world_scratch_2
.L9:
    lda.l world_slopes,x
    cmp.b world_scratch_2
    beq .L10
    sta.b world_scratch_2
    inc.b world_scratch_1
    lda.b #$02
    sta.w world_sprites+210,y
    lda.b #$06
    sta.w world_sprites+270,y
    lda.b #$0A
    sta.w world_sprites+330,y
    lda.b #$0E
    sta.w world_sprites+390,y
    lda.b #$22
    sta.w world_sprites+450,y
    bra .L11
.L10:
    tdc
    sta.w world_sprites+210,y
    lda.b #$04
    sta.w world_sprites+270,y
    lda.b #$08
    sta.w world_sprites+330,y
    lda.b #$0C
    sta.w world_sprites+390,y
    lda.b #$20
    sta.w world_sprites+450,y
.L11:
    lda.b world_scratch_1
    sta.w world_sprites+209,y
    clc
    adc.b #$10
    sta.w world_sprites+269,y
    adc.b #$10
    sta.w world_sprites+329,y
    adc.b #$10
    sta.w world_sprites+389,y
    adc.b #$10
    sta.w world_sprites+449,y
    inx
    lda.l world_slopes,x
    cmp.b world_scratch_2
    beq .L12
    sta.b world_scratch_2
    inc.b world_scratch_1
.L12:
    dec.b world_loop_count_1
    beq .L13
    iny
    iny
    iny
    iny
    inx
    bra .L9
.L13:
    bra .L17
.L14:
    lda.w #$00C0
    sec
    sbc.b world_ground_lines
    sta.b world_scratch_1
    sep #$20
    stz.b world_scratch_2
    ldy.w #$0000
.L15:
    ldx.w #$000F
.L16:
    lda.b world_scratch_1
    sta.w world_sprites+209,y
    lda.b world_scratch_2
    sta.w world_sprites+210,y
    iny
    iny
    iny
    iny
    dex
    bne .L16
    clc
    adc.b #$14
    and.b #$2F
    sta.b world_scratch_2
    lda.b world_scratch_1
    clc
    adc.b #$10
    sta.b world_scratch_1
    cpy.w #$012C
    bne .L15
.L17:
    plb
    rts

; @routine EE:39FF WorldSkyLeanColumns
; WHAT IT DOES: Gives the sky its scroll down, for each of its 32 columns, so that it leans with the picture.
; HOW: Layer 2 is scrolled to the horizon, $87 less 100 lines (and less the lean itself, for a lean above
; zero). The same number, with the slope's height at each column added or, for a lean below zero, taken off,
; is written to the low bytes of the 32 words at $4C20 of video memory.
; WAITS: no; it has to be called while video memory can be written.
; Entry: nothing. Exit: nothing.
    %at($EE39FF, $EE39F9)
WorldSkyLeanColumns:
    rep #$20
    rep #$10
    stz.w VMAIN
    lda.w #$4C20
    sta.w VMADDL
    lda.b world_lean
    beq .L4
    bmi .L2
    sta.b world_scratch_2
    xba
    lsr a
    lsr a
    lsr a
    tax
    lda.b world_ground_lines
    sep #$20
    sec
    sbc.b #$64
    sec
    sbc.b world_scratch_2
    sta.b world_scratch_1
    sta.w BG2VOFS
    stz.w BG2VOFS
    ldy.w #$0020
.L1:
    lda.b world_scratch_1
    clc
    adc.l world_slopes,x
    sta.w VMDATAL
    inx
    dey
    bne .L1
    bra .L6
.L2:
    eor.w #$FFFF
    inc a
    xba
    lsr a
    lsr a
    lsr a
    tax
    lda.b world_ground_lines
    sep #$20
    sec
    sbc.b #$64
    sta.b world_scratch_1
    sta.w BG2VOFS
    stz.w BG2VOFS
    ldy.w #$0020
.L3:
    lda.b world_scratch_1
    sec
    sbc.l world_slopes,x
    sta.w VMDATAL
    inx
    dey
    bne .L3
    bra .L6
.L4:
    lda.b world_ground_lines
    sep #$20
    sec
    sbc.b #$64
    sta.w BG2VOFS
    stz.w BG2VOFS
    ldy.w #$0020
.L5:
    sta.w VMDATAL
    dey
    bne .L5
.L6:
    rts
