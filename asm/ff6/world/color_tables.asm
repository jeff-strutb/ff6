; Colors of the world map scenes: dimming the palette, and the table that shades the picture downwards.

; @routine EE:15C7 WorldPaletteSplit
; WHAT IT DOES: Takes the first 128 colors of the palette in work RAM apart into red, green and
; blue, so that they can be dimmed.
; HOW: Three tables of one byte a color: red at $7E:BE62, green at $7E:BEE2, blue at $7E:BF62.
; WAITS: no.
; Entry: the palette at $7E:E000. Exit: the last color's blue.
    %at($EE15C7, $EE15C7)
WorldPaletteSplit:
    php
    phb
    sep #$20
    lda.b #$7E
    pha
    plb
    rep #$20
    ldx.w #$0000
    ldy.w #$0000
.L1:
    sep #$20
    lda.w world_colours,x
    and.b #$1F
    sta.w world_palette_red,y
    rep #$20
    lda.w world_colours,x
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    and.w #$001F
    sep #$20
    sta.w world_palette_green,y
    lda.w world_colours+1,x
    lsr a
    lsr a
    and.b #$1F
    sta.w world_palette_blue,y
    inx
    inx
    iny
    cpy.w #$0080
    bne .L1
    plb
    plp
    rts

; @routine EE:1608 WorldPaletteDim
; WHAT IT DOES: Puts the first 128 colors of the palette in work RAM back together at a given
; brightness.
; HOW: Each of red, green and blue from the three tables is multiplied by the brightness in 256ths,
; by the hardware multiplier. Green is taken from the product's high byte in its place, three bits
; lower, and red and blue are gathered at $5A and $5B.
; WAITS: no.
; Entry: $58, brightness, 0 to 255; the tables of the split palette. Exit: nothing.
    %at($EE1608, $EE1608)
WorldPaletteDim:
    php
    phb
    sep #$30
    lda.b #$7E
    pha
    plb
    ldx.b #$FE
    ldy.b #$00
.L1:
    sep #$20
    lda.b world_scratch_1
    sta.l WRMPYA
    lda.w world_palette_red,y
    sta.l WRMPYB
    nop
    nop
    nop
    lda.l RDMPYH
    sta.b world_scratch_2
    lda.w world_palette_blue,y
    sta.l WRMPYB
    inx
    inx
    nop
    lda.l RDMPYH
    asl a
    asl a
    sta.b world_scratch_2+1
    lda.w world_palette_green,y
    sta.l WRMPYB
    iny
    nop
    rep #$20
    lda.l RDMPYL
    and.w #$1F00
    lsr a
    lsr a
    lsr a
    ora.b world_scratch_2
    sta.w world_colours,x
    cpy.b #$80
    bne .L1
    plb
    plp
    rts

; @routine EE:1930 WorldShadeTableBuild
; WHAT IT DOES: Builds the table of fixed colors, one word to a screen line, that shades the
; picture from strong at the top to nothing.
; HOW: The first byte of a word is blue, the second red and green together, each with the bits
; that tell the fixed color register which it is. Blue starts at 18 and loses an eighth a line,
; red and green start at 9 and lose a sixteenth, so 144 lines are colored; the rest of the 512
; bytes is 0, which changes nothing.
; WAITS: no.
; Entry: nothing. Exit: the table at $7E:6007.
    %at($EE1930, $EE1930)
WorldShadeTableBuild:
    php
    rep #$30
    lda.w #$1200
    sta.b world_scratch_1
    lda.w #$0900
    sta.b world_scratch_2
    ldx.w #$0000
.L1:
    sep #$20
    lda.b world_scratch_1+1
    ora.b #$80
    sta.l world_shade_colors,x
    lda.b world_scratch_2+1
    ora.b #$60
    sta.l world_shade_colors+1,x
    inx
    inx
    rep #$20
    lda.b world_scratch_1
    sec
    sbc.w #$0020
    sta.b world_scratch_1
    lda.b world_scratch_2
    sec
    sbc.w #$0010
    sta.b world_scratch_2
    bne .L1
    tdc
.L2:
    cpx.w #$0200
    beq .L3
    sta.l world_shade_colors,x
    inx
    inx
    bra .L2
.L3:
    plp
    rts
