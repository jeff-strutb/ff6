; The palettes of battle animations.

; @routine C1:9BD4 BattleGfxLoadSpriteAnimationColours
; WHAT IT DOES: Loads the 8 colours of an animation's sprites.
; HOW: Into both halves of sprite palette 3, in the working palettes and in the ones
; that are kept to go back to. Greyed when the battle is shown in grey.
; WAITS: no.
; Entry: palette number, 8 colours each from D2:6000. Exit: 0.
    %at($C19BD4, $C19B85)
BattleGfxLoadSpriteAnimationColours:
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
    sta.w battle_colours_kept+352,y
    sta.w animation_palette_half_b,y
    sta.w battle_colours_kept+368,y
    inx
    inx
    iny
    iny
    cpy.w #$0010
    bne .L1
    tdc
    sep #$20
    lda.w pause_forbidden
    beq .L2
    ldx.w #$0160
    stx.b display_scratch_5
    ldx.w #$0180
    stx.b display_scratch_6
    jsl BattleGfxColoursToOneTint
.L2:
    rts

; @routine C1:9C0D BattleGfxLoadUpperSpriteColours
; WHAT IT DOES: Loads the upper 8 colours of sprite palette 3 from the short list at C2:B07D.
; HOW: 16 bytes, into the working palettes only.
; WAITS: no.
; Entry: number in the list, in the low byte; the high byte is 0. Exit: the last byte copied.
    %at($C19C0D, $C19BBE)
BattleGfxLoadUpperSpriteColours:
    asl a
    asl a
    asl a
    asl a
    tax
    tdc
    tay
.L1:
    lda.l short_colour_list,x
    sta.w animation_palette_half_b,y
    iny
    inx
    cpy.w #$0010
    bne .L1
    rts

; @routine C1:9C23 BattleGfxLoadLayer1AnimationColours
; WHAT IT DOES: Loads the 8 colours of an animation drawn on background layer 1.
; HOW: Into both halves of background palettes 3 and 4, in the working palettes and in
; the kept ones, so that all four halves show the same colours. Only palette 3 is greyed.
; WAITS: no.
; Entry: palette number, 8 colours each from D2:6000. Exit: 0.
    %at($C19C23, $C19BD4)
BattleGfxLoadLayer1AnimationColours:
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
    sta.w layer_palettes,y
    sta.w layer_palettes+16,y
if !JP == 0
    sta.w layer_palettes+32,y
else
    sta.w jp_layer_palettes+32,y
endif
    sta.w layer_palettes+48,y
    sta.w layer_palettes_copy,y
    sta.w layer_palettes_copy+16,y
    sta.w layer_palettes_copy+32,y
    sta.w layer_palettes_copy+48,y
    inx
    inx
    iny
    iny
    cpy.w #$0010
    bne .L1
    tdc
    sep #$20
    lda.w pause_forbidden
    beq .L2
    ldx.w #$0060
    stx.b display_scratch_5
    ldx.w #$0080
    stx.b display_scratch_6
    jsl BattleGfxColoursToOneTint
.L2:
    rts

; @routine C1:9C68 BattleGfxLoadLayer3AnimationColours
; WHAT IT DOES: Loads the 4 colours of an animation drawn on background layer 3.
; HOW: Into the four colour palette 4, in the working palettes and in the kept ones; the
; same palette serves the message line. Then goes on into the greying.
; WAITS: no.
; Entry: palette number, 8 colours each from D2:6000, of which 4 are taken. Exit: 0.
    %at($C19C68, $C19C19)
BattleGfxLoadLayer3AnimationColours:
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
    sta.w battle_colours+32,y
    sta.w battle_colours_kept+32,y
    inx
    inx
    iny
    iny
    cpy.w #$0008
    bne .L1
    tdc
    sep #$20

; @routine C1:9C87 BattleGfxGreyLayer3Colours
; WHAT IT DOES: Greys the four colours of layer 3's palette 4 when the battle is shown in grey.
; HOW: $628A tells; the greying takes byte offsets $20 to $28 of the palettes.
; WAITS: no.
; Entry: only the high byte of `kept` counts. Exit: that high byte with 0 below, or 0
; after greying.
    %at($C19C87, $C19C38)
BattleGfxGreyLayer3Colours:
    lda.w pause_forbidden
    beq .L1
    ldx.w #$0020
    stx.b display_scratch_5
    ldx.w #$0028
    stx.b display_scratch_6
    jsl BattleGfxColoursToOneTint
.L1:
    rts
