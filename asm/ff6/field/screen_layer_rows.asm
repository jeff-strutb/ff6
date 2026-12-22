; The field screen's rows of layers and tilemaps: what each 8 lines show, and from where.

; @routine C0:3A05 FieldLayersPointersInit
; WHAT IT DOES: Has every row of the screen show the map's own choice of
; layers, but the topmost row nothing at all.
; HOW: Points the 27 entries of the layers table at the set in $8163, then the
; first one at the empty set in $8173.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C03A05, $C03A05)
FieldLayersPointersInit:
    lda.b #$7E
    pha
    plb
    rep #$20
    ldx.b zero_word
.L1:
    lda.w #$8163
    sta.w layers_table+1,x
    inx
    inx
    inx
    cpx.w #$0051
    bne .L1
    lda.w #$8173
    sta.w layers_table+1
    tdc
    sep #$20
    tdc
    pha
    plb
    rts

; @routine C0:3A28 FieldLayersSetsInit
; WHAT IT DOES: Builds the five sets of layers a row of the screen can show.
; HOW: Each set is 8 lines of two bytes, the main screen's layers and the sub
; screen's, sent through the work RAM port: $8173 nothing, $8183 layers 1 and
; 3 (the dialogue window), $8193 everything (text over the map), $8163 the
; map's own from $51 and $52, $81A3 layer 3 alone (text on black).
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C03A28, $C03A28)
FieldLayersSetsInit:
    ldx.w #$8173
    stx.w WMADDL
    lda.b #$7E
    sta.w WMADDH
    tdc
    sta.w WMDATA
    sta.w WMDATA
    sta.w WMDATA
    sta.w WMDATA
    sta.w WMDATA
    sta.w WMDATA
    sta.w WMDATA
    sta.w WMDATA
    sta.w WMDATA
    sta.w WMDATA
    sta.w WMDATA
    sta.w WMDATA
    sta.w WMDATA
    sta.w WMDATA
    sta.w WMDATA
    sta.w WMDATA
    ldx.w #$8183
    stx.w WMADDL
    lda.b #$7E
    sta.w WMADDH
    lda.b #$05
    sta.w WMDATA
    xba
    sta.w WMDATA
    xba
    sta.w WMDATA
    xba
    sta.w WMDATA
    xba
    sta.w WMDATA
    xba
    sta.w WMDATA
    xba
    sta.w WMDATA
    xba
    sta.w WMDATA
    xba
    sta.w WMDATA
    xba
    sta.w WMDATA
    xba
    sta.w WMDATA
    xba
    sta.w WMDATA
    xba
    sta.w WMDATA
    xba
    sta.w WMDATA
    xba
    sta.w WMDATA
    xba
    sta.w WMDATA
    tdc
    ldx.w #$8193
    stx.w WMADDL
    lda.b #$7E
    sta.w WMADDH
    lda.b #$1F
    sta.w WMDATA
    xba
    sta.w WMDATA
    xba
    sta.w WMDATA
    xba
    sta.w WMDATA
    xba
    sta.w WMDATA
    xba
    sta.w WMDATA
    xba
    sta.w WMDATA
    xba
    sta.w WMDATA
    xba
    sta.w WMDATA
    xba
    sta.w WMDATA
    xba
    sta.w WMDATA
    xba
    sta.w WMDATA
    xba
    sta.w WMDATA
    xba
    sta.w WMDATA
    xba
    sta.w WMDATA
    xba
    sta.w WMDATA
    tdc
    ldx.w #$8163
    stx.w WMADDL
    lda.b #$7E
    sta.w WMADDH
    lda.b main_screen_layers
    sta.w WMDATA
    xba
    lda.b sub_screen_layers
    sta.w WMDATA
    xba
    sta.w WMDATA
    xba
    sta.w WMDATA
    xba
    sta.w WMDATA
    xba
    sta.w WMDATA
    xba
    sta.w WMDATA
    xba
    sta.w WMDATA
    xba
    sta.w WMDATA
    xba
    sta.w WMDATA
    xba
    sta.w WMDATA
    xba
    sta.w WMDATA
    xba
    sta.w WMDATA
    xba
    sta.w WMDATA
    xba
    sta.w WMDATA
    xba
    sta.w WMDATA
    tdc
    ldx.w #$81A3
    stx.w WMADDL
    lda.b #$7E
    sta.w WMADDH
    lda.b #$04
    sta.w WMDATA
    xba
    sta.w WMDATA
    xba
    sta.w WMDATA
    xba
    sta.w WMDATA
    xba
    sta.w WMDATA
    xba
    sta.w WMDATA
    xba
    sta.w WMDATA
    xba
    sta.w WMDATA
    xba
    sta.w WMDATA
    xba
    sta.w WMDATA
    xba
    sta.w WMDATA
    xba
    sta.w WMDATA
    xba
    sta.w WMDATA
    xba
    sta.w WMDATA
    xba
    sta.w WMDATA
    xba
    sta.w WMDATA
    tdc
    rts

; @routine C0:3EE7 FieldTilemapRowsInit
; WHAT IT DOES: Builds the sets of tilemap settings a row of the screen can
; use, and gives every row the map's own.
; HOW: Points the 27 entries at the set in $8233, then fills six sets of 8
; lines, each line four bytes: mosaic, then the tilemap places of layers 1, 2
; and 3. $81B3 is the dialogue window (layer 1 its frame, layer 3 its text),
; $81D3 the text alone over the map, $8213 and $8233 the map, the second with
; mosaic allowed on every layer, $8253 the text below a cut off picture. In
; $81F3 layer 1 is the frame too. $81B3 and $81F3 leave out layer 2's place.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C03EE7, $C03EE7)
FieldTilemapRowsInit:
    ldx.b zero_word
    lda.b #$7E
    pha
    plb
    rep #$20
.L1:
    lda.w #$8233
if !JP == 0
    sta.w tilemap_table+1,x
else
    sta.w tilemap_table+49,x
endif
    inx
    inx
    inx
    cpx.w #$0051
    bne .L1
    tdc
    sep #$20
    ldx.b zero_word
.L2:
    tdc
    sta.w tilemap_set_window,x
    sta.w tilemap_set_text,x
    sta.w tilemap_set_map_plain,x
if !JP == 0
    sta.w tilemap_set_text_below,x
else
    sta.w tilemap_set_text_below_jp,x
endif
    lda.b #$0F
    sta.w tilemap_set_window_mosaic,x
    sta.w tilemap_set_map,x
    lda.b #$40
    sta.w tilemap_set_window+1,x
    sta.w tilemap_set_window_mosaic+1,x
    lda.b #$48
    sta.w tilemap_set_map_plain+1,x
    sta.w tilemap_set_map+1,x
    sta.w tilemap_set_text+1,x
if !JP == 0
    sta.w tilemap_set_text_below+1,x
else
    sta.w tilemap_set_text_below_jp+1,x
endif
    lda.b #$50
    sta.w tilemap_set_text+2,x
    sta.w tilemap_set_map_plain+2,x
    sta.w tilemap_set_map+2,x
if !JP == 0
    sta.w tilemap_set_text_below+2,x
else
    sta.w tilemap_set_text_below+50,x
endif
    lda.b #$44
    sta.w tilemap_set_window+3,x
    sta.w tilemap_set_text+3,x
    sta.w tilemap_set_window_mosaic+3,x
if !JP == 0
    sta.w tilemap_set_text_below+3,x
else
    sta.w tilemap_set_text_below_jp+3,x
endif
    lda.b #$58
    sta.w tilemap_set_map_plain+3,x
    sta.w tilemap_set_map+3,x
    inx
    inx
    inx
    inx
    cpx.w #$0020
    bne .L2
    tdc
    pha
    plb
    rts

; @routine C0:3F5E FieldLayer1FlipPage
; WHAT IT DOES: Turns the screen to layer 1's other tilemap page, once the map
; has been redrawn there.
; HOW: Flips the page bit of the place kept in $058C and writes it into the
; three sets that show the map's layer 1, all 8 lines.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C03F5E, $C03F5E)
FieldLayer1FlipPage:
    ldx.b zero_word
    lda.w layer1_tilemap_place
    eor.b #$04
    sta.w layer1_tilemap_place
.L1:
    sta.l tilemap_set_map_plain+1,x
    sta.l tilemap_set_map+1,x
    sta.l tilemap_set_text+1,x
    inx
    inx
    inx
    inx
    cpx.w #$0020
    bne .L1
    rts

; @routine C0:3F7E FieldLayer2FlipPage
; WHAT IT DOES: Turns the screen to layer 2's other tilemap page.
; HOW: As for layer 1, with the place kept in $058E.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C03F7E, $C03F7E)
FieldLayer2FlipPage:
    ldx.b zero_word
    lda.w layer2_tilemap_place
    eor.b #$04
    sta.w layer2_tilemap_place
.L1:
    sta.l tilemap_set_text+2,x
    sta.l tilemap_set_map_plain+2,x
    sta.l tilemap_set_map+2,x
    inx
    inx
    inx
    inx
    cpx.w #$0020
    bne .L1
    rts

; @routine C0:3F9E FieldLayer3FlipPage
; WHAT IT DOES: Turns the screen to layer 3's other tilemap page.
; HOW: As for layer 1, with the place kept in $0590; only two sets show the
; map's layer 3, as in the others it is the text.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C03F9E, $C03F9E)
FieldLayer3FlipPage:
    ldx.b zero_word
    lda.w layer3_tilemap_place
    eor.b #$04
    sta.w layer3_tilemap_place
.L1:
    sta.l tilemap_set_map_plain+3,x
    sta.l tilemap_set_map+3,x
    inx
    inx
    inx
    inx
    cpx.w #$0020
    bne .L1
    rts

; @routine C0:3FBA FieldAllLayersFlipPage
; WHAT IT DOES: Turns the screen to the other tilemap page of all three layers
; at once. Nothing calls it.
; HOW: The three routines before it in one.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C03FBA, $C03FBA)
FieldAllLayersFlipPage:
    lda.w layer1_tilemap_place
    eor.b #$04
    sta.w layer1_tilemap_place
    lda.w layer2_tilemap_place
    eor.b #$04
    sta.w layer2_tilemap_place
    lda.w layer3_tilemap_place
    eor.b #$04
    sta.w layer3_tilemap_place
    ldx.b zero_word
.L1:
    lda.w layer1_tilemap_place
    sta.l tilemap_set_map_plain+1,x
    sta.l tilemap_set_map+1,x
    sta.l tilemap_set_text+1,x
    lda.w layer2_tilemap_place
    sta.l tilemap_set_text+2,x
    sta.l tilemap_set_map_plain+2,x
    sta.l tilemap_set_map+2,x
    lda.w layer3_tilemap_place
    sta.l tilemap_set_map_plain+3,x
    sta.l tilemap_set_map+3,x
    inx
    inx
    inx
    inx
    cpx.w #$0020
    bne .L1
    rts

; @routine C0:4007 FieldTextMosaicFlicker
; WHAT IT DOES: Gives each of the 8 lines in the set for text over the map a
; random mosaic, so that the text would crackle. Nothing calls it.
; HOW: Takes 8 bytes of the random table, starting at 4 times the frame
; counter. One in four, $C0 and over, gives layer 3 a mosaic of size 1 to 4
; from its bits 4 and 5, the others none.
; WAITS: no.
; Entry: a, only its high byte counts, the high byte of the place in the
; table. Exit: nothing.
    %at($C04007, $C04007)
FieldTextMosaicFlicker:
    lda.b #$7E
    pha
    plb
    lda.b field_frame_count_2
    asl a
    asl a
    tax
    ldy.b zero_word
.L1:
    lda.l random_table,x
    cmp.b #$C0
    bcc .L2
    and.b #$30
    ora.b #$04
    bra .L3
.L2:
    tdc
.L3:
    sta.w tilemap_set_text,y
    inx
    iny
    iny
    iny
    iny
    cpy.w #$0020
    bne .L1
    tdc
    pha
    plb
    rts
