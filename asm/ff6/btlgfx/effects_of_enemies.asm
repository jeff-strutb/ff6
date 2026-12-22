; The screen effects of the enemies' attacks, and of the lores and dances that share
; them.

; @routine C2:EB1D BattleGfxEffectWaveCannon
; WHAT IT DOES: Effect $76, for WaveCannon: layer 1 seen through the window.
; HOW: Layer 2 and the sprites added to layer 1.
; WAITS: for line 160.
; Entry: nothing. Exit: nothing.
    %at($C2EB1D, $C2EADF)
BattleGfxEffectWaveCannon:
    jsr.w BattleGfxShutWindows
    lda.b #$3C
    sta.l W12SEL
    stz.w effect_window_shape
    jmp.w BattleGfxBlend1With2Sprites

; @routine C2:EB2C BattleGfxEffectHyperDrive
; WHAT IT DOES: Effect $72, for HyperDrive: as Ultima, with the animation six times at once
; on each target.
; HOW: Effect $22, layer 1's animation let go again, then effect $32.
; WAITS: for line 160.
; Entry: nothing. Exit: nothing.
    %at($C2EB2C, $C2EAEE)
BattleGfxEffectHyperDrive:
    jsr.w BattleGfxEffectDispel
    stz.w layer1_animation_held
    jmp.w BattleGfxEffectUltima

; @routine C2:EC52 BattleGfxEffectForceField
; WHAT IT DOES: Effect $65, for ForceField: layer 3 seen through a window of shape 6.
; HOW: The window only.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C2EC52, $C2EC14)
BattleGfxEffectForceField:
    jsr.w BattleGfxShutWindows
    lda.b #$06
    sta.w effect_window_shape
    lda.b #$CC
    sta.l W34SEL
    rts

; @routine C2:ED8E BattleGfxEffectFlareStar
; WHAT IT DOES: Effect $61, for Flare Star: layers 1 and 3 seen through the window.
; HOW: Layer 1 added to layer 3; two effect records for each figure. The window keeps the
; shape it had.
; WAITS: for line 160.
; Entry: nothing. Exit: nothing.
    %at($C2ED8E, $C2ED50)
BattleGfxEffectFlareStar:
    jsr.w BattleGfxBlend3With1
    jsr.w BattleGfxShutWindows
    lda.b #$3C
    sta.l W12SEL
    lda.b #$CC
    sta.l W34SEL
    jmp.w BattleGfxTwoEffectRecords

; @routine C2:EDA3 BattleGfxEffectGoner
; WHAT IT DOES: Effect $60, for Goner: the window shut and of shape 0.
; HOW: No layer is put into the window here; two effect records for each figure.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C2EDA3, $C2ED65)
BattleGfxEffectGoner:
    jsr.w BattleGfxShutWindows
    stz.w effect_window_shape
    jmp.w BattleGfxTwoEffectRecords

; @routine C2:EDF5 BattleGfxEffectChocobop
; WHAT IT DOES: Effect $5E, for Chocobop and L.4 Flare: the animation twice on each target.
; HOW: One copy, four frames later; layer 2 and the sprites added to layer 1.
; WAITS: for line 160.
; Entry: nothing. Exit: nothing.
    %at($C2EDF5, $C2EDB7)
BattleGfxEffectChocobop:
    jsr.w BattleGfxBlend1With2Sprites
    lda.b #$04
    jmp.w BattleGfxTrailOne

; @routine C2:EDFD BattleGfxEffectTrain
; WHAT IT DOES: Effect $5D, for GrandTrain and Train: layer 3 seen through the window.
; HOW: Layer 2 and the sprites added to layers 1 and 3.
; WAITS: for line 160.
; Entry: nothing. Exit: nothing.
    %at($C2EDFD, $C2EDBF)
BattleGfxEffectTrain:
    stz.w effect_window_shape
    jsr.w BattleGfxShutWindows
    lda.b #$CC
    sta.l W34SEL
    jmp.w BattleGfxBlend13With2Sprites

; @routine C2:EE0C BattleGfxEffectMissile
; WHAT IT DOES: Effect $5C, for TekMissile, CleanSweep, Launcher and Missile: layer 1's
; animation three times, seen in the first 72 lines only.
; HOW: The window is opened there. The third loose slot is copied twice, and the three
; wait 8, 16 and 24 frames. Layer 2 and the sprites are added to layer 1.
; WAITS: for line 160.
; Entry: nothing. Exit: nothing.
    %at($C2EE0C, $C2EDCE)
BattleGfxEffectMissile:
    jsr.w BattleGfxShutWindows
    lda.b #$3C
    sta.l W12SEL
    ldx.w #$0120
    jsr.w BattleGfxOpenWindowLines
    jsr.w BattleGfxCopyLooseSlot
    lda.b #$08
    sta.w slot_82_countdown
    lda.b #$10
    sta.w slot_83_countdown
    lda.b #$18
    sta.w slot_84_countdown
    jmp.w BattleGfxBlend1With2Sprites

; @routine C2:EE30 BattleGfxEffectAtMembersFacing
; WHAT IT DOES: Effect $59: animations that start at the members, facing the way the
; formation asks, with the members turned to match.
; HOW: In a pincer attack all four face one way: 0 if any enemy that is there and shown
; stands on the left, else 1, which mirrors the members too. In a side attack only the
; animations of the last two members are turned round.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C2EE30, $C2EDF2)
BattleGfxEffectAtMembersFacing:
    jsr.w BattleGfxStartAtTarget
    lda.w battle_formation_kind
    cmp.b #$02
    bne .L3
    lda.w enemies_in_battle
    and.w enemies_shown
    and.w enemies_on_left
    beq .L1
    tdc
    bra .L2
.L1:
    lda.b #$01
.L2:
    sta.w slot_facing
    sta.w slot_8_facing
    sta.w slot_16_facing
    sta.w slot_24_facing
    ror a
    ror a
    ror a
    and.b #$40
    sta.w member_flips
    sta.w member_1_flips
    sta.w member_2_flips
    sta.w member_3_flips
    rts
.L3:
    lda.w battle_formation_kind
    cmp.b #$03
    bne .L4
    inc.w slot_16_facing
    inc.w slot_24_facing
.L4:
    rts

; @routine C2:EE76 BattleGfxEffectDeltaHit
; WHAT IT DOES: Effect $5B, for Delta Hit and Evil Toot: layer 1's animation three times,
; seen through the window.
; HOW: The third loose slot is copied twice; three effect records for each figure; layer 2
; and the sprites added to layer 1.
; WAITS: for line 160.
; Entry: nothing. Exit: nothing.
    %at($C2EE76, $C2EE38)
BattleGfxEffectDeltaHit:
    jsr.w BattleGfxCopyLooseSlot
    lda.b #$03
    jsr.w BattleGfxSetEffectRecords
    jsr.w BattleGfxShutWindows
    lda.b #$3C
    sta.l W12SEL
    stz.w effect_window_shape
    jmp.w BattleGfxBlend1With2Sprites

; @routine C2:EEDE BattleGfxEffectConfuser
; WHAT IT DOES: Effect $54, for Confuser, 50 Gs and Revenger: layer 3 seen through the
; window, layer 1 with small tiles.
; HOW: Layers 1 and 3 mixed half and half with layer 2 and the sprites.
; WAITS: for line 160.
; Entry: nothing. Exit: nothing.
    %at($C2EEDE, $C2EEA0)
BattleGfxEffectConfuser:
    jsr.w BattleGfxBlendHalf13With2Sprites
    jsr.w BattleGfxShutWindows
    lda.b #$CC
    sta.l W34SEL
    stz.w effect_window_shape
    lda.w battle_mode_top
    and.b #$EF
    sta.w battle_mode_top
    rts

; @routine C2:EEF6 BattleGfxEffectGravBomb
; WHAT IT DOES: Effect $53, for Grav Bomb: the animation six times on each target, layer
; 1's held back.
; HOW: Five copies, two frames apart; layer 1 mixed half and half with layer 2 and the
; sprites.
; WAITS: for line 160.
; Entry: nothing. Exit: nothing.
    %at($C2EEF6, $C2EEB8)
BattleGfxEffectGravBomb:
    jsr.w BattleGfxBlendHalf1With2Sprites
    inc.w layer1_animation_held
    lda.b #$02

; @routine C2:EF1F BattleGfxEffectSnare
; WHAT IT DOES: Effect $50, for Snare: layer 1 behind the figures, seen through a window of
; shape 6.
; HOW: Layer 2 added to layer 1. The first 32 entries of the map lose their priority and
; all figures are put in front.
; WAITS: for line 160.
; Entry: nothing. Exit: nothing.
    %at($C2EF1F, $C2EEE1)
BattleGfxEffectSnare:
    jsr.w BattleGfxBlend1With2
    tdc
    tax
.L1:
    lda.l layer1_frame_maps+1,x
    and.b #$DF
    sta.l layer1_frame_maps+1,x
    inx
    inx
    cpx.w #$0040
    bne .L1
    jsl BattleGfxFiguresOverFar
    jsr.w BattleGfxShutWindows
    lda.b #$3C
    sta.l W12SEL
    lda.b #$06
    sta.w effect_window_shape
    rts

; @routine C2:EF59 BattleGfxEffectCaveIn
; WHAT IT DOES: Effect $4D, for Cave In, Snowball and Lode Stone: the animation three times
; on each target.
; HOW: Two copies, 16 frames apart.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C2EF59, $C2EF1B)
BattleGfxEffectCaveIn:
    lda.b #$10

; @routine C2:EF67 BattleGfxEffectLandSlide
; WHAT IT DOES: Effect $4C, for Land Slide: the animation eight times on each target, layer
; 1 seen through a window of shape 3.
; HOW: Effect $16, seven copies six frames apart, and the sprites added to layer 1.
; WAITS: for line 160.
; Entry: nothing. Exit: nothing.
    %at($C2EF67, $C2EF29)
BattleGfxEffectLandSlide:
    jsr.w BattleGfxEffectRemedy
    lda.b #$06
    sta.b display_scratch_12
    lda.b #$07
    jsr.w BattleGfxCopyTargetSlots
    lda.b #$08
    jsr.w BattleGfxSetEffectRecords
    jmp.w BattleGfxBlend1WithSprites

; @routine C2:EF7B BattleGfxEffectSpecter
; WHAT IT DOES: Effect $4B, for Specter: layer 1 shows the picture of the member who acts,
; with the animation eight times on each target.
; HOW: Effect $4A. Then in two maps the first 32 entries, but for those with the empty tile
; $EE, move on by four tiles for each member before him and to the tiles from $200 on, and
; his colours go to the layer's palette. Layer 1 is mixed half and half with layer 2 and
; the sprites.
; WAITS: for line 160.
; Entry: nothing. Exit: nothing.
    %at($C2EF7B, $C2EF3D)
BattleGfxEffectSpecter:
    jsr.w BattleGfxEffectElfFire
    jsl BattleGfxFindActorFar
    tdc
    tax
    lda.b display_scratch_1
    asl a
    asl a
    sta.b display_scratch_2
.L1:
    lda.l layer1_frame_maps,x
    cmp.b #$EE
    beq .L2
    clc
    adc.b display_scratch_2
    sta.l layer1_frame_maps,x
    sta.l layer1_frame_maps+512,x
    lda.l layer1_frame_maps+1,x
    ora.b #$02
    sta.l layer1_frame_maps+1,x
    lda.l layer1_frame_maps+513,x
    ora.b #$02
    sta.l layer1_frame_maps+513,x
.L2:
    inx
    inx
    cpx.w #$0040
    bne .L1
    lda.b display_scratch_1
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
    inx
    iny
    cpy.w #$0020
    bne .L3
    jmp.w BattleGfxBlendHalf1With2Sprites

; @routine C2:EFD2 BattleGfxEffectElfFire
; WHAT IT DOES: Effect $4A, for Elf Fire and Fire Wall: the animation eight times on each
; target.
; HOW: Seven copies, one frame apart; the sprites added to layer 2.
; WAITS: for line 160.
; Entry: nothing. Exit: nothing.
    %at($C2EFD2, $C2EF94)
BattleGfxEffectElfFire:
    jsr.w BattleGfxBlend2WithSprites
    lda.b #$01
    sta.b display_scratch_12
    lda.b #$07
    jsr.w BattleGfxCopyTargetSlots
    lda.b #$08
    jmp.w BattleGfxSetEffectRecords

; @routine C2:EFE3 BattleGfxEffectAntlion
; WHAT IT DOES: Effect $49, for Antlion and Lifeshaver: layer 1 behind the figures.
; HOW: As Snare without the window, for the first 16 entries of the map.
; WAITS: for line 160.
; Entry: nothing. Exit: nothing.
    %at($C2EFE3, $C2EFA5)
BattleGfxEffectAntlion:
    jsr.w BattleGfxBlend1With2
    tdc
    tax
.L1:
    lda.l layer1_frame_maps+1,x
    and.b #$DF
    sta.l layer1_frame_maps+1,x
    inx
    inx
    cpx.w #$0020
    bne .L1
    jsl BattleGfxFiguresOverFar
    rts
