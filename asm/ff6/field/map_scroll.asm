; Scrolling the map's three layers, and drawing the strips that come into view.

; @routine C0:2102 MapBuildNewStrips
; WHAT IT DOES: Builds in work RAM the columns and rows of tiles that the last
; step of scrolling asked for, so that the vertical blank can send them.
; HOW: A flag of 1 has its strip built and becomes 2. Layer 3 gets its row or
; else its column. Of layers 1 and 2 the columns come first, and when layer
; 2's column was built the rows are left for the next frame, which keeps the
; work, and the sending, of one frame short.
; WAITS: no.
; Entry: the high byte of a is handed on. Exit: what the last routine called
; handed back, or the last flag looked at.
    %at($C02102, $C02102)
MapBuildNewStrips:
    lda.w layer3_row_state
    cmp.b #$01
    bne .L1
    jsr.w MapLayer3BuildRow
    inc.w layer3_row_state
    bra .L2
.L1:
    lda.w layer3_column_state
    cmp.b #$01
    bne .L2
    jsr.w MapLayer3BuildColumn
    inc.w layer3_column_state
.L2:
    lda.w layer1_column_state
    cmp.b #$01
    bne .L3
    jsr.w MapLayer1BuildColumn
    inc.w layer1_column_state
.L3:
    lda.w layer2_column_state
    cmp.b #$01
    bne .L4
    jsr.w MapLayer2BuildColumn
    inc.w layer2_column_state
    rts
.L4:
    lda.w layer1_row_state
    cmp.b #$01
    bne .L5
    jsr.w MapLayer1BuildRow
    inc.w layer1_row_state
.L5:
    lda.w layer2_row_state
    cmp.b #$01
    bne .L6
    jsr.w MapLayer2BuildRow
    inc.w layer2_row_state
.L6:
    rts

; @routine C0:2BD0 MapScrollLayers
; WHAT IT DOES: Moves the map's three layers by one frame's scrolling and
; notes which of them need a new column or row of tiles.
; HOW: For each layer, across and then down, two speeds are added: the one at
; $73 and the layer's own at $0547. The sum goes onto a 32-bit place counted
; in 1/256 pixels. If its low 12 bits pass an end, a tile was crossed: the
; layer's tile number moves by one and the strip's flag becomes 1. Backwards
; the sum is made positive and taken away. The words at $00 and $02 stand
; for 0 and $FFFF, as everywhere in the field code.
; WAITS: no.
; Entry: nothing. Exit: 0.
    %at($C02BD0, $C02BD0)
MapScrollLayers:
    rep #$20
    sep #$10
    ldy.b #$01
    lda.b scroll_speed_1_x
    clc
    adc.w pan_speed_1_x
    sta.b field_scratch_3
    beq .L4
    bmi .L2
    lda.b layer_place
    and.w #$0FFF
    ora.w #$F000
    clc
    adc.b field_scratch_3
    bcc .L1
    sty.w layer1_column_state
    ldx.w camera_tile_x
    inx
    stx.w camera_tile_x
.L1:
    lda.b layer_place
    clc
    adc.b field_scratch_3
    sta.b layer_place
    lda.b layer1_scroll_x+1
    adc.b zero_word
    sta.b layer1_scroll_x+1
    bra .L4
.L2:
    eor.b all_ones_word
    inc a
    sta.b field_scratch_3
    lda.b layer_place
    and.w #$0FFF
    sec
    sbc.b field_scratch_3
    bcs .L3
    sty.w layer1_column_state
    ldx.w camera_tile_x
    dex
    stx.w camera_tile_x
.L3:
    lda.b layer_place
    sec
    sbc.b field_scratch_3
    sta.b layer_place
    lda.b layer1_scroll_x+1
    sbc.b zero_word
    sta.b layer1_scroll_x+1
.L4:
    lda.b scroll_speed_1_y
    clc
    adc.w pan_speed_1_y
    sta.b field_scratch_3
    bmi .L6
    lda.b layer_place+4
    and.w #$0FFF
    ora.w #$F000
    clc
    adc.b field_scratch_3
    bcc .L5
    sty.w layer1_row_state
    ldx.w camera_tile_y
    inx
    stx.w camera_tile_y
.L5:
    lda.b layer_place+4
    clc
    adc.b field_scratch_3
    sta.b layer_place+4
    lda.b layer1_scroll_y+1
    adc.b zero_word
    sta.b layer1_scroll_y+1
    bra .L8
.L6:
    eor.b all_ones_word
    inc a
    sta.b field_scratch_3
    lda.b layer_place+4
    and.w #$0FFF
    sec
    sbc.b field_scratch_3
    bcs .L7
    sty.w layer1_row_state
    ldx.w camera_tile_y
    dex
    stx.w camera_tile_y
.L7:
    lda.b layer_place+4
    sec
    sbc.b field_scratch_3
    sta.b layer_place+4
    lda.b layer1_scroll_y+1
    sbc.b zero_word
    sta.b layer1_scroll_y+1
.L8:
    lda.b scroll_speed_2_x
    clc
    adc.w pan_speed_2_x
    sta.b field_scratch_3
    beq .L12
    bmi .L10
    lda.b layer_place+8
    and.w #$0FFF
    ora.w #$F000
    clc
    adc.b field_scratch_3
    bcc .L9
    sty.w layer2_column_state
    ldx.w layer2_tile_x
    inx
    stx.w layer2_tile_x
.L9:
    lda.b layer_place+8
    clc
    adc.b field_scratch_3
    sta.b layer_place+8
    lda.b layer2_scroll_x+1
    adc.b zero_word
    sta.b layer2_scroll_x+1
    bra .L12
.L10:
    eor.b all_ones_word
    inc a
    sta.b field_scratch_3
    lda.b layer_place+8
    and.w #$0FFF
    sec
    sbc.b field_scratch_3
    bcs .L11
    sty.w layer2_column_state
    ldx.w layer2_tile_x
    dex
    stx.w layer2_tile_x
.L11:
    lda.b layer_place+8
    sec
    sbc.b field_scratch_3
    sta.b layer_place+8
    lda.b layer2_scroll_x+1
    sbc.b zero_word
    sta.b layer2_scroll_x+1
.L12:
    lda.b scroll_speed_2_y
    clc
    adc.w pan_speed_2_y
    sta.b field_scratch_3
    bmi .L14
    lda.b layer_place+12
    and.w #$0FFF
    ora.w #$F000
    clc
    adc.b field_scratch_3
    bcc .L13
    sty.w layer2_row_state
    ldx.w layer2_tile_y
    inx
    stx.w layer2_tile_y
.L13:
    lda.b layer_place+12
    clc
    adc.b field_scratch_3
    sta.b layer_place+12
    lda.b layer2_scroll_y+1
    adc.b zero_word
    sta.b layer2_scroll_y+1
    bra .L16
.L14:
    eor.b all_ones_word
    inc a
    sta.b field_scratch_3
    lda.b layer_place+12
    and.w #$0FFF
    sec
    sbc.b field_scratch_3
    bcs .L15
    sty.w layer2_row_state
    ldx.w layer2_tile_y
    dex
    stx.w layer2_tile_y
.L15:
    lda.b layer_place+12
    sec
    sbc.b field_scratch_3
    sta.b layer_place+12
    lda.b layer2_scroll_y+1
    sbc.b zero_word
    sta.b layer2_scroll_y+1
.L16:
    lda.b scroll_speed_3_x
    clc
    adc.w pan_speed_3_x
    sta.b field_scratch_3
    beq .L20
    bmi .L18
    lda.b layer_place+16
    and.w #$0FFF
    ora.w #$F000
    clc
    adc.b field_scratch_3
    bcc .L17
    sty.w layer3_column_state
    ldx.w layer3_tile_x
    inx
    stx.w layer3_tile_x
.L17:
    lda.b layer_place+16
    clc
    adc.b field_scratch_3
    sta.b layer_place+16
    lda.b layer3_scroll_x+1
    adc.b zero_word
    sta.b layer3_scroll_x+1
    bra .L20
.L18:
    eor.b all_ones_word
    inc a
    sta.b field_scratch_3
    lda.b layer_place+16
    and.w #$0FFF
    sec
    sbc.b field_scratch_3
    bcs .L19
    sty.w layer3_column_state
    ldx.w layer3_tile_x
    dex
    stx.w layer3_tile_x
.L19:
    lda.b layer_place+16
    sec
    sbc.b field_scratch_3
    sta.b layer_place+16
    lda.b layer3_scroll_x+1
    sbc.b zero_word
    sta.b layer3_scroll_x+1
.L20:
    lda.b scroll_speed_3_y
    clc
    adc.w pan_speed_3_y
    sta.b field_scratch_3
    bmi .L22
    lda.b layer_place+20
    and.w #$0FFF
    ora.w #$F000
    clc
    adc.b field_scratch_3
    bcc .L21
    sty.w layer3_row_state
    ldx.w layer3_tile_y
    inx
    stx.w layer3_tile_y
.L21:
    lda.b layer_place+20
    clc
    adc.b field_scratch_3
    sta.b layer_place+20
    lda.b layer3_scroll_y+1
    adc.b zero_word
    sta.b layer3_scroll_y+1
    bra .L24
.L22:
    eor.b all_ones_word
    inc a
    sta.b field_scratch_3
    lda.b layer_place+20
    and.w #$0FFF
    sec
    sbc.b field_scratch_3
    bcs .L23
    sty.w layer3_row_state
    ldx.w layer3_tile_y
    dex
    stx.w layer3_tile_y
.L23:
    lda.b layer_place+20
    sec
    sbc.b field_scratch_3
    sta.b layer_place+20
    lda.b layer3_scroll_y+1
    sbc.b zero_word
    sta.b layer3_scroll_y+1
.L24:
    rep #$10
    tdc
    sep #$20
    rts
