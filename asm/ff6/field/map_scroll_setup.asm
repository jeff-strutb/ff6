; A map's properties, and the scrolling and sizes that follow from them.

; @routine C0:166D MapLoadLayerSpeeds
; WHAT IT DOES: Sets how layers 2 and 3 move by themselves and how far they
; follow the party.
; HOW: The map's number at $0536 picks eight bytes: four signed speeds, stored
; times 16 at $054B to $0551, and four plain bytes for $0553 to $0556, the
; share of the party's movement each layer makes.
; WAITS: no.
; Entry: the high half of a is part of the table index and is zero. Exit: the
; last byte.
    %at($C0166D, $C0166D)
MapLoadLayerSpeeds:
    lda.w map_layer_speeds_no
    asl a
    asl a
    asl a
    tax
    lda.l layer_speed_settings,x
    bmi .L1
    rep #$20
    asl a
    asl a
    asl a
    asl a
    sta.w pan_speed_2_x
    tdc
    sep #$20
    bra .L2
.L1:
    eor.b all_ones_word
    inc a
    rep #$20
    asl a
    asl a
    asl a
    asl a
    eor.b all_ones_word
    inc a
    sta.w pan_speed_2_x
    tdc
    sep #$20
.L2:
    lda.l layer_speed_settings+1,x
    bmi .L3
    rep #$20
    asl a
    asl a
    asl a
    asl a
    sta.w pan_speed_2_y
    tdc
    sep #$20
    bra .L4
.L3:
    eor.b all_ones_word
    inc a
    rep #$20
    asl a
    asl a
    asl a
    asl a
    eor.b all_ones_word
    inc a
    sta.w pan_speed_2_y
    tdc
    sep #$20
.L4:
    lda.l layer_speed_settings+2,x
    bmi .L5
    rep #$20
    asl a
    asl a
    asl a
    asl a
    sta.w pan_speed_3_x
    tdc
    sep #$20
    bra .L6
.L5:
    eor.b all_ones_word
    inc a
    rep #$20
    asl a
    asl a
    asl a
    asl a
    eor.b all_ones_word
    inc a
    sta.w pan_speed_3_x
    tdc
    sep #$20
.L6:
    lda.l layer_speed_settings+3,x
    bmi .L7
    rep #$20
    asl a
    asl a
    asl a
    asl a
    sta.w pan_speed_3_y
    tdc
    sep #$20
    bra .L8
.L7:
    eor.b all_ones_word
    inc a
    rep #$20
    asl a
    asl a
    asl a
    asl a
    eor.b all_ones_word
    inc a
    sta.w pan_speed_3_y
    tdc
    sep #$20
.L8:
    lda.l layer_speed_settings+4,x
    sta.w scroll_share_2_x
    lda.l layer_speed_settings+5,x
    sta.w scroll_share_2_y
    lda.l layer_speed_settings+6,x
    sta.w scroll_share_3_x
    lda.l layer_speed_settings+7,x
    sta.w scroll_share_3_y
    rts

; @routine C0:1729 MapResetScroll
; WHAT IT DOES: Clears all the scrolling before a new map, then works out the
; layers' sizes and the first camera place.
; HOW: Zeroes the words from $5B to $7D (scroll places and movement), the six
; speeds from $0547 to $0551 and the six flags for new rows and columns.
; WAITS: no.
; Entry: the high half of a goes on to the size table's index and is zero.
; Exit: nothing.
    %at($C01729, $C01729)
MapResetScroll:
    ldx.b zero_word
    stx.b layer_place
    stx.b layer1_scroll_x+1
    stx.b layer_place+4
    stx.b layer1_scroll_y+1
    stx.b layer_place+8
    stx.b layer2_scroll_x+1
    stx.b layer_place+12
    stx.b layer2_scroll_y+1
    stx.b layer_place+16
    stx.b layer3_scroll_x+1
    stx.b layer_place+20
    stx.b layer3_scroll_y+1
    stx.b scroll_speed_1_x
    stx.b scroll_speed_1_y
    stx.b scroll_speed_2_x
    stx.b scroll_speed_2_y
    stx.b scroll_speed_3_x
    stx.b scroll_speed_3_y
    stx.w pan_speed_1_x
    stx.w pan_speed_1_y
    stx.w pan_speed_2_x
    stx.w pan_speed_2_y
    stx.w pan_speed_3_x
    stx.w pan_speed_3_y
    stz.w layer1_column_state
    stz.w layer1_row_state
    stz.w layer2_column_state
    stz.w layer2_row_state
    stz.w layer3_column_state
    stz.w layer3_row_state
    jsr.w MapLoadLayerSizes
    jsr.w MapPlaceCamera
    rts

; @routine C0:177F MapPlaceCamera
; WHAT IT DOES: Puts the camera on the party's place, but not so near the
; map's edge that what lies outside would show.
; HOW: The map's size at $053E and $053F gives the bounds: 8 to width - 7
; across, 7 to height - 7 down. A size of zero in both means no edges, 0 to
; 255. The place at $1FC0 is copied to $1F66 and held between them.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C0177F, $C0177F)
MapPlaceCamera:
    ldx.w arrival_tile_x
    stx.w camera_start_x
    ldx.w map_edge_x
    bne .L1
    stz.w scroll_limit_left
    stz.w scroll_limit_top
    lda.b #$FF
    sta.w scroll_limit_right
    sta.w scroll_limit_bottom
    bra .L2
.L1:
    lda.b #$08
    sta.w scroll_limit_left
    lda.w map_edge_x
    sec
    sbc.b #$07
    sta.w scroll_limit_right
    lda.b #$07
    sta.w scroll_limit_top
    lda.w map_edge_y
    sec
    sbc.b #$07
    sta.w scroll_limit_bottom
.L2:
    lda.w scroll_limit_left
    cmp.w camera_start_x
    bcc .L3
    sta.w camera_start_x
    bra .L4
.L3:
    lda.w scroll_limit_right
    cmp.w camera_start_x
    bcs .L4
    sta.w camera_start_x
.L4:
    lda.w scroll_limit_top
    cmp.w camera_start_y
    bcc .L5
    sta.w camera_start_y
    bra .L6
.L5:
    lda.w scroll_limit_bottom
    cmp.w camera_start_y
    bcs .L6
    sta.w camera_start_y
.L6:
    rts

; @routine C0:17E7 MapLoadLayerSizes
; WHAT IT DOES: Works out the width and height of the three layers.
; HOW: Six two-bit sizes in $0537 and $0538 pick the masks coordinates wrap
; by, for $86 to $8B: 15, 31, 63 or 127. The lowest bits of $0538 are spread
; over $0591 to $0593; the last two both get bit 1, and nothing found reads any
; of the three.
; WAITS: no.
; Entry: the high half of a is part of the table index and is zero. Exit: nothing.
    %at($C017E7, $C017E7)
MapLoadLayerSizes:
    lda.w map_sizes_layers_1_2
    and.b #$03
    tax
    lda.l layer_size_masks,x
    sta.b layer2_mask_y
    lda.w map_sizes_layers_1_2
    lsr a
    lsr a
    and.b #$03
    tax
    lda.l layer_size_masks,x
    sta.b layer2_mask_x
    lda.w map_sizes_layers_1_2
    lsr a
    lsr a
    lsr a
    lsr a
    and.b #$03
    tax
    lda.l layer_size_masks,x
    sta.b layer1_mask_y
    lda.w map_sizes_layers_1_2
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    tax
    lda.l layer_size_masks,x
    sta.b layer1_mask_x
    lda.w map_sizes_layer_3
    lsr a
    lsr a
    lsr a
    lsr a
    and.b #$03
    tax
    lda.l layer_size_masks,x
    sta.b layer3_mask_y
    lda.w map_sizes_layer_3
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    tax
    lda.l layer_size_masks,x
    sta.b layer3_mask_x
    lda.w map_sizes_layer_3
    and.b #$01
    sta.w map_size_low_bits
    lda.w map_sizes_layer_3
    lsr a
    and.b #$01
    sta.w map_size_low_bits+1
    lda.w map_sizes_layer_3
    lsr a
    and.b #$01
    sta.w map_size_low_bits+2
    rts

; @routine C0:1B7B MapPlaceLayers
; WHAT IT DOES: Sets the scroll of all three layers for the camera's place.
; HOW: Layer 1 is the camera's tile less 7, times 16. Layers 2 and 3 start at
; the tiles given by the map ($0532 to $0535) and add the camera's tile times
; their rate, where 16 is as fast as layer 1. The hardware multiplier does the
; product. Their middle tiles are kept at $0543 to $0546, wrapped to their size.
; WAITS: no.
; Entry: the camera's tile at $0541 and $0542. Exit: nothing.
    %at($C01B7B, $C01B7B)
MapPlaceLayers:
    rep #$20
    lda.w camera_tile_x
    and.w #$00FF
    sec
    sbc.w #$0007
    asl a
    asl a
    asl a
    asl a
    sta.b layer1_scroll_x
    lda.w camera_tile_y
    and.w #$00FF
    sec
    sbc.w #$0007
    asl a
    asl a
    asl a
    asl a
    sta.b layer1_scroll_y
    tdc
    sep #$20
    lda.w scroll_share_2_x
    sta.w WRMPYA
    lda.w camera_tile_x
    sta.w WRMPYB
    lda.b layer2_mask_x
    rep #$20
    asl a
    asl a
    asl a
    asl a
    ora.w #$000F
    sta.b field_scratch_3
    lda.w layer2_start_x
    and.w #$00FF
    asl a
    asl a
    asl a
    asl a
    clc
    adc.w RDMPYL
    sta.b field_scratch_4
    lsr a
    lsr a
    lsr a
    lsr a
    sep #$20
    and.b layer2_mask_x
    sta.w layer2_tile_x
    rep #$20
    lda.b field_scratch_4
    sec
    sbc.w #$0070
    and.b field_scratch_3
    sta.b layer2_scroll_x
    tdc
    sep #$20
    lda.w scroll_share_2_y
    sta.w WRMPYA
    lda.w camera_tile_y
    sta.w WRMPYB
    lda.b layer2_mask_y
    rep #$20
    asl a
    asl a
    asl a
    asl a
    ora.w #$000F
    sta.b field_scratch_3
    lda.w layer2_start_y
    and.w #$00FF
    asl a
    asl a
    asl a
    asl a
    clc
    adc.w RDMPYL
    sta.b field_scratch_4
    lsr a
    lsr a
    lsr a
    lsr a
    sep #$20
    and.b layer2_mask_y
    sta.w layer2_tile_y
    rep #$20
    lda.b field_scratch_4
    sec
    sbc.w #$0070
    and.b field_scratch_3
    sta.b layer2_scroll_y
    tdc
    sep #$20
    lda.w scroll_share_3_x
    sta.w WRMPYA
    lda.w camera_tile_x
    sta.w WRMPYB
    lda.b layer3_mask_x
    rep #$20
    asl a
    asl a
    asl a
    asl a
    ora.w #$000F
    sta.b field_scratch_3
    lda.w layer3_start_x
    and.w #$00FF
    asl a
    asl a
    asl a
    asl a
    clc
    adc.w RDMPYL
    sta.b field_scratch_4
    lsr a
    lsr a
    lsr a
    lsr a
    sep #$20
    and.b layer3_mask_x
    sta.w layer3_tile_x
    rep #$20
    lda.b field_scratch_4
    sec
    sbc.w #$0070
    and.b field_scratch_3
    sta.b layer3_scroll_x
    tdc
    sep #$20
    lda.w scroll_share_3_y
    sta.w WRMPYA
    lda.w camera_tile_y
    sta.w WRMPYB
    lda.b layer3_mask_y
    rep #$20
    asl a
    asl a
    asl a
    asl a
    ora.w #$000F
    sta.b field_scratch_3
    lda.w layer3_start_y
    and.w #$00FF
    asl a
    asl a
    asl a
    asl a
    clc
    adc.w RDMPYL
    sta.b field_scratch_4
    lsr a
    lsr a
    lsr a
    lsr a
    sep #$20
    and.b layer3_mask_y
    sta.w layer3_tile_y
    rep #$20
    lda.b field_scratch_4
    sec
    sbc.w #$0070
    and.b field_scratch_3
    sta.b layer3_scroll_y
    tdc
    sep #$20
    rts

; @routine C0:1CAD MapLoadProperties
; WHAT IT DOES: Fetches the map's property record.
; HOW: Copies the 33 bytes at 33 times the map's number to $0520.
; WAITS: no.
; Entry: the map at $82. Exit: nothing.
    %at($C01CAD, $C01CAD)
MapLoadProperties:
    rep #$20
    lda.b map_number
    asl a
    asl a
    asl a
    asl a
    asl a
    clc
    adc.b map_number
    tax
    tdc
    sep #$20
    ldy.b zero_word
.L1:
    lda.l map_property_records,x
    sta.w map_properties,y
    inx
    iny
    cpy.w #$0021
    bne .L1
    rts

; @routine C0:1CCE MapUnpackTileProperties
; WHAT IT DOES: Unpacks the properties of the map's tiles (what can be walked on
; and how) to $7E:7600.
; HOW: The number at $0524 picks an offset into the packed data at D9:A800; the
; unpacker takes its source at $F3 and its destination at $F6.
; WAITS: no.
; Entry: the high half of a is part of the table index and is zero. Exit: nothing.
    %at($C01CCE, $C01CCE)
MapUnpackTileProperties:
    lda.w map_tile_properties_no
    asl a
    tax
    rep #$21
    lda.l tile_properties_offsets,x
    adc.w #$A800
    sta.b unpack_source
    tdc
    sep #$20
    lda.b #$D9
    sta.b unpack_source+2
    ldx.w #$7600
    stx.b unpack_target
    lda.b #$7E
    sta.b unpack_target+2
    jsl FieldUnpack
    rts
