; Battle animations: palettes changed by the script.

; @routine C1:CB31 BattleGfxAnimRestoreThreePalettes
; WHAT IT DOES: Script command: puts three sprite palettes back as they should be.
; HOW: Copies 96 bytes from the clean colours at $7DA0 to those on show at $7FA0.
; WAITS: no.
; Entry: nothing. Exit: the last byte copied.
    %at($C1CB31, $C1CAE2)
BattleGfxAnimRestoreThreePalettes:
    tdc
    tax
.L1:
    lda.w battle_colours_kept+416,x
    sta.w member_palettes+32,x
    inx
    cpx.w #$0060
    bne .L1
    rts

; @routine C1:CBCE BattleGfxAnimTakeLayerAPalette
; WHAT IT DOES: Script command: gives the animation the palette at $7E60.
; HOW: Far call to the routine in the next bank, which copies it to $7FC0.
; WAITS: no.
; Entry: nothing. Exit: A as that routine leaves it.
    %at($C1CBCE, $C1CB7F)
BattleGfxAnimTakeLayerAPalette:
    jsl BattleGfxAnimationTakesLayerPalette
    rts

; @routine C1:CBD3 BattleGfxAnimLoadPictureColoursB
; WHAT IT DOES: Script command: loads the second palette of the picture chosen by $6169
; into the last sprite palette.
; HOW: Far call; 32 bytes from D2:7840 on go to $7FE0 and its clean copy.
; WAITS: no.
; Entry: nothing. Exit: A as that routine leaves it.
    %at($C1CBD3, $C1CB84)
BattleGfxAnimLoadPictureColoursB:
    jsl BattleGfxLoadPictureSpriteColours
    rts

; @routine C1:CBDD BattleGfxAnimRandomPaletteOften
; WHAT IT DOES: Script command: gives the animation one of eight palettes at random, each
; eighth frame.
; HOW: Far call to the routine in the next bank.
; WAITS: no.
; Entry: acc is passed on, high byte 0. Exit: A as that routine leaves it.
    %at($C1CBDD, $C1CB8E)
BattleGfxAnimRandomPaletteOften:
    jsl BattleGfxRandomAnimationColours
    rts

; @routine C1:CF7C BattleGfxAnimRandomPalette
; WHAT IT DOES: Script command: gives the animation's sprites one of eight palettes at
; random.
; HOW: The palettes' numbers are at C1:CF74.
; WAITS: no.
; Entry: acc: high byte 0. Exit: A as the palette loader leaves it.
    %at($C1CF7C, $C1CF2D)
BattleGfxAnimRandomPalette:
    jsr.w BattleGfxRandom
    and.b #$07
    tax
    lda.l random_anim_palettes,x
    jsr.w BattleGfxLoadSpriteAnimationColours
    rts

; @routine C1:D28A BattleGfxAnimCopyThreePalettes
; WHAT IT DOES: Script command: shows the first three sprite palettes in the place of the
; sixth to eighth.
; HOW: Copies 96 bytes from $7F00 to $7FA0.
; WAITS: no.
; Entry: nothing. Exit: the last byte copied.
    %at($C1D28A, $C1D23B)
BattleGfxAnimCopyThreePalettes:
    tdc
    tax
.L1:
    lda.w enemy_palettes,x
    sta.w member_palettes+32,x
    inx
    cpx.w #$0060
    bne .L1
    rts

; @routine C1:D38B BattleGfxAnimLoadHalfPalette
; WHAT IT DOES: Script command: loads eight colours into the first half of the fifth
; sprite palette.
; HOW: The parameter is a number in the list of animation palettes at D2:6000, 16 bytes
; each. Only the colours on show at $7F80 are written, not their clean copy.
; WAITS: no.
; Entry: acc: high byte 0; arg: 1, the parameter's place. Exit: 0.
    %at($C1D38B, $C1D33C)
BattleGfxAnimLoadHalfPalette:
    lda.b [anim_script_at],y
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
    sta.w member_palettes,y
    inx
    inx
    iny
    iny
    cpy.w #$0010
    bne .L1
    tdc
    sep #$20
    jmp.w BattleGfxAnimSkipOne

; @routine C1:D439 BattleGfxAnimLoadLayerAPalette
; WHAT IT DOES: Script command: loads the first animation layer's palette.
; HOW: The parameter is its number in the list at D2:6000; the loader writes $7E60 on
; and the clean copy.
; WAITS: no.
; Entry: acc: high byte 0; arg: 1, the parameter's place. Exit: A as the loader leaves
; it.
    %at($C1D439, $C1D3EA)
BattleGfxAnimLoadLayerAPalette:
    lda.b [anim_script_at],y
    jsr.w BattleGfxLoadLayer1AnimationColours
    jmp.w BattleGfxAnimSkipOne

; @routine C1:D441 BattleGfxAnimLoadLayerBPalette
; WHAT IT DOES: Script command: loads the second animation layer's palette.
; HOW: The parameter is its number in the list at D2:6000; the loader writes $7E20 on
; and the clean copy.
; WAITS: no.
; Entry: acc: high byte 0; arg: 1, the parameter's place. Exit: A as the loader leaves
; it.
    %at($C1D441, $C1D3F2)
BattleGfxAnimLoadLayerBPalette:
    lda.b [anim_script_at],y
    jsr.w BattleGfxLoadLayer3AnimationColours
    jmp.w BattleGfxAnimSkipOne

; @routine C1:D449 BattleGfxAnimLoadSpritePalette
; WHAT IT DOES: Script command: loads the palette of the animation's sprites.
; HOW: The parameter is its number in the list at D2:6000; the loader writes $7F60 on
; and the clean copy.
; WAITS: no.
; Entry: acc: high byte 0; arg: 1, the parameter's place. Exit: A as the loader leaves
; it.
    %at($C1D449, $C1D3FA)
BattleGfxAnimLoadSpritePalette:
    lda.b [anim_script_at],y
    jsr.w BattleGfxLoadSpriteAnimationColours
    jmp.w BattleGfxAnimSkipOne

; @routine C1:D674 BattleGfxAnimLoadPictureColours
; WHAT IT DOES: Script command: loads the first palette of the picture chosen by $6169.
; HOW: $6169 is an offset into the palettes at D2:7820; 32 bytes go to the colours on
; show at $7E60 and their clean copy at $7C60.
; WAITS: no.
; Entry: nothing. Exit: the last byte copied.
    %at($C1D674, $C1D625)
BattleGfxAnimLoadPictureColours:
    ldx.w picture_colours
    tdc
    tay
.L1:
    lda.l enemy_palette_colours,x
    sta.w layer_palettes,y
    sta.w layer_palettes_copy,y
    inx
    iny
    cpy.w #$0020
    bne .L1
    rts
