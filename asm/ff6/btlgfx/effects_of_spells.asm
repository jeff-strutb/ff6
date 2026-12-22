; The screen effects of the magic spells.

; @routine C2:EA88 BattleGfxEffectXZoneTrail
; WHAT IT DOES: Effect $7A: as X-Zone, with the animation eight times on each target.
; HOW: Seven copies, four frames apart; layer 3's animation held back.
; WAITS: for line 160.
; Entry: nothing. Exit: nothing.
    %at($C2EA88, $C2EA4A)
BattleGfxEffectXZoneTrail:
    jsr.w BattleGfxEffectXZone
    lda.b #$04
    sta.b display_scratch_12
    lda.b #$07
    jsr.w BattleGfxCopyTargetSlots
    lda.b #$08
    jsr.w BattleGfxSetEffectRecords
    inc.w layer3_animation_held
    rts

; @routine C2:EC43 BattleGfxEffectDemi
; WHAT IT DOES: Effect $67, for Demi, Quartr, Reflect and Charm: the animation four times
; on each target.
; HOW: Three copies, eight frames apart; layer 1 mixed half and half with layer 2 and the
; sprites.
; WAITS: for line 160, twice.
; Entry: nothing. Exit: nothing.
    %at($C2EC43, $C2EC05)
BattleGfxEffectDemi:
    lda.b #$08
    jsr.w BattleGfxTrailThreeBlend2
    jmp.w BattleGfxBlendHalf1With2Sprites

; @routine C2:EEA7 BattleGfxEffectSleep
; WHAT IT DOES: Effect $57, for Sleep, 7-Flush, Fire Ball, Love Token and Meteo: the
; animation four times on each target.
; HOW: Three copies, 16 frames apart; the sprites added to layer 2.
; WAITS: for line 160.
; Entry: nothing. Exit: nothing.
    %at($C2EEA7, $C2EE69)
BattleGfxEffectSleep:
    lda.b #$10
    jmp.w BattleGfxTrailThreeBlend2

; @routine C2:EEAC BattleGfxEffectBolt3
; WHAT IT DOES: Effect $56, for Bolt 3, Blow Fish, Exploder and others: the animation
; three times on each target.
; HOW: Two copies, seven frames apart; layer 2 and the sprites added to layer 1.
; WAITS: for line 160.
; Entry: nothing. Exit: nothing.
    %at($C2EEAC, $C2EE6E)
BattleGfxEffectBolt3:
    lda.b #$07
    sta.b display_scratch_12
    lda.b #$02
    jsr.w BattleGfxCopyTargetSlots
    lda.b #$03
    jsr.w BattleGfxSetEffectRecords
    jmp.w BattleGfxBlend1With2Sprites

; @routine C2:F00F BattleGfxEffectMute
; WHAT IT DOES: Effect $47, for Mute, Slow 2, Cure 3, Sun Bath, El Nino and others: the
; animation four times on each target.
; HOW: Three copies, three frames apart; the sprites added to layer 2.
; WAITS: for line 160.
; Entry: nothing. Exit: nothing.
    %at($C2F00F, $C2EFD1)
BattleGfxEffectMute:
    lda.b #$03

; @routine C2:F299 BattleGfxEffectUltima
; WHAT IT DOES: Effect $32, for Ultima: layers 1 and 3 seen through a window of shape 7.
; HOW: Layer 1 mixed half and half with layer 3 and the sprites, layer 3 not in front.
; WAITS: for line 160.
; Entry: nothing. Exit: nothing.
    %at($C2F299, $C2F25B)
BattleGfxEffectUltima:
    jsr.w BattleGfxBlendHalf1With3Sprites
    jsr.w BattleGfxShutWindows
    lda.b #$3C
    sta.l W12SEL
    lda.b #$CC
    sta.l W34SEL
    lda.b #$07
    sta.w effect_window_shape
    lda.w battle_mode_top
    and.b #$F7
    sta.w battle_mode_top
    rts

; @routine C2:F3E9 BattleGfxEffectXZone
; WHAT IT DOES: Effect $2A, for X-Zone: layer 3 seen through a window of shape 2.
; HOW: The sprites added to layer 3.
; WAITS: for line 160.
; Entry: nothing. Exit: nothing.
    %at($C2F3E9, $C2F3AB)
BattleGfxEffectXZone:
    jsr.w BattleGfxBlend3WithSprites
    jsr.w BattleGfxShutWindows
    lda.b #$CC
    sta.l W34SEL
    lda.b #$02
    sta.w effect_window_shape
    rts

; @routine C2:F3FB BattleGfxEffectPearl
; WHAT IT DOES: Effect $31, for Pearl: the animation three times at once on each target.
; HOW: Two copies without a delay; layer 3 not in front and added to layer 2, layer 1's
; animation held back.
; WAITS: for line 160.
; Entry: nothing. Exit: nothing.
    %at($C2F3FB, $C2F3BD)
BattleGfxEffectPearl:
    lda.b #$00
    sta.b display_scratch_12
    lda.b #$02
    jsr.w BattleGfxCopyTargetSlots
    lda.b #$03
    jsr.w BattleGfxSetEffectRecords
    lda.w battle_mode_top
    and.b #$F7
    sta.w battle_mode_top
    jsr.w BattleGfxBlend2With3
    inc.w layer1_animation_held
    rts

; @routine C2:F418 BattleGfxEffectRasp
; WHAT IT DOES: Effect $1A, for Rasp: the animation six times on each target, layer 3
; seen through the window.
; HOW: Five copies, eight frames apart; layers 1 and 2 and the sprites added to layer 3.
; WAITS: for line 160.
; Entry: nothing. Exit: nothing.
    %at($C2F418, $C2F3DA)
BattleGfxEffectRasp:
    lda.b #$08
    sta.b display_scratch_12
    lda.b #$05
    jsr.w BattleGfxCopyTargetSlots
    lda.b #$06
    jsr.w BattleGfxSetEffectRecords
    jsr.w BattleGfxBlend3With12Sprites
    jsr.w BattleGfxShutWindows
    lda.b #$CC
    sta.l W34SEL
    stz.w effect_window_shape
    rts

; @routine C2:F58D BattleGfxEffectFlare
; WHAT IT DOES: Effect $15, for Flare, Step Mine and Dread: the animation six times on
; each target.
; HOW: Layers 1 and 2 and the sprites added to layer 3, then five copies, eight frames
; apart.
; WAITS: for line 160.
; Entry: nothing. Exit: nothing.
    %at($C2F58D, $C2F54F)
BattleGfxEffectFlare:
    jsr.w BattleGfxBlend3With12Sprites

; @routine C2:F59E BattleGfxEffectMerton
; WHAT IT DOES: Effect $2D, for Merton: layers 1 and 2 and the sprites added to layer 3.
; HOW: The colour arithmetic only.
; WAITS: for line 160.
; Entry: nothing. Exit: nothing.
    %at($C2F59E, $C2F560)
BattleGfxEffectMerton:
    jmp.w BattleGfxBlend3With12Sprites

; @routine C2:F5A1 BattleGfxEffectHaste2
; WHAT IT DOES: Effect $23, for Haste2 and Phantasm: layers 1 and 2 and the sprites added
; to layer 3.
; HOW: The colour arithmetic only.
; WAITS: for line 160.
; Entry: nothing. Exit: nothing.
    %at($C2F5A1, $C2F563)
BattleGfxEffectHaste2:
    jmp.w BattleGfxBlend3With12Sprites

; @routine C2:F5A4 BattleGfxEffectBreak
; WHAT IT DOES: Effect $30, for Break: the animation eight times at once on each target,
; layer 1 seen through the window.
; HOW: Seven copies without a delay; the sprites added to layer 1.
; WAITS: for line 160.
; Entry: nothing. Exit: nothing.
    %at($C2F5A4, $C2F566)
BattleGfxEffectBreak:
    lda.b #$00
    sta.b display_scratch_12
    lda.b #$07
    jsr.w BattleGfxCopyTargetSlots
    lda.b #$08
    jsr.w BattleGfxSetEffectRecords
    jsr.w BattleGfxShutWindows
    lda.b #$3C
    sta.l W12SEL
    stz.w effect_window_shape
    jmp.w BattleGfxBlend1WithSprites

; @routine C2:F5C1 BattleGfxEffectDispel
; WHAT IT DOES: Effect $22, for Dispel and Shock Wave: the animation six times at once on
; each target, layer 1's held back.
; HOW: Five copies without a delay.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C2F5C1, $C2F583)
BattleGfxEffectDispel:
    inc.w layer1_animation_held
    lda.b #$00
    sta.b display_scratch_12
    lda.b #$05
    jsr.w BattleGfxCopyTargetSlots
    lda.b #$06
    jmp.w BattleGfxSetEffectRecords

; @routine C2:F637 BattleGfxEffectLife
; WHAT IT DOES: Effect $14, for Life, Life 2, Whump and Fallen One: the animation six
; times on each target.
; HOW: Five copies, six frames apart.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C2F637, $C2F5F2)
BattleGfxEffectLife:
    lda.b #$06
    sta.b display_scratch_12
    lda.b #$05
    jsr.w BattleGfxCopyTargetSlots
    lda.b #$06
    jmp.w BattleGfxSetEffectRecords

; @routine C2:F645 BattleGfxEffectFire3
; WHAT IT DOES: Effect $1C, for Fire 3, Muddle, Cure 2 and others: the animation four
; times at once on each target.
; HOW: Three copies without a delay; layer 2 and the sprites added to layer 1.
; WAITS: for line 160.
; Entry: nothing. Exit: nothing.
    %at($C2F645, $C2F600)
BattleGfxEffectFire3:
    stz.b display_scratch_12
    lda.b #$03
    jsr.w BattleGfxCopyTargetSlots
    lda.b #$04
    jsr.w BattleGfxSetEffectRecords
    jmp.w BattleGfxBlend1With2Sprites

; @routine C2:F662 BattleGfxEffectMeteor
; WHAT IT DOES: Effect $28, for Meteor and Fire Dance: the animation several times on each
; target, layers 1 and 3 seen through a window of shape 6.
; HOW: Layer 1 and the sprites added to layer 3; copies by the number of targets, eight
; frames apart.
; WAITS: for line 160.
; Entry: nothing. Exit: nothing.
    %at($C2F662, $C2F61D)
BattleGfxEffectMeteor:
    jsr.w BattleGfxBlend3With1Sprites
    jsr.w BattleGfxShutWindows
    lda.b #$3C
    sta.l W12SEL
    lda.b #$CC
    sta.l W34SEL

; @routine C2:F6AB BattleGfxEffectDrain
; WHAT IT DOES: Effect $18, for Drain, Osmose, Raid and Cold Dust: the animation six times
; on each target.
; HOW: Five copies, three frames apart; the sprites added to layer 1, which is seen
; through the window and held back.
; WAITS: for line 160.
; Entry: nothing. Exit: nothing.
    %at($C2F6AB, $C2F666)
BattleGfxEffectDrain:
    jsr.w BattleGfxBlend1WithSprites
    jsr.w BattleGfxShutWindows
    lda.b #$3C
    sta.l W12SEL
    stz.w effect_window_shape
    inc.w layer1_animation_held
    lda.b #$03
    sta.b display_scratch_12
    lda.b #$05
    jsr.w BattleGfxCopyTargetSlots
    lda.b #$06
    jmp.w BattleGfxSetEffectRecords

; @routine C2:F6CB BattleGfxEffectFire
; WHAT IT DOES: Effect $25, for Fire, Bio, Sonic Boom and Plasma: the animation three
; times on each target.
; HOW: Two copies, eight frames apart; the sprites added to layers 1 and 2.
; WAITS: for line 160.
; Entry: nothing. Exit: nothing.
    %at($C2F6CB, $C2F686)
BattleGfxEffectFire:
    jsr.w BattleGfxBlend12WithSprites
    lda.b #$08
    sta.b display_scratch_12
    lda.b #$02
    jsr.w BattleGfxCopyTargetSlots
    lda.b #$03
    jmp.w BattleGfxSetEffectRecords

; @routine C2:F6DC BattleGfxEffectLife3
; WHAT IT DOES: Effect $17, for Life 3: the animation twice on each target.
; HOW: One copy, 40 frames later; layer 2 and the sprites added to layer 1.
; WAITS: for line 160.
; Entry: nothing. Exit: nothing.
    %at($C2F6DC, $C2F697)
BattleGfxEffectLife3:
    jsr.w BattleGfxBlend1With2Sprites
    lda.b #$28

; @routine C2:F76A BattleGfxEffectRemedy
; WHAT IT DOES: Effect $16, for Remedy and Wild Bear: layer 1 seen through a window of
; shape 3.
; HOW: Layer 2 and the sprites added to layer 1; two effect records for each figure.
; WAITS: for line 160.
; Entry: nothing. Exit: nothing.
    %at($C2F76A, $C2F725)
BattleGfxEffectRemedy:
    jsr.w BattleGfxBlend1With2Sprites
    jsr.w BattleGfxShutWindows
    lda.b #$3C
    sta.l W12SEL
    lda.b #$03
    sta.w effect_window_shape
    lda.b #$02
    sta.w effect_records_enemy
    sta.w effect_records_member
    rts

; @routine C2:F784 BattleGfxEffectScan
; WHAT IT DOES: Effect $19, for Scan and Targetting: layer 1 seen through the window.
; HOW: Layer 1 mixed half and half with the sprites; two effect records for each figure.
; WAITS: for line 160.
; Entry: nothing. Exit: nothing.
    %at($C2F784, $C2F73F)
BattleGfxEffectScan:
    jsr.w BattleGfxBlendHalf1WithSprites
    jsr.w BattleGfxShutWindows
    lda.b #$3C
    sta.l W12SEL
    stz.w effect_window_shape
    lda.b #$02
    sta.w effect_records_enemy
    sta.w effect_records_member
    rts

; @routine C2:F83D BattleGfxEffectBolt
; WHAT IT DOES: Effect $00, for Bolt and Suplex among others: the sprites added to layers
; 1 and 2.
; HOW: The colour arithmetic only.
; WAITS: for line 160.
; Entry: nothing. Exit: nothing.
    %at($C2F83D, $C2F7F8)
BattleGfxEffectBolt:
    jmp.w BattleGfxBlend12WithSprites

; @routine C2:F840 BattleGfxEffectIce
; WHAT IT DOES: Effect $1B, for Ice, Fire 2, Bolt 2, Ice 3, Safe, Shell and some twenty
; more: layer 2 and the sprites added to layer 1.
; HOW: The colour arithmetic only.
; WAITS: for line 160.
; Entry: nothing. Exit: nothing.
    %at($C2F840, $C2F7FB)
BattleGfxEffectIce:
    jmp.w BattleGfxBlend1With2Sprites
