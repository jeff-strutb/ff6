; The attacks' screen effects: how one is started, and how they multiply and change the
; animation slots of who is struck. Each of the ten figures has eight slots of 16 bytes,
; $80 bytes to a figure; five more at $500 belong to nobody and play on the layers.

; @routine C2:E8D0 BattleGfxRunScreenEffect
; WHAT IT DOES: Does what an attack's screen effect needs before its animation runs.
; HOW: The attack's record names one of 127 routines, listed at C2:E8D8. They choose the
; colour arithmetic and the windows, multiply the animation slots, load pictures, or put
; the figure that is struck on a layer.
; WAITS: as the effect does.
; Entry: the effect's number, bit 7 not looked at; the high byte is 0. Exit: nothing.
    %at($C2E8D0, $C2E892)
BattleGfxRunScreenEffect:
    and.b #$7F
    asl a
    tax
    jsr.w (BattleGfxScreenEffectTable,x)
    rtl

; @routine C2:E9D6 BattleGfxEffectNone
; WHAT IT DOES: Effect $0D: nothing.
; HOW: Returns.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C2E9D6, $C2E998)
BattleGfxEffectNone:
    rts

; @routine C2:E9D7 BattleGfxEffectFromMember13
; WHAT IT DOES: Effect $7E: makes every animation start at the party member whose figure
; is number 13, and fly to where it would have started.
; HOW: Looks for the member with $0D at $2EC6. In the first slot of each figure the owner
; and the start of the flight become its target and goal, and that member, with his
; middle less 8 both ways, the new owner and start. Layer 1 is held back, and $E9EE keeps
; the slots from being settled afterwards. Without such a member nothing else is done.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C2E9D7, $C2E999)
BattleGfxEffectFromMember13:
    inc.w layer1_animation_held
    tdc
    tax
    tay
.L1:
    lda.w member_character,x
    cmp.b #$0D
    beq .L2
    iny
    txa
    clc
    adc.b #$20
    tax
    cpx.w #$0080
    bne .L1
    rts
.L2:
    sty.b display_scratch_1
    tya
    asl a
    tay
    rep #$20
    lda.w member_middle_x,y
    sec
    sbc.w #$0008
    sta.b display_scratch_3
    lda.w member_middle_y,y
    sec
    sbc.w #$0008
    sta.b display_scratch_4
    tdc
    sep #$20
    tdc
    tax
.L3:
    lda.w slot_owner,x
    sta.w slot_target,x
    lda.b display_scratch_1
    sta.w slot_owner,x
    rep #$20
    lda.w slot_start_x,x
    sta.w slot_end_x,x
    lda.w slot_start_y,x
    sta.w slot_end_y,x
    lda.b display_scratch_3
    sta.w slot_start_x,x
    lda.b display_scratch_4
    sta.w slot_start_y,x
    txa
    clc
    adc.w #$0080
    tax
    tdc
    sep #$20
    cpx.w #$0500
    bne .L3
    inc.w effect_slots_settled
    rts

; @routine C2:EEFE BattleGfxTrailFive
; WHAT IT DOES: Shows the animation six times on each figure that is struck.
; HOW: Five copies.
; WAITS: no.
; Entry: the frames between them. Exit: nothing.
    %at($C2EEFE, $C2EEC0)
BattleGfxTrailFive:
    sta.b display_scratch_12
    lda.b #$05
    jsr.w BattleGfxCopyTargetSlots
    lda.b #$06
    jmp.w BattleGfxSetEffectRecords

; @routine C2:EF5B BattleGfxTrailTwo
; WHAT IT DOES: Shows the animation three times on each figure that is struck.
; HOW: Two copies.
; WAITS: no.
; Entry: the frames between them. Exit: nothing.
    %at($C2EF5B, $C2EF1D)
BattleGfxTrailTwo:
    sta.b display_scratch_12
    lda.b #$02
    jsr.w BattleGfxCopyTargetSlots
    lda.b #$03
    jmp.w BattleGfxSetEffectRecords

; @routine C2:F011 BattleGfxTrailThreeBlend2
; WHAT IT DOES: Shows the animation four times on each figure that is struck, the sprites
; added to layer 2.
; HOW: Three copies, then the colour arithmetic.
; WAITS: for line 160.
; Entry: the frames between them. Exit: nothing.
    %at($C2F011, $C2EFD3)
BattleGfxTrailThreeBlend2:
    sta.b display_scratch_12
    lda.b #$03
    jsr.w BattleGfxCopyTargetSlots
    lda.b #$04
    jsr.w BattleGfxSetEffectRecords
    jmp.w BattleGfxBlend2WithSprites

; @routine C2:F098 BattleGfxStartAtTarget
; WHAT IT DOES: Makes the animations on the four members start at who is struck.
; HOW: In the first slot of each, the target and the goal of the flight are copied over
; the owner and the start. Two effect records are drawn for each figure.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C2F098, $C2F05A)
BattleGfxStartAtTarget:
    tdc
    tay
    tax
.L1:
    lda.w slot_target,x
    sta.w slot_owner,x
    rep #$20
    lda.w slot_end_x,x
    sta.w slot_start_x,x
    lda.w slot_end_y,x
    sta.w slot_start_y,x
    txa
    clc
    adc.w #$0080
    tax
    tdc
    sep #$20
    iny
    cpx.w #$0200
    bne .L1
    jmp.w BattleGfxTwoEffectRecords

; @routine C2:F1CA BattleGfxCopyLooseSlot
; WHAT IT DOES: Makes two copies of the third of the slots that belong to nobody.
; HOW: Slots 83 and 84 get what 82 has, and the three are numbered 0, 1 and 2.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C2F1CA, $C2F18C)
BattleGfxCopyLooseSlot:
    stz.w slot_82_copy_number
    ldx.w #$0520
.L1:
    lda.w slot_kind,x
    sta.w slot_1_kind,x
    sta.w slot_2_kind,x
    lda.w slot_start_x,x
    sta.w slot_1_start_x,x
    sta.w slot_2_start_x,x
    lda.w slot_offset_x,x
    sta.w slot_1_offset_x,x
    sta.w slot_2_offset_x,x
    inx
    cpx.w #$0530
    bne .L1
    inc.w slot_83_copy_number
    lda.b #$02
    sta.w slot_84_copy_number
    rts

; @routine C2:F4B3 BattleGfxActorSecondSlot
; WHAT IT DOES: Finds the second animation slot of who acts.
; HOW: The list at C2:CE8B has each figure's first slot; 16 more is the second. An enemy
; who acts has bit 7 in his number, which would lead past the list's end.
; WAITS: no.
; Entry: only the high byte of `kept` counts, 0. Exit: the slot's offset.
    %at($C2F4B3, $C2F475)
BattleGfxActorSecondSlot:
    jsl BattleGfxFindActorFar
    lda.b display_scratch_1
    rep #$20
    asl a
    tax
    lda.l battler_slots,x
    clc
    adc.w #$0010
    tax
    tdc
    sep #$20
    rts

; @routine C2:F4CA BattleGfxEffectThreeAroundActor
; WHAT IT DOES: Effect $12: spaces three pictures at who acts evenly round a circle.
; HOW: His second to fourth slot start together, their angles a third of a turn apart.
; The sprites are added to layers 1 and 2, and four effect records are drawn for a member.
; WAITS: for line 160.
; Entry: only the high byte of `kept` counts, 0. Exit: nothing.
    %at($C2F4CA, $C2F48C)
BattleGfxEffectThreeAroundActor:
    jsr.w BattleGfxActorSecondSlot
    lda.b #$01
    sta.w slot_countdown,x
    sta.w slot_1_countdown,x
    sta.w slot_2_countdown,x
    lda.b #$00
    sta.w slot_orbit_angle,x
    lda.b #$55
    sta.w slot_1_orbit_angle,x
    lda.b #$AA
    sta.w slot_2_orbit_angle,x
    ldx.w #$0302
    stx.b display_scratch_1
    lda.b #$10
    jsl BattleGfxSetColourMathFar
    lda.b #$04
    sta.w effect_records_member
    rts

; @routine C2:F4F8 BattleGfxCopyTargetSlots
; WHAT IT DOES: Gives each figure that is struck more copies of its animation, each
; starting some frames after the one before.
; HOW: The first slot of the figure is copied into the ones after it, numbered from 1 on
; at $6A36, and the wait at $6A35 grows by $26 with each. Members are bits 0 to 3 of
; $613D and enemies bits 8 on; pushed together they make ten bits, looked at one by one
; while they are shifted out. A figure that has an animation of its own ($6080, whose
; lowest four bits are dropped first) gets no copies; that set is used up.
; WAITS: no.
; Entry: the number of copies, 1 to 7; $26 the frames between them. Exit: nothing.
    %at($C2F4F8, $C2F4BA)
BattleGfxCopyTargetSlots:
    sta.b display_scratch_10
    lda.b display_scratch_12
    sta.b display_scratch_13
    ldx.w aimed_members
    stx.b display_scratch_2
    txa
    asl a
    asl a
    asl a
    asl a
    sta.b display_scratch_2
    rep #$20
    lda.b display_scratch_2
    lsr a
    lsr a
    lsr a
    lsr a
    sta.b display_scratch_2
    lda.w targets_apart
    lsr a
    lsr a
    lsr a
    lsr a
    sta.w targets_apart
    stz.b display_scratch_11
    tdc
    sep #$20
.L1:
    lda.w targets_apart
    and.b #$01
    bne .L4
    lda.b display_scratch_2
    and.b #$01
    beq .L4
    lda.b display_scratch_10
    sta.b display_scratch_3
    ldx.b display_scratch_11
    lda.b #$01
    sta.b display_scratch_6
.L2:
    stx.b display_scratch_8
    lda.b #$10
    sta.b display_scratch_1
.L3:
    lda.w slot_kind,x
    sta.w slot_1_kind,x
    lda.w slot_start_x,x
    sta.w slot_1_start_x,x
    lda.w slot_offset_x,x
    sta.w slot_1_offset_x,x
    inx
    dec.b display_scratch_1
    bne .L3
    phx
    ldx.b display_scratch_8
    lda.b display_scratch_6
    sta.w slot_1_copy_number,x
    inc.b display_scratch_6
    lda.w slot_countdown,x
    clc
    adc.b display_scratch_12
    sta.w slot_1_countdown,x
    plx
    dec.b display_scratch_3
    bne .L2
.L4:
    ror.b display_scratch_2+1
    ror.b display_scratch_2
    ror.w targets_apart+1
    ror.w targets_apart
    rep #$20
    lda.b display_scratch_11
    clc
    adc.w #$0080
    sta.b display_scratch_11
    tax
    tdc
    sep #$20
    cpx.w #$0500
    bne .L1
    rts

; @routine C2:F590 BattleGfxTrailFiveByEight
; WHAT IT DOES: Shows the animation six times on each figure that is struck, eight frames
; apart.
; HOW: Five copies.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C2F590, $C2F552)
BattleGfxTrailFiveByEight:
    lda.b #$08
    sta.b display_scratch_12
    lda.b #$05
    jsr.w BattleGfxCopyTargetSlots
    lda.b #$06
    jmp.w BattleGfxSetEffectRecords

; @routine C2:F674 BattleGfxTrailShareByEight
; WHAT IT DOES: As C2:F676, eight frames apart.
; HOW: Runs on into it.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C2F674, $C2F62F)
BattleGfxTrailShareByEight:
    lda.b #$08

; @routine C2:F676 BattleGfxTrailShare
; WHAT IT DOES: Shows the animation more often the fewer figures are struck, so that the
; sprites are enough for all.
; HOW: Counts the bits of $613D, at most 6, and takes the number of copies from C2:F654
; (5 for one figure, 2, 1, 1, and none from five on) and that of the effect records
; from C2:F65B. The window gets shape 6.
; WAITS: no.
; Entry: the frames between the copies. Exit: nothing.
    %at($C2F676, $C2F631)
BattleGfxTrailShare:
    sta.b display_scratch_12
    tdc
    tax
    rep #$20
    lda.w aimed_members
    ldy.w #$0010
.L1:
    asl a
    bcc .L2
    inx
.L2:
    dey
    bne .L1
    cpx.w #$0006
    bcc .L3
    ldx.w #$0006
.L3:
    tdc
    sep #$20
    lda.b #$06
    sta.w effect_window_shape
    lda.l trail_copies,x
    beq .L4
    phx
    jsr.w BattleGfxCopyTargetSlots
    plx
.L4:
    lda.l trail_records,x
    jmp.w BattleGfxSetEffectRecords

; @routine C2:F6E1 BattleGfxTrailOne
; WHAT IT DOES: Shows the animation twice on each figure that is struck.
; HOW: One copy.
; WAITS: no.
; Entry: the frames between the two. Exit: nothing.
    %at($C2F6E1, $C2F69C)
BattleGfxTrailOne:
    sta.b display_scratch_12
    lda.b #$01
    jsr.w BattleGfxCopyTargetSlots
    lda.b #$02
    jmp.w BattleGfxSetEffectRecords

; @routine C2:F6ED BattleGfxSetEffectRecords
; WHAT IT DOES: Sets how many effect records are drawn for each figure.
; HOW: The same number for members and enemies.
; WAITS: no.
; Entry: the number. Exit: nothing.
    %at($C2F6ED, $C2F6A8)
BattleGfxSetEffectRecords:
    sta.w effect_records_member
    sta.w effect_records_enemy
    rts

; @routine C2:F810 BattleGfxTwoEffectRecords
; WHAT IT DOES: Effects $0B and $10, the plainest of all and used by most of the attacks:
; two effect records are drawn for each figure.
; HOW: Two stores.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C2F810, $C2F7CB)
BattleGfxTwoEffectRecords:
    lda.b #$02
    sta.w effect_records_enemy
    sta.w effect_records_member
    rts

; The jump table of BattleGfxRunScreenEffect.
    %at($C2E8D8, $C2E89A)
BattleGfxScreenEffectTable:
    dw lo16(BattleGfxEffectBolt)
    dw lo16(BattleGfxEffectPlainStrike)
    dw lo16(BattleGfxEffectSixRecords)
    dw lo16(BattleGfxEffectSourMouth)
    dw lo16(BattleGfxEffectAroundActor)
    dw lo16(BattleGfxEffectBlink)
    dw lo16(BattleGfxEffectStruckEnemyOnLayer1)
    dw lo16(BattleGfxEffectPlainStrike)
    dw lo16(BattleGfxEffectDarkenThroughLayer3)
    dw lo16(BattleGfxEffectPummel)
    dw lo16(BattleGfxEffectSpinEdge)
    dw lo16(BattleGfxTwoEffectRecords)
    dw lo16(BattleGfxEffectAuraBolt)
    dw lo16(BattleGfxEffectNone)
    dw lo16(BattleGfxEffectMantra)
    dw lo16(BattleGfxEffectSpiraler)
    dw lo16(BattleGfxTwoEffectRecords)
    dw lo16(BattleGfxEffectThreePairs)
    dw lo16(BattleGfxEffectThreeAroundActor)
    dw lo16(BattleGfxEffectStorm)
    dw lo16(BattleGfxEffectLife)
    dw lo16(BattleGfxEffectFlare)
    dw lo16(BattleGfxEffectRemedy)
    dw lo16(BattleGfxEffectLife3)
    dw lo16(BattleGfxEffectDrain)
    dw lo16(BattleGfxEffectScan)
    dw lo16(BattleGfxEffectRasp)
    dw lo16(BattleGfxEffectIce)
    dw lo16(BattleGfxEffectFire3)
    dw lo16(BattleGfxEffectTargetOnLayer1)
    dw lo16(BattleGfxEffectTrailShape4)
    dw lo16(BattleGfxEffectImp)
    dw lo16(BattleGfxEffectTekBarrier)
    dw lo16(BattleGfxEffectTrailShape5)
    dw lo16(BattleGfxEffectDispel)
    dw lo16(BattleGfxEffectHaste2)
    dw lo16(BattleGfxEffectRegen)
    dw lo16(BattleGfxEffectFire)
    dw lo16(BattleGfxEffectCondemned)
    dw lo16(BattleGfxEffectDoom)
    dw lo16(BattleGfxEffectMeteor)
    dw lo16(BattleGfxEffectQuake)
    dw lo16(BattleGfxEffectXZone)
    dw lo16(BattleGfxEffectHalfMix)
    dw lo16(BattleGfxEffectLayer3Window)
    dw lo16(BattleGfxEffectMerton)
    dw lo16(BattleGfxEffectTrailHeld)
    dw lo16(BattleGfxEffectFormationEnemy)
    dw lo16(BattleGfxEffectBreak)
    dw lo16(BattleGfxEffectPearl)
    dw lo16(BattleGfxEffectUltima)
    dw lo16(BattleGfxEffectIfrit)
    dw lo16(BattleGfxEffectShoat)
    dw lo16(BattleGfxEffectTerrato)
    dw lo16(BattleGfxEffectBismark)
    dw lo16(BattleGfxEffectZoneSeek)
    dw lo16(BattleGfxEffectRamuh)
    dw lo16(BattleGfxEffectShiva)
    dw lo16(BattleGfxEffectSiren)
    dw lo16(BattleGfxEffectAlexander)
    dw lo16(BattleGfxEffectCarbunkl)
    dw lo16(BattleGfxEffectKirin)
    dw lo16(BattleGfxEffectUnicorn)
    dw lo16(BattleGfxEffectPhoenix)
    dw lo16(BattleGfxEffectSeraphim)
    dw lo16(BattleGfxEffectStarlet)
    dw lo16(BattleGfxEffectBahamut)
    dw lo16(BattleGfxEffectMaduin)
    dw lo16(BattleGfxEffectPalidor)
    dw lo16(BattleGfxEffectOdin)
    dw lo16(BattleGfxEffectFenrir)
    dw lo16(BattleGfxEffectMute)
    dw lo16(BattleGfxEffectHarvester)
    dw lo16(BattleGfxEffectAntlion)
    dw lo16(BattleGfxEffectElfFire)
    dw lo16(BattleGfxEffectSpecter)
    dw lo16(BattleGfxEffectLandSlide)
    dw lo16(BattleGfxEffectCaveIn)
    dw lo16(BattleGfxEffectTekBeam)
    dw lo16(BattleGfxEffectKitty)
    dw lo16(BattleGfxEffectSnare)
    dw lo16(BattleGfxEffectBoltEdge)
    dw lo16(BattleGfxEffectBioBlast)
    dw lo16(BattleGfxEffectGravBomb)
    dw lo16(BattleGfxEffectConfuser)
    dw lo16(BattleGfxEffectXfer)
    dw lo16(BattleGfxEffectBolt3)
    dw lo16(BattleGfxEffectSleep)
    dw lo16(BattleGfxEffectClear)
    dw lo16(BattleGfxEffectAtMembersFacing)
    dw lo16(BattleGfxEffectSlimer)
    dw lo16(BattleGfxEffectDeltaHit)
    dw lo16(BattleGfxEffectMissile)
    dw lo16(BattleGfxEffectTrain)
    dw lo16(BattleGfxEffectChocobop)
    dw lo16(BattleGfxEffectQuasar)
    dw lo16(BattleGfxEffectGoner)
    dw lo16(BattleGfxEffectFlareStar)
    dw lo16(BattleGfxEffectActingEnemyOnLayer1)
    dw lo16(BattleGfxEffectSouthernCross)
    dw lo16(BattleGfxEffectOvercast)
    dw lo16(BattleGfxEffectForceField)
    dw lo16(BattleGfxEffectMirager)
    dw lo16(BattleGfxEffectDemi)
    dw lo16(BattleGfxEffectStray)
    dw lo16(BattleGfxEffectGolem)
    dw lo16(BattleGfxEffectRagnarok)
    dw lo16(BattleGfxEffectRaiden)
    dw lo16(BattleGfxEffectTritoch)
    dw lo16(BattleGfxEffectPhantom)
    dw lo16(BattleGfxEffectTigerBreak)
    dw lo16(BattleGfxEffectSlow)
    dw lo16(BattleGfxEffectTargetLoses)
    dw lo16(BattleGfxEffectTrailFiveSlow)
    dw lo16(BattleGfxEffectHyperDrive)
    dw lo16(BattleGfxEffectSoulOut)
    dw lo16(BattleGfxEffectCrusader)
    dw lo16(BattleGfxEffectHBomb)
    dw lo16(BattleGfxEffectWaveCannon)
    dw lo16(BattleGfxEffectActorOnLayer1)
    dw lo16(BattleGfxEffectTrailThree)
    dw lo16(BattleGfxEffectChosenEsper)
    dw lo16(BattleGfxEffectXZoneTrail)
    dw lo16(BattleGfxEffectTargetHiddenOnLayer1)
    dw lo16(BattleGfxEffectTargetOnLayer1Text)
    dw lo16(BattleGfxEffectTrailTwoBlend)
    dw lo16(BattleGfxEffectFromMember13)
