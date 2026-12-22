; Drawing the enemies as part of a background layer, for effects that work on layers.

; @routine C1:1E3C BattleGfxFlaggedEnemies
; WHAT IT DOES: Makes a mask of the enemies whose flag at $80F4 is set.
; HOW: Bit 0 of each enemy's flag goes in at the top of $0024 and moves down, enemy 0
; ending at bit 0.
; WAITS: no.
; Entry: nothing. Exit: the mask at $0024.
    %at($C11E3C, $C11E14)
BattleGfxFlaggedEnemies:
    tdc
    tax
    stz.b display_scratch_11
.L1:
    lda.w enemy_facing+1,x
    lsr a
    ora.b display_scratch_11
    ror a
    sta.b display_scratch_11
    inx
    inx
    cpx.w #$000C
    bne .L1
    lsr a
    lsr a
    sta.b display_scratch_11
    rts

; @routine C1:1E55 BattleGfxClearEnemyLayerFar
; WHAT IT DOES: Empties the enemies' layer, for callers in other banks.
; HOW: Calls C1:1E59.
; WAITS: for frames, while the map is sent.
; Entry: nothing. Exit: as C1:1F1A.
    %at($C11E55, $C11E2D)
BattleGfxClearEnemyLayerFar:
    jsr.w BattleGfxClearEnemyLayer
    rtl

; @routine C1:1E59 BattleGfxClearEnemyLayer
; WHAT IT DOES: Empties the layer the enemies may be drawn on, on the screen too.
; HOW: Clears the drawn map and sends it.
; WAITS: for frames, while the map is sent.
; Entry: nothing. Exit: as C1:1F1A.
    %at($C11E59, $C11E31)
BattleGfxClearEnemyLayer:
    jsr.w BattleGfxClearLayerMap
    jmp.w BattleGfxSendEnemyLayer

; @routine C1:1E5F BattleGfxDrawEnemiesOnLayerFar
; WHAT IT DOES: Draws chosen enemies into the layer's map, for callers in other banks.
; HOW: Calls C1:1E63.
; WAITS: no.
; Entry: a bit for each enemy wanted. Exit: as C1:1E89.
    %at($C11E5F, $C11E37)
BattleGfxDrawEnemiesOnLayerFar:
    jsr.w BattleGfxDrawEnemiesOnLayer
    rtl

; @routine C1:1E63 BattleGfxDrawEnemiesOnLayer
; WHAT IT DOES: Draws chosen enemies into the map of a background layer, in work RAM only.
; HOW: Sets the scrolling back, clears the map and leaves out the enemies that are not
; there ($201E), not shown ($61AB) or masked by $E9E6. The Japanese version does the same
; without the routine the American one runs on into, which there looks at $6191 as well.
; WAITS: no.
; Entry: a bit for each enemy wanted. Exit: as C1:1E89.
    %at($C11E63, $C11E3B)
BattleGfxDrawEnemiesOnLayer:
    pha
    jsr.w BattleGfxFillScrollDown
    jsr.w BattleGfxClearLayerMap
    pla
if !JP == 0
    bra BattleGfxDrawShownOnLayer
else
    and.w enemies_in_battle
    and.w enemies_shown
    and.w enemies_not_vanished
    sta.b display_scratch_11
    jmp.w BattleGfxDrawMaskOnLayer
endif

; @routine C1:1E6D BattleGfxDrawFlaggedOnLayer
; WHAT IT DOES: Draws the enemies whose flag at $80F4 is set into the layer's map.
; HOW: As C1:1E63 with that mask, and $6191 has a say here in both versions.
; WAITS: no.
; Entry: nothing. Exit: as C1:1E89.
    %at($C11E6D, $C11E51)
BattleGfxDrawFlaggedOnLayer:
    jsr.w BattleGfxFillScrollDown
    jsr.w BattleGfxClearLayerMap
    jsr.w BattleGfxFlaggedEnemies
    lda.b display_scratch_11
if !JP == 0
    and.w enemies_not_hidden
else
    and.w enemies_in_battle
endif

; @routine C1:1E7B BattleGfxDrawShownOnLayer
; WHAT IT DOES: Leaves out the enemies that are not to be seen and draws the others.
; HOW: The American version masks with $201E, $61AB and $E9E6, the Japanese one, which
; comes here from C1:1E6D alone, with $61AB, $E9E6 and $6191.
; WAITS: no.
; Entry: a bit for each enemy wanted. Exit: as C1:1E89.
    %at($C11E7B, $C11E5F)
BattleGfxDrawShownOnLayer:
if !JP == 0
    and.w enemies_in_battle
else
    and.w enemies_shown
endif
if !JP == 0
    and.w enemies_shown
else
    and.w enemies_not_vanished
endif
if !JP == 0
    and.w enemies_not_vanished
else
    and.w enemies_not_hidden
endif
    sta.b display_scratch_11
    jmp.w BattleGfxDrawMaskOnLayer

; @routine C1:1E89 BattleGfxDrawMaskOnLayer
; WHAT IT DOES: Draws the enemies in a mask into the layer's map: palettes first, then
; their tiles.
; HOW: An enemy's 32 bytes of colours go from the sprites' copy at $7F00 to the layer's
; palettes from 3 on, in the order they come. A tile word's high byte is that palette, the
; enemy's priority bit at $8100 and tiles from $300 up; its first tile is byte 2 of its
; sprite layout, whose address is in the table at C2:C474.
; WAITS: no.
; Entry: a bit for each enemy at $0024. Exit: 0.
    %at($C11E89, $C11E6D)
BattleGfxDrawMaskOnLayer:
    lda.b display_scratch_11
    sta.b display_scratch_10
    tdc
    tax
    stz.b display_scratch_1
.L1:
    lsr.b display_scratch_10
    bcc .L3
    phx
    lda.b display_scratch_1
    sta.w enemy_layer_looks,x
    asl a
    asl a
    asl a
    asl a
    asl a
    tay
    lda.w enemy_sprite_flags,x
    lsr a
    asl a
    asl a
    asl a
    asl a
    asl a
    tax
    lda.b #$20
    sta.b display_scratch_2
.L2:
    lda.w enemy_palettes,x
    sta.w layer_palettes,y
    inx
    iny
    dec.b display_scratch_2
    bne .L2
    inc.b display_scratch_1
    plx
.L3:
    inx
    inx
    cpx.w #$000C
    bne .L1
    tdc
    tax
.L4:
    lsr.b display_scratch_11
    bcc .L5
    lda.w enemy_left_x,x
    lsr a
    lsr a
    lsr a
    sta.b display_scratch_3
    lda.w enemy_top_y,x
    lsr a
    lsr a
    lsr a
    sta.b display_scratch_4
    lda.w enemy_size_tiles,x
    sta.b display_scratch_1
    lda.w enemy_size_tiles+1,x
    sta.b display_scratch_2
    lda.w enemy_layer_looks,x
    clc
    adc.b #$03
    asl a
    asl a
    sta.b display_scratch_10
    lda.w enemy_layer_looks+1,x
    ora.b display_scratch_10
    ora.b #$03
    sta.b display_scratch_5+1
    lda.l enemy_sprite_layouts,x
    sta.b display_scratch_12
    lda.l enemy_sprite_layouts+1,x
    sta.b display_scratch_12+1
    ldy.w #$0002
    lda.b (display_scratch_12),y
    sta.b display_scratch_5
    jsr.w BattleGfxDrawEnemyOnLayer
.L5:
    inx
    inx
    cpx.w #$000C
    bne .L4
    rts

; @routine C1:1F16 BattleGfxSendEnemyLayerFar
; WHAT IT DOES: Sends the layer's map to video memory, for callers in other banks.
; HOW: Calls C1:1F1A.
; WAITS: for frames, while the map is sent.
; Entry: the high byte of A is passed on. Exit: as C1:1F1A.
    %at($C11F16, $C11EFA)
BattleGfxSendEnemyLayerFar:
    jsr.w BattleGfxSendEnemyLayer
    rtl

; @routine C1:1F1A BattleGfxSendEnemyLayer
; WHAT IT DOES: Sends the layer's map, 19 rows of 32 tiles, to video memory.
; HOW: Through the frame interrupt, to $0C00.
; WAITS: for frames, while the map is sent.
; Entry: the high byte of A is passed on. Exit: as C1:198D.
    %at($C11F1A, $C11EFE)
BattleGfxSendEnemyLayer:
    ldx.w #$04C0
    stx.b display_scratch_1
    ldx.w #ver($A97F,$A94F)
    lda.b #$7E
    ldy.w #$0C00
    jmp.w BattleGfxSendInPieces

; @routine C1:1F2A BattleGfxFitEnemyToLayer
; WHAT IT DOES: Works out where in the layer's map an enemy goes and cuts off what would
; stick out right or below.
; HOW: $0010 and $0012 are its width and height, $0014 and $0016 its column and row, all in
; tiles. The cut width goes to $001E, the cut height back to $0012, the address of its
; corner to $001A; both widths and the column are doubled for the map's words.
; WAITS: no.
; Entry: the four numbers in place. Exit: as said. X is kept.
    %at($C11F2A, $C11F0E)
BattleGfxFitEnemyToLayer:
    phx
    lda.b display_scratch_1
    sta.b display_scratch_8
    lda.b display_scratch_3
    clc
    adc.b display_scratch_1
    cmp.b #$20
    bcc .L1
    lda.b #$20
    sec
    sbc.b display_scratch_3
    sta.b display_scratch_8
.L1:
    lda.b display_scratch_4
    clc
    adc.b display_scratch_2
    cmp.b #$13
    bcc .L2
    lda.b #$13
    sec
    sbc.b display_scratch_4
    sta.b display_scratch_2
.L2:
    stz.b display_scratch_1+1
    stz.b display_scratch_2+1
    stz.b display_scratch_3+1
    stz.b display_scratch_4+1
    stz.b display_scratch_8+1
    stz.b display_scratch_9+1
    rep #$20
    lda.b display_scratch_4
    asl a
    asl a
    asl a
    asl a
    asl a
    asl a
    asl.b display_scratch_3
    clc
    adc.b display_scratch_3
    adc.w #ver($A97F,$A94F)
    sta.b display_scratch_6
    asl.b display_scratch_1
    asl.b display_scratch_8
    sep #$20
    plx
    rts

; @routine C1:1F77 BattleGfxDrawEnemyOnLayer
; WHAT IT DOES: Draws one enemy into the layer's map.
; HOW: Its tiles stand in a square 16 wide, so each row begins 16 tiles further on. One
; that is turned round is drawn from the right end of each row back, every tile mirrored.
; An enemy cut to no width or height at all is not caught.
; WAITS: no.
; Entry: X is the enemy times 2; width, height, column and row at $0010 to $0016, the
; first tile word at $0018. Exit: 0. X is kept.
    %at($C11F77, $C11F5B)
BattleGfxDrawEnemyOnLayer:
    phx
    jsr.w BattleGfxFitEnemyToLayer
    lda.w enemy_facing,x
    eor.w enemy_mirror_now,x
    and.b #$01
    bne .L3
    rep #$20
.L1:
    tdc
    tay
    lda.b display_scratch_5
.L2:
    sta.b (display_scratch_6),y
    inc a
    iny
    iny
    cpy.b display_scratch_8
    bne .L2
    lda.b display_scratch_5
    clc
    adc.w #$0010
    sta.b display_scratch_5
    lda.b display_scratch_6
    clc
    adc.w #$0040
    sta.b display_scratch_6
    dec.b display_scratch_2
    bne .L1
    tdc
    sep #$20
    plx
    rts
.L3:
    rep #$20
    lda.b display_scratch_1
    lsr a
    dec a
    clc
    adc.b display_scratch_5
    ora.w #$4000
    sta.b display_scratch_5
.L4:
    tdc
    tay
    lda.b display_scratch_5
.L5:
    sta.b (display_scratch_6),y
    dec a
    iny
    iny
    cpy.b display_scratch_8
    bne .L5
    lda.b display_scratch_5
    clc
    adc.w #$0010
    sta.b display_scratch_5
    lda.b display_scratch_6
    clc
    adc.w #$0040
    sta.b display_scratch_6
    dec.b display_scratch_2
    bne .L4
    tdc
    sep #$20
    plx
    rts

; @routine C1:1FE1 BattleGfxClearLayerMap1EE
; WHAT IT DOES: Fills the layer's map in work RAM with empty tile $1EE.
; HOW: Goes on in C1:1FF1.
; WAITS: no.
; Entry: nothing. Exit: 0.
    %at($C11FE1, $C11FC5)
BattleGfxClearLayerMap1EE:
    rep #$20
    tdc
    tax
    lda.w #$01EE
    bra BattleGfxFillLayerMap

; @routine C1:1FEA BattleGfxClearLayerMap
; WHAT IT DOES: Fills the layer's map in work RAM with empty tile $2EE.
; HOW: Runs on into C1:1FF1.
; WAITS: no.
; Entry: nothing. Exit: 0.
    %at($C11FEA, $C11FCE)
BattleGfxClearLayerMap:
    rep #$20
    tdc
    tax
    lda.w #$02EE

; @routine C1:1FF1 BattleGfxFillLayerMap
; WHAT IT DOES: Fills the layer's map of 19 rows with one tile word.
; HOW: Eight parts of 152 bytes at a time.
; WAITS: no.
; Entry: the tile word, and where in each part to begin, 0. Exit: 0.
    %at($C11FF1, $C11FD5)
BattleGfxFillLayerMap:
    sta.w enemy_layer_map,x
    sta.w enemy_layer_map+152,x
    sta.w enemy_layer_map+304,x
    sta.w enemy_layer_map+456,x
    sta.w enemy_layer_map+608,x
    sta.w enemy_layer_map+760,x
    sta.w enemy_layer_map+912,x
    sta.w enemy_layer_map+1064,x
    inx
    inx
    cpx.w #$0098
    bne BattleGfxFillLayerMap
    tdc
    sep #$20
    rts
