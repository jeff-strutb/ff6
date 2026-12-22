; The HDMA tables the field screen is drawn from: laying them out on entering a map.

; @routine C0:3821 FieldScreenTablesInit
; WHAT IT DOES: Sets all eight HDMA channels for the field screen and builds
; the tables they read, so that every 8 lines can have their own scroll,
; tilemaps, layers, colour math and window shape.
; HOW: Every channel reads pointers from its table in bank $7E and data from
; the same bank. Channel by channel the registers fed are: 0 layer 2 scroll,
; 7 mosaic and tilemap places, 4 layer 1 scroll, 3 layer 3 scroll, 2 the fixed
; colour, 5 window 2's edges, 6 the layers on both screens, 1 colour math.
; All the tables get the same line counts, the first entry one line less.
; Then each table's pointers and data are filled in by a routine of its own.
; The table at $7B40 gets counts too, but no channel is set to it here.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C03821, $C03821)
FieldScreenTablesInit:
    lda.b #$43
    sta.w DMAP0
    lda.b #$0F
    sta.w BBAD0
    ldx.w #$7C51
    stx.w A1T0L
    lda.b #$7E
    sta.w A1B0
    sta.w DASB0
    lda.b #$44
    sta.w DMAP7
    lda.b #$06
    sta.w BBAD7
    ldx.w #$7B9B
    stx.w A1T7L
    lda.b #$7E
    sta.w A1B7
    sta.w DASB7
    lda.b #$43
    sta.w DMAP4
    lda.b #$0D
    sta.w BBAD4
    ldx.w #$7BF6
    stx.w A1T4L
    lda.b #$7E
    sta.w A1B4
    sta.w DASB4
    lda.b #$43
    sta.w DMAP3
    lda.b #$11
    sta.w BBAD3
    ldx.w #$7CAC
    stx.w A1T3L
    lda.b #$7E
    sta.w A1B3
    sta.w DASB3
    lda.b #$42
    sta.w DMAP2
    lda.b #$32
    sta.w BBAD2
    ldx.w #$7D07
    stx.w A1T2L
    lda.b #$7E
    sta.w A1B2
    sta.w DASB2
    lda.b #$41
    sta.w DMAP5
    lda.b #$28
    sta.w BBAD5
    ldx.w #$7D62
    stx.w A1T5L
    lda.b #$7E
    sta.w A1B5
    sta.w DASB5
    lda.b #$41
    sta.w DMAP6
    lda.b #$2C
    sta.w BBAD6
    ldx.w #$7DBD
    stx.w A1T6L
    lda.b #$7E
    sta.w A1B6
    sta.w DASB6
    lda.b #$41
    sta.w DMAP1
    lda.b #$30
    sta.w BBAD1
    ldx.w #$7E18
    stx.w A1T1L
    lda.b #$7E
    sta.w A1B1
    sta.w DASB1
    lda.b #$7E
    pha
    plb
    ldx.b zero_word
    lda.b #$88
.L1:
    sta.w unused_colour_table,x
if !JP == 0
    sta.w tilemap_table,x
else
    sta.w tilemap_table+48,x
endif
    sta.w layer1_scroll_table,x
    sta.w layer2_scroll_table,x
    sta.w layer3_scroll_table,x
    sta.w fixed_colour_table,x
    sta.w window_shape_table,x
    sta.w layers_table,x
    sta.w colour_math_table,x
    inx
    inx
    inx
    cpx.w #$0051
    bne .L1
    lda.b #$87
    sta.w unused_colour_table
if !JP == 0
    sta.w tilemap_table
else
    sta.w tilemap_table+48
endif
    sta.w layer1_scroll_table
    sta.w layer2_scroll_table
    sta.w layer3_scroll_table
    sta.w fixed_colour_table
    sta.w window_shape_table
    sta.w layers_table
    sta.w colour_math_table
    lda.b #$80
    sta.w unused_colour_table,x
if !JP == 0
    sta.w tilemap_table,x
else
    sta.w tilemap_table+48,x
endif
    sta.w layer1_scroll_table,x
    sta.w layer2_scroll_table,x
    sta.w layer3_scroll_table,x
    sta.w fixed_colour_table,x
    sta.w window_shape_table,x
    sta.w layers_table,x
    sta.w colour_math_table,x
    tdc
    pha
    plb
    jsr.w FieldSpareTableInit
    jsr.w FieldScrollTablesInit
    jsr.w FieldTilemapRowsInit
    jsr.w FieldColourMathPointersInit
    jsr.w FieldColourMathSetsInit
    jsr.w FieldShapeShowCopy
    jsr.w FieldShapeSetsInit
    jsr.w FieldLayersPointersInit
    jsr.w FieldLayersSetsInit
    jsr.w FieldFixedColourPointersInit
    jsr.w FieldFixedColourSetsInit
    rts

; @routine C0:396B FieldSpareTableInit
; WHAT IT DOES: Fills the pointers of the table at $7B40, which no channel is
; set to, and the one block of 8 lines they all point at.
; HOW: All 27 entries point at $8143, which gets eight greys from ROM, from
; dark to light. The copy is 32 bytes long but there are only 16 of data, so
; the first 16 bytes of the next routine's code follow them. It does no
; harm, as nothing is shown from there.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C0396B, $C0396B)
FieldSpareTableInit:
    lda.b #$7E
    pha
    plb
    rep #$20
    ldx.b zero_word
.L1:
    lda.w #$8143
    sta.w unused_colour_table+1,x
    inx
    inx
    inx
    cpx.w #$0051
    bne .L1
    ldx.b zero_word
.L2:
    lda.l unused_greys,x
    sta.w unused_colour_lines,x
    inx
    inx
    cpx.w #$0020
    bne .L2
    tdc
    sep #$20
    tdc
    pha
    plb
    rts

; @routine C0:39A8 FieldScreenSplitForText
; WHAT IT DOES: If the event bit at $1ED8 bit 0 is set, lays the screen out
; with the lowest 64 lines given over to the text layer alone, and the picture
; above them darkened softly along its top and bottom edges.
; HOW: Changes pointers in the tables made on entering the map: the fixed
; colour and colour math of rows 1, 2, 17 and 18 (two
; for each edge, a fixed colour subtracted that weakens line by line), and for
; rows 19 to 26 the layers shown (layer 3 only), the scroll of layer 3, the
; tilemaps and the colour math.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C039A8, $C039A8)
FieldScreenSplitForText:
    lda.w event_flags+88
    and.b #$01
    beq .L2
    lda.b #$7E
    pha
    plb
    rep #$20
    lda.w #$8903
    sta.w fixed_colour_table+4
    lda.w #$8913
    sta.w fixed_colour_table+7
    lda.w #$8923
    sta.w fixed_colour_table+52
    lda.w #$8933
    sta.w fixed_colour_table+55
    lda.w #$8C93
    sta.w colour_math_table+4
    sta.w colour_math_table+7
    sta.w colour_math_table+52
    sta.w colour_math_table+55
    ldx.b zero_word
.L1:
    lda.w #$81A3
    sta.w layers_table+58,x
    lda.w #$8733
    sta.w layer3_scroll_table+58,x
    lda.w #$8253
if !JP == 0
    sta.w tilemap_table+58,x
else
    sta.w tilemap_table+106,x
endif
    lda.w #$8C73
    sta.w colour_math_table+58,x
    inx
    inx
    inx
    cpx.w #$0018
    bne .L1
    tdc
    sep #$20
    tdc
    pha
    plb
.L2:
    rts
