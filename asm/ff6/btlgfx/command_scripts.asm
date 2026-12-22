; What each battle command shows: which glow, which attack data, in what order.

; @routine C1:B75D BattleGfxScriptCommand
; WHAT IT DOES: Display command 6: shows a battle command, such as an attack, a spell or
; an item.
; HOW: Ends all animation threads, then jumps by the kind of command, unless its bit 7 is
; set. Afterwards the pointer goes on to the next result entry.
; WAITS: for the frames the command's animations take.
; Entry: nothing. Exit: nothing.
    %at($C1B75D, $C1B70E)
BattleGfxScriptCommand:
    jsr.w BattleGfxClearAnimationThreads
    stz.w extra_sounds_on
    ldy.w #$0001
    lda.b (display_command_pointer),y
    bmi .L1
    asl a
    tax
    jsr.w (BattleGfxCommandScriptTable,x)
.L1:
    jmp.w BattleGfxNextAction

; @routine C1:B7C0 BattleGfxShowArmour
; WHAT IT DOES: Shows command 29, the attacks of a magic armour.
; HOW: Attacks from number $86 on show the armour's glow, are played like a spell, and then
; count for the actor. Of those below, one that strikes nobody shows the glow alone, any
; other is played like a spell.
; WAITS: for the frames the animations take.
; Entry: A's high byte is handed on. Exit: nothing.
    %at($C1B7C0, $C1B771)
BattleGfxShowArmour:
    ldy.w #$0002
    lda.b (display_command_pointer),y
    cmp.b #$86
    bcc .L1
    lda.b #$2A
    jsr.w BattleGfxPlayCommandOnActor
    jsr.w BattleGfxShowMagic
    jmp.w BattleGfxMarkActorDone
.L1:
    ldy.w #$0004
    lda.b (display_action_pointer),y
    iny
    ora.b (display_action_pointer),y
    bne .L2
    lda.b #$2A
    jmp.w BattleGfxPlayCommandOnActor
.L2:
    jmp.w BattleGfxShowMagic

; @routine C1:B7E6 BattleGfxShowCommand34
; WHAT IT DOES: Shows command 34: command animation $29 on the actor.
; HOW: Raises $62A4 first, so that the members' counters at $61AE stay as they are.
; WAITS: for the frames the animation takes.
; Entry: A's high byte is handed on. Exit: nothing.
    %at($C1B7E6, $C1B797)
BattleGfxShowCommand34:
    inc.w action_not_counted
    lda.b #$29
    jmp.w BattleGfxPlayCommandOnActor

; @routine C1:B7EE BattleGfxShowRoulette
; WHAT IT DOES: Shows command 33: the hand that picks a target by chance.
; HOW: Starts it; the frame's sprite work does the rest.
; WAITS: no.
; Entry: A's high byte is handed on. Exit: nothing.
    %at($C1B7EE, $C1B79F)
BattleGfxShowRoulette:
    jsr.w BattleGfxStartRoulette
    rts

; @routine C1:B7F2 BattleGfxPlayAttackData
; WHAT IT DOES: Plays one attack from its place in the table of attack data.
; HOW: The actor steps out, the player is reset, the data is loaded, the attack is played
; from start to end, and the player is reset again.
; WAITS: for the frames the animation takes.
; Entry: X the place, A's high byte is handed on. Exit: A's low byte is 1.
    %at($C1B7F2, $C1B7A3)
BattleGfxPlayAttackData:
    phx
    jsr.w BattleGfxReadyActor
    jsr.w BattleGfxResetAnimationState
    plx
    stx.b display_scratch_8
    tdc
    jsr.w BattleGfxOpenAnimation
    jsr.w BattleGfxPlayAttack
    jsr.w BattleGfxResetAnimationState
    rts

; @routine C1:B807 BattleGfxShowRow
; WHAT IT DOES: Shows command 20: a member changes between the front and the back row.
; HOW: Turns over the row's bit in his record and moves his figure two dots a frame for six
; frames, in the pose of $61C0 = 4. The way he goes depends on the row, on him, and on the
; side of the screen each member fights from ($201F). For an enemy one frame passes.
; WAITS: seven frames.
; Entry: A's high byte is handed on. Exit: nothing.
    %at($C1B807, $C1B7B8)
BattleGfxShowRow:
    jsr.w BattleGfxWhoActs
    lda.b display_scratch_1
    bmi .L5
    asl a
    asl a
    asl a
    asl a
    asl a
    tay
    lda.w battle_formation_kind
    asl a
    asl a
    clc
    adc.b display_scratch_1
    tax
    lda.w member_row,y
    eor.b #$01
    sta.w member_row,y
    and.b #$01
    beq .L1
    stz.b display_scratch_1+1
    lda.l row_steps_back,x
    bra .L2
.L1:
    lda.l row_steps_front,x
.L2:
    sta.b display_scratch_1
    bpl .L3
    dec.b display_scratch_1+1
.L3:
    lda.b #$04
    sta.w member_asked_pose_row,y
    lda.b #$06
.L4:
    pha
    phy
    ldx.b display_scratch_1
    phx
    jsr.w BattleGfxFrameStep
    plx
    stx.b display_scratch_1
    ply
    rep #$20
    lda.w member_ground_x,y
    clc
    adc.b display_scratch_1
    sta.w member_ground_x,y
    tdc
    sep #$20
    pla
    dec a
    bne .L4
    tdc
    sta.w member_asked_pose_row,y
.L5:
    jsr.w BattleGfxFrameStep
    rts

; @routine C1:B87D BattleGfxStartAttackDataFar
; WHAT IT DOES: Loads an attack's data and starts its animation, for bank C2.
; HOW: Calls the routine that does it.
; WAITS: for the frames loading takes.
; Entry: $1E the data's place in the table. Exit: as C1:B881.
    %at($C1B87D, $C1B82E)
BattleGfxStartAttackDataFar:
    jsr.w BattleGfxStartAttackData
    rtl

; @routine C1:B881 BattleGfxStartAttackData
; WHAT IT DOES: Loads an attack's data and starts its animation, without playing it on.
; HOW: Clears $62C0, so that the entry's own target bits count.
; WAITS: for the frames loading and the screen effect's start take.
; Entry: $1E the data's place in the table. Exit: A as C1:AC68 leaves it.
    %at($C1B881, $C1B832)
BattleGfxStartAttackData:
    stz.w animation_on_actor
    ldx.b display_scratch_8
    tdc
    jsr.w BattleGfxOpenAnimation
    jmp.w BattleGfxStartAttack

; @routine C1:B88D BattleGfxPlayCommandOnTargets
; WHAT IT DOES: Plays one of the commands' own animations on the action's targets.
; HOW: Its place in the attack data comes from the table at C2:B4BE.
; WAITS: for the frames the animation takes.
; Entry: A the animation's number. Exit: A is 0.
    %at($C1B88D, $C1B83E)
BattleGfxPlayCommandOnTargets:
    asl a
    tax
    rep #$20
    ldy.w #$0004
    lda.b (display_action_pointer),y
    pha
    lda.l command_attack_data,x
    tax
    tdc
    sep #$20
    bra BattleGfxPlayCommandData

; @routine C1:B8A1 BattleGfxPlayCommandOnActor
; WHAT IT DOES: Plays one of the commands' own animations, the kind shown on or by the
; actor before the attack proper.
; HOW: $62C0 says so to the player. While it plays, the entry's struck bits are the same
; as its target bits. The place in the attack data comes from the table at C2:B4BE.
; WAITS: for the frames the animation takes.
; Entry: A the animation's number. Exit: A is 0.
    %at($C1B8A1, $C1B852)
BattleGfxPlayCommandOnActor:
    inc.w animation_on_actor
    asl a
    tax
    rep #$20
    ldy.w #$0004
    lda.b (display_action_pointer),y
    pha
    ldy.w #$0002
    lda.b (display_action_pointer),y
    iny
    iny
    sta.b (display_action_pointer),y
    lda.l command_attack_data,x
    tax
    tdc
    sep #$20

; @routine C1:B8BF BattleGfxPlayCommandData
; WHAT IT DOES: Plays an animation from the attack data for a command, with the enemies'
; state kept safe.
; HOW: Notes how the enemies are shown, reads the targets, clears the actor's $61BB before
; and after, and puts the entry's struck bits back.
; WAITS: for the frames the animation takes.
; Entry: X the data's place, and the struck bits to put back. Exit: A is 0.
    %at($C1B8BF, $C1B870)
BattleGfxPlayCommandData:
    phx
    jsr.w BattleGfxKeepEnemyLooks
    jsr.w BattleGfxReadTargets
    jsr.w BattleGfxClearActorPose
    plx
    jsr.w BattleGfxPlayAttackData
    jsr.w BattleGfxRestoreEnemyLooks
    jsr.w BattleGfxClearActorPose
    rep #$20
    pla
    ldy.w #$0004
    sta.b (display_action_pointer),y
    tdc
    sep #$20
    stz.w animation_on_actor
    rts

; @routine C1:B8E2 BattleGfxShowLore
; WHAT IT DOES: Shows command 12, a lore.
; HOW: Unless the entry's flag $10 is set or an enemy acts (flag $80), the command's glow
; comes first. If anybody is a target the lore is played like a spell.
; WAITS: for the frames the animations take.
; Entry: nothing. Exit: nothing.
    %at($C1B8E2, $C1B893)
BattleGfxShowLore:
    jsr.w BattleGfxMakeFiguresReady
    lda.b (display_action_pointer)
    and.b #$10
    bne .L1
    lda.b (display_action_pointer)
    bmi .L1
    lda.b #$28
    jsr.w BattleGfxMotionAndHold
.L1:
    jsr.w BattleGfxAnyTargets
    bcc .L2
    jsr.w BattleGfxShowMagic
.L2:
    rts

; @routine C1:B8FD BattleGfxShowSlot
; WHAT IT DOES: Shows command 15, what the slot machine gave.
; HOW: The glow at $0F6C comes first. Unless the entry's flag $80 is set, the attack is
; played like a spell, the layers' maps are cleared and the member's action is counted.
; WAITS: for the frames the animations take.
; Entry: nothing. Exit: nothing.
    %at($C1B8FD, $C1B8AE)
BattleGfxShowSlot:
    jsr.w BattleGfxMakeFiguresReady
    ldx.w #$0F6C
    jsr.w BattleGfxPlayAttackData
    lda.b (display_action_pointer)
    bmi .L1
    jsr.w BattleGfxShowMagic
    jsr.w BattleGfxClearAnimationMaps
    jsr.w BattleGfxMarkActorDone
    jsr.w BattleGfxRestoreEnemyLooks
.L1:
    rts

; @routine C1:B917 BattleGfxShowBlitz
; WHAT IT DOES: Shows command 10, a blitz.
; HOW: Command animation 4 first; then, if anybody is a target, the attack itself from the
; run of attack data at $0516. The member's action is counted.
; WAITS: for the frames the animations take.
; Entry: nothing. Exit: nothing.
    %at($C1B917, $C1B8C8)
BattleGfxShowBlitz:
    jsr.w BattleGfxMakeFiguresReady
    lda.b #$04
    jsr.w BattleGfxPlayCommandOnActor
    jsr.w BattleGfxAnyTargets
    bcc .L1
    ldx.w #$0516
    stx.b display_scratch_8
    ldy.w #$0002
    lda.b (display_command_pointer),y
    jsr.w BattleGfxOpenAnimation
    jsr.w BattleGfxPlayAttack
    jsr.w BattleGfxRestoreEnemyLooks
.L1:
    jsr.w BattleGfxMarkActorDone
    jsr.w BattleGfxClearActorPose
    rts

; @routine C1:B93E BattleGfxAnyTargets
; WHAT IT DOES: Tells whether the action has any target in any of its sets.
; HOW: All bits of the result entry's bytes 2 to 11 together.
; WAITS: no.
; Entry: nothing. Exit: the carry set if there is one; A those bits.
    %at($C1B93E, $C1B8EF)
BattleGfxAnyTargets:
    ldy.w #$0002
    tdc
.L1:
    ora.b (display_action_pointer),y
    iny
    cpy.w #$000C
    bne .L1
    cmp.b #$00
    beq .L2
    sec
    rts
.L2:
    clc
    rts

; @routine C1:B952 BattleGfxShowCommand38
; WHAT IT DOES: Shows command 38: command animation $0C or $0D on the actor.
; HOW: The command's bytes 2 and 3 hold three numbers of four bits, which are put at $EBFB,
; $EBFC and $EBFD for the animation; what is left in the command is the upper half of byte
; 2, and $51 in byte 3. The first number being 15 picks $0D.
; WAITS: for the frames the animation takes.
; Entry: nothing. Exit: nothing.
    %at($C1B952, $C1B903)
BattleGfxShowCommand38:
    jsr.w BattleGfxMakeFiguresReady
    ldy.w #$0002
    lda.b (display_command_pointer),y
    and.b #$0F
    sta.w dice_faces
    lda.b (display_command_pointer),y
    and.b #$F0
    sta.b (display_command_pointer),y
    iny
    lda.b (display_command_pointer),y
    lsr a
    lsr a
    lsr a
    lsr a
    sta.w dice_faces+1
    lda.b (display_command_pointer),y
    and.b #$0F
    sta.w dice_faces+2
    lda.b #$51
    sta.b (display_command_pointer),y
    lda.w dice_faces
    cmp.b #$0F
    bne .L1
    lda.b #$0D
    bra .L2
.L1:
    lda.b #$0C
.L2:
    jmp.w BattleGfxPlayCommandOnActor

; @routine C1:B98A BattleGfxShowSwordSkill
; WHAT IT DOES: Shows command 7, a sword skill.
; HOW: Command animation 3 first, unless $60AE says that it is left out. If anybody is a
; target the skill itself is played from the run of attack data at $04A6; a number with
; bit 7 set has none.
; WAITS: for the frames the animations take.
; Entry: nothing. Exit: nothing.
    %at($C1B98A, $C1B93B)
BattleGfxShowSwordSkill:
    jsr.w BattleGfxMakeFiguresReady
    lda.w animation_tiles_kept
    bne .L1
    jsr.w BattleGfxClearActorPose
    lda.b #$03
    jsr.w BattleGfxMotionAndHold
    jsr.w BattleGfxAnyTargets
    bcc .L3
    bra .L2
.L1:
    jsr.w BattleGfxAnyTargets
    bcc .L3
    jsr.w BattleGfxReadTargets
.L2:
    jsr.w BattleGfxReadyActor
    ldx.w #$04A6
    stx.b display_scratch_8
    ldy.w #$0002
    lda.b (display_command_pointer),y
    bmi .L3
    jsr.w BattleGfxOpenAnimation
    jsr.w BattleGfxPlayAttack
    jsr.w BattleGfxRestoreEnemyLooks
.L3:
    rts

; @routine C1:B9C2 BattleGfxShowThrow
; WHAT IT DOES: Shows command 8, a thrown item.
; HOW: The table at D1:0040 gives each item's looks. With bit 7 set the throw is changed
; into a plain attack with that weapon; otherwise the lower half picks one of the command
; animations from $14 on.
; WAITS: for the frames the animation takes.
; Entry: nothing. Exit: nothing.
    %at($C1B9C2, $C1B973)
BattleGfxShowThrow:
    jsr.w BattleGfxMakeFiguresReady
    ldy.w #$0002
    lda.b (display_command_pointer),y
    inc a
    tax
    lda.l item_battle_looks,x
    bpl .L1
    tdc
    sta.b (display_command_pointer),y
    txa
    iny
    sta.b (display_command_pointer),y
    jmp.w BattleGfxStrike
.L1:
    and.b #$0F
    clc
    adc.b #$14
    jsr.w BattleGfxMotionAndHold
    rts

; @routine C1:B9E5 BattleGfxShowSketch
; WHAT IT DOES: Shows command 13, the sketching of an enemy.
; HOW: Raises $ECBB, plays command animation $25 on the target and counts the member's
; action.
; WAITS: for the frames the animation takes.
; Entry: nothing. Exit: nothing.
    %at($C1B9E5, $C1B996)
BattleGfxShowSketch:
    inc.w extra_sounds_on
    jsr.w BattleGfxMakeFiguresReady
    lda.b #$25
    jsr.w BattleGfxPlayCommandOnTargets
    jsr.w BattleGfxMarkActorDone
    rts

; @routine C1:B9F4 BattleGfxShowJump
; WHAT IT DOES: Shows command 22, a jump: going up, or coming down with a weapon.
; HOW: With the entry's flag $80 set it is animation 9, or 11 if nobody is struck. Without
; it and with no target it is animation 10. Otherwise the member comes down with the first
; of his two weapons that has flag $10; the upper half of the weapon's looks, from the
; table at D1:0040, picks one of the animations from $2B on. Flag 2 is kept at $EC10.
; WAITS: for the frames the animation takes.
; Entry: A's high byte is handed on. Exit: nothing.
    %at($C1B9F4, $C1B9A5)
BattleGfxShowJump:
    lda.b (display_action_pointer)
    and.b #$02
    sta.w jump_blows_to_come
    jsr.w BattleGfxReadyActor
    lda.b (display_action_pointer)
    bpl .L3
    ldy.w #$0004
    lda.b (display_action_pointer),y
    iny
    ora.b (display_action_pointer),y
    bne .L1
    lda.b #$0B
    bra .L2
.L1:
    lda.b #$09
.L2:
    jmp.w BattleGfxMotionAndHold
.L3:
    ldy.w #$0002
    lda.b (display_action_pointer),y
    iny
    ora.b (display_action_pointer),y
    bne .L4
    lda.b #$0A
    jmp.w BattleGfxMotionAndHold
.L4:
    ldy.w #$0001
    lda.b (display_action_pointer),y
    tax
    lda.l member_hands_at,x
    tax
    lda.w right_hand_items+1,x
    and.b #$10
    bne .L6
    lda.w left_hand_items+1,x
    and.b #$10
    bne .L5
    lda.b #$FF
    bra .L7
.L5:
    lda.w left_hand_items,x
    inc a
    bra .L7
.L6:
    lda.w right_hand_items,x
    inc a
.L7:
    tax
    lda.l item_battle_looks,x
    and.b #$7F
    lsr a
    lsr a
    lsr a
    lsr a
    clc
    adc.b #$2B
    jmp.w BattleGfxMotionAndHold

; The jump table of BattleGfxScriptCommand.
    %at($C1B772, $C1B723)
BattleGfxCommandScriptTable:
    dw lo16(BattleGfxStrike)
    dw lo16(BattleGfxCommandItem)
    dw lo16(BattleGfxShowMagic)
    dw lo16(BattleGfxCommandMorph)
    dw lo16(BattleGfxCommandRevert)
    dw lo16(BattleGfxCommandSteal)
    dw lo16(BattleGfxCommandCapture)
    dw lo16(BattleGfxShowSwordSkill)
    dw lo16(BattleGfxShowThrow)
    dw lo16(BattleGfxCommandTools)
    dw lo16(BattleGfxShowBlitz)
    dw lo16(BattleGfxCommandRunic)
    dw lo16(BattleGfxShowLore)
    dw lo16(BattleGfxShowSketch)
    dw lo16(BattleGfxCommandControl)
    dw lo16(BattleGfxShowSlot)
    dw lo16(BattleGfxCommandRage)
    dw lo16(BattleGfxCommandLeap)
    dw lo16(BattleGfxCommandUnseen)
    dw lo16(BattleGfxCommandDance)
    dw lo16(BattleGfxShowRow)
    dw lo16(BattleGfxCommandUnseen)
    dw lo16(BattleGfxShowJump)
    dw lo16(BattleGfxShowMagic)
    dw lo16(BattleGfxCommandGpRain)
    dw lo16(BattleGfxShowMagic)
    dw lo16(BattleGfxCommandHealth)
    dw lo16(BattleGfxCommandShock)
    dw lo16(BattleGfxCommandPossess)
    dw lo16(BattleGfxShowArmour)
    dw lo16(BattleGfxCommandUnseen)
    dw lo16(BattleGfxCommandUnseen)
    dw lo16(BattleGfxCommand20)
    dw lo16(BattleGfxShowRoulette)
    dw lo16(BattleGfxShowCommand34)
    dw lo16(BattleGfxCommand23)
    dw lo16(BattleGfxCommand24)
    dw lo16(BattleGfxCommand25)
    dw lo16(BattleGfxShowCommand38)
