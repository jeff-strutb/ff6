; Who acts and at whom: what the display program reads from an action's result entry.

; @routine C1:AA9E BattleGfxPickTargetFar
; WHAT IT DOES: Finds the first target of the action, for callers in bank C2.
; HOW: Calls the routine that does it.
; WAITS: no.
; Entry: A's high byte is handed on. Exit: A as C1:AAA2 leaves it, the target in $12.
    %at($C1AA9E, $C1AA4F)
BattleGfxPickTargetFar:
    jsr.w BattleGfxPickTarget
    rtl

; @routine C1:AAA2 BattleGfxPickTarget
; WHAT IT DOES: Finds the first target of the action.
; HOW: When $62D1 says that the result entry is a list of blows, from that list;
; otherwise from the target bits at $613D and $613E.
; WAITS: no.
; Entry: A's high byte is handed on. Exit: A as the routine chosen leaves it; the target
; in $12.
    %at($C1AAA2, $C1AA53)
BattleGfxPickTarget:
    lda.w blow_list_on
    bne BattleGfxPickBlowTarget
    jmp.w BattleGfxWhoIsAimedAt

; @routine C1:AAAA BattleGfxFindBlowsActor
; WHAT IT DOES: Finds who strikes, for an action that is a list of blows.
; HOW: The entry's bytes 14 and 15 have a bit for the member or the enemy who acts. The
; first bit set gives the number; an enemy counts from 4 and has bit 7 set.
; WAITS: no.
; Entry: A's high byte is handed on. Exit: the actor in A's low byte.
    %at($C1AAAA, $C1AA5B)
BattleGfxFindBlowsActor:
    ldy.w #$000E
    lda.b (display_action_pointer),y
    beq .L1
    jmp.w BattleGfxNumberOfBit
.L1:
    iny
    lda.b (display_action_pointer),y
    jsr.w BattleGfxNumberOfBit
    clc
    adc.b #$04
    ora.b #$80
    rts

; @routine C1:AAC0 BattleGfxPickBlowTarget
; WHAT IT DOES: For an action that is a list of blows, notes in $6140 who acts.
; HOW: With $62D0 set one battler strikes every blow, and the entry names him. Without it
; each blow of the list has a striker of its own: the first place of the list that is
; used gives the striker, and what stands there the target, which goes to $12. A list
; with nothing in it counts as striker 0 and target 0.
; WAITS: no.
; Entry: A's high byte is handed on. Exit: the actor in A.
    %at($C1AAC0, $C1AA71)
BattleGfxPickBlowTarget:
    lda.w one_striker
    beq .L1
    jsr.w BattleGfxFindBlowsActor
    sta.w animation_actor
    rts
.L1:
    tdc
    tay
.L2:
    lda.b (display_action_pointer),y
    bpl .L3
    iny
    cpy.w #$000A
    bne .L2
    tdc
    tay
.L3:
    cmp.b #$04
    bcc .L4
    ora.b #$80
.L4:
    sta.b display_scratch_2
    tya
    sta.w animation_actor
    rts

; @routine C1:AB64 BattleGfxReadTargets
; WHAT IT DOES: Takes the action's targets from its result entry.
; HOW: Byte 2 has a bit for each member and goes to $613D, byte 3 a bit for each enemy
; and goes to $613E.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C1AB64, $C1AB15)
BattleGfxReadTargets:
    ldy.w #$0002
    lda.b (display_action_pointer),y
    sta.w aimed_members
    iny
    lda.b (display_action_pointer),y
    sta.w aimed_enemies
    rts

; @routine C1:AB73 BattleGfxScriptClearActorPose
; WHAT IT DOES: Display commands 14 and 22 to 26: clears $61BB in the display record of
; the member the command names. An enemy has no such record and nothing happens.
; HOW: The member's number times 32 leads to his record.
; WAITS: no.
; Entry: A's high byte, which is 0. Exit: nothing.
    %at($C1AB73, $C1AB24)
BattleGfxScriptClearActorPose:
    ldy.w #$0001
    lda.b (display_command_pointer),y
    cmp.b #$04
    bcs .L1
    and.b #$03
    asl a
    asl a
    asl a
    asl a
    asl a
    tax
    stz.w member_act_pose,x
.L1:
    rts

; @routine C1:AB88 BattleGfxClearActorPose
; WHAT IT DOES: Clears $61BB in the display record of the member who acts, as the result
; entry names him. For an enemy nothing happens.
; HOW: The member's number times 32 leads to his record.
; WAITS: no.
; Entry: A's high byte is kept. Exit: A is 0 for a member, the number for an enemy.
    %at($C1AB88, $C1AB39)
BattleGfxClearActorPose:
    ldy.w #$0001
    lda.b (display_action_pointer),y
    cmp.b #$04
    bcs .L1
    asl a
    asl a
    asl a
    asl a
    asl a
    tay
    tdc
    sta.w member_act_pose,y
.L1:
    rts

; @routine C1:B017 BattleGfxSetActorPose
; WHAT IT DOES: Puts $30 into $61BD of the acting member's display record, the value
; every record gets when an effect takes the screen.
; HOW: Asks who acts; an enemy is left alone.
; WAITS: no.
; Entry: A's high byte is handed on. Exit: A's low byte is $30, or the enemy's number.
    %at($C1B017, $C1AFC8)
BattleGfxSetActorPose:
    jsr.w BattleGfxWhoActs
    lda.b display_scratch_1
    bmi .L1
    asl a
    asl a
    asl a
    asl a
    asl a
    tay
    lda.b #$30
    sta.w member_priority,y
.L1:
    rts

; @routine C1:B868 BattleGfxMarkActorDone
; WHAT IT DOES: After a member's action, counts up his byte at $61AE, by which the
; party's figures are moved. Nothing happens for an enemy, or while $62A4 forbids it.
; HOW: Asks who acts and adds one to the byte of that member.
; WAITS: no.
; Entry: A's high byte is handed on. Exit: A's low byte is $62A4, or the enemy's number.
; X is kept.
    %at($C1B868, $C1B819)
BattleGfxMarkActorDone:
    jsr.w BattleGfxWhoActs
    lda.b display_scratch_1
    bmi .L2
    and.b #$03
    phx
    tax
    lda.w action_not_counted
    bne .L1
    inc.w member_stepped_out,x
.L1:
    plx
.L2:
    rts
