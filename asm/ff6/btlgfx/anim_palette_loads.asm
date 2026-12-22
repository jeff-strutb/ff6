; Battle animations: palettes loaded, turned and picked at random for the script.

; @routine C2:BBB4 BattleGfxAnimationTakesLayerPalette
; WHAT IT DOES: Gives the animation the 16 colours of what is drawn on a layer, and has
; loose effects drawn behind everybody.
; HOW: Has the picture prepared and sent again by C1:2468, then copies 32 bytes from
; $7E60 to $7FC0 and adds one to $62B0.
; WAITS: for the frame interrupt, while the picture is sent.
; Entry: nothing. Exit: the last byte copied. The slot at $7AF6 is handed back in X, where
; nobody looks for it.
    %at($C2BBB4, $C2BB56)
BattleGfxAnimationTakesLayerPalette:
    ldx.w animation_slot
    phx
    jsl BattleGfxShowPicture18F
    tdc
    tax
.L1:
    lda.w layer_palettes,x
    sta.w member_palettes+64,x
    inx
    cpx.w #$0020
    bne .L1
    inc.w loose_effect_behind
    plx
    rtl

; @routine C2:BBCF BattleGfxLoadPictureSpriteColours
; WHAT IT DOES: Loads the colours of the enemy picture drawn last into the last sprite
; palette, and into its clean copy.
; HOW: $6169 is their offset at D2:7840; 32 bytes go to $7FE0 and $7DE0.
; WAITS: no.
; Entry: nothing. Exit: the last byte copied.
    %at($C2BBCF, $C2BB71)
BattleGfxLoadPictureSpriteColours:
    ldx.w picture_colours
    tdc
    tay
.L1:
    lda.l enemy_palette_colours+32,x
    sta.w member_palettes+96,y
    sta.w last_sprite_palette_clean,y
    inx
    iny
    cpy.w #$0020
    bne .L1
    rtl

; @routine C2:BBE6 BattleGfxLookRandom
; WHAT IT DOES: The next random byte for the look of the battle, which has nothing to do
; with the chance that decides the battle itself.
; HOW: $72 counts through the table of 256 mixed bytes.
; WAITS: no.
; Entry: the high byte of A, always 0, goes into the index. Exit: the byte.
    %at($C2BBE6, $C2BB88)
BattleGfxLookRandom:
    phx
    lda.b battle_effect_random_index
    tax
    inc.b battle_effect_random_index
    lda.l random_table,x
    plx
    rts

; @routine C2:BC08 BattleGfxRandomAnimationColours
; WHAT IT DOES: Once in eight frames gives the animation one of eight palettes at random.
; HOW: Three bits of a random byte pick a palette number from C2:BBF2. Its eight colours
; at D2:6000 go into both halves of the palette at $7F60. In the other frames nothing.
; WAITS: no.
; Entry: the high byte of A, always 0. Exit: 0, or the frame's place in the eight when
; nothing was done.
    %at($C2BC08, $C2BBAA)
BattleGfxRandomAnimationColours:
    lda.b battle_clock
    and.b #$07
    bne .L2
    jsr.w BattleGfxLookRandom
    and.b #$07
    tax
    lda.l random_palette_numbers,x
    rep #$20
    asl a
    asl a
    asl a
    asl a
    tax
    tdc
    tay
.L1:
    lda.l animation_colours,x
    sta.w animation_palette_half_a,y
    sta.w animation_palette_half_b,y
    inx
    inx
    iny
    iny
    cpy.w #$0010
    bne .L1
    tdc
    sep #$20
.L2:
    rtl

; @routine C2:C115 BattleGfxScriptTurnedEnemyColours
; WHAT IT DOES: Script command: puts one of a row of palettes into the first enemy palette.
; HOW: The parameter picks 32 bytes at C2:D499. The palettes there are one another's
; colours moved on by a place, so that showing them in turn makes the colours run.
; WAITS: no.
; Entry: the high byte of A, always 0. Exit: the last byte copied.
    %at($C2C115, $C2C0B7)
BattleGfxScriptTurnedEnemyColours:
    ldy.w #$0001
    lda.b [anim_script_at],y
    asl a
    asl a
    asl a
    asl a
    asl a
    tax
    tdc
    tay
.L1:
    lda.l running_enemy_palettes,x
    sta.w enemy_palettes,y
    inx
    iny
    cpy.w #$0020
    bne .L1
    ldy.b anim_script_at
    iny
    sty.b anim_script_at
    rts
