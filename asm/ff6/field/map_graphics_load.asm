; Loading a map's colours, tile graphics and tile sets, as its properties name them.

; @routine C0:265C MapLoadPalette
; WHAT IT DOES: Loads the map's 128 background colours.
; HOW: Copies 256 bytes from the palette table to both palettes in work RAM,
; the one that is kept and the one that is shown, and makes colour 0 black in both.
; WAITS: no.
; Entry: a's high byte, 0 from the caller, would be added to the palette's address. Exit: nothing.
    %at($C0265C, $C0265C)
MapLoadPalette:
    lda.w map_palette
    rep #$20
    xba
    tax
    tdc
    sep #$20
    lda.b #$7E
    pha
    plb
    ldy.b zero_word
.L1:
    lda.l map_palettes,x
    sta.w background_colours_kept,y
    sta.w background_colours,y
    inx
    iny
    cpy.w #$0100
    bne .L1
    stz.w background_colours_kept
    stz.w background_colours_kept+1
    stz.w background_colours
    stz.w background_colours+1
    tdc
    pha
    plb
    rts

; @routine C0:268D MapLoadGraphics
; WHAT IT DOES: Loads the four sets of graphics for the map's layers 1 and 2.
; HOW: The sets' numbers are 7 bits each, packed from bit 0 of $0527 on. They
; go to $0000, $1000, $1800 and $2000 of video memory, 8 KB each, so that the
; third writes over the second half of the second and the fourth over the
; second half of the third. The fourth is left out when it is the same as the third.
; WAITS: no.
; Entry: a's high byte is handed on with the first number. Exit: nothing.
    %at($C0268D, $C0268D)
MapLoadGraphics:
    ldy.w #$0000
    lda.w map_graphics_sets
    and.b #$7F
    jsr.w MapSendGraphicsSet
    ldy.w #$1000
    rep #$20
    lda.w map_graphics_sets
    asl a
    and.w #$7F00
    xba
    sep #$20
    jsr.w MapSendGraphicsSet
    ldy.w #$1800
    rep #$20
    lda.w map_graphics_sets+1
    asl a
    asl a
    and.w #$7F00
    xba
    sep #$20
    sta.b field_scratch_1+1
    jsr.w MapSendGraphicsSet
    ldy.w #$2000
    rep #$20
    lda.w map_graphics_sets+2
    asl a
    asl a
    asl a
    and.w #$7F00
    xba
    sep #$20
    cmp.b field_scratch_1+1
    beq .L1
    jsr.w MapSendGraphicsSet
.L1:
    rts

; @routine C0:26D8 MapSendGraphicsSet
; WHAT IT DOES: Sends one set of graphics, 8 KB, from ROM to video memory.
; HOW: The set's address is $DF:DB00 plus its entry in the table at $DF:DA00.
; DMA does not go on into the next bank, so a set that runs over the end of
; one is sent in two parts, the second from the start of the next bank.
; WAITS: no; the screen is off while a map is loaded.
; Entry: a the set (the high byte, 0 from the caller, would be added to the table offset times 256),
; y the address in video memory. Exit: nothing.
    %at($C026D8, $C026D8)
MapSendGraphicsSet:
    sty.w VMADDL
    sta.b field_scratch_1
    asl a
    clc
    adc.b field_scratch_1
    tax
    stz.w MDMAEN
    lda.b #$80
    sta.w VMAIN
    lda.b #$41
    sta.w DMAP0
    lda.b #$18
    sta.w BBAD0
    rep #$20
    lda.l map_graphics_offsets,x
    clc
    adc.w #$DB00
    sta.b field_scratch_pointer
    sta.w A1T0L
    sep #$20
    lda.l map_graphics_offsets+2,x
    adc.b #$DF
    sta.b field_scratch_pointer+2
    sta.w A1B0
    sta.w DASB0
    rep #$20
    lda.b field_scratch_pointer
    beq .L1
    tdc
    sec
    sbc.b field_scratch_pointer
    cmp.w #$2000
    bcs .L1
    sta.w DAS0L
    sta.b field_scratch_3
    lda.w #$2000
    sec
    sbc.b field_scratch_3
    sta.b field_scratch_3
    tdc
    sep #$20
    lda.b #$01
    sta.w MDMAEN
    lda.b field_scratch_pointer+2
    inc a
    sta.w A1B0
    sta.w DASB0
    ldx.b zero_word
    stx.w A1T0L
    ldx.b field_scratch_3
    stx.w DAS0L
    lda.b #$01
    sta.w MDMAEN
    rts
.L1:
    tdc
    sep #$20
    ldx.w #$2000
    stx.w DAS0L
    lda.b #$01
    sta.w MDMAEN
    rts

; @routine C0:275F MapLoadLayer3Graphics
; WHAT IT DOES: Loads the graphics of the map's layer 3 and the palettes of its tiles.
; HOW: The set's number is 6 bits from bit 4 of $052A on. What is unpacked
; starts with 64 bytes, a palette for each tile, which go to $7F:D000; the 4 KB
; after them go to $3000 of video memory.
; WAITS: no; the screen is off while a map is loaded.
; Entry: nothing. Exit: 1.
    %at($C0275F, $C0275F)
MapLoadLayer3Graphics:
    rep #$20
    lda.w map_graphics_sets+3
    lsr a
    lsr a
    lsr a
    lsr a
    and.w #$003F
    sep #$20
    sta.b field_scratch_1
    asl a
    clc
    adc.b field_scratch_1
    tax
    rep #$21
    lda.l layer3_graphics_offsets,x
    adc.w #$8780
    sta.b unpack_source
    tdc
    sep #$20
    lda.b #$E6
    sta.b unpack_source+2
    ldx.w #$D040
    stx.b unpack_target
    lda.b #$7F
    sta.b unpack_target+2
    jsl FieldUnpack
    lda.b #$7F
    pha
    plb
    ldx.b zero_word
.L1:
    lda.w map_unpack_buffer,x
    sta.w layer3_tile_palettes,x
    inx
    cpx.w #$0040
    bne .L1
    tdc
    pha
    plb
    stz.w MDMAEN
    lda.b #$80
    sta.w VMAIN
    ldx.w #$3000
    stx.w VMADDL
    lda.b #$41
    sta.w DMAP0
    lda.b #$18
    sta.w BBAD0
    ldx.w #$D080
    stx.w A1T0L
    lda.b #$7F
    sta.w A1B0
    sta.w DASB0
    ldx.w #$1000
    stx.w DAS0L
    lda.b #$01
    sta.w MDMAEN
    rts

; @routine C0:27DA MapLoadTileSets
; WHAT IT DOES: Loads the tile sets of layers 1 and 2: for each of 256 tiles
; the four tilemap words it is made of.
; HOW: The sets' numbers are 7 bits each, from bit 2 of $052B on. A set is
; packed as 1,024 low bytes and then 1,024 high bytes; these are brought
; together as words at $7F:C000 for layer 1 and $7F:C800 for layer 2.
; WAITS: no.
; Entry: nothing. Exit: the last byte copied.
    %at($C027DA, $C027DA)
MapLoadTileSets:
    rep #$20
    lda.w map_tile_sets
    lsr a
    lsr a
    and.w #$007F
    sep #$20
    sta.b field_scratch_1
    asl a
    clc
    adc.b field_scratch_1
    tax
    rep #$21
    lda.l map_tile_set_offsets,x
    adc.w #$0000
    sta.b unpack_source
    tdc
    sep #$20
    lda.l map_tile_set_offsets+2,x
    adc.b #$DE
    sta.b unpack_source+2
    ldx.w #$D040
    stx.b unpack_target
    lda.b #$7F
    sta.b unpack_target+2
    jsl FieldUnpack
    ldx.w #$C000
    stx.w WMADDL
    lda.b #$7F
    sta.w WMADDH
    ldx.b zero_word
.L1:
    lda.l map_unpack_buffer,x
    sta.w WMDATA
    lda.l map_unpack_buffer+1024,x
    sta.w WMDATA
    inx
    cpx.w #$0400
    bne .L1
    lda.w map_tile_sets+1
    lsr a
    and.b #$7F
    sta.b field_scratch_1
    asl a
    clc
    adc.b field_scratch_1
    tax
    rep #$21
    lda.l map_tile_set_offsets,x
    adc.w #$0000
    sta.b unpack_source
    tdc
    sep #$20
    lda.l map_tile_set_offsets+2,x
    adc.b #$DE
    sta.b unpack_source+2
    ldx.w #$D040
    stx.b unpack_target
    lda.b #$7F
    sta.b unpack_target+2
    jsl FieldUnpack
    ldx.w #$C800
    stx.w WMADDL
    lda.b #$7F
    sta.w WMADDH
    ldx.b zero_word
.L2:
    lda.l map_unpack_buffer,x
    sta.w WMDATA
    lda.l map_unpack_buffer+1024,x
    sta.w WMDATA
    inx
    cpx.w #$0400
    bne .L2
    rts
