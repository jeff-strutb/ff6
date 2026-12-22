; New columns, rows and half screens of tiles for the map's layer 3, built in work RAM.

; @routine C0:2081 MapLayer3BuildHalfScreen
; WHAT IT DOES: Builds half of the screen for layer 3 when its layout was
; changed: the upper 8 lines of tiles in one frame, the lower 8 in the next.
; HOW: The counter at $055C says what is to be done: 4 the upper half, 3 the
; lower half. 5 waits, and what is below 3 belongs to the sending. The lines
; go into a whole tilemap at $7F:E9C0, each where it stands in the 16 line
; tilemap, and are to be sent to the tilemap that is not on show, which is
; the one $0400 words from the other. The counter then goes down by one.
; WAITS: no.
; Entry: the high byte of a is handed back when nothing is done. Exit: the
; counter if nothing was done, else 0.
    %at($C02081, $C02081)
MapLayer3BuildHalfScreen:
    lda.w layer3_redraw_stage
    cmp.b #$05
    beq .L1
    cmp.b #$03
    bcs .L2
.L1:
    rts
.L2:
    cmp.b #$04
    bne .L3
    lda.w layer3_tile_y
    sec
    sbc.b #$07
    bra .L4
.L3:
    lda.w layer3_tile_y
    inc a
.L4:
    and.b layer3_mask_y
    clc
    sta.b field_scratch_pointer+1
    lda.w layer3_tile_x
    sec
    sbc.b #$07
    and.b layer3_mask_x
    sta.b field_scratch_pointer
    sta.b field_scratch_6
    lda.w layer3_tilemap_place
    eor.b #$04
    sta.b layer3_row_vram+1
    stz.b layer3_row_vram
    tdc
    sep #$20
    lda.b field_scratch_pointer
    and.b #$0F
    asl a
    asl a
    sta.b field_scratch_3
    stz.b field_scratch_3+1
    lda.b field_scratch_pointer+1
    and.b #$0F
    xba
    rep #$20
    lsr a
    ora.b field_scratch_3
    sta.b field_scratch_3
    tdc
    sep #$20
    lda.b #$08
    sta.b field_scratch_8
.L5:
    lda.b #$10
    sta.b field_scratch_1+1
    ldy.b field_scratch_3
    lda.b field_scratch_6
    sta.b field_scratch_pointer
    jsr.w MapLayer3BuildLine
    lda.b field_scratch_pointer+1
    inc a
    and.b layer3_mask_y
    sta.b field_scratch_pointer+1
    rep #$21
    lda.b field_scratch_3
    adc.w #$0080
    and.w #$07FF
    sta.b field_scratch_3
    tdc
    sep #$20
    dec.b field_scratch_8
    bne .L5
    dec.w layer3_redraw_stage
    rts

; @routine C0:244E MapLayer3BuildRow
; WHAT IT DOES: Builds layer 3's row of tiles that comes into view when it scrolls up or down.
; HOW: The sign of the layer's speed says which edge: the row 7 above the view's tile or 8 below it.
; WAITS: no.
; Entry: nothing. Exit: 0.
    %at($C0244E, $C0244E)
MapLayer3BuildRow:
    rep #$21
    lda.b scroll_speed_3_y
    adc.w pan_speed_3_y
    bmi MapLayer3BuildTopRow

; @routine C0:2457 MapLayer3BuildBottomRow
; WHAT IT DOES: Builds layer 3's row of tiles below the view.
; HOW: Line 8 below the view's tile. The first drawing of a map uses it too, line after line.
; WAITS: no.
; Entry: nothing. Exit: 0.
    %at($C02457, $C02457)
MapLayer3BuildBottomRow:
    tdc
    sep #$20
    lda.w layer3_tile_y
    clc
    adc.b #$08
    and.b layer3_mask_y
    sta.b field_scratch_pointer+1
    bra MapLayer3BuildRowAt

; @routine C0:2466 MapLayer3BuildTopRow
; WHAT IT DOES: Builds layer 3's row of tiles above the view.
; HOW: Line 7 above the view's tile.
; WAITS: no.
; Entry: nothing. Exit: 0.
    %at($C02466, $C02466)
MapLayer3BuildTopRow:
    tdc
    sep #$20
    lda.w layer3_tile_y
    sec
    sbc.b #$07
    and.b layer3_mask_y
    sta.b field_scratch_pointer+1

; @routine C0:2473 MapLayer3BuildRowAt
; WHAT IT DOES: Builds one row of layer 3 and the address it is to be sent to.
; HOW: The line at $2B, its place in the 16 line tilemap, gives the address
; at $9D; the column 7 before the view's tile is where the row starts.
; WAITS: no.
; Entry: the map line at $2B; a's high byte, always 0, would go into the address. Exit: 0.
    %at($C02473, $C02473)
MapLayer3BuildRowAt:
    lda.w layer3_tile_x
    sec
    sbc.b #$07
    and.b layer3_mask_x
    sta.b field_scratch_pointer
    lda.b field_scratch_pointer+1
    and.b #$0F
    rep #$20
    xba
    lsr a
    lsr a
    clc
    adc.w layer_tilemap_vram+4
    sta.b layer3_row_vram
    tdc
    sep #$20
    lda.b field_scratch_pointer
    and.b #$0F
    asl a
    asl a
    tay
    jsr.w MapLayer3BuildLine
    rts

; @routine C0:249A MapLayer3BuildLine
; WHAT IT DOES: Builds 16 tiles of a layer 3 map line as two lines of 32 tilemap words.
; HOW: From the layout place at $2A on, wrapping at the map's width, into the
; tilemap at $7F:E9C0, wrapping at the tilemap's line. A tile's palette is in
; the table at $7F:D000. The original writes the four mirrorings out one by one.
; WAITS: no.
; Entry: y the first tile's place in the tilemap buffer, $2A the place in the layout. Exit: 0.
    %at($C0249A, $C0249A)
MapLayer3BuildLine:
    lda.w map_battle_background
    and.b #$80
    lsr a
    lsr a
    sta.b layer3_priority_bit
    stz.b layer3_priority_bit+1
    ldx.b field_scratch_pointer
    stx.b field_scratch_pointer_2
    lda.b #$10
    sta.b field_scratch_1+1
    lda.b #$7F
    pha
    plb
.L1:
    ldx.b field_scratch_pointer
    lda.w layer3_layout,x
    rep #$20
    sta.b field_scratch_4
    and.w #$003F
    tax
    lda.b field_scratch_4
    and.w #$00C0
    ora.b layer3_priority_bit
    sta.b field_scratch_4
    lda.w layer3_tile_palettes,x
    and.w #$001C
    ora.b field_scratch_4
    xba
    sta.b field_scratch_5
    and.w #$C000
    cmp.w #$4000
    beq .L2
    cmp.w #$8000
    beq .L3
    cmp.w #$C000
    beq .L4
    txa
    asl a
    asl a
    ora.b field_scratch_5
    sta.w layer3_tilemap_buffer,y
    inc a
    sta.w layer3_tilemap_buffer+2,y
    inc a
    sta.w layer3_tilemap_buffer+64,y
    inc a
    sta.w layer3_tilemap_buffer+66,y
    bra .L5
.L2:
    txa
    asl a
    asl a
    ora.b field_scratch_5
    sta.w layer3_tilemap_buffer+2,y
    inc a
    sta.w layer3_tilemap_buffer,y
    inc a
    sta.w layer3_tilemap_buffer+66,y
    inc a
    sta.w layer3_tilemap_buffer+64,y
    bra .L5
.L3:
    txa
    asl a
    asl a
    ora.b field_scratch_5
    sta.w layer3_tilemap_buffer+64,y
    inc a
    sta.w layer3_tilemap_buffer+66,y
    inc a
    sta.w layer3_tilemap_buffer,y
    inc a
    sta.w layer3_tilemap_buffer+2,y
    bra .L5
.L4:
    txa
    asl a
    asl a
    ora.b field_scratch_5
    sta.w layer3_tilemap_buffer+66,y
    inc a
    sta.w layer3_tilemap_buffer+64,y
    inc a
    sta.w layer3_tilemap_buffer+2,y
    inc a
    sta.w layer3_tilemap_buffer,y
.L5:
    tya
    inc a
    inc a
    inc a
    inc a
    and.w #$FFBF
    tay
    tdc
    sep #$20
    lda.b field_scratch_pointer
    inc a
    and.b layer3_mask_x
    sta.b field_scratch_pointer
    dec.b field_scratch_1+1
    beq .L6
    jmp.w .L1
.L6:
    lda.b #$00
    pha
    plb
    rts

; @routine C0:2559 MapLayer3BuildColumn
; WHAT IT DOES: Builds layer 3's column of tiles that comes into view when it scrolls left or right.
; HOW: The column 7 before the view's tile or 8 after it, by the sign of the
; speed. Its left halves go to $7F:D940 and its right halves to $7F:D980, and
; the addresses to send them to are left at $9F and $A1.
; WAITS: no.
; Entry: nothing. Exit: the high byte of the tilemap's address.
    %at($C02559, $C02559)
MapLayer3BuildColumn:
    rep #$21
    lda.b scroll_speed_3_x
    adc.w pan_speed_3_x
    bmi .L1
    tdc
    sep #$20
    lda.w layer3_tile_x
    clc
    adc.b #$08
    and.b layer3_mask_x
    sta.b field_scratch_pointer
    bra .L2
.L1:
    tdc
    sep #$20
    lda.w layer3_tile_x
    sec
    sbc.b #$07
    and.b layer3_mask_x
    sta.b field_scratch_pointer
.L2:
    lda.w layer3_tile_y
    sec
    sbc.b #$07
    and.b layer3_mask_y
    sta.b field_scratch_pointer+1
    and.b #$0F
    asl a
    asl a
    tay
    lda.w map_battle_background
    and.b #$80
    lsr a
    lsr a
    sta.b layer3_priority_bit
    stz.b layer3_priority_bit+1
    ldx.b field_scratch_pointer
    stx.b field_scratch_pointer_2
    lda.b #$10
    sta.b field_scratch_1+1
    lda.b #$7F
    pha
    plb
.L3:
    ldx.b field_scratch_pointer
    lda.w layer3_layout,x
    rep #$20
    sta.b field_scratch_4
    and.w #$003F
    tax
    lda.b field_scratch_4
    and.w #$00C0
    ora.b layer3_priority_bit
    sta.b field_scratch_4
    lda.w layer3_tile_palettes,x
    and.w #$001C
    ora.b field_scratch_4
    xba
    sta.b field_scratch_5
    and.w #$C000
    cmp.w #$4000
    beq .L4
    cmp.w #$8000
    beq .L5
    cmp.w #$C000
    beq .L6
    txa
    asl a
    asl a
    ora.b field_scratch_5
    sta.w layer3_column_buffer,y
    inc a
    sta.w layer3_column_buffer+64,y
    inc a
    sta.w layer3_column_buffer+2,y
    inc a
    sta.w layer3_column_buffer+66,y
    bra .L7
.L4:
    txa
    asl a
    asl a
    ora.b field_scratch_5
    sta.w layer3_column_buffer+64,y
    inc a
    sta.w layer3_column_buffer,y
    inc a
    sta.w layer3_column_buffer+66,y
    inc a
    sta.w layer3_column_buffer+2,y
    bra .L7
.L5:
    txa
    asl a
    asl a
    ora.b field_scratch_5
    sta.w layer3_column_buffer+2,y
    inc a
    sta.w layer3_column_buffer+66,y
    inc a
    sta.w layer3_column_buffer,y
    inc a
    sta.w layer3_column_buffer+64,y
    bra .L7
.L6:
    txa
    asl a
    asl a
    ora.b field_scratch_5
    sta.w layer3_column_buffer+66,y
    inc a
    sta.w layer3_column_buffer+2,y
    inc a
    sta.w layer3_column_buffer+64,y
    inc a
    sta.w layer3_column_buffer,y
.L7:
    tdc
    sep #$20
    lda.b field_scratch_pointer+1
    inc a
    and.b layer3_mask_y
    sta.b field_scratch_pointer+1
    tya
    inc a
    inc a
    inc a
    inc a
    and.b #$3F
    tay
    dec.b field_scratch_1+1
    beq .L8
    jmp.w .L3
.L8:
    lda.b #$00
    pha
    plb
    lda.b field_scratch_pointer_2
    and.b #$0F
    asl a
    sta.b layer3_column_vram
    inc a
    sta.b layer3_column_vram+2
    lda.w layer3_tilemap_place
    sta.b layer3_column_vram+1
    sta.b layer3_column_vram+3
    rts
