; Screen effects that single out a figure: they put who is struck, or who acts, on a layer
; of its own so that the effect can change it, or let figures stand before or behind the
; animation.

; @routine C2:EA65 BattleGfxEffectTargetOnLayer1Text
; WHAT IT DOES: Effect $7C: the figure that is struck on layer 1, layer 3 in front.
; HOW: C2:F8D1, then the bit of layer 3.
; WAITS: as C2:F8D1.
; Entry: nothing. Exit: nothing.
    %at($C2EA65, $C2EA27)
BattleGfxEffectTargetOnLayer1Text:
    jsr.w BattleGfxEffectTargetOnLayer1
    lda.w battle_mode_top
    ora.b #$08
    sta.w battle_mode_top
    rts

; @routine C2:EA71 BattleGfxEffectTargetHiddenOnLayer1
; WHAT IT DOES: Effect $7B: as effect $7C, with layer 1 off the main screen.
; HOW: Takes the layer off after line 160, and C2:F8D1 leaves it off.
; WAITS: as C2:F8D1.
; Entry: nothing. Exit: nothing.
    %at($C2EA71, $C2EA33)
BattleGfxEffectTargetHiddenOnLayer1:
    jsr.w BattleGfxWaitLine160
    lda.w battle_main_layers
    and.b #$FE
    sta.w battle_main_layers
    jsr.w BattleGfxEffectTargetOnLayer1
    lda.w battle_mode_top
    ora.b #$08
    sta.w battle_mode_top
    rts

; @routine C2:EACB BattleGfxEffectActorOnLayer1
; WHAT IT DOES: Effect $77: readies layer 1 for the figure of the member who acts.
; HOW: As C2:F8D1 does for a member who is struck, without the wait for line 160.
; WAITS: for the frames of the transfers, and for line 160 at the end.
; Entry: nothing. Exit: nothing.
    %at($C2EACB, $C2EA8D)
BattleGfxEffectActorOnLayer1:
    stz.w draw_figures_way
    jsl BattleGfxFiguresOverFar
    jsl BattleGfxFrameStepFar
    jsl BattleGfxClearLayer3MapFar
    jsl BattleGfxFindActorFar
    pha
    lda.w battle_main_layers
    pha
    and.b #$FE
    sta.w battle_main_layers
    lda.w battle_mode_top
    and.b #$E7
    ora.b #$50
    sta.w battle_mode_top
    jsl BattleGfxClearEnemyLayerFar
    pla
    sta.w battle_main_layers
    pla
    and.b #$03
    asl a
    asl a
    asl a
    asl a
    asl a
    tax
    tdc
    tay
.L1:
    lda.w member_palettes,x
    sta.w layer_palettes,y
    iny
    inx
    cpy.w #$0020
    bne .L1
    lda.w animation_screen_effect
    and.b #$7F
    sta.w animation_screen_effect
    jmp.w BattleGfxBlend1With3

; @routine C2:EB87 BattleGfxEffectSoulOut
; WHAT IT DOES: Effect $73, for Soul Out: as Doom, with the animation four times on each
; target, all at once, and layer 1's held back.
; HOW: Effect $27, then three copies without a delay.
; WAITS: as effect $27.
; Entry: nothing. Exit: nothing.
    %at($C2EB87, $C2EB49)
BattleGfxEffectSoulOut:
    jsr.w BattleGfxEffectDoom
    tdc
    inc.w layer1_animation_held
    jmp.w BattleGfxTrailThreeBlend2

; @routine C2:EB97 BattleGfxEffectTargetLoses
; WHAT IT DOES: Effect $70: the figure that is struck on layer 1, with its animation six
; times at once; nothing plays on the layers if a struck member has bit 7 set at $2EC1.
; HOW: The copies, then C2:F8D1. The first two loose slots are ended in that case.
; WAITS: as C2:F8D1.
; Entry: nothing. Exit: nothing.
    %at($C2EB97, $C2EB59)
BattleGfxEffectTargetLoses:
    jsr.w BattleGfxEffectDispel
    jsr.w BattleGfxEffectTargetOnLayer1
    stz.w layer1_animation_held
    jsl BattleGfxPickTargetFar
    lda.b display_scratch_2
    bmi .L1
    and.b #$03
    asl a
    asl a
    asl a
    asl a
    asl a
    tax
    lda.w party_display_records+19,x
    bpl .L1
    stz.w slot_80_kind
    stz.w slot_81_kind
.L1:
    rts

; @routine C2:EBBC BattleGfxEffectSlow
; WHAT IT DOES: Effect $6F, for Slow: the animation four times on each target, and the
; figure that is struck on layer 1.
; HOW: Effect $47, then C2:F8D1.
; WAITS: as C2:F8D1.
; Entry: nothing. Exit: nothing.
    %at($C2EBBC, $C2EB7E)
BattleGfxEffectSlow:
    jsr.w BattleGfxEffectMute
    jmp.w BattleGfxEffectTargetOnLayer1

; @routine C2:EC4B BattleGfxEffectMirager
; WHAT IT DOES: Effect $66, for Mirager: the figure that is struck on layer 1, the
; animation of that layer held back.
; HOW: C2:F8D1, then $60AC.
; WAITS: as C2:F8D1.
; Entry: nothing. Exit: nothing.
    %at($C2EC4B, $C2EC0D)
BattleGfxEffectMirager:
    jsr.w BattleGfxEffectTargetOnLayer1
    inc.w layer1_animation_held
    rts

; @routine C2:ED6E BattleGfxEffectActingEnemyOnLayer1
; WHAT IT DOES: Effect $62, for Mind Blast, Seize and Zinger: puts the enemy who acts on
; layer 1.
; HOW: As C2:F305 with the other figure.
; WAITS: for the frames of the transfers.
; Entry: nothing. Exit: nothing.
    %at($C2ED6E, $C2ED30)
BattleGfxEffectActingEnemyOnLayer1:
    jsl BattleGfxFiguresOverFar
    stz.w draw_figures_way
    jsl BattleGfxFrameStepFar
    jsl BattleGfxTargetUnderFar
    lda.w battle_mode_top
    and.b #$EF
    sta.w battle_mode_top
    jsl BattleGfxFindActorFar
    lda.b display_scratch_1
    jmp.w BattleGfxEnemyOntoLayer1

; @routine C2:EE8D BattleGfxEffectSlimer
; WHAT IT DOES: Effect $5A, for Slimer: as Mantra, with window shape 8 and layer 2 added
; as well.
; HOW: Effect $0E, then the two changes.
; WAITS: for line 160.
; Entry: nothing. Exit: nothing.
    %at($C2EE8D, $C2EE4F)
BattleGfxEffectSlimer:
    jsr.w BattleGfxEffectMantra
    jsr.w BattleGfxBlend1With2Sprites
    lda.b #$08
    sta.w effect_window_shape
    rts

; @routine C2:EE99 BattleGfxEffectClear
; WHAT IT DOES: Effect $58, for Clear: the figure that is struck on layer 1, layer 3 in
; front with layers 1 and 2 and the sprites added to it.
; HOW: C2:F8D1, then the changes.
; WAITS: as C2:F8D1.
; Entry: nothing. Exit: nothing.
    %at($C2EE99, $C2EE5B)
BattleGfxEffectClear:
    jsr.w BattleGfxEffectTargetOnLayer1
    lda.w battle_mode_top
    ora.b #$08
    sta.w battle_mode_top
    jmp.w BattleGfxBlend3With12Sprites

; @routine C2:EEBD BattleGfxEffectXfer
; WHAT IT DOES: Effect $55, for X-fer: as Clear, with layer 3 seen through a window of
; shape 3 and the animation six times on each target.
; HOW: C2:F8D1, the window, five copies two frames apart, and the colour arithmetic.
; WAITS: as C2:F8D1.
; Entry: nothing. Exit: nothing.
    %at($C2EEBD, $C2EE7F)
BattleGfxEffectXfer:
    jsr.w BattleGfxEffectTargetOnLayer1
    jsr.w BattleGfxShutWindows
    lda.b #$CC
    sta.l W34SEL
    lda.b #$03
    sta.w effect_window_shape
    lda.w battle_mode_top
    ora.b #$08
    sta.w battle_mode_top
    lda.b #$02
    jsr.w BattleGfxTrailFive
    jmp.w BattleGfxBlend3With12Sprites

; @routine C2:EFFE BattleGfxEffectHarvester
; WHAT IT DOES: Effect $48, for Harvester and Scar Beam: the animation several times, over
; the figures whose feet are above line 96.
; HOW: Copies by the number of targets, 16 frames apart; everybody goes to the front and
; the far ones back.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C2EFFE, $C2EFC0)
BattleGfxEffectHarvester:
    lda.b #$10
    jsr.w BattleGfxTrailShare
    jsl BattleGfxFiguresOverFar
    ldx.w #$0060
    jsl BattleGfxFiguresAboveUnderFar
    rts

; @routine C2:F2B9 BattleGfxEffectRegen
; WHAT IT DOES: Effect $24, for Antdot, Regen and Star Prism: the animation six times on
; each target, and the figure that is struck on layer 1.
; HOW: Effect $14, then C2:F8D1.
; WAITS: as C2:F8D1.
; Entry: nothing. Exit: nothing.
    %at($C2F2B9, $C2F27B)
BattleGfxEffectRegen:
    jsr.w BattleGfxEffectLife
    jmp.w BattleGfxEffectTargetOnLayer1

; @routine C2:F2BF BattleGfxEffectDarkenThroughLayer3
; WHAT IT DOES: Effect $08: the figure that is struck on layer 1, and layer 3, seen
; through the window, darkened by all the others.
; HOW: C2:F8D1; then layers 1 and 2 and the sprites are taken away from layer 3, whose map
; is cleared once more and put in front with big tiles. Layer 2's scroll starts at 0 and
; layer 3's animation is held back.
; WAITS: as C2:F8D1.
; Entry: nothing. Exit: nothing.
    %at($C2F2BF, $C2F281)
BattleGfxEffectDarkenThroughLayer3:
    jsr.w BattleGfxEffectTargetOnLayer1
    ldx.w #$8402
    stx.b display_scratch_1
    lda.b #$13
    jsl BattleGfxSetColourMathFar
    jsr.w BattleGfxShutWindows
    lda.b #$CC
    sta.l W34SEL
    stz.w effect_window_shape
    jsl BattleGfxClearLayer3MapFar
    lda.w battle_mode_top
    ora.b #$48
    sta.w battle_mode_top
    tdc
    tax
    stx.w scroll_table_c
    stx.w scroll_table_c+2
    inc.w layer3_animation_held
    rts

; @routine C2:F2F1 BattleGfxActorInFront
; WHAT IT DOES: Puts the member who acts before all layers.
; HOW: His sprite priority becomes 3. Nothing is done for an enemy.
; WAITS: no.
; Entry: only the high byte of `kept` counts, 0. Exit: that high byte; the low one is $30,
; or the enemy's number.
    %at($C2F2F1, $C2F2B3)
BattleGfxActorInFront:
    jsl BattleGfxFindActorFar
    lda.b display_scratch_1
    bmi .L1
    asl a
    asl a
    asl a
    asl a
    asl a
    tay
    lda.b #$30
    sta.w member_priority,y
.L1:
    rts

; @routine C2:F305 BattleGfxEffectStruckEnemyOnLayer1
; WHAT IT DOES: Effect $06: puts the enemy that is struck on layer 1.
; HOW: The figures' depth is set by where the target stands, then C2:F322 draws the enemy.
; WAITS: for the frames of the transfers.
; Entry: nothing. Exit: nothing.
    %at($C2F305, $C2F2C7)
BattleGfxEffectStruckEnemyOnLayer1:
    jsl BattleGfxFiguresOverFar
    stz.w draw_figures_way
    jsl BattleGfxFrameStepFar
    jsl BattleGfxTargetUnderFar
    lda.w battle_mode_top
    and.b #$EF
    sta.w battle_mode_top
    jsl BattleGfxPickTargetFar
    lda.b display_scratch_2

; @routine C2:F322 BattleGfxEnemyOntoLayer1
; WHAT IT DOES: Draws one enemy alone on layer 1, the member who acts before it.
; HOW: The mask at $60AB takes the enemy out of the others' drawing. Two effect records
; are drawn for each figure.
; WAITS: for the frames of the transfers.
; Entry: the enemy, 4 to 9, bit 7 not looked at; the high byte 0. Exit: nothing.
    %at($C2F322, $C2F2E4)
BattleGfxEnemyOntoLayer1:
    and.b #$7F
    sec
    sbc.b #$04
    jsr.w BattleGfxEnemyBit
    pha
    jsl BattleGfxDrawEnemiesOnLayerFar
    jsr.w BattleGfxActorInFront
    jsl BattleGfxSendEnemyLayerFar
    jsl BattleGfxFrameStepFar
    pla
    eor.b #$FF
    sta.w enemies_drawn_mask
    lda.w animation_screen_effect
    and.b #$7F
    sta.w animation_screen_effect
    lda.b #$02
    sta.w effect_records_enemy
    sta.w effect_records_member
    rts

; @routine C2:F351 BattleGfxEffectQuake
; WHAT IT DOES: Effect $29, for Quake: as Imp, with window shape 6 and layer 1's animation
; running.
; HOW: Effect $1F, then the two changes.
; WAITS: for line 160.
; Entry: nothing. Exit: nothing.
    %at($C2F351, $C2F313)
BattleGfxEffectQuake:
    jsr.w BattleGfxEffectImp
    lda.b #$06
    sta.w effect_window_shape
    stz.w layer1_animation_held
    rts

; @routine C2:F35D BattleGfxEffectImp
; WHAT IT DOES: Effect $1F, for Imp: the figure that is struck stands before layer 1,
; whose animation is held back and seen through the window.
; HOW: The sprites are added to layer 2; the target gets sprite priority 3.
; WAITS: for line 160.
; Entry: nothing. Exit: nothing.
    %at($C2F35D, $C2F31F)
BattleGfxEffectImp:
    inc.w layer1_animation_held
    jsr.w BattleGfxBlend2WithSprites
    jsr.w BattleGfxShutWindows
    stz.w effect_window_shape
    lda.b #$3C
    sta.l W12SEL

; @routine C2:F36F BattleGfxTargetInFront
; WHAT IT DOES: Puts the figure that is struck before all layers.
; HOW: Sprite priority 3 for the enemy or the member.
; WAITS: no.
; Entry: only the high byte of `kept` counts, 0. Exit: that high byte, the low one the
; attribute written.
    %at($C2F36F, $C2F331)
BattleGfxTargetInFront:
    jsl BattleGfxPickTargetFar
    lda.b display_scratch_2
    bpl .L1
    and.b #$0F
    sec
    sbc.b #$04
    asl a
    tay
    lda.b #$31
    sta.w enemy_layer,y
    rts
.L1:
    and.b #$03
    asl a
    asl a
    asl a
    asl a
    asl a
    tay
    lda.b #$30
    sta.w member_priority,y
    rts

; @routine C2:F436 BattleGfxEffectAroundActor
; WHAT IT DOES: Effect $04: the animation on layer 1, seen through the window, goes behind
; the member who acts and before those nearer than him.
; HOW: Sets everybody's sprite priority by where he stands, his own back to the front.
; WAITS: for line 160.
; Entry: nothing. Exit: nothing.
    %at($C2F436, $C2F3F8)
BattleGfxEffectAroundActor:
    jsr.w BattleGfxBlend3With12Sprites
    jsr.w BattleGfxShutWindows
    lda.b #$3C
    sta.l W12SEL
    stz.w effect_window_shape
    jsl BattleGfxFiguresOverFar
    jsl BattleGfxFindActorFar
    lda.b display_scratch_1
    jsl BattleGfxFiguresFromUnderFar
    lda.b display_scratch_1
    and.b #$03
    asl a
    asl a
    asl a
    asl a
    asl a
    tay
    lda.b #$30
    sta.w member_priority,y
    lda.b #$02
    sta.w effect_records_enemy
    sta.w effect_records_member
    rts

; @routine C2:F748 BattleGfxEffectSpiraler
; WHAT IT DOES: Effect $0F, for W Wind and Spiraler: the animation on layer 1 before who
; acts, added to layer 2 and the sprites.
; HOW: Sets everybody's sprite priority by where he stands; layer 3 goes behind.
; WAITS: for line 160.
; Entry: nothing. Exit: nothing.
    %at($C2F748, $C2F703)
BattleGfxEffectSpiraler:
    jsr.w BattleGfxBlend1With2Sprites
    jsl BattleGfxFiguresOverFar
    jsl BattleGfxFindActorFar
    lda.b display_scratch_1
    jsl BattleGfxFiguresFromUnderFar
    lda.b #$02
    sta.w effect_records_enemy
    sta.w effect_records_member
    lda.w battle_mode_top
    and.b #$F7
    sta.w battle_mode_top
    rts

; @routine C2:F7A8 BattleGfxEffectStorm
; WHAT IT DOES: Effect $13, for Storm: as effect $0F, with layer 1 seen through a window
; of shape 0.
; HOW: The window first, then the figures' depth.
; WAITS: for line 160.
; Entry: nothing. Exit: nothing.
    %at($C2F7A8, $C2F763)
BattleGfxEffectStorm:
    jsr.w BattleGfxBlend1With2Sprites
    jsr.w BattleGfxShutWindows
    lda.b #$3C
    sta.l W12SEL
    stz.w effect_window_shape
    jsl BattleGfxFiguresOverFar
    jsl BattleGfxFindActorFar
    lda.b display_scratch_1
    jsl BattleGfxFiguresFromUnderFar
    lda.b #$02
    sta.w effect_records_enemy
    sta.w effect_records_member
    rts

; @routine C2:F7CE BattleGfxEffectMantra
; WHAT IT DOES: Effect $0E, for Mantra: the animation on layer 1 before who acts, seen
; through a window of shape 2, the sprites added to it.
; HOW: As effect $13.
; WAITS: for line 160.
; Entry: nothing. Exit: nothing.
    %at($C2F7CE, $C2F789)
BattleGfxEffectMantra:
    jsr.w BattleGfxBlend1WithSprites
    jsr.w BattleGfxShutWindows
    lda.b #$3C
    sta.l W12SEL
    jsl BattleGfxFiguresOverFar
    jsl BattleGfxFindActorFar
    lda.b display_scratch_1
    jsl BattleGfxFiguresFromUnderFar
    lda.b #$02
    sta.w effect_window_shape
    lda.b #$02
    sta.w effect_records_enemy
    sta.w effect_records_member
    rts

; @routine C2:F84E BattleGfxEffectDoom
; WHAT IT DOES: Effect $27, for Doom, Roulette and SabreSoul: puts the figure that is
; struck on layer 1 and adds layer 2 and the sprites to it.
; HOW: Nothing is done if everybody who is struck has an animation of his own. An enemy is
; drawn alone on the layer; for a member only his colours are loaded and layer 1 gets big
; tiles. The figure's sprite is put before all layers, and layer 3 behind.
; WAITS: for the frames of the transfers, and for line 160.
; Entry: nothing. Exit: nothing.
    %at($C2F84E, $C2F809)
BattleGfxEffectDoom:
    rep #$20
    lda.w targets_apart
    eor.w #$FFFF
    sta.b display_scratch_10
    lda.w targets_struck
    and.b display_scratch_10
    pha
    tdc
    sep #$20
    plx
    bne .L1
    rts
.L1:
    stz.w draw_figures_way
    jsl BattleGfxFiguresOverFar
    jsl BattleGfxFrameStepFar
    jsl BattleGfxTargetUnderFar
    jsl BattleGfxClearLayer3MapFar
    jsl BattleGfxPickTargetFar
    lda.b display_scratch_2
    bpl .L2
    and.b #$7F
    sec
    sbc.b #$04
    jsr.w BattleGfxEnemyBit
    jsl BattleGfxDrawEnemiesOnLayerFar
    jsl BattleGfxSendEnemyLayerFar
    jsl BattleGfxFrameStepFar
    bra .L4
.L2:
    and.b #$03
    asl a
    asl a
    asl a
    asl a
    asl a
    tax
    tdc
    tay
.L3:
    lda.w member_palettes,x
    sta.w layer_palettes,y
    iny
    inx
    cpy.w #$0020
    bne .L3
    lda.w battle_mode_top
    ora.b #$10
    sta.w battle_mode_top
.L4:
    lda.w animation_screen_effect
    and.b #$7F
    sta.w animation_screen_effect
    jsr.w BattleGfxTargetInFront
    jsl BattleGfxFrameStepFar
    lda.w battle_mode_top
    and.b #$F7
    ora.b #$40
    sta.w battle_mode_top
    jmp.w BattleGfxBlend1With2Sprites

; @routine C2:F8D1 BattleGfxEffectTargetOnLayer1
; WHAT IT DOES: Effect $1D, for Haste, Bserk, Joker Doom, Bum Rush, Dischord and
; WallChange, and the start of several others: puts the figure that is struck on layer 1.
; HOW: Clears layer 3's map. An enemy is drawn alone on layer 1 and taken out of the
; others' drawing by the mask at $60AB. For a member layer 1 is emptied and gets his
; colours. The layer is off the main screen while its map changes. Bit 7 of $627D, which
; asked for this, is cleared, and layer 3 is added to layer 1.
; WAITS: for the frames of the transfers, and for line 160.
; Entry: nothing. Exit: as C2:FA16.
    %at($C2F8D1, $C2F88C)
BattleGfxEffectTargetOnLayer1:
    stz.w draw_figures_way
    jsl BattleGfxFiguresOverFar
    jsl BattleGfxFrameStepFar
    jsl BattleGfxClearLayer3MapFar
    jsl BattleGfxPickTargetFar
    lda.b display_scratch_2
    bpl .L1
    and.b #$7F
    sec
    sbc.b #$04
    jsr.w BattleGfxEnemyBit
    pha
    sta.b display_scratch_3
    jsr.w BattleGfxWaitLine160
    lda.w battle_main_layers
    pha
    and.b #$FE
    sta.w battle_main_layers
    lda.b display_scratch_3
    jsl BattleGfxDrawEnemiesOnLayerFar
    jsl BattleGfxSendEnemyLayerFar
    jsl BattleGfxTargetUnderFar
    jsl BattleGfxFrameStepFar
    jsr.w BattleGfxWaitLine160
    lda.w battle_mode_top
    and.b #$E7
    sta.w battle_mode_top
    pla
    sta.w battle_main_layers
    pla
    eor.b #$FF
    sta.w enemies_drawn_mask
    jsl BattleGfxFrameStepFar
    bra .L3
.L1:
    pha
    jsr.w BattleGfxWaitLine160
    lda.w battle_main_layers
    pha
    and.b #$FE
    sta.w battle_main_layers
    lda.w battle_mode_top
    and.b #$E7
    ora.b #$50
    sta.w battle_mode_top
    jsl BattleGfxClearEnemyLayerFar
    pla
    sta.w battle_main_layers
    pla
    and.b #$03
    asl a
    asl a
    asl a
    asl a
    asl a
    tax
    tdc
    tay
.L2:
    lda.w member_palettes,x
    sta.w layer_palettes,y
    iny
    inx
    cpy.w #$0020
    bne .L2
.L3:
    lda.w animation_screen_effect
    and.b #$7F
    sta.w animation_screen_effect
    jmp.w BattleGfxBlend1With3

; @routine C2:FAA5 BattleGfxEnemyBit
; WHAT IT DOES: The bit of an enemy's number.
; HOW: From the list at C1:1A01.
; WAITS: no.
; Entry: the number, the high byte 0. Exit: the bit.
    %at($C2FAA5, $C2FA60)
BattleGfxEnemyBit:
    tax
    lda.l number_bits,x
    rts
