; Drawing whole layers: at a map's start, and when an event changes the tiles.

; @routine C0:185C MapDrawAllLayers
; WHAT IT DOES: Draws the three layers into video memory when a map starts.
; HOW: Moves the camera's row 15 up and lets the routines that draw one new
; row for each layer, and those that send it, run for 16 rows, then puts the
; camera's rows back.
; WAITS: no.
; Entry: the screen is off. Exit: nothing.
    %at($C0185C, $C0185C)
MapDrawAllLayers:
    lda.w camera_tile_y
    sec
    sbc.b #$0F
    sta.w camera_tile_y
    lda.w layer2_tile_y
    sec
    sbc.b #$0F
    sta.w layer2_tile_y
    lda.w layer3_tile_y
    sec
    sbc.b #$0F
    sta.w layer3_tile_y
    lda.b #$10
.L1:
    pha
    jsr.w MapLayer1BuildBottomRow
    jsr.w MapLayer1SendRow
    jsr.w MapLayer2BuildBottomRow
    jsr.w MapLayer2SendRow
    jsr.w MapLayer3BuildBottomRow
    jsr.w MapLayer3SendRow
    inc.w camera_tile_y
    inc.w layer2_tile_y
    inc.w layer3_tile_y
    pla
    dec a
    bne .L1
    dec.w camera_tile_y
    dec.w layer2_tile_y
    dec.w layer3_tile_y
    rts

; @routine C0:1CF3 MapSendLayer1Upper
; WHAT IT DOES: Sends the upper half of the redrawn layer 1 to video memory.
; HOW: 1024 bytes by DMA from $7F:D9C0 to the page at $91.
; WAITS: no.
; Entry: in the vertical blank. Exit: nothing.
    %at($C01CF3, $C01CF3)
MapSendLayer1Upper:
    stz.w MDMAEN
    lda.b #$80
    sta.w VMAIN
    ldx.b layer1_row_vram
    stx.w VMADDL
    lda.b #$41
    sta.w DMAP0
    lda.b #$18
    sta.w BBAD0
    ldx.w #$D9C0
    stx.w A1T0L
    lda.b #$7F
    sta.w A1B0
    sta.w DASB0
    ldx.w #$0400
    stx.w DAS0L
    lda.b #$01
    sta.w MDMAEN
    rts

; @routine C0:1D24 MapSendLayer1Lower
; WHAT IT DOES: Sends the lower half of the redrawn layer 1 to video memory.
; HOW: 1024 bytes by DMA from $7F:DDC0 to 512 words into the page at $91.
; WAITS: no.
; Entry: in the vertical blank. Exit: 1.
    %at($C01D24, $C01D24)
MapSendLayer1Lower:
    stz.w MDMAEN
    lda.b #$80
    sta.w VMAIN
    rep #$20
    lda.w layer1_row_vram
    clc
    adc.w #$0200
    sta.w VMADDL
    tdc
    sep #$20
    lda.b #$41
    sta.w DMAP0
    lda.b #$18
    sta.w BBAD0
    ldx.w #$DDC0
    stx.w A1T0L
    lda.b #$7F
    sta.w A1B0
    sta.w DASB0
    ldx.w #$0400
    stx.w DAS0L
    lda.b #$01
    sta.w MDMAEN
    rts

; @routine C0:1D5F MapSendLayer2Upper
; WHAT IT DOES: Sends the upper half of the redrawn layer 2 to video memory.
; HOW: 1024 bytes by DMA from $7F:E1C0 to the page at $97.
; WAITS: no.
; Entry: in the vertical blank. Exit: nothing.
    %at($C01D5F, $C01D5F)
MapSendLayer2Upper:
    stz.w MDMAEN
    lda.b #$80
    sta.w VMAIN
    ldx.b layer2_row_vram
    stx.w VMADDL
    lda.b #$41
    sta.w DMAP0
    lda.b #$18
    sta.w BBAD0
    ldx.w #$E1C0
    stx.w A1T0L
    lda.b #$7F
    sta.w A1B0
    sta.w DASB0
    ldx.w #$0400
    stx.w DAS0L
    lda.b #$01
    sta.w MDMAEN
    rts

; @routine C0:1D90 MapSendLayer2Lower
; WHAT IT DOES: Sends the lower half of the redrawn layer 2 to video memory.
; HOW: 1024 bytes by DMA from $7F:E5C0 to 512 words into the page at $97.
; WAITS: no.
; Entry: in the vertical blank. Exit: 1.
    %at($C01D90, $C01D90)
MapSendLayer2Lower:
    stz.w MDMAEN
    lda.b #$80
    sta.w VMAIN
    rep #$20
    lda.w layer2_row_vram
    clc
    adc.w #$0200
    sta.w VMADDL
    tdc
    sep #$20
    lda.b #$41
    sta.w DMAP0
    lda.b #$18
    sta.w BBAD0
    ldx.w #$E5C0
    stx.w A1T0L
    lda.b #$7F
    sta.w A1B0
    sta.w DASB0
    ldx.w #$0400
    stx.w DAS0L
    lda.b #$01
    sta.w MDMAEN
    rts

; @routine C0:1DCB MapSendLayer3Upper
; WHAT IT DOES: Sends the upper half of the redrawn layer 3 to video memory.
; HOW: 1024 bytes by DMA from $7F:E9C0 to the page at $9D.
; WAITS: no.
; Entry: in the vertical blank. Exit: nothing.
    %at($C01DCB, $C01DCB)
MapSendLayer3Upper:
    stz.w MDMAEN
    lda.b #$80
    sta.w VMAIN
    ldx.b layer3_row_vram
    stx.w VMADDL
    lda.b #$41
    sta.w DMAP0
    lda.b #$18
    sta.w BBAD0
    ldx.w #$E9C0
    stx.w A1T0L
    lda.b #$7F
    sta.w A1B0
    sta.w DASB0
    ldx.w #$0400
    stx.w DAS0L
    lda.b #$01
    sta.w MDMAEN
    rts

; @routine C0:1DFC MapSendLayer3Lower
; WHAT IT DOES: Sends the lower half of the redrawn layer 3 to video memory.
; HOW: 1024 bytes by DMA from $7F:EDC0 to 512 words into the page at $9D.
; WAITS: no.
; Entry: in the vertical blank. Exit: 1.
    %at($C01DFC, $C01DFC)
MapSendLayer3Lower:
    stz.w MDMAEN
    lda.b #$80
    sta.w VMAIN
    rep #$20
    lda.w layer3_row_vram
    clc
    adc.w #$0200
    sta.w VMADDL
    tdc
    sep #$20
    lda.b #$41
    sta.w DMAP0
    lda.b #$18
    sta.w BBAD0
    ldx.w #$EDC0
    stx.w A1T0L
    lda.b #$7F
    sta.w A1B0
    sta.w DASB0
    ldx.w #$0400
    stx.w DAS0L
    lda.b #$01
    sta.w MDMAEN
    rts

; @routine C0:1E37 MapSendRedrawnLayers
; WHAT IT DOES: Sends one half of one redrawn layer in each vertical blank, and
; shows the new pages once every layer is done.
; HOW: The first layer whose stage is 2 or 1 is served; after its lower half its
; bit is set at $5A. When no layer has anything left to do, the layers with a
; bit are switched to their other page all at once and $5A is cleared.
; WAITS: no.
; Entry: in the vertical blank; the high half of a is kept unless a lower half
; was sent, when it is zero. Exit: the stages still open or'ed together, or what
; the switching left.
    %at($C01E37, $C01E37)
MapSendRedrawnLayers:
    lda.w layer1_redraw_stage
    beq .L2
    cmp.b #$03
    bcs .L2
    dec a
    bne .L1
    jsr.w MapSendLayer1Lower
    lda.b redrawn_layers
    ora.b #$01
    sta.b redrawn_layers
    stz.w layer1_redraw_stage
    bra .L6
.L1:
    jsr.w MapSendLayer1Upper
    dec.w layer1_redraw_stage
    bra .L6
.L2:
    lda.w layer2_redraw_stage
    beq .L4
    cmp.b #$03
    bcs .L4
    dec a
    bne .L3
    jsr.w MapSendLayer2Lower
    lda.b redrawn_layers
    ora.b #$02
    sta.b redrawn_layers
    stz.w layer2_redraw_stage
    bra .L6
.L3:
    jsr.w MapSendLayer2Upper
    dec.w layer2_redraw_stage
    bra .L6
.L4:
    lda.w layer3_redraw_stage
    beq .L6
    cmp.b #$03
    bcs .L6
    dec a
    bne .L5
    jsr.w MapSendLayer3Lower
    lda.b redrawn_layers
    ora.b #$04
    sta.b redrawn_layers
    stz.w layer3_redraw_stage
    bra .L6
.L5:
    jsr.w MapSendLayer3Upper
    dec.w layer3_redraw_stage
.L6:
    lda.w layer1_redraw_stage
    ora.w layer2_redraw_stage
    ora.w layer3_redraw_stage
    bne .L10
    lda.b redrawn_layers
    and.b #$01
    beq .L7
    jsr.w FieldLayer1FlipPage
.L7:
    lda.b redrawn_layers
    and.b #$02
    beq .L8
    jsr.w FieldLayer2FlipPage
.L8:
    lda.b redrawn_layers
    and.b #$04
    beq .L9
    jsr.w FieldLayer3FlipPage
.L9:
    stz.b redrawn_layers
.L10:
    rts

; @routine C0:1EC4 MapPutTileBlock
; WHAT IT DOES: Writes a rectangle of tiles into one of the map's layers.
; HOW: The data at the pointer $8C is a width, a height and the tiles row by row.
; Layers are 256 bytes to a row in bank $7F, each 64 rows after the one before,
; so a place is y in the high byte and x in the low. x wraps inside its row.
; A width or height of zero would count as 65536 or 256.
; WAITS: no.
; Entry: x at $8F, y at $90, the layer's first row ($00, $40 or $80) at $2B.
; Exit: a zero, y the offset past the data; $2A has the place without the
; layer, $26 the width, $28 the height.
    %at($C01EC4, $C01EC4)
MapPutTileBlock:
    lda.b #$7F
    sta.b field_scratch_pointer_2+2
    lda.b tile_block_x
    sta.b field_scratch_pointer
    lda.b tile_block_y
    clc
    adc.b field_scratch_pointer+1
    sta.b field_scratch_pointer+1
    sta.b field_scratch_pointer_2+1
    ldy.b zero_word
    lda.b [tile_block_data],y
    sta.b field_scratch_7
    stz.b field_scratch_7+1
    iny
    lda.b [tile_block_data],y
    sta.b field_scratch_8
    sta.b field_scratch_8+1
    iny
.L1:
    ldx.b field_scratch_7
    lda.b field_scratch_pointer
    sta.b field_scratch_pointer_2
.L2:
    lda.b [tile_block_data],y
    sta.b [field_scratch_pointer_2]
    iny
    inc.b field_scratch_pointer_2
    dex
    bne .L2
    inc.b field_scratch_pointer_2+1
    dec.b field_scratch_8+1
    bne .L1
    rep #$20
    lda.b field_scratch_pointer
    and.w #$3FFF
    sta.b field_scratch_pointer
    tdc
    sep #$20
    rts

; @routine C0:1F08 MapBuildLayer1Half
; WHAT IT DOES: Builds half a screen of layer 1 again after its tiles were changed.
; HOW: Stage 4 does the 8 rows from 7 above the middle, any other the 8 below
; them. The words go to $7F:D9C0 at the place the scrolling expects them, and
; $91 is pointed at the page that is not on show. The stage goes down by one.
; WAITS: no.
; Entry: the high half of a is kept if there is nothing to do. Exit: the stage
; if there was nothing to build, zero otherwise.
    %at($C01F08, $C01F08)
MapBuildLayer1Half:
    lda.w layer1_redraw_stage
    cmp.b #$05
    beq .L1
    cmp.b #$03
    bcs .L2
.L1:
    rts
.L2:
    cmp.b #$04
    bne .L3
    lda.w camera_tile_y
    sec
    sbc.b #$07
    bra .L4
.L3:
    lda.w camera_tile_y
    inc a
.L4:
    and.b layer1_mask_y
    sta.b field_scratch_pointer+1
    lda.w camera_tile_x
    sec
    sbc.b #$07
    and.b layer1_mask_x
    sta.b field_scratch_pointer
    sta.b field_scratch_4
    lda.w layer1_tilemap_place
    eor.b #$04
    sta.b layer1_row_vram+1
    stz.b layer1_row_vram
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
    lda.b #$7F
    pha
    plb
.L5:
    lda.b #$10
    sta.b field_scratch_1+1
    ldy.b field_scratch_3
    lda.b field_scratch_4
    sta.b field_scratch_pointer
.L6:
    lda.b (field_scratch_pointer)
    rep #$20
    asl a
    tax
    lda.w layer1_tile_words,x
    sta.w layer1_tilemap_buffer,y
    lda.w layer1_tile_words+512,x
    sta.w layer1_tilemap_buffer+2,y
    lda.w layer1_tile_words+1024,x
    sta.w layer1_tilemap_buffer+64,y
    lda.w layer1_tile_words+1536,x
    sta.w layer1_tilemap_buffer+66,y
    tya
    clc
    adc.w #$0004
    and.w #$FFBF
    tay
    tdc
    sep #$20
    lda.b field_scratch_pointer
    inc a
    and.b layer1_mask_x
    sta.b field_scratch_pointer
    dec.b field_scratch_1+1
    bne .L6
    lda.b field_scratch_pointer+1
    inc a
    and.b layer1_mask_y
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
    lda.b #$00
    pha
    plb
    dec.w layer1_redraw_stage
    rts

; @routine C0:1FC2 MapBuildLayer2Half
; WHAT IT DOES: Builds half a screen of layer 2 again after its tiles were changed.
; HOW: As MapBuildLayer1Half, from the layer at $7F:4000 to $7F:E1C0 and the
; page at $97.
; WAITS: no.
; Entry: the high half of a is kept if there is nothing to do. Exit: the stage
; if there was nothing to build, zero otherwise.
    %at($C01FC2, $C01FC2)
MapBuildLayer2Half:
    lda.w layer2_redraw_stage
    cmp.b #$05
    beq .L1
    cmp.b #$03
    bcs .L2
.L1:
    rts
.L2:
    cmp.b #$04
    bne .L3
    lda.w layer2_tile_y
    sec
    sbc.b #$07
    bra .L4
.L3:
    lda.w layer2_tile_y
    inc a
.L4:
    and.b layer2_mask_y
    clc
    adc.b #$40
    sta.b field_scratch_pointer+1
    lda.w layer2_tile_x
    sec
    sbc.b #$07
    and.b layer2_mask_x
    sta.b field_scratch_pointer
    sta.b field_scratch_4
    lda.w layer2_tilemap_place
    eor.b #$04
    sta.b layer2_row_vram+1
    stz.b layer2_row_vram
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
    lda.b #$7F
    pha
    plb
.L5:
    lda.b #$10
    sta.b field_scratch_1+1
    ldy.b field_scratch_3
    lda.b field_scratch_4
    sta.b field_scratch_pointer
.L6:
    lda.b (field_scratch_pointer)
    rep #$20
    asl a
    tax
    lda.w layer2_tile_words,x
    sta.w layer2_tilemap_buffer,y
    lda.w layer2_tile_words+512,x
    sta.w layer2_tilemap_buffer+2,y
    lda.w layer2_tile_words+1024,x
    sta.w layer2_tilemap_buffer+64,y
    lda.w layer2_tile_words+1536,x
    sta.w layer2_tilemap_buffer+66,y
    tya
    clc
    adc.w #$0004
    and.w #$FFBF
    tay
    tdc
    sep #$20
    lda.b field_scratch_pointer
    inc a
    and.b layer2_mask_x
    sta.b field_scratch_pointer
    dec.b field_scratch_1+1
    bne .L6
    lda.b field_scratch_pointer+1
    inc a
    and.b layer2_mask_y
    ora.b #$40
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
    lda.b #$00
    pha
    plb
    dec.w layer2_redraw_stage
    rts
