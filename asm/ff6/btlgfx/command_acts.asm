; How the battle commands look: the motion of who acts and the animation that goes with it,
; one routine for each command.

; @routine C1:BA5C BattleGfxCommand24
; WHAT IT DOES: Shows battle command $24. An act without a target is given to the party
; member that is character 13.
; HOW: If the act record aims at nobody, looks through the four members for the number
; 13 at $2EC6, 32 bytes apart, and writes his place into the record as who acts; without
; him nothing is shown. Then motion $36, unless the ready animation was all there was.
; WAITS: for the frames the motion takes.
; Entry: nothing. Exit: nothing.
    %at($C1BA5C, $C1BA0D)
BattleGfxCommand24:
    jsr.w BattleGfxMakeFiguresReady
    jsr.w BattleGfxAnyTargets
    bcs .L3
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
    tya
    ldy.w #$0001
    sta.b (display_action_pointer),y
.L3:
    jsr.w BattleGfxHasTarget
    bcc .L4
    lda.b #$36
    jmp.w BattleGfxPlayCommandOnActor
.L4:
    rts

; @routine C1:BA8B BattleGfxCommand23
; WHAT IT DOES: Shows battle command $23: motion $35, if there is a target.
; HOW: The figures are made ready, then the motion is played.
; WAITS: for the frames the motion takes.
; Entry: nothing. Exit: nothing.
    %at($C1BA8B, $C1BA3C)
BattleGfxCommand23:
    jsr.w BattleGfxMakeFiguresReady
    jsr.w BattleGfxHasTarget
    bcc .L1
    lda.b #$35
    jsr.w BattleGfxMotionAndHold
.L1:
    rts

; @routine C1:BA99 BattleGfxCommandPossess
; WHAT IT DOES: Shows Possess: motion $34, if there is a target.
; HOW: The motion routine that leaves the act record as it is.
; WAITS: for the frames the motion takes.
; Entry: nothing. Exit: nothing.
    %at($C1BA99, $C1BA4A)
BattleGfxCommandPossess:
    jsr.w BattleGfxHasTarget
    bcc .L1
    lda.b #$34
    jsr.w BattleGfxPlayCommandOnTargets
    jsr.w BattleGfxMarkActorDone
.L1:
    rts

; @routine C1:BAA7 BattleGfxCommandRunic
; WHAT IT DOES: Shows Runic: motion 5, unless the act record says to leave it out.
; HOW: Bit 7 of the record's flags leaves it out.
; WAITS: for the frames the motion takes.
; Entry: nothing. Exit: nothing.
    %at($C1BAA7, $C1BA58)
BattleGfxCommandRunic:
    jsr.w BattleGfxMakeFiguresReady
    lda.b (display_action_pointer)
    bmi .L1
    lda.b #$05
    jsr.w BattleGfxMotionAndHold
.L1:
    rts

; @routine C1:BAB4 BattleGfxCommand25
; WHAT IT DOES: Shows battle command $25: motion $37, unless the act record says to leave
; it out.
; HOW: Here it is bit 6 of the record's flags that leaves it out.
; WAITS: for the frames the motion takes.
; Entry: nothing. Exit: nothing.
    %at($C1BAB4, $C1BA65)
BattleGfxCommand25:
    jsr.w BattleGfxMakeFiguresReady
    lda.b (display_action_pointer)
    and.b #$40
    bne .L1
    lda.b #$37
    jsr.w BattleGfxMotionAndHold
.L1:
    rts

; @routine C1:BB07 BattleGfxCommand20
; WHAT IT DOES: Shows battle command $20: motion $38.
; HOW: The figures are made ready, then the motion is played.
; WAITS: for the frames the motion takes.
; Entry: nothing. Exit: nothing.
    %at($C1BB07, $C1BAB8)
BattleGfxCommand20:
    jsr.w BattleGfxMakeFiguresReady
    lda.b #$38
    jmp.w BattleGfxMotionAndHold

; @routine C1:BB0F BattleGfxCommandDance
; WHAT IT DOES: Shows Dance: the battle background turns into the dance's own, then the
; dance goes on like Rage.
; HOW: Byte 3 of the display command is the new background, $FF for none. A background
; that has a mark in the list at C2:E462 stays.
; WAITS: for the frames the change and the motion take.
; Entry: nothing. Exit: nothing.
    %at($C1BB0F, $C1BAC0)
BattleGfxCommandDance:
    jsr.w BattleGfxMakeFiguresReady
    lda.w battle_background_shown
    tax
    lda.l background_kept_by_dance,x
    bne BattleGfxCommandRage
    ldy.w #$0003
    lda.b (display_command_pointer),y
    cmp.b #$FF
    beq BattleGfxCommandRage
    jsr.w BattleGfxChangeBackground

; @routine C1:BB28 BattleGfxCommandRage
; WHAT IT DOES: Shows Rage, and the second half of Dance: motion 6, then the attack that
; came of it.
; HOW: Bits 4 and 7 of the act record's flags each leave the motion out. The attack is
; shown as magic if there is a target. Raises $ECBB, which the animation commands for
; sound ask for.
; WAITS: for the frames the motion and the animation take.
; Entry: nothing. Exit: nothing.
    %at($C1BB28, $C1BAD9)
BattleGfxCommandRage:
    inc.w extra_sounds_on
    jsr.w BattleGfxMakeFiguresReady
    lda.b (display_action_pointer)
    and.b #$10
    bne .L1
    lda.b (display_action_pointer)
    bmi .L1
    lda.b #$06
    jsr.w BattleGfxMotionAndHold
.L1:
    jsr.w BattleGfxAnyTargets
    bcc .L2
    jsr.w BattleGfxShowMagic
.L2:
    rts

; @routine C1:BB46 BattleGfxCommandShock
; WHAT IT DOES: Shows Shock: motion 7, if there is a target.
; HOW: The figures are made ready by the target check itself.
; WAITS: for the frames the motion takes.
; Entry: nothing. Exit: nothing.
    %at($C1BB46, $C1BAF7)
BattleGfxCommandShock:
    jsr.w BattleGfxHasTarget
    bcc .L1
    lda.b #$07
    jsr.w BattleGfxMotionAndHold
.L1:
    rts

; @routine C1:BB51 BattleGfxCommandControl
; WHAT IT DOES: Shows Control: motion $39, if there is a target.
; HOW: The motion routine that leaves the act record as it is.
; WAITS: for the frames the motion takes.
; Entry: nothing. Exit: nothing.
    %at($C1BB51, $C1BB02)
BattleGfxCommandControl:
    jsr.w BattleGfxHasTarget
    bcc .L1
    lda.b #$39
    jsr.w BattleGfxPlayCommandOnTargets
    jsr.w BattleGfxMarkActorDone
.L1:
    rts

; @routine C1:BB5F BattleGfxCommandHealth
; WHAT IT DOES: Shows Health: the ready animation, then motion $27, if there is a target.
; HOW: Without a target the check has shown the ready animation already.
; WAITS: for the frames the animation and the motion take.
; Entry: nothing. Exit: nothing.
    %at($C1BB5F, $C1BB10)
BattleGfxCommandHealth:
    jsr.w BattleGfxHasTarget
    bcc .L1
    jsr.w BattleGfxMakeFiguresReady
    ldx.w #$0F6C
    jsr.w BattleGfxPlayAttackData
    lda.b #$27
    jsr.w BattleGfxMotionAndHold
.L1:
    rts

; @routine C1:BB73 BattleGfxCommandLeap
; WHAT IT DOES: Shows Leap: motion $26, if there is a target.
; HOW: The motion routine that leaves the act record as it is.
; WAITS: for the frames the motion takes.
; Entry: nothing. Exit: nothing.
    %at($C1BB73, $C1BB24)
BattleGfxCommandLeap:
    jsr.w BattleGfxMakeFiguresReady
    jsr.w BattleGfxHasTarget
    bcc .L1
    lda.b #$26
    jsr.w BattleGfxPlayCommandOnTargets
    jsr.w BattleGfxMarkActorDone
.L1:
    rts

; @routine C1:BB84 BattleGfxCommandSteal
; WHAT IT DOES: Shows Steal: motion 2 at the target, or an animation of its own if there
; is none.
; HOW: Bit 7 of the act record's flags, or no target, picks the animation at offset
; $1626 of the records.
; WAITS: for the frames the motion or the animation takes.
; Entry: nothing. Exit: nothing.
    %at($C1BB84, $C1BB35)
BattleGfxCommandSteal:
    jsr.w BattleGfxMakeFiguresReady
    lda.b (display_action_pointer)
    bmi .L1
    jsr.w BattleGfxHasTarget
    bcc .L1
    lda.b #$02
    jsr.w BattleGfxPlayCommandOnActor
    jmp.w BattleGfxMakeFiguresReady
.L1:
    jsr.w BattleGfxMakeFiguresReady
    ldx.w #$1626
    jsr.w BattleGfxPlayAttackData
    rts

; @routine C1:BBA2 BattleGfxCommandCapture
; WHAT IT DOES: Shows Capture: motion $0E to the target, the strike with the weapon, and
; motion $0F back.
; HOW: Counts up the member's mark at $61AE meanwhile, unless $62A4 forbids it: he stands
; out of his row between the parts. It is 0 afterwards.
; WAITS: for the frames the motions and the strike take.
; Entry: nothing. Exit: nothing.
    %at($C1BBA2, $C1BB53)
BattleGfxCommandCapture:
    jsr.w BattleGfxMakeFiguresReady
    lda.b (display_action_pointer)
    bmi .L3
    jsr.w BattleGfxHasTarget
    bcc .L3
    jsr.w BattleGfxWhoActs
    lda.b display_scratch_1
    and.b #$03
    tax
    phx
    lda.w action_not_counted
    bne .L1
    inc.w member_stepped_out,x
.L1:
    lda.b #$0E
    jsr.w BattleGfxPlayCommandOnActor
    jsr.w BattleGfxStrike
    lda.b #$0F
    jsr.w BattleGfxPlayCommandOnActor
    plx
    lda.w action_not_counted
    bne .L2
    stz.w member_stepped_out,x
.L2:
    jsr.w BattleGfxMakeFiguresReady
.L3:
    rts

; @routine C1:BBD9 BattleGfxCommandRevert
; WHAT IT DOES: Shows Revert: motion 1.
; HOW: The figures are made ready, then the motion is played.
; WAITS: for the frames the motion takes.
; Entry: nothing. Exit: nothing.
    %at($C1BBD9, $C1BB8A)
BattleGfxCommandRevert:
    jsr.w BattleGfxMakeFiguresReady
    lda.b #$01

; @routine C1:BBDE BattleGfxMotionAndHold
; WHAT IT DOES: Plays a motion and marks the member who acts as out of his row, so that he
; is brought back later.
; HOW: The motion routine that also copies bytes 2 and 3 of the act record over its bytes
; 4 and 5, then the mark at $61AE.
; WAITS: for the frames the motion takes.
; Entry: the motion's number, the high byte 0. Exit: nothing.
    %at($C1BBDE, $C1BB8F)
BattleGfxMotionAndHold:
    jsr.w BattleGfxPlayCommandOnActor
    jmp.w BattleGfxMarkActorDone

; @routine C1:BBE4 BattleGfxCommandMorph
; WHAT IT DOES: Shows Morph: motion 0.
; HOW: The figures are made ready, then the motion is played.
; WAITS: for the frames the motion takes.
; Entry: nothing. Exit: nothing.
    %at($C1BBE4, $C1BB95)
BattleGfxCommandMorph:
    jsr.w BattleGfxMakeFiguresReady
    tdc
    bra BattleGfxMotionAndHold

; @routine C1:BBEA BattleGfxCommandGpRain
; WHAT IT DOES: Shows GP Rain: motion $24, if there is a target.
; HOW: The figures are made ready by the target check itself.
; WAITS: for the frames the motion takes.
; Entry: nothing. Exit: nothing.
    %at($C1BBEA, $C1BB9B)
BattleGfxCommandGpRain:
    jsr.w BattleGfxHasTarget
    bcc .L1
    lda.b #$24
    bra BattleGfxMotionAndHold
.L1:
    rts

; @routine C1:BBF4 BattleGfxHasTarget
; WHAT IT DOES: Says whether the command has anything to show at a target. If it has none,
; who acts still gets ready before nothing happens.
; HOW: Bytes 2 to 11 of the act record are all 0 when there is no target. Then the
; figures are made ready and the ready animation is played, unless bit 7 of the flags
; leaves it out; with that bit the answer is yes all the same.
; WAITS: for the frames of the ready animation if it is played.
; Entry: nothing. Exit: carry set if the command's motion is to be shown.
    %at($C1BBF4, $C1BBA5)
BattleGfxHasTarget:
    jsr.w BattleGfxAnyTargets
    bcs .L1
    jsr.w BattleGfxMakeFiguresReady
    lda.b (display_action_pointer)
    bmi .L1
    ldx.w #$0F6C
    jsr.w BattleGfxPlayAttackData
    jsr.w BattleGfxMarkActorDone
    jsr.w BattleGfxRestoreEnemyLooks
    clc
    rts
.L1:
    sec
    rts

; @routine C1:BC10 BattleGfxCommandTools
; WHAT IT DOES: Shows Tools: the animation of the tool that was used, if there is a target.
; HOW: Byte 2 of the display command is the tool, counted from the first; their
; animations start at offset $11F0 of the records.
; WAITS: for the frames the animation takes.
; Entry: nothing. Exit: nothing.
    %at($C1BC10, $C1BBC1)
BattleGfxCommandTools:
    jsr.w BattleGfxMakeFiguresReady
    jsr.w BattleGfxHasTarget
    bcc .L1
    jsr.w BattleGfxMakeFiguresReady
    ldx.w #$11F0
    stx.b display_scratch_8
    ldy.w #$0002
    lda.b (display_command_pointer),y
    jsr.w BattleGfxOpenAnimation
    jsr.w BattleGfxPlayAttack
    jsr.w BattleGfxRestoreEnemyLooks
    jsr.w BattleGfxMarkActorDone
.L1:
    rts

; @routine C1:BC32 BattleGfxMakeFiguresReady
; WHAT IT DOES: Gets the figures ready for an act: the enemies' attributes put aside, who
; is aimed at noted, and who acts turned towards them.
; HOW: Four steps, each a routine of its own.
; WAITS: for a few frames if an enemy flashes before it acts.
; Entry: nothing. Exit: A as the last step leaves it, its high byte 0.
    %at($C1BC32, $C1BBE3)
BattleGfxMakeFiguresReady:
    jsr.w BattleGfxKeepEnemyLooks
    jsr.w BattleGfxReadTargets
    jsr.w BattleGfxClearActorPose
    jmp.w BattleGfxReadyActor

; @routine C1:BC3E BattleGfxCommandItem
; WHAT IT DOES: Shows Item: the ready animation, then the item's own if there is a target.
; HOW: Byte 2 of the display command is the item. The words at D1:0000 are the offsets
; of the animation records for items $E0 on, $FF $FF for none; an item below $E0 takes
; the entry $E0 itself.
; WAITS: for the frames the animations take.
; Entry: nothing. Exit: nothing.
    %at($C1BC3E, $C1BBEF)
BattleGfxCommandItem:
    jsr.w BattleGfxMakeFiguresReady
    lda.b (display_action_pointer)
    bmi .L1
    ldx.w #$0F6C
    jsr.w BattleGfxPlayAttackData
    jsr.w BattleGfxMarkActorDone
.L1:
    jsr.w BattleGfxAnyTargets
    bcc .L4
    ldy.w #$0002
    lda.b (display_command_pointer),y
    cmp.b #$E0
    bcc .L2
    sec
    sbc.b #$E0
    bra .L3
.L2:
    lda.b #$E0
.L3:
    rep #$20
    asl a
    tax
    lda.l item_animations,x
    tax
    tdc
    sep #$20
    cpx.w #$FFFF
    beq .L4
    phx
    jsr.w BattleGfxResetAnimationState
    plx
    stx.b display_scratch_8
    tdc
    jsr.w BattleGfxOpenAnimation
    jsr.w BattleGfxPlayAttack
.L4:
    jmp.w BattleGfxRestoreEnemyLooks

; @routine C1:BC85 BattleGfxCommandUnseen
; WHAT IT DOES: The battle commands with nothing of their own to show: Mimic, Defend, $1E
; and $1F.
; HOW: Returns.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C1BC85, $C1BC36)
BattleGfxCommandUnseen:
    rts
