; The display script: what the battle program wants shown, one command after another.

; @routine C1:9121 BattleGfxSceneAnimationStart
; WHAT IT DOES: Prepares for an animation inside a scene: keeps the colours and the
; enemies' looks, to be put back after it.
; HOW: Resets the animation's settings first; clears the two bytes at $62D0.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C19121, $C190D7)
BattleGfxSceneAnimationStart:
    jsr.w BattleGfxResetAnimationState
    stz.w loose_effect_behind
    jsr.w BattleGfxKeepColours
    jsr.w BattleGfxKeepEnemyLooks
    stz.w one_striker
    stz.w blow_list_on
    rtl

; @routine C1:9134 BattleGfxSceneAnimationEnd
; WHAT IT DOES: Cleans up after an animation inside a scene.
; HOW: Keeps the colours as they are now, puts the enemies' looks back and has the
; animation's layers cleared.
; WAITS: for the frames in which the cleared layers are sent.
; Entry: nothing. Exit: a as the clearing leaves it.
    %at($C19134, $C190EA)
BattleGfxSceneAnimationEnd:
    jsr.w BattleGfxKeepColours
    jsr.w BattleGfxRestoreEnemyLooks
    jsr.w BattleGfxEndAttackScreen
    stz.w one_striker
    stz.w blow_list_on
    rtl

; @routine C1:9144 BattleGfxCommandAct
; WHAT IT DOES: Display command 12: somebody begins a battle command; shows what goes
; before the action itself.
; HOW: The second byte is the battle command. Jump, $16, has an animation of its own, one
; for a party member and another for an enemy. A party member then takes the pose that a
; table has for the command.
; WAITS: for the frames that the turn, and the animation of a jump, take.
; Entry: $0076 and $0078 as for every command. Exit: nothing.
    %at($C19144, $C190FA)
BattleGfxCommandAct:
    jsr.w BattleGfxBeginAttack
    jsr.w BattleGfxStepBack
    ldy.w #$0001
    lda.b (display_action_pointer),y
    pha
    lda.b (display_command_pointer),y
    pha
    cmp.b #$16
    bne .L3
    ldy.w #$0001
    lda.b (display_action_pointer),y
    cmp.b #$04
    bcc .L1
    ldx.w #$1022
    bra .L2
.L1:
    ldx.w #$0F50
.L2:
    stx.b display_scratch_8
    tdc
    jsr.w BattleGfxOpenAnimation
    jsr.w BattleGfxPlayAttack
.L3:
    pla
    tax
    pla
    cmp.b #$04
    bcs .L4
    asl a
    asl a
    asl a
    asl a
    asl a
    tay
    cpx.w #$00FF
    beq .L4
    lda.l command_poses,x
    sta.w member_act_pose,y
.L4:
    rts

; @routine C1:91C9 BattleGfxCommandEnemyEffect
; WHAT IT DOES: Display command 20: runs one of the enemies' moving effects.
; HOW: The bank that has them does it all.
; WAITS: as the effect does.
; Entry: a's high byte goes on. Exit: nothing.
    %at($C191C9, $C1917F)
BattleGfxCommandEnemyEffect:
    jsl BattleGfxRunEnemyEffect
    rts

; @routine C1:93DF BattleGfxCommandEmpty
; WHAT IT DOES: Display commands 5 and 8: nothing.
; HOW: A bare return.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C193DF, $C19395)
BattleGfxCommandEmpty:
    rts

; @routine C1:950F BattleGfxRunDisplayScript
; WHAT IT DOES: Does everything the display script asks for, from its first command to its
; end.
; HOW: Keeps the colours, then takes the commands one by one until one is $FF. After the
; last it lets four full frames pass, except while the battle is being set up.
; WAITS: for the frames each command takes, and four at the end.
; Entry: nothing. Exit: a as the last frame leaves it, or $628C's value.
    %at($C1950F, $C194C5)
BattleGfxRunDisplayScript:
    jsr.w BattleGfxKeepColours
    ldx.w #$2D6E
    stx.b display_command_pointer
    ldx.w #$2C6E
    stx.b display_action_pointer
    stz.w animation_tiles_kept
    stz.w action_not_counted
    lda.b #$17
    sta.w battle_main_layers
    stz.w number_row
    stz.w one_striker
    stz.w blow_list_on
.L1:
    tdc
    tax
    stx.w member_blockers
    stx.w member_blockers+2
    lda.b (display_command_pointer)
    cmp.b #$FF
    beq .L2
    jsr.w BattleGfxDoDisplayCommand
    rep #$20
    lda.b display_command_pointer
    clc
    adc.w #$0004
    sta.b display_command_pointer
    tdc
    sep #$20
    bra .L1
.L2:
    lda.w battle_opening
    bne .L3
    jsl BattleGfxFrameStepFull
    jsl BattleGfxFrameStepFull
    jsl BattleGfxFrameStepFull
    jsl BattleGfxFrameStepFull
.L3:
    rtl

; @routine C1:9566 BattleGfxDoDisplayCommand
; WHAT IT DOES: Does one command of the display script.
; HOW: Through a table of routines.
; WAITS: as the command does.
; Entry: a is the command's number. Exit: nothing.
    %at($C19566, $C1951C)
BattleGfxDoDisplayCommand:
    asl a
    tax
    jmp.w (BattleGfxDisplayCommandTable,x)

; @routine C1:956B BattleGfxNextAction
; WHAT IT DOES: Goes on to the next action's record.
; HOW: The records are 16 bytes.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C1956B, $C19521)
BattleGfxNextAction:
    rep #$20
    lda.b display_action_pointer
    clc
    adc.w #$0010
    sta.b display_action_pointer
    tdc
    sep #$20
    rts

; @routine C1:9606 BattleGfxCommandNumbers
; WHAT IT DOES: Display command 3: shows the numbers of damage and healing and stays until
; they have gone.
; HOW: Has the numbers drawn, then lets frames pass while any of the ten who may have a
; number, or any of the four flags at $631A, is still at it.
; WAITS: until the numbers have gone.
; Entry: nothing. Exit: nothing.
    %at($C19606, $C195BC)
BattleGfxCommandNumbers:
    jsr.w BattleGfxShowNumbers
.L1:
    jsr.w BattleGfxFrameStep
    tdc
    tax
.L2:
    ora.w number_shown,x
    inx
    cpx.w #$000A
    bne .L2
    ora.w single_number_shown
    ora.w single_number_shown+1
    ora.w single_number_shown+2
    ora.w single_number_shown+3
    bne .L1
    rts

; @routine C1:968D BattleGfxCommandSkipAction
; WHAT IT DOES: Display command 7: passes over an action without showing it.
; HOW: Goes on to the next record.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C1968D, $C19643)
BattleGfxCommandSkipAction:
    jsr.w BattleGfxNextAction
    rts

; @routine C1:9691 BattleGfxCommandNone
; WHAT IT DOES: Display commands 0 and 4: nothing.
; HOW: A bare return.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C19691, $C19647)
BattleGfxCommandNone:
    rts

; The jump table of BattleGfxDoDisplayCommand.
    %at($C19193, $C19149)
BattleGfxDisplayCommandTable:
    dw lo16(BattleGfxCommandNone)
    dw lo16(BattleGfxCommandName)
    dw lo16(BattleGfxCommandMessage)
    dw lo16(BattleGfxCommandNumbers)
    dw lo16(BattleGfxCommandNone)
    dw lo16(BattleGfxCommandEmpty)
    dw lo16(BattleGfxScriptCommand)
    dw lo16(BattleGfxCommandSkipAction)
    dw lo16(BattleGfxCommandEmpty)
    dw lo16(BattleGfxPlaySpell)
    dw lo16(BattleGfxCommandDialogue)
    dw lo16(BattleGfxShowSingleNumber)
    dw lo16(BattleGfxCommandAct)
    dw lo16(BattleGfxStepBack)
    dw lo16(BattleGfxScriptClearActorPose)
    dw lo16(BattleGfxPlayScene)
    dw lo16(BattleGfxCommandEnemyText)
    dw lo16(BattleGfxCommandEnemyAttackName)
    dw lo16(BattleGfxCommandNewFormation)
    dw lo16(BattleGfxCommandEnemiesComeAndGo)
    dw lo16(BattleGfxCommandEnemyEffect)
    dw lo16(BattleGfxScriptBlowList)
    dw lo16(BattleGfxScriptClearActorPose)
    dw lo16(BattleGfxScriptClearActorPose)
    dw lo16(BattleGfxScriptClearActorPose)
    dw lo16(BattleGfxScriptClearActorPose)
    dw lo16(BattleGfxScriptClearActorPose)
