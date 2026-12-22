; Playing animation scripts: 85 slots, each with a script of pictures and commands.

; @routine C1:C650 BattleGfxPlayAnimation
; WHAT IT DOES: Plays the animations that have been started until the last one is over.
; HOW: Each round counts down every running slot, takes the next picture of those whose
; time has come, and lets a frame pass; $7B14 counts the slots that ran, and a round
; without any ends it. While $99 is not 0 only the last five slots move. A picture goes
; to the list at $64DE for the sprites, or to the first or the third layer; a layer that
; has not taken its last picture yet ($60AC and $60AD) lets the slot wait. The figures'
; list from back to front is made again each round unless $62D2 is not 0. At the end the
; colour arithmetic is off, the layer requests are cleared and both layers show their
; empty half.
; WAITS: for a frame each round.
; Entry: nothing. Exit: 0.
    %at($C1C650, $C1C601)
BattleGfxPlayAnimation:
    tdc
    tax
.L1:
    stz.w layer1_wave_height,x
    inx
    cpx.w #$0012
    bne .L1
    jsr.w BattleGfxOrderByDepth
    stz.w leap_moves_battler_only
    stz.w animation_a_keep_map
    stz.w animation_b_keep_map
    tdc
    tax
.L2:
    stz.w layer1_wave_height,x
    inx
    cpx.w #$0012
    bne .L2
    tdc
    tax
    tay
.L3:
    lda.w member_palette,x
    sta.w battler_palettes_kept,y
    txa
    clc
    adc.b #$20
    tax
    iny
    cpy.w #$0004
    bne .L3
    tdc
    tax
.L4:
    lda.w enemy_sprite_flags,x
    sta.w battler_palettes_kept,y
    inx
    inx
    iny
    cpy.w #$000A
    bne .L4
    tdc
    tax
.L5:
    stz.w colour_turn_frames,x
    inx
    cpx.w #$0010
    bne .L5
.L6:
    tdc
    tax
    stz.w animation_slots_running
.L7:
    stz.b script_picture_forced
    lda.w slot_kind,x
    beq .L12
    lda.b animation_last_slots_only
    beq .L8
    cpx.w #$0500
    bcc .L12
.L8:
    inc.w animation_slots_running
    dec.w slot_countdown,x
    bne .L12
    lda.w slot_speed,x
    sta.w slot_countdown,x
    ldy.w slot_script_place,x
    sty.b anim_script_at
    lda.w slot_script_place+2,x
    sta.b anim_script_at+2
.L9:
    lda.w slot_layers,x
    and.b #$03
    beq .L11
    and.b #$01
    bne .L10
    stz.w slot_picture_shown,x
    lda.w layer3_animation_held
    bne .L17
    jsr.w BattleGfxShowOnLayer3
    bra .L16
.L10:
    stz.w slot_picture_shown,x
    lda.w layer1_animation_held
    bne .L17
    jsr.w BattleGfxShowOnLayer1
    bcc .L16
.L11:
    lda.b script_picture_forced
    bne .L14
    lda.b [anim_script_at]
    bpl .L14
    cmp.b #$FF
    bne .L13
    stz.w slot_kind,x
    stz.w slot_picture_shown,x
.L12:
    bra .L17
.L13:
    jsr.w BattleGfxAnimRunCommand
    ldy.b anim_script_at
    iny
    sty.b anim_script_at
    bra .L9
.L14:
    stz.b script_picture_forced
    cmp.b #$1F
    beq .L15
    clc
    adc.w slot_picture_added,x
    and.b #$7F
.L15:
    sta.w slot_picture,x
    lda.w slot_first_tile,x
    sta.w slot_picture_tile,x
    rep #$20
    lda.w slot_x,x
    clc
    adc.w slot_offset_x,x
    sta.w slot_picture_x,x
    lda.w slot_y,x
    clc
    adc.w slot_offset_y,x
    sta.w slot_picture_y,x
    tdc
    sep #$20
    lda.w slot_facing,x
    sta.w slot_picture_mirrored,x
    lda.w slot_layers,x
    and.b #$30
    ora.w slot_picture_attributes,x
    sta.w slot_picture_flags,x
    lda.b #$01
    sta.w slot_picture_shown,x
.L16:
    rep #$20
    lda.b anim_script_at
    inc a
    sta.w slot_script_place,x
.L17:
    rep #$20
    txa
    clc
    adc.w #$0010
    tax
    tdc
    sep #$20
    cpx.w #$0550
    beq .L18
    jmp.w .L7
.L18:
    jsr.w BattleGfxFrameStep
    lda.w drawing_order_held
    bne .L19
    jsr.w BattleGfxOrderByDepth
.L19:
    lda.w animation_slots_running
    beq .L20
    jmp.w .L6
.L20:
    tdc
    tax
    stx.b display_scratch_1
    jsr.w BattleGfxFillColourArithmetic
    stz.w drawing_order_held
    stz.w enemies_targeted
    jsr.w BattleGfxOrderByDepth
    tdc
    tax
.L21:
    sta.w layer1_map_asked,x
    sta.w layer3_map_asked,x
    inx
    cpx.w #$000C
    bne .L21
    ldx.w #$0100
    stx.w scroll_table_a
    stx.w animation_a_scroll_x
    stx.w scroll_table_c
    tdc
    tax
    stx.w animation_a_scroll_y
    stx.w scroll_table_c+2
    rts

; @routine C1:C7B6 BattleGfxShowOnLayer1
; WHAT IT DOES: Takes the next picture of a slot that is drawn on the first screen layer.
; HOW: Runs the commands of the script at $5B until a picture comes. Picture maps are 512
; bytes each from $7F:C400; the map and the place it is to stand at go into the request
; at $7B15, which the frame step takes. $1F is the empty picture, map 15. At the script's
; end the slot stops and the layer shows its empty half. A command that takes the slot
; off the layers ends this with carry set, and the caller goes on with sprites. Byte $7F
; counts as a command too, since the test is on the difference from $FF.
; WAITS: no.
; Entry: the high byte of A, always 0; the slot. Exit: the slot, carry set if the slot is
; no longer on a layer.
    %at($C1C7B6, $C1C767)
BattleGfxShowOnLayer1:
    lda.w slot_layers,x
    and.b #$03
    bne .L1
    sec
    rts
.L1:
    lda.b [anim_script_at]
    cmp.b #$1F
    beq .L2
    cmp.b #$FF
    bne .L3
    stz.w slot_kind,x
    ldy.w #$0100
    sty.w scroll_table_a
    sty.w animation_a_scroll_x
    clc
    rts
.L2:
    lda.b #$0F
    bra .L4
.L3:
    bmi .L5
    clc
    adc.w slot_picture_added,x
    and.b #$7F
.L4:
    rep #$20
    xba
    asl a
    clc
    adc.w #$C400
    sta.w layer1_map_from
    lda.w slot_x,x
    clc
    adc.w slot_offset_x,x
    sta.w layer1_map_x
    lda.w slot_y,x
    clc
    adc.w slot_offset_y,x
    sta.w layer1_map_y
    tdc
    sep #$20
    lda.b #$7F
    sta.w layer1_map_from+2
    stz.w slot_picture_shown,x
    lda.b #$01
    sta.w layer1_map_asked
    clc
    rts
.L5:
    jsr.w BattleGfxAnimRunCommand
    ldy.b anim_script_at
    iny
    sty.b anim_script_at
    bra BattleGfxShowOnLayer1

; @routine C1:C820 BattleGfxShowOnLayer3
; WHAT IT DOES: Takes the next picture of a slot that is drawn on the third screen layer.
; HOW: As on the first layer, but the maps are at $7F:E400, the request is the one at
; $7B21, there is no empty picture, and the slot is not asked again whether it is still
; on a layer. Byte $7F counts as a command here too.
; WAITS: no.
; Entry: the high byte of A, always 0; the slot. Exit: the slot.
    %at($C1C820, $C1C7D1)
BattleGfxShowOnLayer3:
    lda.b [anim_script_at]
    cmp.b #$FF
    bne .L1
    stz.w slot_kind,x
    ldy.w #$0100
    sty.w scroll_table_c
    rts
.L1:
    bmi .L2
    clc
    adc.w slot_picture_added,x
    and.b #$7F
    rep #$20
    xba
    asl a
    clc
    adc.w #$E400
    sta.w layer3_map_from
    lda.w slot_x,x
    clc
    adc.w slot_offset_x,x
    sta.w layer3_map_x
    lda.w slot_y,x
    clc
    adc.w slot_offset_y,x
    sta.w layer3_map_y
    tdc
    sep #$20
    lda.b #$7F
    sta.w layer3_map_from+2
    lda.b #$01
    sta.w layer3_map_asked
    rts
.L2:
    jsr.w BattleGfxAnimRunCommand
    ldy.b anim_script_at
    iny
    sty.b anim_script_at
    bra BattleGfxShowOnLayer3

; @routine C1:C870 BattleGfxAnimationMoreFar
; WHAT IT DOES: Animation command $C7: door to a second family of commands in bank C2,
; picked by the byte after it.
; HOW: A far call.
; WAITS: as the command does.
; Entry: the high byte of A, always 0; the script at $5B. Exit: the slot.
    %at($C1C870, $C1C821)
BattleGfxAnimationMoreFar:
    jsl BattleGfxScriptExtraCommand
    rts

; @routine C1:C875 BattleGfxAnimationMore
; WHAT IT DOES: Animation command $80: a family of commands, picked by the byte after it.
; HOW: The jump table at C1:C888. The commands get 1 as their first step into the script:
; $5B is on the byte that picked them, so it is their first operand.
; WAITS: as the command does.
; Entry: the high byte of A, always 0; the script at $5B. Exit: the slot.
    %at($C1C875, $C1C826)
BattleGfxAnimationMore:
    lda.b [anim_script_at]
    rep #$20
    asl a
    tax
    tdc
    sep #$20
    ldy.w #$0001
    jsr.w (BattleGfxAnimMoreTable,x)
    ldx.w animation_slot
    rts

; The jump table of BattleGfxAnimationMore.
    %at($C1C888, $C1C839)
BattleGfxAnimMoreTable:
    dw lo16(BattleGfxAnimAimAtOwnerPlace)
    dw lo16(BattleGfxAnimEndLeap)
    dw lo16(BattleGfxAnimKeepOwnerFacing)
    dw lo16(BattleGfxAnimRestoreOwnerFacing)
    dw lo16(BattleGfxAnimRandomOrbit)
    dw lo16(BattleGfxAnimStartWeaponInHand)
    dw lo16(BattleGfxAnimStartSwirl)
    dw lo16(BattleGfxAnimSetSwirlMiddle)
    dw lo16(BattleGfxAnimOffsetFromFlight)
    dw lo16(BattleGfxAnimSortByLine)
    dw lo16(BattleGfxAnimSlantedOrbit)
    dw lo16(BattleGfxAnimSpiral)
    dw lo16(BattleGfxAnimFollowFirstSlot)
    dw lo16(BattleGfxAnimLeapToEnd)
    dw lo16(BattleGfxAnimKeepEnemyPlace)
    dw lo16(BattleGfxAnimScatterForward)
    dw lo16(BattleGfxAnimPlaceOnGoal)
    dw lo16(BattleGfxAnimSpiralAtRandom)
    dw lo16(BattleGfxAnimSpiralAtZero)
    dw lo16(BattleGfxAnimToggleImp)
    dw lo16(BattleGfxAnimSetTargetVanished)
    dw lo16(BattleGfxAnimWindowOnSlot)
    dw lo16(BattleGfxAnimClearAngles)
    dw lo16(BattleGfxAnimTargetBehind)
    dw lo16(BattleGfxAnimLoadPictureColours)
    dw lo16(BattleGfxAnimStandOnOwner)
    dw lo16(BattleGfxAnimShowTargetEnemy)
    dw lo16(BattleGfxAnimMoveBattlerOnly)
    dw lo16(BattleGfxAnimDarken)
    dw lo16(BattleGfxAnimCircleWide)
    dw lo16(BattleGfxAnimSinkLayerB)
    dw lo16(BattleGfxAnimRoundLayerB)
    dw lo16(BattleGfxAnimBendLayerB)
    dw lo16(BattleGfxAnimSetCircleDepth)
    dw lo16(BattleGfxAnimBendLayerA)
    dw lo16(BattleGfxAnimSinkLayerA)
    dw lo16(BattleGfxAnimClearScrollB)
    dw lo16(BattleGfxAnimClearScrollA)
    dw lo16(BattleGfxAnimHideParty)
    dw lo16(BattleGfxAnimStopFigureTransfers)
    dw lo16(BattleGfxAnimSetPartyPriority)
    dw lo16(BattleGfxAnimHideCursors)
    dw lo16(BattleGfxAnimLoadSpritePalette)
    dw lo16(BattleGfxAnimLoadLayerAPalette)
    dw lo16(BattleGfxAnimLoadLayerBPalette)
    dw lo16(BattleGfxAnimJumpByFormation)
    dw lo16(BattleGfxAnimSetPlace)
    dw lo16(BattleGfxAnimScatterAround)
    dw lo16(BattleGfxAnimLoadHalfPalette)
    dw lo16(BattleGfxAnimWaveDownLarge)
    dw lo16(BattleGfxAnimJumpByFacing)
    dw lo16(BattleGfxAnimRainbowWaves)
    dw lo16(BattleGfxAnimCopyThreePalettes)
    dw lo16(BattleGfxAnimEnemyColoursUp)
    dw lo16(BattleGfxAnimEnemyColoursDown)
    dw lo16(BattleGfxAnimClearLineColours)
    dw lo16(BattleGfxAnimLayer3InFront)
    dw lo16(BattleGfxAnimBlueWaves)
    dw lo16(BattleGfxAnimSetDarkness)
    dw lo16(BattleGfxAnimRecolourTarget)
    dw lo16(BattleGfxAnimRestoreTargetColours)
    dw lo16(BattleGfxAnimAimBesideTarget)
    dw lo16(BattleGfxAnimSetLayersShown)
    dw lo16(BattleGfxAnimWaitForColumn)
    dw lo16(BattleGfxAnimSetMode)
    dw lo16(BattleGfxAnimScalePlane)
    dw lo16(BattleGfxAnimSetPlaneEdges)
    dw lo16(BattleGfxAnimSmearUp)
    dw lo16(BattleGfxAnimFollowSlotBefore)
    dw lo16(BattleGfxAnimWindowLayers1And2)
    dw lo16(BattleGfxAnimSetLayerMap)
    dw lo16(BattleGfxAnimSetColourMath)
    dw lo16(BattleGfxAnimRemoveTargetEnemy)
    dw lo16(BattleGfxAnimRandomPalette)
    dw lo16(BattleGfxAnimClearPartyTurns)
    dw lo16(BattleGfxAnimTwoColourWaves)
    dw lo16(BattleGfxAnimMarkPlace)
    dw lo16(BattleGfxAnimFlyFromMark)
    dw lo16(BattleGfxAnimPlainPictures)
    dw lo16(BattleGfxAnimPlaceOnOwner)
    dw lo16(BattleGfxAnimStreamLayerB)
    dw lo16(BattleGfxAnimMirrorBattlers)
    dw lo16(BattleGfxAnimCircleSmall)
    dw lo16(BattleGfxAnimWalkToRow)
    dw lo16(BattleGfxAnimToggleRow)
    dw lo16(BattleGfxAnimSmearDown)
    dw lo16(BattleGfxAnimStreamLayerA)
    dw lo16(BattleGfxAnimWindowLayers3And4)
    dw lo16(BattleGfxAnimSetRoundWindow)
    dw lo16(BattleGfxAnimOpenShutter)
    dw lo16(BattleGfxAnimFallStep)
    dw lo16(BattleGfxAnimFallStart)
    dw lo16(BattleGfxAnimFallClear)
    dw lo16(BattleGfxAnimBob)
    dw lo16(BattleGfxAnimSpinPlane)
    dw lo16(BattleGfxAnimBlueFromEdges)
    dw lo16(BattleGfxAnimToggleOwnerStates)
    dw lo16(BattleGfxAnimSwingDown)
    dw lo16(BattleGfxAnimSwingAcross)
    dw lo16(BattleGfxAnimWaveDownSmall)
    dw lo16(BattleGfxAnimSmallTiles)
    dw lo16(BattleGfxAnimRandomPaletteOften)
    dw lo16(BattleGfxAnimClearOffset)
    dw lo16(BattleGfxAnimLoadPictureColoursB)
    dw lo16(BattleGfxAnimTakeLayerAPalette)
    dw lo16(BattleGfxAnimOwnerBehind)
    dw lo16(BattleGfxAnimAlignBottoms)
    dw lo16(BattleGfxAnimAlignTops)
    dw lo16(BattleGfxAnimBlankMaps)
    dw lo16(BattleGfxAnimForbidMenus)
    dw lo16(BattleGfxAnimSlantLines)
    dw lo16(BattleGfxAnimAskHdma5)
    dw lo16(BattleGfxAnimLevelLayerB)
    dw lo16(BattleGfxAnimRestoreThreePalettes)
    dw lo16(BattleGfxAnimSkipUnlessFlagged)
    dw lo16(BattleGfxAnimShowDie)
    dw lo16(BattleGfxAnimationSkipUnlessHome)
    dw lo16(BattleGfxAnimationSwingDown)
    dw lo16(BattleGfxAnimationBendLayer)
    dw lo16(BattleGfxAnimationMemberCarried)
    dw lo16(BattleGfxAnimationMemberPutDown)
    dw lo16(BattleGfxAnimationPartyUp)
    dw lo16(BattleGfxAnimationPartyDown)
    dw lo16(BattleGfxAnimationPartyAbout)
    dw lo16(BattleGfxAnimationSwapEnds)
    dw lo16(BattleGfxAnimationSkipIfEC10)
    dw lo16(BattleGfxAnimationTurnMemberOver)
    dw lo16(BattleGfxAnimationHideEnemies)
    dw lo16(BattleGfxAnimationDarken)
    dw lo16(BattleGfxAnimationDarkenStart)
    dw lo16(BattleGfxAnimationMoveEnemies)
    dw lo16(BattleGfxAnimationEnemyAway)
    dw lo16(BattleGfxAnimationEnemyBack)
    dw lo16(BattleGfxAnimationLoadColours)
    dw lo16(BattleGfxAnimationSound)
    dw lo16(BattleGfxAnimationSoundIfAsked)
    dw lo16(BattleGfxAnimationToMember)
    dw lo16(BattleGfxAnimationShake)
    dw lo16(BattleGfxAnimationEnemyLowest)
    dw lo16(BattleGfxAnimationSound2C)
    dw lo16(BattleGfxAnimationSoundMiddle)
