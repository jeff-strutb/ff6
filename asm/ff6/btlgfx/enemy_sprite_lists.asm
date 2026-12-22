; The enemies' sprites laid out ahead of the battle, for all four ways they can be mirrored.

; @routine C1:3E6F BattleGfxBuildEnemySprites
; WHAT IT DOES: Makes the lists of 32 dot sprites that draw the six enemies: plain,
; mirrored across, mirrored down and both.
; HOW: The enemies' layout in video memory, $2000, picks six streams from the table at
; C2:C4A4: where the enemy's picture begins, then numbers of 32 dot blocks up to one with
; bit 7 set. A block's four bytes at C2:B9E7 are its place, tile and attributes. The
; plain lists at $8259 are copied to the other three, whose places are then turned over
; by each enemy's width and height at $812F. Last, the sprites of each enemy are counted
; into $88B9. The lists should first be filled with $FF, but a TDC straight after the
; value is loaded makes it 0; the end marks save it.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C13E6F, $C13E4A)
BattleGfxBuildEnemySprites:
    lda.b #$FF
    tdc
    tax
.L1:
    sta.w enemy_sprites_plain,x
    sta.w enemy_sprites_mirrored,x
    sta.w enemy_sprites_upturned,x
    sta.w enemy_sprites_both,x
    inx
    cpx.w #$0198
    bne .L1
    lda.w formation_layout
    sta.b display_scratch_10
    lda.b #$0C
    sta.b display_scratch_11
    jsr.w BattleGfxMultiplyBytes
    lda.b display_scratch_12
    tax
    lda.l enemy_block_streams,x
    sta.b display_scratch_1
    lda.l enemy_block_streams+1,x
    sta.b display_scratch_1+1
    lda.b #$C2
    sta.b display_scratch_2
    ldx.w #ver($8259,$8229)
    stx.b display_scratch_3
    lda.b #$06
    sta.b display_scratch_4
.L2:
    rep #$20
    lda.b [display_scratch_1]
    sta.b display_scratch_5
    inc.b display_scratch_1
    inc.b display_scratch_1
    tdc
    sep #$20
    ldy.b zero_word
.L3:
    lda.b [display_scratch_1]
    bmi .L4
    asl a
    asl a
    tax
    lda.l enemy_blocks,x
    sec
    sbc.b display_scratch_5
    sta.b (display_scratch_3),y
    iny
    lda.l enemy_blocks+1,x
    sec
    sbc.b display_scratch_5+1
    sta.b (display_scratch_3),y
    iny
    lda.l enemy_blocks+2,x
    sta.b (display_scratch_3),y
    iny
    lda.l enemy_blocks+3,x
    sta.b (display_scratch_3),y
    iny
    ldx.b display_scratch_1
    inx
    stx.b display_scratch_1
    bra .L3
.L4:
    sta.b (display_scratch_3),y
    rep #$20
    inc.b display_scratch_1
    lda.b display_scratch_3
    clc
    adc.w #$0044
    sta.b display_scratch_3
    tdc
    sep #$20
    dec.b display_scratch_4
    bne .L2
    ldx.b zero_word
.L5:
    lda.w enemy_sprites_plain,x
    sta.w enemy_sprites_mirrored,x
    sta.w enemy_sprites_upturned,x
    sta.w enemy_sprites_both,x
    inx
    cpx.w #$0198
    bne .L5
    stz.b display_scratch_3
    lda.b #$01
    sta.b display_scratch_2
    ldx.b zero_word
.L6:
    dec.b display_scratch_2
    bne .L7
    lda.b #$11
    sta.b display_scratch_2
    lda.b display_scratch_3
    asl a
    tay
    lda.w enemy_size_tiles,y
    asl a
    asl a
    asl a
    sta.b display_scratch_1
    inc.b display_scratch_3
.L7:
    lda.w enemy_sprites_plain,x
    cmp.b #$FF
    beq .L8
    eor.b #$FF
    inc a
    sec
    sbc.b #$20
    clc
    adc.b display_scratch_1
.L8:
    sta.w enemy_sprites_mirrored,x
    sta.w enemy_sprites_both,x
    inx
    inx
    inx
    inx
    cpx.w #$0198
    bne .L6
    stz.b display_scratch_3
    lda.b #$01
    sta.b display_scratch_2
    ldx.b zero_word
.L9:
    dec.b display_scratch_2
    bne .L10
    lda.b #$11
    sta.b display_scratch_2
    lda.b display_scratch_3
    asl a
    tay
    lda.w enemy_size_tiles+1,y
    asl a
    asl a
    asl a
    sta.b display_scratch_1
    inc.b display_scratch_3
.L10:
    lda.w enemy_sprites_plain+1,x
    cmp.b #$FF
    beq .L11
    eor.b #$FF
    inc a
    sec
    sbc.b #$20
    clc
    adc.b display_scratch_1
.L11:
    sta.w enemy_sprites_upturned+1,x
    sta.w enemy_sprites_both+1,x
    inx
    inx
    inx
    inx
    cpx.w #$0198
    bne .L9
    tdc
    tay
.L12:
    tya
    asl a
    tax
    lda.l enemy_sprite_layouts,x
    sta.b display_scratch_1
    lda.l enemy_sprite_layouts+1,x
    sta.b display_scratch_1+1
    lda.b #$11
    sta.b display_scratch_2
    tdc
    sta.w enemy_sprite_count,y
.L13:
    lda.b (display_scratch_1)
    cmp.b #$FF
    beq .L14
    lda.w enemy_sprite_count,y
    inc a
    sta.w enemy_sprite_count,y
    ldx.b display_scratch_1
    inx
    inx
    inx
    inx
    stx.b display_scratch_1
    dec.b display_scratch_2
    bne .L13
.L14:
    iny
    cpy.w #$0006
    bne .L12
    rts
