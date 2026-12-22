; Battle animation scripts: reading on, jumping and waiting.

; @routine C1:CB45 BattleGfxAnimSkipUnlessFlagged
; WHAT IT DOES: Script command: goes over a stretch of the script unless the slot's
; flag at $6F88 is set.
; HOW: Far call to the routine in the next bank; the parameter is the stretch's length.
; WAITS: no.
; Entry: acc is passed on, high byte 0. Exit: A as that routine leaves it.
    %at($C1CB45, $C1CAF6)
BattleGfxAnimSkipUnlessFlagged:
    jsl BattleGfxSkipIfAsDrawn
    rts

; @routine C1:CFC3 BattleGfxAnimSkipOne
; WHAT IT DOES: Steps the script over one byte, the parameter a command has used.
; HOW: Adds one to the low 16 bits of the pointer at $5B.
; WAITS: no.
; Entry: nothing. Exit: nothing; A is left alone.
    %at($C1CFC3, $C1CF74)
BattleGfxAnimSkipOne:
    ldy.b anim_script_at
    iny
    sty.b anim_script_at
    rts

; @routine C1:D0DD BattleGfxAnimWaitForColumn
; WHAT IT DOES: Script command: holds the script until the picture of slot $50 stands
; over the column this slot started from.
; HOW: Columns are counted in eights of a pixel. The start column at $6F7E and its
; mirror image both count as reached; the other slot's place is taken eight to the
; left, but not in a formation of kind 2. While it is not there, or is off the screen,
; the script goes back three bytes, to the picture before this command, which is so
; shown once more.
; WAITS: no; the script comes round again in the next frame.
; Entry: acc: high byte 0. Exit: what was compared last.
    %at($C1D0DD, $C1D08E)
BattleGfxAnimWaitForColumn:
    ldx.w animation_slot
    lda.w slot_start_x,x
    lsr a
    lsr a
    lsr a
    sta.b display_scratch_1
    lda.w slot_start_x,x
    eor.b #$FF
    inc a
    lsr a
    lsr a
    lsr a
    sta.b display_scratch_2
    lda.w battle_formation_kind
    and.b #$03
    cmp.b #$02
    bne .L1
    tdc
    bra .L2
.L1:
    lda.b #$08
.L2:
    sta.b display_scratch_3
    lda.w slot_80_x+1
    and.b #$01
    bne .L3
    lda.w slot_80_x
    sec
    sbc.b display_scratch_3
    lsr a
    lsr a
    lsr a
    cmp.b display_scratch_1
    beq .L4
    cmp.b display_scratch_2
    beq .L4
.L3:
    ldy.b anim_script_at
    dey
    dey
    dey
    sty.b anim_script_at
.L4:
    rts

; @routine C1:D33B BattleGfxAnimJumpByFacing
; WHAT IT DOES: Script command: jumps to one of two places, by which way the animation
; faces.
; HOW: Two addresses follow the command: the first is for $6F87 at 0, the second for
; anything else.
; WAITS: no.
; Entry: acc: high byte 0. Exit: 0.
    %at($C1D33B, $C1D2EC)
BattleGfxAnimJumpByFacing:
    ldx.w animation_slot
    lda.w slot_facing,x
    beq .L1
    lda.b #$01
    bra .L2
.L1:
    tdc
.L2:
    rep #$20
    asl a
    sta.b display_scratch_10
    lda.b anim_script_at
    inc a
    clc
    adc.b display_scratch_10
    sta.b anim_script_at
    lda.b [anim_script_at]
    dec a
    sta.b anim_script_at
    tdc
    sep #$20
    rts

; @routine C1:D402 BattleGfxAnimFormationKind
; WHAT IT DOES: Tells what kind of formation the slot's owner is in, 0 to 2.
; HOW: It is the battle's own kind at $201F, but for kind 3, where the party stands on
; two sides: there the third and fourth members count as kind 1, everybody else,
; enemies too, as kind 2.
; WAITS: no.
; Entry: nothing. Exit: the kind.
    %at($C1D402, $C1D3B3)
BattleGfxAnimFormationKind:
    ldx.w animation_slot
    lda.w battle_formation_kind
    and.b #$03
    cmp.b #$03
    bne .L2
    lda.w slot_owner,x
    bmi .L1
    cmp.b #$02
    bcc .L1
    lda.b #$01
    bra .L2
.L1:
    lda.b #$02
    rts
    %at($C1D41F, $C1D3D0)
.L2:
    rts

; @routine C1:D420 BattleGfxAnimJumpByFormation
; WHAT IT DOES: Script command: jumps to one of three places, by the formation the
; slot's owner is in.
; HOW: Three addresses follow the command, for kinds 0, 1 and 2.
; WAITS: no.
; Entry: acc: high byte 0. Exit: 0.
    %at($C1D420, $C1D3D1)
BattleGfxAnimJumpByFormation:
    jsr.w BattleGfxAnimFormationKind
    rep #$20
    asl a
    sta.b display_scratch_10
    lda.b anim_script_at
    inc a
    clc
    adc.b display_scratch_10
    sta.b anim_script_at
    lda.b [anim_script_at]
    dec a
    sta.b anim_script_at
    tdc
    sep #$20
    rts

; @routine C1:D9D4 BattleGfxAnimRunCommand
; WHAT IT DOES: Carries out one script command, a byte from $80 on.
; HOW: The low seven bits pick the routine from a table; the script is moved on to the
; byte after the command first.
; WAITS: as the command does.
; Entry: acc: the command, high byte 0; slot: the slot at work, kept in $7AF6.
; Exit: A and X as the command leaves them, X being the slot again.
    %at($C1D9D4, $C1D985)
BattleGfxAnimRunCommand:
    and.b #$7F
    asl a
    stx.w animation_slot
    tax
    ldy.b anim_script_at
    iny
    sty.b anim_script_at
    jmp.w (BattleGfxAnimCommandTable,x)

; @routine C1:DB20 BattleGfxAnimJump
; WHAT IT DOES: Script command: goes on at the address that follows it.
; HOW: The pointer is set one byte short, for the loop's own step.
; WAITS: no.
; Entry: nothing. Exit: 0 and the slot.
    %at($C1DB20, $C1DAD1)
BattleGfxAnimJump:
    ldx.w animation_slot
    rep #$20
    lda.b [anim_script_at]
    dec a
    sta.b anim_script_at
    tdc
    sep #$20
    rts

; @routine C1:DB2E BattleGfxAnimJumpBySide
; WHAT IT DOES: Script command: jumps to one of two places by the flag at $64BA.
; HOW: Two addresses follow: the first is for 0, the second for anything else.
; WAITS: no.
; Entry: acc: high byte 0. Exit: 0 and the slot.
    %at($C1DB2E, $C1DADF)
BattleGfxAnimJumpBySide:
    ldx.w animation_slot
    lda.w party_in_armour
    beq .L1
    lda.b #$01
.L1:
    rep #$20
    asl a
    sta.b display_scratch_10
    lda.b anim_script_at
    clc
    adc.b display_scratch_10
    sta.b anim_script_at
    lda.b [anim_script_at]
    dec a
    sta.b anim_script_at
    tdc
    sep #$20
    rts

; @routine C1:DB4D BattleGfxAnimWaitForLine
; WHAT IT DOES: Script command: waits until the screen is drawn down to a line, so that
; what the script does next shows below it.
; HOW: The parameter is the line. The counter is latched and read, low byte only, until
; it is there. The US version first waits for the vertical blank to be over and then
; for the end of a horizontal one.
; WAITS: for the end of the vertical blank and of one horizontal blank (US), then for
; the line.
; Entry: nothing. Exit: the slot.
    %at($C1DB4D, $C1DAFE)
BattleGfxAnimWaitForLine:
if !JP == 0
    lda.l HVBJOY
else
    lda.l STAT78
endif
if !JP == 0
    bmi BattleGfxAnimWaitForLine
.L1:
    lda.l HVBJOY
    and.b #$40
    beq .L1
.L2:
    lda.l HVBJOY
    and.b #$40
    bne .L2
.L3:
    lda.l STAT78
endif
    lda.l SLHV
    lda.l OPVCT
    cmp.b [anim_script_at]
if !JP == 0
    bcc .L3
else
    bcc BattleGfxAnimWaitForLine
endif
    ldx.w animation_slot
    rts

; @routine C1:DB77 BattleGfxAnimJumpByOwner
; WHAT IT DOES: Script command: jumps by who the slot belongs to.
; HOW: Five addresses follow: one for each party member and one for the enemies.
; WAITS: no.
; Entry: acc: high byte 0. Exit: 0 and the slot.
    %at($C1DB77, $C1DB12)
BattleGfxAnimJumpByOwner:
    ldx.w animation_slot
    lda.w slot_owner,x
    bra BattleGfxAnimJumpByBattler

; @routine C1:DB7F BattleGfxAnimJumpByTarget
; WHAT IT DOES: Script command: jumps by whom the slot is aimed at.
; HOW: Five addresses follow: one for each party member and one for the enemies.
; WAITS: no.
; Entry: acc: high byte 0. Exit: 0 and the slot.
    %at($C1DB7F, $C1DB1A)
BattleGfxAnimJumpByTarget:
    ldx.w animation_slot
    lda.w slot_target,x

; @routine C1:DB85 BattleGfxAnimJumpByBattler
; WHAT IT DOES: Goes on where the script's list says for one battler.
; HOW: Entries 0 to 3 are the party's, entry 4 is for every enemy.
; WAITS: no.
; Entry: battler: its number, high byte 0; enemy: whether that has its top bit set.
; Exit: 0.
    %at($C1DB85, $C1DB20)
BattleGfxAnimJumpByBattler:
    bmi .L1
    and.b #$03
    bra .L2
.L1:
    lda.b #$04
.L2:
    rep #$20
    asl a
    sta.b display_scratch_10
    lda.b anim_script_at
    clc
    adc.b display_scratch_10
    sta.b anim_script_at
    lda.b [anim_script_at]
    dec a
    sta.b anim_script_at
    tdc
    sep #$20
    rts

; The jump table of BattleGfxAnimRunCommand.
    %at($C1D9E3, $C1D994)
BattleGfxAnimCommandTable:
    dw lo16(BattleGfxAnimationMore)
    dw lo16(BattleGfxAnimPoseOwner)
    dw lo16(BattleGfxAnimPoseTarget)
    dw lo16(BattleGfxAnimStep)
    dw lo16(BattleGfxAnimSetPictureTime)
    dw lo16(BattleGfxAnimPlaceOnStart)
    dw lo16(BattleGfxAnimStepOwner)
    dw lo16(BattleGfxAnimStepTarget)
    dw lo16(BattleGfxAnimHopForward)
    dw lo16(BattleGfxAnimLoopStart)
    dw lo16(BattleGfxAnimLoopEnd)
    dw lo16(BattleGfxAnimPictureLoopStart)
    dw lo16(BattleGfxAnimPictureLoopEnd)
    dw lo16(BattleGfxAnimStepIfNearHand)
    dw lo16(BattleGfxAnimSetBehindByHand)
    dw lo16(BattleGfxAnimStepIfNearHand)
    dw lo16(BattleGfxAnimSetPriority)
    dw lo16(BattleGfxAnimStartAsOwner)
    dw lo16(BattleGfxAnimFly)
    dw lo16(BattleGfxAnimSetDistance)
    dw lo16(BattleGfxAnimAimAtRandomSpot)
    dw lo16(BattleGfxAnimMeasureFlight)
    dw lo16(BattleGfxAnimFlyAndReturn)
    dw lo16(BattleGfxAnimStartReturnFlight)
    dw lo16(BattleGfxAnimCyclePictures)
    dw lo16(BattleGfxAnimSetPictureBits)
    dw lo16(BattleGfxAnimFaceAsTarget)
    dw lo16(BattleGfxAnimSetBehindByTargetSide)
    dw lo16(BattleGfxAnimStepIfTargetUsual)
    dw lo16(BattleGfxAnimPictureByTargetSide)
    dw lo16(BattleGfxAnimTurnByTargetSide)
    dw lo16(BattleGfxAnimLoopStartByTargets)
    dw lo16(BattleGfxAnimLeapForward)
    dw lo16(BattleGfxAnimLeapBack)
    dw lo16(BattleGfxAnimTurnPictures)
    dw lo16(BattleGfxAnimTurnColoursUp)
    dw lo16(BattleGfxAnimTurnColoursDown)
    dw lo16(BattleGfxAnimSetRoundWindowAll)
    dw lo16(BattleGfxAnimChangeRoundWindow)
    dw lo16(BattleGfxAnimDrawRoundWindow)
    dw lo16(BattleGfxAnimRoundWindowOnStart)
    dw lo16(BattleGfxAnimMoveRoundWindow)
    dw lo16(BattleGfxAnimSetLayer3Darker)
    dw lo16(BattleGfxAnimSetLayer3Lighter)
    dw lo16(BattleGfxAnimSetWaves)
    dw lo16(BattleGfxAnimChooseScrollTable)
    dw lo16(BattleGfxAnimRunWaves)
    dw lo16(BattleGfxAnimSetBackgroundDarker)
    dw lo16(BattleGfxAnimSetBackgroundLighter)
    dw lo16(BattleGfxAnimSetSpritesDarker)
    dw lo16(BattleGfxAnimSetSpritesLighter)
    dw lo16(BattleGfxAnimStepLayer3Lighter)
    dw lo16(BattleGfxAnimStepLayer3Darker)
    dw lo16(BattleGfxAnimStepBackgroundLighter)
    dw lo16(BattleGfxAnimStepBackgroundDarker)
    dw lo16(BattleGfxAnimStepSpritesLighter)
    dw lo16(BattleGfxAnimStepSpritesDarker)
    dw lo16(BattleGfxAnimSetEnemiesDarker)
    dw lo16(BattleGfxAnimSetEnemiesLighter)
    dw lo16(BattleGfxAnimStepEnemiesLighter)
    dw lo16(BattleGfxAnimStepEnemiesDarker)
    dw lo16(BattleGfxAnimKeepMaps)
    dw lo16(BattleGfxAnimSetMosaic)
    dw lo16(BattleGfxAnimCall)
    dw lo16(BattleGfxAnimReturn)
    dw lo16(BattleGfxAnimFlyThrough)
    dw lo16(BattleGfxAnimLetGoOn)
    dw lo16(BattleGfxAnimRoundWindowOnGoal)
    dw lo16(BattleGfxAnimAnchorLayer)
    dw lo16(BattleGfxAnimJumpByBlow)
    dw lo16(BattleGfxAnimHomeMember)
    dw lo16(BattleGfxAnimationMoreFar)
    dw lo16(BattleGfxAnimSetPoseRow)
    dw lo16(BattleGfxAnimPlaySound)
    dw lo16(BattleGfxAnimSetFastSteps)
    dw lo16(BattleGfxAnimSetTrail)
    dw lo16(BattleGfxAnimSetLayer1Darker)
    dw lo16(BattleGfxAnimSetLayer1Lighter)
    dw lo16(BattleGfxAnimStepLayer1Lighter)
    dw lo16(BattleGfxAnimStepLayer1Darker)
    dw lo16(BattleGfxAnimSetAllPriorities)
    dw lo16(BattleGfxAnimHoldDrawingOrder)
    dw lo16(BattleGfxAnimSetGoal)
    dw lo16(BattleGfxAnimRoundWindowOnMember)
    dw lo16(BattleGfxAnimSetColourArithmetic)
    dw lo16(BattleGfxAnimTurnTarget)
    dw lo16(BattleGfxAnimSetBackgroundDrift)
    dw lo16(BattleGfxAnimSway)
    dw lo16(BattleGfxAnimCircleMember)
    dw lo16(BattleGfxAnimSetOwnerPriority)
    dw lo16(BattleGfxAnimSwingOnWave)
    dw lo16(BattleGfxAnimSkipUnlessInPlace)
    dw lo16(BattleGfxAnimTriangleDraw)
    dw lo16(BattleGfxAnimTriangleSet)
    dw lo16(BattleGfxAnimTriangleToOwner)
    dw lo16(BattleGfxAnimTriangleToTarget)
    dw lo16(BattleGfxAnimTriangleChange)
    dw lo16(BattleGfxAnimShowOwner)
    dw lo16(BattleGfxAnimEnemyLeapsAhead)
    dw lo16(BattleGfxAnimEnemyLeapsBack)
    dw lo16(BattleGfxAnimSetLineByBattlers)
    dw lo16(BattleGfxAnimMemberLeapsAhead)
    dw lo16(BattleGfxAnimMemberLeapsBack)
    dw lo16(BattleGfxAnimSetLineByPlaces)
    dw lo16(BattleGfxAnimSwirl)
    dw lo16(BattleGfxAnimShakePicture)
    dw lo16(BattleGfxAnimPickMapQuarter)
    dw lo16(BattleGfxAnimJumpBySlotCount)
    dw lo16(BattleGfxAnimSetSlotLayer)
    dw lo16(BattleGfxAnimHomePicture)
    dw lo16(BattleGfxAnimSetTargetPriority)
    dw lo16(BattleGfxAnimSwirlFlat)
    dw lo16(BattleGfxAnimJumpByTarget)
    dw lo16(BattleGfxAnimShowTarget)
    dw lo16(BattleGfxAnimMeasureBackward)
    dw lo16(BattleGfxAnimJumpByOwner)
    dw lo16(BattleGfxAnimSetPicturesBehind)
    dw lo16(BattleGfxAnimLoopWhileOthersRun)
    dw lo16(BattleGfxAnimTriangleDrawSkewed)
    dw lo16(BattleGfxAnimWaitForLine)
    dw lo16(BattleGfxAnimJumpBySide)
    dw lo16(BattleGfxAnimSetGlow)
    dw lo16(BattleGfxAnimJump)
    dw lo16(BattleGfxAnimSetPartyDarker)
    dw lo16(BattleGfxAnimSetPartyLighter)
    dw lo16(BattleGfxAnimStepPartyLighter)
    dw lo16(BattleGfxAnimStepPartyDarker)
