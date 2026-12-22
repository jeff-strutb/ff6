; New columns and rows of tiles for the map's layers 1 and 2, built in work RAM.

; @routine C0:2154 MapLayer1BuildRow
; WHAT IT DOES: Builds layer 1's row of tiles that comes into view when it scrolls up or down.
; HOW: The sign of the layer's speed says which edge: the row 7 above the view's tile or 8 below it.
; WAITS: no.
; Entry: nothing. Exit: 0.
    %at($C02154, $C02154)
MapLayer1BuildRow:
    rep #$21
    lda.b scroll_speed_1_y
    adc.w pan_speed_1_y
    bmi MapLayer1BuildTopRow

; @routine C0:215D MapLayer1BuildBottomRow
; WHAT IT DOES: Builds layer 1's row of tiles below the view.
; HOW: Line 8 below the view's tile. The first drawing of a map uses it too, line after line.
; WAITS: no.
; Entry: nothing. Exit: 0.
    %at($C0215D, $C0215D)
MapLayer1BuildBottomRow:
    tdc
    sep #$20
    lda.w camera_tile_y
    clc
    adc.b #$08
    bra MapLayer1BuildRowAt

; @routine C0:2168 MapLayer1BuildTopRow
; WHAT IT DOES: Builds layer 1's row of tiles above the view.
; HOW: Line 7 above the view's tile.
; WAITS: no.
; Entry: nothing. Exit: 0.
    %at($C02168, $C02168)
MapLayer1BuildTopRow:
    tdc
    sep #$20
    lda.w camera_tile_y
    sec
    sbc.b #$07

; @routine C0:2171 MapLayer1BuildRowAt
; WHAT IT DOES: Builds one row of layer 1, 16 tiles of a map line as two lines of 32 tilemap words.
; HOW: The line wraps at the map's height and its place in the 16 line
; tilemap gives the address the vertical blank sends to, kept at $91. The
; tiles go to $7F:D9C0 and $7F:DA00 at the column they have in the tilemap,
; which wraps too. A tile's four words are in four tables 512 bytes apart
; from $7F:C000. The original has the loop twice, for tiles below and above $80.
; WAITS: no.
; Entry: a the map line, high byte 0. Exit: 0.
    %at($C02171, $C02171)
MapLayer1BuildRowAt:
    and.b layer1_mask_y
    clc
    adc.b #$00
    sta.b field_scratch_pointer+1
    and.b #$0F
    rep #$20
    xba
    lsr a
    lsr a
    clc
    adc.w layer_tilemap_vram
    sta.b layer1_row_vram
    tdc
    sep #$20
    lda.w camera_tile_x
    sec
    sbc.b #$07
    and.b layer1_mask_x
    sta.b field_scratch_pointer
    lda.b field_scratch_pointer
    and.b #$0F
    asl a
    asl a
    tay
    sep #$10
    lda.b #$10
    sta.b field_scratch_1+1
    lda.b #$7F
    pha
    plb
.L1:
    lda.b (field_scratch_pointer)
    bmi .L2
    asl a
    tax
    rep #$20
    lda.w layer1_tile_words,x
    sta.w layer1_tilemap_buffer,y
    lda.w layer1_tile_words+512,x
    sta.w layer1_tilemap_buffer+2,y
    lda.w layer1_tile_words+1024,x
    sta.w layer1_tilemap_buffer+64,y
    lda.w layer1_tile_words+1536,x
    sta.w layer1_tilemap_buffer+66,y
    tdc
    sep #$21
    tya
    adc.b #$03
    and.b #$BF
    tay
    lda.b field_scratch_pointer
    inc a
    and.b layer1_mask_x
    sta.b field_scratch_pointer
    dec.b field_scratch_1+1
    bne .L1
    bra .L3
.L2:
    asl a
    tax
    rep #$20
    lda.w layer1_tile_words+256,x
    sta.w layer1_tilemap_buffer,y
    lda.w layer1_tile_words+768,x
    sta.w layer1_tilemap_buffer+2,y
    lda.w layer1_tile_words+1280,x
    sta.w layer1_tilemap_buffer+64,y
    lda.w layer1_tile_words+1792,x
    sta.w layer1_tilemap_buffer+66,y
    tdc
    sep #$21
    tya
    adc.b #$03
    and.b #$BF
    tay
    lda.b field_scratch_pointer
    inc a
    and.b layer1_mask_x
    sta.b field_scratch_pointer
    dec.b field_scratch_1+1
    bne .L1
.L3:
    lda.b #$00
    pha
    plb
    rep #$10
    rts

; @routine C0:2210 MapLayer1BuildColumn
; WHAT IT DOES: Builds layer 1's column of tiles that comes into view when it scrolls left or right.
; HOW: The column 7 before the view's tile or 8 after it, by the sign of the
; speed. Its left halves go to $7F:D840 and its right halves to $7F:D880, and
; the addresses to send them to are left at $93 and $95.
; WAITS: no.
; Entry: nothing. Exit: the high byte of the tilemap's address.
    %at($C02210, $C02210)
MapLayer1BuildColumn:
    rep #$21
    lda.b scroll_speed_1_x
    adc.w pan_speed_1_x
    bmi .L1
    tdc
    sep #$20
    lda.w camera_tile_x
    clc
    adc.b #$08
    bra .L2
.L1:
    tdc
    sep #$20
    lda.w camera_tile_x
    sec
    sbc.b #$07
.L2:
    and.b layer1_mask_x
    sta.b field_scratch_pointer
    lda.w camera_tile_y
    sec
    sbc.b #$07
    and.b layer1_mask_y
    clc
    adc.b #$00
    sta.b field_scratch_pointer+1
    and.b #$0F
    asl a
    asl a
    tay
    ldx.b field_scratch_pointer
    stx.b field_scratch_pointer_2
    sep #$10
    lda.b #$10
    sta.b field_scratch_1+1
    lda.b #$7F
    pha
    plb
.L3:
    lda.b (field_scratch_pointer)
    bmi .L4
    asl a
    tax
    rep #$20
    lda.w layer1_tile_words,x
    sta.w layer1_column_buffer,y
    lda.w layer1_tile_words+1024,x
    sta.w layer1_column_buffer+2,y
    lda.w layer1_tile_words+512,x
    sta.w layer1_column_buffer+64,y
    lda.w layer1_tile_words+1536,x
    sta.w layer1_column_buffer+66,y
    tdc
    sep #$21
    tya
    adc.b #$03
    and.b #$3F
    tay
    lda.b field_scratch_pointer+1
    inc a
    and.b layer1_mask_y
    sta.b field_scratch_pointer+1
    dec.b field_scratch_1+1
    bne .L3
    bra .L5
.L4:
    asl a
    tax
    rep #$20
    lda.w layer1_tile_words+256,x
    sta.w layer1_column_buffer,y
    lda.w layer1_tile_words+1280,x
    sta.w layer1_column_buffer+2,y
    lda.w layer1_tile_words+768,x
    sta.w layer1_column_buffer+64,y
    lda.w layer1_tile_words+1792,x
    sta.w layer1_column_buffer+66,y
    tdc
    sep #$21
    tya
    adc.b #$03
    and.b #$3F
    tay
    lda.b field_scratch_pointer+1
    inc a
    and.b layer1_mask_y
    sta.b field_scratch_pointer+1
    dec.b field_scratch_1+1
    bne .L3
.L5:
    rep #$10
    lda.b #$00
    pha
    plb
    lda.b field_scratch_pointer_2
    and.b #$0F
    asl a
    sta.b layer1_column_vram
    inc a
    sta.b layer1_column_vram+2
    lda.w layer1_tilemap_place
    sta.b layer1_column_vram+1
    sta.b layer1_column_vram+3
    rts

; @routine C0:22CF MapLayer2BuildRow
; WHAT IT DOES: Builds layer 2's row of tiles that comes into view when it scrolls up or down.
; HOW: As for layer 1, by the sign of the layer's speed.
; WAITS: no.
; Entry: nothing. Exit: 0.
    %at($C022CF, $C022CF)
MapLayer2BuildRow:
    rep #$21
    lda.b scroll_speed_2_y
    adc.w pan_speed_2_y
    bmi MapLayer2BuildTopRow

; @routine C0:22D8 MapLayer2BuildBottomRow
; WHAT IT DOES: Builds layer 2's row of tiles below the view.
; HOW: Line 8 below the view's tile. The first drawing of a map uses it too, line after line.
; WAITS: no.
; Entry: nothing. Exit: 0.
    %at($C022D8, $C022D8)
MapLayer2BuildBottomRow:
    tdc
    sep #$20
    lda.w layer2_tile_y
    clc
    adc.b #$08
    bra MapLayer2BuildRowAt

; @routine C0:22E3 MapLayer2BuildTopRow
; WHAT IT DOES: Builds layer 2's row of tiles above the view.
; HOW: Line 7 above the view's tile.
; WAITS: no.
; Entry: nothing. Exit: 0.
    %at($C022E3, $C022E3)
MapLayer2BuildTopRow:
    tdc
    sep #$20
    lda.w layer2_tile_y
    sec
    sbc.b #$07

; @routine C0:22EC MapLayer2BuildRowAt
; WHAT IT DOES: Builds one row of layer 2, 16 tiles of a map line as two lines of 32 tilemap words.
; HOW: As for layer 1, with the layout at $7F:4000, the tiles' words from
; $7F:C800, the row at $7F:E1C0 and its address in video memory at $97.
; WAITS: no.
; Entry: a the map line, high byte 0. Exit: 0.
    %at($C022EC, $C022EC)
MapLayer2BuildRowAt:
    and.b layer2_mask_y
    clc
    adc.b #$40
    sta.b field_scratch_pointer+1
    and.b #$0F
    rep #$20
    xba
    lsr a
    lsr a
    clc
    adc.w layer_tilemap_vram+2
    sta.b layer2_row_vram
    tdc
    sep #$20
    lda.w layer2_tile_x
    sec
    sbc.b #$07
    and.b layer2_mask_x
    sta.b field_scratch_pointer
    lda.b field_scratch_pointer
    and.b #$0F
    asl a
    asl a
    tay
    sep #$10
    lda.b #$10
    sta.b field_scratch_1+1
    lda.b #$7F
    pha
    plb
.L1:
    lda.b (field_scratch_pointer)
    bmi .L2
    asl a
    tax
    rep #$20
    lda.w layer2_tile_words,x
    sta.w layer2_tilemap_buffer,y
    lda.w layer2_tile_words+512,x
    sta.w layer2_tilemap_buffer+2,y
    lda.w layer2_tile_words+1024,x
    sta.w layer2_tilemap_buffer+64,y
    lda.w layer2_tile_words+1536,x
    sta.w layer2_tilemap_buffer+66,y
    tdc
    sep #$21
    tya
    adc.b #$03
    and.b #$BF
    tay
    lda.b field_scratch_pointer
    inc a
    and.b layer2_mask_x
    sta.b field_scratch_pointer
    dec.b field_scratch_1+1
    bne .L1
    bra .L3
.L2:
    asl a
    tax
    rep #$20
    lda.w layer2_tile_words+256,x
    sta.w layer2_tilemap_buffer,y
    lda.w layer2_tile_words+768,x
    sta.w layer2_tilemap_buffer+2,y
    lda.w layer2_tile_words+1280,x
    sta.w layer2_tilemap_buffer+64,y
    lda.w layer2_tile_words+1792,x
    sta.w layer2_tilemap_buffer+66,y
    tdc
    sep #$21
    tya
    adc.b #$03
    and.b #$BF
    tay
    lda.b field_scratch_pointer
    inc a
    and.b layer2_mask_x
    sta.b field_scratch_pointer
    dec.b field_scratch_1+1
    bne .L1
.L3:
    lda.b #$00
    pha
    plb
    rep #$10
    rts

; @routine C0:238B MapLayer2BuildColumn
; WHAT IT DOES: Builds layer 2's column of tiles that comes into view when it scrolls left or right.
; HOW: As for layer 1. The halves go to $7F:D8C0 and $7F:D900, their addresses to $99 and $9B.
; WAITS: no.
; Entry: nothing. Exit: the high byte of the tilemap's address.
    %at($C0238B, $C0238B)
MapLayer2BuildColumn:
    rep #$21
    lda.b scroll_speed_2_x
    adc.w pan_speed_2_x
    bmi .L1
    tdc
    sep #$20
    lda.w layer2_tile_x
    clc
    adc.b #$08
    bra .L2
.L1:
    tdc
    sep #$20
    lda.w layer2_tile_x
    sec
    sbc.b #$07
.L2:
    and.b layer2_mask_x
    sta.b field_scratch_pointer
    lda.w layer2_tile_y
    sec
    sbc.b #$07
    and.b layer2_mask_y
    clc
    adc.b #$40
    sta.b field_scratch_pointer+1
    and.b #$0F
    asl a
    asl a
    tay
    ldx.b field_scratch_pointer
    stx.b field_scratch_pointer_2
    sep #$10
    lda.b #$10
    sta.b field_scratch_1+1
    lda.b #$7F
    pha
    plb
.L3:
    lda.b (field_scratch_pointer)
    bmi .L4
    asl a
    tax
    rep #$20
    lda.w layer2_tile_words,x
    sta.w layer2_column_buffer,y
    lda.w layer2_tile_words+1024,x
    sta.w layer2_column_buffer+2,y
    lda.w layer2_tile_words+512,x
    sta.w layer2_column_buffer+64,y
    lda.w layer2_tile_words+1536,x
    sta.w layer2_column_buffer+66,y
    tdc
    sep #$21
    tya
    adc.b #$03
    and.b #$3F
    tay
    lda.b field_scratch_pointer+1
    inc a
    and.b layer2_mask_y
    ora.b #$40
    sta.b field_scratch_pointer+1
    dec.b field_scratch_1+1
    bne .L3
    bra .L5
.L4:
    asl a
    tax
    rep #$20
    lda.w layer2_tile_words+256,x
    sta.w layer2_column_buffer,y
    lda.w layer2_tile_words+1280,x
    sta.w layer2_column_buffer+2,y
    lda.w layer2_tile_words+768,x
    sta.w layer2_column_buffer+64,y
    lda.w layer2_tile_words+1792,x
    sta.w layer2_column_buffer+66,y
    tdc
    sep #$21
    tya
    adc.b #$03
    and.b #$3F
    tay
    lda.b field_scratch_pointer+1
    inc a
    and.b layer2_mask_y
    ora.b #$40
    sta.b field_scratch_pointer+1
    dec.b field_scratch_1+1
    bne .L3
.L5:
    rep #$10
    lda.b #$00
    pha
    plb
    lda.b field_scratch_pointer_2
    and.b #$0F
    asl a
    sta.b layer2_column_vram
    inc a
    sta.b layer2_column_vram+2
    lda.w layer2_tilemap_place
    sta.b layer2_column_vram+1
    sta.b layer2_column_vram+3
    rts
