; The world map's script for a party on foot: reading commands, how the party stands, the end.

; @routine EE:78FB WorldWalkScriptFrame
; WHAT IT DOES: Runs the world map's script for one frame.
; HOW: Stops the party first (both speeds to 0). A command that said it takes more
; frames is done again from $F0; otherwise the next one is read.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($EE78FB, $EE78F5)
WorldWalkScriptFrame:
    php
    ldx.w #$0000
    stx.b world_party_speed_x
    stx.b world_party_speed_y
    lda.b world_party_state
    bit.b #$04
    beq WorldWalkScriptNext
    lda.b world_script_command
    bra WorldWalkScriptDispatch

; @routine EE:790D WorldWalkScriptNext
; WHAT IT DOES: Takes the next command of the world map's script and does it.
; HOW: Reads the byte at the script's pointer plus offset into $F0, moves the
; offset on and runs into the dispatcher. Every command that takes no time ends here.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($EE790D, $EE7907)
WorldWalkScriptNext:
    ldy.b world_script_place
    lda.b [world_script_pointer],y
    sta.b world_script_command
    iny
    sty.b world_script_place

; @routine EE:7916 WorldWalkScriptDispatch
; WHAT IT DOES: Goes to the routine of a script command.
; HOW: The command's number, doubled, is the place in a table of 256 addresses.
; WAITS: no.
; Entry: the command. Exit: nothing.
    %at($EE7916, $EE7910)
WorldWalkScriptDispatch:
    rep #$20
    and.w #$00FF
    asl a
    tax
    jmp.w (WorldWalkScriptCommandTable,x)

; @routine EE:7920 WorldWalkScriptFrameDone
; WHAT IT DOES: Ends the script's work for this frame.
; HOW: The original only puts back the processor flags that the frame's start saved
; and returns; nothing of that is left in C.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($EE7920, $EE791A)
WorldWalkScriptFrameDone:
    plp
    rts

; @routine EE:7922 WorldWalkScriptPose
; WHAT IT DOES: Commands $00 to $7F: shows the party's leader in the pose of that number.
; HOW: The command itself is the pose; the routine called sets up the sprite.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($EE7922, $EE791C)
WorldWalkScriptPose:
    sep #$20
    lda.b world_script_command
    sta.b world_leader_pose
    sep #$10
    jsr.w WorldFigureShow
    rep #$10
    jmp.w WorldWalkScriptNext

; @routine EE:7D9E WorldWalkScriptTurnUp
; WHAT IT DOES: Commands $CA to $CC: turns the party to face up.
; HOW: Facing 0; the picture is set by the routine called.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($EE7D9E, $EE7D98)
WorldWalkScriptTurnUp:
    sep #$20
    lda.b #$00
    sta.b world_party_facing
    sep #$10
    jsr.w WorldFigurePose
    rep #$10
    jmp.w WorldWalkScriptNext

; @routine EE:7DAE WorldWalkScriptTurnRight
; WHAT IT DOES: Command $CD: turns the party to face right.
; HOW: Facing 1; the picture is set by the routine called.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($EE7DAE, $EE7DA8)
WorldWalkScriptTurnRight:
    sep #$20
    lda.b #$01
    sta.b world_party_facing
    sep #$10
    jsr.w WorldFigurePose
    rep #$10
    jmp.w WorldWalkScriptNext

; @routine EE:7DBE WorldWalkScriptTurnDown
; WHAT IT DOES: Command $CE: turns the party to face down.
; HOW: Facing 2; the picture is set by the routine called.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($EE7DBE, $EE7DB8)
WorldWalkScriptTurnDown:
    sep #$20
    lda.b #$02
    sta.b world_party_facing
    sep #$10
    jsr.w WorldFigurePose
    rep #$10
    jmp.w WorldWalkScriptNext

; @routine EE:7DCE WorldWalkScriptTurnLeft
; WHAT IT DOES: Command $CF: turns the party to face left.
; HOW: Facing 3; the picture is set by the routine called.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($EE7DCE, $EE7DC8)
WorldWalkScriptTurnLeft:
    sep #$20
    lda.b #$03
    sta.b world_party_facing
    sep #$10
    jsr.w WorldFigurePose
    rep #$10
    jmp.w WorldWalkScriptNext

; @routine EE:7DDE WorldWalkScriptShowParty
; WHAT IT DOES: Command $D0: shows the party again.
; HOW: Clears bit 5 of $E7. The sprite follows when its picture is next set.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($EE7DDE, $EE7DD8)
WorldWalkScriptShowParty:
    sep #$20
    lda.b world_party_state
    and.b #$DF
    sta.b world_party_state
    jmp.w WorldWalkScriptNext

; @routine EE:7DE9 WorldWalkScriptHideParty
; WHAT IT DOES: Command $D1: hides the party.
; HOW: Sets bit 5 of $E7, which places the sprite below the screen when its picture
; is next set.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($EE7DE9, $EE7DE3)
WorldWalkScriptHideParty:
    sep #$20
    lda.b world_party_state
    ora.b #$20
    sta.b world_party_state
    jmp.w WorldWalkScriptNext

; @routine EE:817E WorldWalkScriptEnd
; WHAT IT DOES: Command $FF: ends the script and gives the party back to the player.
; HOW: Clears bits 0 and 1 of $E7.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($EE817E, $EE8178)
WorldWalkScriptEnd:
    sep #$20
    lda.b world_party_state
    and.b #$FC
    sta.b world_party_state
    jmp.w WorldWalkScriptFrameDone

; The jump table of WorldWalkScriptDispatch.
    %at($EE8189, $EE8183)
WorldWalkScriptCommandTable:
    dw lo16(WorldWalkScriptPose)
    dw lo16(WorldWalkScriptPose)
    dw lo16(WorldWalkScriptPose)
    dw lo16(WorldWalkScriptPose)
    dw lo16(WorldWalkScriptPose)
    dw lo16(WorldWalkScriptPose)
    dw lo16(WorldWalkScriptPose)
    dw lo16(WorldWalkScriptPose)
    dw lo16(WorldWalkScriptPose)
    dw lo16(WorldWalkScriptPose)
    dw lo16(WorldWalkScriptPose)
    dw lo16(WorldWalkScriptPose)
    dw lo16(WorldWalkScriptPose)
    dw lo16(WorldWalkScriptPose)
    dw lo16(WorldWalkScriptPose)
    dw lo16(WorldWalkScriptPose)
    dw lo16(WorldWalkScriptPose)
    dw lo16(WorldWalkScriptPose)
    dw lo16(WorldWalkScriptPose)
    dw lo16(WorldWalkScriptPose)
    dw lo16(WorldWalkScriptPose)
    dw lo16(WorldWalkScriptPose)
    dw lo16(WorldWalkScriptPose)
    dw lo16(WorldWalkScriptPose)
    dw lo16(WorldWalkScriptPose)
    dw lo16(WorldWalkScriptPose)
    dw lo16(WorldWalkScriptPose)
    dw lo16(WorldWalkScriptPose)
    dw lo16(WorldWalkScriptPose)
    dw lo16(WorldWalkScriptPose)
    dw lo16(WorldWalkScriptPose)
    dw lo16(WorldWalkScriptPose)
    dw lo16(WorldWalkScriptPose)
    dw lo16(WorldWalkScriptPose)
    dw lo16(WorldWalkScriptPose)
    dw lo16(WorldWalkScriptPose)
    dw lo16(WorldWalkScriptPose)
    dw lo16(WorldWalkScriptPose)
    dw lo16(WorldWalkScriptPose)
    dw lo16(WorldWalkScriptPose)
    dw lo16(WorldWalkScriptPose)
    dw lo16(WorldWalkScriptPose)
    dw lo16(WorldWalkScriptPose)
    dw lo16(WorldWalkScriptPose)
    dw lo16(WorldWalkScriptPose)
    dw lo16(WorldWalkScriptPose)
    dw lo16(WorldWalkScriptPose)
    dw lo16(WorldWalkScriptPose)
    dw lo16(WorldWalkScriptPose)
    dw lo16(WorldWalkScriptPose)
    dw lo16(WorldWalkScriptPose)
    dw lo16(WorldWalkScriptPose)
    dw lo16(WorldWalkScriptPose)
    dw lo16(WorldWalkScriptPose)
    dw lo16(WorldWalkScriptPose)
    dw lo16(WorldWalkScriptPose)
    dw lo16(WorldWalkScriptPose)
    dw lo16(WorldWalkScriptPose)
    dw lo16(WorldWalkScriptPose)
    dw lo16(WorldWalkScriptPose)
    dw lo16(WorldWalkScriptPose)
    dw lo16(WorldWalkScriptPose)
    dw lo16(WorldWalkScriptPose)
    dw lo16(WorldWalkScriptPose)
    dw lo16(WorldWalkScriptPose)
    dw lo16(WorldWalkScriptPose)
    dw lo16(WorldWalkScriptPose)
    dw lo16(WorldWalkScriptPose)
    dw lo16(WorldWalkScriptPose)
    dw lo16(WorldWalkScriptPose)
    dw lo16(WorldWalkScriptPose)
    dw lo16(WorldWalkScriptPose)
    dw lo16(WorldWalkScriptPose)
    dw lo16(WorldWalkScriptPose)
    dw lo16(WorldWalkScriptPose)
    dw lo16(WorldWalkScriptPose)
    dw lo16(WorldWalkScriptPose)
    dw lo16(WorldWalkScriptPose)
    dw lo16(WorldWalkScriptPose)
    dw lo16(WorldWalkScriptPose)
    dw lo16(WorldWalkScriptPose)
    dw lo16(WorldWalkScriptPose)
    dw lo16(WorldWalkScriptPose)
    dw lo16(WorldWalkScriptPose)
    dw lo16(WorldWalkScriptPose)
    dw lo16(WorldWalkScriptPose)
    dw lo16(WorldWalkScriptPose)
    dw lo16(WorldWalkScriptPose)
    dw lo16(WorldWalkScriptPose)
    dw lo16(WorldWalkScriptPose)
    dw lo16(WorldWalkScriptPose)
    dw lo16(WorldWalkScriptPose)
    dw lo16(WorldWalkScriptPose)
    dw lo16(WorldWalkScriptPose)
    dw lo16(WorldWalkScriptPose)
    dw lo16(WorldWalkScriptPose)
    dw lo16(WorldWalkScriptPose)
    dw lo16(WorldWalkScriptPose)
    dw lo16(WorldWalkScriptPose)
    dw lo16(WorldWalkScriptPose)
    dw lo16(WorldWalkScriptPose)
    dw lo16(WorldWalkScriptPose)
    dw lo16(WorldWalkScriptPose)
    dw lo16(WorldWalkScriptPose)
    dw lo16(WorldWalkScriptPose)
    dw lo16(WorldWalkScriptPose)
    dw lo16(WorldWalkScriptPose)
    dw lo16(WorldWalkScriptPose)
    dw lo16(WorldWalkScriptPose)
    dw lo16(WorldWalkScriptPose)
    dw lo16(WorldWalkScriptPose)
    dw lo16(WorldWalkScriptPose)
    dw lo16(WorldWalkScriptPose)
    dw lo16(WorldWalkScriptPose)
    dw lo16(WorldWalkScriptPose)
    dw lo16(WorldWalkScriptPose)
    dw lo16(WorldWalkScriptPose)
    dw lo16(WorldWalkScriptPose)
    dw lo16(WorldWalkScriptPose)
    dw lo16(WorldWalkScriptPose)
    dw lo16(WorldWalkScriptPose)
    dw lo16(WorldWalkScriptPose)
    dw lo16(WorldWalkScriptPose)
    dw lo16(WorldWalkScriptPose)
    dw lo16(WorldWalkScriptPose)
    dw lo16(WorldWalkScriptPose)
    dw lo16(WorldWalkScriptPose)
    dw lo16(WorldWalkScriptPose)
    dw lo16(WorldWalkScriptWalk)
    dw lo16(WorldWalkScriptWalk)
    dw lo16(WorldWalkScriptWalk)
    dw lo16(WorldWalkScriptWalk)
    dw lo16(WorldWalkScriptWalk)
    dw lo16(WorldWalkScriptWalk)
    dw lo16(WorldWalkScriptWalk)
    dw lo16(WorldWalkScriptWalk)
    dw lo16(WorldWalkScriptWalk)
    dw lo16(WorldWalkScriptWalk)
    dw lo16(WorldWalkScriptWalk)
    dw lo16(WorldWalkScriptWalk)
    dw lo16(WorldWalkScriptWalk)
    dw lo16(WorldWalkScriptWalk)
    dw lo16(WorldWalkScriptWalk)
    dw lo16(WorldWalkScriptWalk)
    dw lo16(WorldWalkScriptWalk)
    dw lo16(WorldWalkScriptWalk)
    dw lo16(WorldWalkScriptWalk)
    dw lo16(WorldWalkScriptWalk)
    dw lo16(WorldWalkScriptWalk)
    dw lo16(WorldWalkScriptWalk)
    dw lo16(WorldWalkScriptWalk)
    dw lo16(WorldWalkScriptWalk)
    dw lo16(WorldWalkScriptWalk)
    dw lo16(WorldWalkScriptWalk)
    dw lo16(WorldWalkScriptWalk)
    dw lo16(WorldWalkScriptWalk)
    dw lo16(WorldWalkScriptWalk)
    dw lo16(WorldWalkScriptWalk)
    dw lo16(WorldWalkScriptWalk)
    dw lo16(WorldWalkScriptWalk)
    dw lo16(WorldWalkScriptStepUpRight)
    dw lo16(WorldWalkScriptStepDownRight)
    dw lo16(WorldWalkScriptStepDownLeft)
    dw lo16(WorldWalkScriptStepUpLeft)
    dw lo16(WorldWalkScriptStepUpUpRight)
    dw lo16(WorldWalkScriptStepUpRightRight)
    dw lo16(WorldWalkScriptStepDownRightRight)
    dw lo16(WorldWalkScriptStepDownDownRight)
    dw lo16(WorldWalkScriptStepDownDownLeft)
    dw lo16(WorldWalkScriptStepDownLeftLeft)
    dw lo16(WorldWalkScriptStepUpLeftLeft)
    dw lo16(WorldWalkScriptStepUpUpLeft)
    dw lo16(WorldWalkScriptJumpIfAny)
    dw lo16(WorldWalkScriptJumpIfAny)
    dw lo16(WorldWalkScriptJumpIfAny)
    dw lo16(WorldWalkScriptJumpIfAny)
    dw lo16(WorldWalkScriptJumpIfAny)
    dw lo16(WorldWalkScriptJumpIfAny)
    dw lo16(WorldWalkScriptJumpIfAny)
    dw lo16(WorldWalkScriptJumpIfAny)
    dw lo16(WorldWalkScriptJumpIfAny)
    dw lo16(WorldWalkScriptJumpIfAny)
    dw lo16(WorldWalkScriptJumpIfAny)
    dw lo16(WorldWalkScriptJumpIfAny)
    dw lo16(WorldWalkScriptJumpIfAll)
    dw lo16(WorldWalkScriptJumpIfAll)
    dw lo16(WorldWalkScriptJumpIfAll)
    dw lo16(WorldWalkScriptJumpIfAll)
    dw lo16(WorldWalkScriptJumpIfAll)
    dw lo16(WorldWalkScriptJumpIfAll)
    dw lo16(WorldWalkScriptJumpIfAll)
    dw lo16(WorldWalkScriptJumpIfAll)
    dw lo16(WorldWalkScriptSpeedSlowest)
    dw lo16(WorldWalkScriptSpeedSlow)
    dw lo16(WorldWalkScriptSpeedMiddle)
    dw lo16(WorldWalkScriptSpeedFast)
    dw lo16(WorldWalkScriptSpeedFastest)
    dw lo16(WorldWalkScriptMoveAirship)
    dw lo16(WorldWalkScriptMoveAirship)
    dw lo16(WorldWalkScriptMoveAirship)
    dw lo16(WorldWalkScriptSetFlag)
    dw lo16(WorldWalkScriptClearFlag)
    dw lo16(WorldWalkScriptTurnUp)
    dw lo16(WorldWalkScriptTurnUp)
    dw lo16(WorldWalkScriptTurnUp)
    dw lo16(WorldWalkScriptTurnRight)
    dw lo16(WorldWalkScriptTurnDown)
    dw lo16(WorldWalkScriptTurnLeft)
    dw lo16(WorldWalkScriptShowParty)
    dw lo16(WorldWalkScriptHideParty)
    dw lo16(WorldWalkScriptLoadMap)
    dw lo16(WorldWalkScriptLoadMapDark)
    dw lo16(WorldWalkScriptJumpUnlessButton)
    dw lo16(WorldWalkScriptJumpUnlessFacing)
    dw lo16(WorldWalkScriptFadeIn)
    dw lo16(WorldWalkScriptFadeIn)
    dw lo16(WorldWalkScriptFadeIn)
    dw lo16(WorldWalkScriptFadeOut)
    dw lo16(WorldWalkScriptHideSmallMap)
    dw lo16(WorldWalkScriptHideSmallMap)
    dw lo16(WorldWalkScriptHideSmallMap)
    dw lo16(WorldWalkScriptHideSmallMap)
    dw lo16(WorldWalkScriptShowSmallMap)
    dw lo16(WorldWalkScriptShowSmallMap)
    dw lo16(WorldWalkScriptPause)
    dw lo16(WorldWalkScriptChangeRider)
    dw lo16(WorldWalkScriptChangeRider)
    dw lo16(WorldWalkScriptChangeRider)
    dw lo16(WorldWalkScriptChangeRider)
    dw lo16(WorldWalkScriptChangeRider)
    dw lo16(WorldWalkScriptChangeRider)
    dw lo16(WorldWalkScriptChangeRider)
    dw lo16(WorldWalkScriptChangeRider)
    dw lo16(WorldWalkScriptChangeRider)
    dw lo16(WorldWalkScriptChangeRider)
    dw lo16(WorldWalkScriptChangeRider)
    dw lo16(WorldWalkScriptChangeRider)
    dw lo16(WorldWalkScriptChangeRider)
    dw lo16(WorldWalkScriptChangeRider)
    dw lo16(WorldWalkScriptChangeRider)
    dw lo16(WorldWalkScriptChangeRider)
    dw lo16(WorldWalkScriptChangeRider)
    dw lo16(WorldWalkScriptChangeRider)
    dw lo16(WorldWalkScriptChangeRider)
    dw lo16(WorldWalkScriptChangeRider)
    dw lo16(WorldWalkScriptChangeRider)
    dw lo16(WorldWalkScriptChangeRider)
    dw lo16(WorldWalkScriptChangeRider)
    dw lo16(WorldWalkScriptChangeRider)
    dw lo16(WorldWalkScriptChangeRider)
    dw lo16(WorldWalkScriptChangeRider)
    dw lo16(WorldWalkScriptChangeRider)
    dw lo16(WorldWalkScriptChangeRider)
    dw lo16(WorldWalkScriptCastleDive)
    dw lo16(WorldWalkScriptCastleRise)
    dw lo16(WorldWalkScriptEnd)
