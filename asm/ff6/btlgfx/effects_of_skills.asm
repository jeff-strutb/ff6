; The screen effects of the party's skills, weapons and machines, and those that no spell,
; esper or named attack uses.

; @routine C2:EA43 BattleGfxEffectTrailTwoBlend
; WHAT IT DOES: Effect $7D: the animation three times on each target.
; HOW: Two copies, five frames apart; the sprites added to layer 2.
; WAITS: for line 160.
; Entry: nothing. Exit: nothing.
    %at($C2EA43, $C2EA05)
BattleGfxEffectTrailTwoBlend:
    lda.b #$05
    sta.b display_scratch_12
    lda.b #$02
    jsr.w BattleGfxCopyTargetSlots
    lda.b #$03
    jsr.w BattleGfxSetEffectRecords
    jmp.w BattleGfxBlend2WithSprites

; @routine C2:EABD BattleGfxEffectTrailThree
; WHAT IT DOES: Effect $78: the animation four times on each target.
; HOW: Three copies, three frames apart.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C2EABD, $C2EA7F)
BattleGfxEffectTrailThree:
    lda.b #$03
    sta.b display_scratch_12
    lda.b #$03
    jsr.w BattleGfxCopyTargetSlots
    lda.b #$04
    jmp.w BattleGfxSetEffectRecords

; @routine C2:EB91 BattleGfxEffectTrailFiveSlow
; WHAT IT DOES: Effect $71: the animation six times on each target.
; HOW: Five copies. The frames between them are the $10 that the colour arithmetic hands
; back; the sprites are added to layer 2.
; WAITS: for line 160.
; Entry: nothing. Exit: nothing.
    %at($C2EB91, $C2EB53)
BattleGfxEffectTrailFiveSlow:
    jsr.w BattleGfxBlend2WithSprites
    jmp.w BattleGfxTrailFive

; @routine C2:EBC2 BattleGfxEffectTigerBreak
; WHAT IT DOES: Effect $6E, for TigerBreak: picture $19B in the first of the party's
; colours.
; HOW: The picture goes to the upper place in video memory; 32 bytes from ED:6300 go to
; its palette and the copy. Layer 2 is added to layer 1.
; WAITS: for the frames the picture takes, and for line 160.
; Entry: nothing. Exit: nothing.
    %at($C2EBC2, $C2EB84)
BattleGfxEffectTigerBreak:
    ldx.w #$019B
    jsl BattleGfxShowPictureHighFar
    tdc
    tax
.L1:
    lda.l look_colours,x
    sta.w animation_palette_half_a,x
    sta.w battle_colours_kept+352,x
    inx
    cpx.w #$0020
    bne .L1
    jsr.w BattleGfxBlend1With2
    jmp.w BattleGfxTwoEffectRecords

; @routine C2:EF0A BattleGfxEffectBioBlast
; WHAT IT DOES: Effect $52, for Bio Blast: layer 1 seen through a window of shape 1.
; HOW: Layer 2 and the sprites added to layer 1.
; WAITS: for line 160.
; Entry: nothing. Exit: nothing.
    %at($C2EF0A, $C2EECC)
BattleGfxEffectBioBlast:
    jsr.w BattleGfxBlend1With2Sprites
    jsr.w BattleGfxShutWindows
    lda.b #$3C
    sta.l W12SEL
    lda.b #$01
    sta.w effect_window_shape
    rts

; @routine C2:EF1C BattleGfxEffectBoltEdge
; WHAT IT DOES: Effect $51, for Bolt Edge, Surge, Diffuser, Flash Rain, Engulf and Slide:
; layer 2 and the sprites added to layers 1 and 3.
; HOW: The colour arithmetic only.
; WAITS: for line 160.
; Entry: nothing. Exit: nothing.
    %at($C2EF1C, $C2EEDE)
BattleGfxEffectBoltEdge:
    jmp.w BattleGfxBlend13With2Sprites

; @routine C2:EF48 BattleGfxEffectKitty
; WHAT IT DOES: Effect $4F, for Kitty and Sneeze: the sprites added to layer 2.
; HOW: The colour arithmetic only.
; WAITS: for line 160.
; Entry: nothing. Exit: nothing.
    %at($C2EF48, $C2EF0A)
BattleGfxEffectKitty:
    jmp.w BattleGfxBlend2WithSprites

; @routine C2:EF4B BattleGfxEffectTekBeam
; WHAT IT DOES: Effect $4E, for Fire Beam, Bolt Beam, Ice Beam and Tek Laser: only the
; loose slots move at first, then the animation three times on each target.
; HOW: $99 holds back the figures' slots and $60AD layer 3's animation. Two copies, eight
; frames apart; layer 2 and the sprites added to layers 1 and 3.
; WAITS: for line 160.
; Entry: nothing. Exit: nothing.
    %at($C2EF4B, $C2EF0D)
BattleGfxEffectTekBeam:
    inc.w animation_last_slots_only
    inc.w layer3_animation_held
    jsr.w BattleGfxBlend13With2Sprites
    lda.b #$08
    jmp.w BattleGfxTrailTwo

; @routine C2:F392 BattleGfxEffectTrailShape4
; WHAT IT DOES: Effect $1E, which no attack's record names: the animation six times on
; each target, layer 1 seen through a window of shape 4 and held back.
; HOW: Five copies, eight frames apart; layer 2 and the sprites added to layer 1.
; WAITS: for line 160.
; Entry: nothing. Exit: nothing.
    %at($C2F392, $C2F354)
BattleGfxEffectTrailShape4:
    lda.b #$08
    sta.b display_scratch_12
    lda.b #$05
    jsr.w BattleGfxCopyTargetSlots
    lda.b #$06
    jsr.w BattleGfxSetEffectRecords
    jsr.w BattleGfxBlend1With2Sprites
    jsr.w BattleGfxShutWindows
    lda.b #$3C
    sta.l W12SEL
    lda.b #$04
    sta.w effect_window_shape
    inc.w layer1_animation_held
    rts

; @routine C2:F3B5 BattleGfxEffectTekBarrier
; WHAT IT DOES: Effect $20, for TekBarrier: the animation six times on each target, layers
; 1 and 3 seen through the window.
; HOW: Five copies, eight frames apart; layer 1 and the sprites added to layer 3.
; WAITS: for line 160.
; Entry: nothing. Exit: nothing.
    %at($C2F3B5, $C2F377)
BattleGfxEffectTekBarrier:
    lda.b #$08
    sta.b display_scratch_12
    lda.b #$05
    jsr.w BattleGfxCopyTargetSlots
    lda.b #$06
    jsr.w BattleGfxSetEffectRecords
    jsr.w BattleGfxBlend3With1Sprites
    jsr.w BattleGfxShutWindows
    lda.b #$3C
    sta.l W12SEL
    lda.b #$CC
    sta.l W34SEL
    stz.w effect_window_shape
    rts

; @routine C2:F3D9 BattleGfxEffectLayer3Window
; WHAT IT DOES: Effect $2C, which no attack's record names: layer 3 seen through the
; window.
; HOW: Layer 2 and the sprites added to layer 1. The window is set before the lines are
; shut, the other way round than elsewhere.
; WAITS: for line 160.
; Entry: nothing. Exit: nothing.
    %at($C2F3D9, $C2F39B)
BattleGfxEffectLayer3Window:
    jsr.w BattleGfxBlend1With2Sprites
    lda.b #$CC
    sta.l W34SEL
    jsr.w BattleGfxShutWindows
    stz.w effect_window_shape
    rts

; @routine C2:F46B BattleGfxEffectAuraBolt
; WHAT IT DOES: Effect $0C, for AuraBolt: layer 3 seen through the window, the animations
; of layers 1 and 3 held back.
; HOW: Layers 1 and 2 and the sprites added to layer 3; two effect records for each figure.
; WAITS: for line 160.
; Entry: nothing. Exit: nothing.
    %at($C2F46B, $C2F42D)
BattleGfxEffectAuraBolt:
    jsr.w BattleGfxBlend3With12Sprites
    jsr.w BattleGfxShutWindows
    lda.b #$CC
    sta.l W34SEL
    stz.w effect_window_shape
    inc.w layer1_animation_held
    inc.w layer3_animation_held
    lda.b #$02
    sta.w effect_records_enemy
    sta.w effect_records_member
    rts

; @routine C2:F489 BattleGfxEffectSpinEdge
; WHAT IT DOES: Effect $0A, for Spin Edge and Takedown: layer 1's animation held back.
; HOW: Layers 1 and 2 and the sprites added to layer 3; two effect records for each figure.
; WAITS: for line 160.
; Entry: nothing. Exit: nothing.
    %at($C2F489, $C2F44B)
BattleGfxEffectSpinEdge:
    jsr.w BattleGfxBlend3With12Sprites
    inc.w layer1_animation_held
    lda.b #$02
    sta.w effect_records_enemy
    sta.w effect_records_member
    rts

; @routine C2:F498 BattleGfxEffectPummelFar
; WHAT IT DOES: Effect $09 for callers in bank C1.
; HOW: Calls C2:F49C.
; WAITS: for line 160.
; Entry: nothing. Exit: as C2:F49C.
    %at($C2F498, $C2F45A)
BattleGfxEffectPummelFar:
    jsr.w BattleGfxEffectPummel
    rtl

; @routine C2:F49C BattleGfxEffectPummel
; WHAT IT DOES: Effect $09, for Pummel, Air Blade, Megahit and MoogleRush: eight effect
; records for each figure, layer 1's animation held back.
; HOW: Layer 2 and the sprites added to layer 1.
; WAITS: for line 160.
; Entry: nothing. Exit: as C1:AFFD, $12 in the low byte.
    %at($C2F49C, $C2F45E)
BattleGfxEffectPummel:
    inc.w layer1_animation_held
    lda.b #$08
    sta.w effect_records_enemy
    sta.w effect_records_member
    ldx.w #$0102
    stx.b display_scratch_1
    lda.b #$12
    jsl BattleGfxSetColourMathFar
    rts

; @routine C2:F5D2 BattleGfxEffectFormationEnemy
; WHAT IT DOES: Effect $2F: shows the picture of one of the formation's enemies on the
; layer.
; HOW: Sends an empty map, takes layer 1 off the main screen, and draws the enemy whose
; number among the six is in the fourth byte of the display command. In the American
; version bit 7 of that byte asks for an empty picture; the Japanese one does not look.
; WAITS: for the frames the picture takes.
; Entry: nothing. Exit: nothing.
    %at($C2F5D2, $C2F594)
BattleGfxEffectFormationEnemy:
    ldy.w #$2800
    jsl BattleGfxSendEmptyMapFar
    lda.w battle_main_layers
    and.b #$FE
    sta.w battle_main_layers
    ldy.w #$0003
    lda.b (display_command_pointer),y
if !JP == 0
    bpl .L1
    ldx.w #$FFFF
    bra .L2
endif
.L1:
    asl a
    tax
    rep #$20
    lda.w formation_enemy_numbers,x
    tax
    tdc
    sep #$20
if !JP == 0
.L2:
    jsl BattleGfxShowPictureOrNone
else
.L2:
    jsl BattleGfxShowEmptyPicture
endif
    jmp.w BattleGfxTwoEffectRecords

; @routine C2:F5FF BattleGfxEffectTrailHeld
; WHAT IT DOES: Effect $2E, which no attack's record names: the animation six times on
; each target, layer 1's held back.
; HOW: Five copies, eight frames apart; layer 2 and the sprites added to layer 1.
; WAITS: for line 160.
; Entry: nothing. Exit: nothing.
    %at($C2F5FF, $C2F5BA)
BattleGfxEffectTrailHeld:
    lda.b #$08
    sta.b display_scratch_12
    lda.b #$05
    jsr.w BattleGfxCopyTargetSlots
    lda.b #$06
    jsr.w BattleGfxSetEffectRecords
    jsr.w BattleGfxBlend1With2Sprites
    inc.w layer1_animation_held
    rts

; @routine C2:F614 BattleGfxEffectTrailShape5
; WHAT IT DOES: Effect $21, which no attack's record names: as effect $1E with window
; shape 5.
; HOW: Only the sprites are added to layer 1.
; WAITS: for line 160.
; Entry: nothing. Exit: nothing.
    %at($C2F614, $C2F5CF)
BattleGfxEffectTrailShape5:
    lda.b #$08
    sta.b display_scratch_12
    lda.b #$05
    jsr.w BattleGfxCopyTargetSlots
    lda.b #$06
    jsr.w BattleGfxSetEffectRecords
    jsr.w BattleGfxBlend1WithSprites
    jsr.w BattleGfxShutWindows
    lda.b #$3C
    sta.l W12SEL
    lda.b #$05
    sta.w effect_window_shape
    inc.w layer1_animation_held
    rts

; @routine C2:F6F4 BattleGfxEffectThreePairs
; WHAT IT DOES: Effect $11: three pairs of pictures at who acts, each pair on opposite
; sides of a circle.
; HOW: His second to seventh slot. The pairs start after 1, 9 and 17 frames; the second
; and third pair use the pictures one and two further on. In each pair one angle is a half
; turn from the other and the distance is 0 and $FF. The rest is effect $0F, and seven
; effect records are drawn for a member. The Japanese version writes one of the angles
; through a fixed address, to the same place in the table.
; WAITS: for line 160.
; Entry: only the high byte of `kept` counts, 0. Exit: nothing.
    %at($C2F6F4, $C2F6AF)
BattleGfxEffectThreePairs:
    jsr.w BattleGfxActorSecondSlot
    lda.b #$01
    sta.w slot_countdown,x
    sta.w slot_1_countdown,x
    lda.b #$09
    sta.w slot_2_countdown,x
    sta.w slot_3_countdown,x
    lda.b #$11
    sta.w slot_4_countdown,x
    sta.w slot_5_countdown,x
    lda.b #$01
    sta.w slot_2_picture_added,x
    sta.w slot_3_picture_added,x
    lda.b #$02
    sta.w slot_4_picture_added,x
    sta.w slot_5_picture_added,x
    lda.b #$80
    sta.w slot_1_orbit_angle,x
if !JP == 0
    sta.w slot_3_orbit_angle,x
else
    sta.w jp_slot_3_orbit_angle,x
endif
    sta.w slot_5_orbit_angle,x
    tdc
    sta.w slot_distance_gone,x
    sta.w slot_2_distance_gone,x
    sta.w slot_4_distance_gone,x
    lda.b #$FF
    sta.w slot_1_distance_gone,x
    sta.w slot_3_distance_gone,x
    sta.w slot_5_distance_gone,x
    jsr.w BattleGfxEffectSpiraler
    lda.b #$07
    sta.w effect_records_member
    rts

; @routine C2:F79C BattleGfxEffectHalfMix
; WHAT IT DOES: Effect $2B, which no attack's record names: layer 1 mixed half and half
; with layer 2 and the sprites.
; HOW: The colour arithmetic, and two effect records for each figure.
; WAITS: for line 160.
; Entry: nothing. Exit: nothing.
    %at($C2F79C, $C2F757)
BattleGfxEffectHalfMix:
    jsr.w BattleGfxBlendHalf1With2Sprites
    lda.b #$02
    sta.w effect_records_enemy
    sta.w effect_records_member
    rts

; @routine C2:F7F6 BattleGfxEffectSourMouth
; WHAT IT DOES: Effect $03, for Sour Mouth, and part of Phantom's: layer 3 seen through a
; window of shape 1.
; HOW: Layers 1 and 2 and the sprites added to layer 3; two effect records for each figure.
; WAITS: for line 160.
; Entry: nothing. Exit: nothing.
    %at($C2F7F6, $C2F7B1)
BattleGfxEffectSourMouth:
    jsr.w BattleGfxBlend3With12Sprites
    jsr.w BattleGfxShutWindows
    lda.b #$CC
    sta.l W34SEL
    lda.b #$01
    sta.w effect_window_shape
    lda.b #$02
    sta.w effect_records_enemy
    sta.w effect_records_member
    rts

; @routine C2:F819 BattleGfxEffectBlink
; WHAT IT DOES: Effect $05: draws the effect records in turns, for there are too many.
; HOW: Six for each enemy and two for each member; $60AA cuts them to two in every other
; frame.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C2F819, $C2F7D4)
BattleGfxEffectBlink:
    inc.w effect_records_in_turns
    lda.b #$06
    sta.w effect_records_enemy
    lda.b #$02
    sta.w effect_records_member
    rts

; @routine C2:F827 BattleGfxEffectPlainStrike
; WHAT IT DOES: Effects $01 and $07: the sprites added to layers 1 and 2, layer 1's
; animation held back.
; HOW: Two effect records for each member; the enemies' number is left alone.
; WAITS: for line 160.
; Entry: nothing. Exit: nothing.
    %at($C2F827, $C2F7E2)
BattleGfxEffectPlainStrike:
    inc.w layer1_animation_held
    lda.b #$02
    sta.w effect_records_member
    jmp.w BattleGfxBlend12WithSprites

; @routine C2:F832 BattleGfxEffectSixRecords
; WHAT IT DOES: Effect $02: six effect records for each figure, the sprites added to
; layers 1 and 2.
; HOW: The two numbers and the colour arithmetic.
; WAITS: for line 160.
; Entry: nothing. Exit: nothing.
    %at($C2F832, $C2F7ED)
BattleGfxEffectSixRecords:
    lda.b #$06
    sta.w effect_records_enemy
    sta.w effect_records_member
    jmp.w BattleGfxBlend12WithSprites

; @routine C2:F843 BattleGfxEffectCondemned
; WHAT IT DOES: Effect $26, for Condemned: layer 3 not in front, and added to layer 1.
; HOW: The bit of layer 3, then the colour arithmetic.
; WAITS: for line 160.
; Entry: nothing. Exit: nothing.
    %at($C2F843, $C2F7FE)
BattleGfxEffectCondemned:
    lda.w battle_mode_top
    and.b #$F7
    sta.w battle_mode_top
    jmp.w BattleGfxBlend1With3
