; A battler's queue of actions: taking entries out, filling it, and how long each action is waited for.

; @routine C2:0301 BattleQueueDropFirst
; WHAT IT DOES: Takes the first action out of a battler's queue, if there is one.
; HOW: The head is at $32CC. Its next at $3184 becomes the head; an entry that names itself was the
; last and leaves $FF. The freed entry gets $FF as its next. Counterattacks have their head one byte
; further on, and are reached with the battler's number plus one.
; WAITS: no.
; Entry: X the battler. Exit: nothing.
    %at($C20301, $C20301)
BattleQueueDropFirst:
    lda.w turn_queue,x
    bmi .L2
    phy
    tay
    lda.w action_next,y
    cmp.w turn_queue,x
    bne .L1
    lda.b #$FF
.L1:
    sta.w turn_queue,x
    lda.b #$FF
    sta.w action_next,y
    ply
.L2:
    rts

; @routine C2:031C BattleGaugeFullChooseAction
; WHAT IT DOES: What happens when a battler's gauge is full: his queue is put in order, or filled
; if it is empty. A monster gets the command to run its script. A member with a script runs it. A
; member who dances, rages or rides Magitek armour gets such an attack at random, and one with no
; will of his own a command and attack at random.
; HOW: A wait of $FF at $322C becomes 0. Flags 5 of $3E4C go, and flag 2 of $3AA1. Bit 7 of the
; script's place at $3255 clear means a member has a script. X-Magic at random is given as two
; actions, a first spell and then the spell already drawn.
; WAITS: no.
; Entry: X the battler, Y whatever the caller has there. Exit: Y, the caller's own where nothing
; here changes it: a monster given its script, and a member in Magitek armour.
    %at($C2031C, $C2031C)
BattleGaugeFullChooseAction:
    stz.b act_targets
    stz.b act_targets+1
    inc.w act_wait,x
    beq .L1
    dec.w act_wait,x
.L1:
    jsr.w BattleDefendEnd
    lda.w battler_act_marks,x
    and.b #$FA
    sta.w battler_act_marks,x
    cpx.b #$08
    bcc .L2
    lda.w turn_queue,x
    bpl .L4
    lda.b #$1F
    sta.w action_to_queue
    jmp.w BattleActTurn
.L2:
    lda.w battler_bit,x
    trb.w members_changed
    lda.w script_start+1,x
    bmi .L3
    jmp.w BattleMonsterScriptRun
.L3:
    lda.w turn_queue,x
    bmi .L6
.L4:
    pha
    asl a
    tay
    rep #$20
    lda.w action_targets,y
    sta.b act_targets
    lda.w action_command,y
    jsr.w BattleActionWaitAndTargets
    lda.b act_targets
    sta.w action_targets,y
    sep #$20
    pla
    tay
    cmp.w action_next,y
    beq .L5
    lda.w action_next,y
    bra .L4
.L5:
    rts
.L6:
    lda.w fighter_states_2,x
    lsr a
    bcs BattleDanceAct
    lda.w fighter_states_2+1,x
    lsr a
    bcs BattleRageAct
    lda.w fighter_states_1,x
    bit.b #$08
    bne BattleMagitekAtRandom
    jsr.w BattleCommandAtRandom
    cmp.b #$17
    bne .L7
    pha
    xba
    pha
    pha
    txy
    jsr.w BattleSpellAtRandom
    sta.b 1,s
    pla
    xba
    lda.b #$02
    jsr.w BattleActionWaitAndTargets
    jsr.w BattleActTurn
    stz.b act_targets
    stz.b act_targets+1
    pla
    xba
    pla
.L7:
    jsr.w BattleRouletteOwnCommand
    jsr.w BattleActionWaitAndTargets
    jmp.w BattleActTurn

; @routine C2:03B9 BattleRouletteOwnCommand
; WHAT IT DOES: Gives the lore Roulette (attack $8C) its own command: $0C, Lore, becomes $1E.
; HOW: One compare of both bytes.
; WAITS: no.
; Entry: A the command, and over it the attack. Exit: the same, changed or not.
    %at($C203B9, $C203B9)
BattleRouletteOwnCommand:
    php
    rep #$20
    cmp.w #$8C0C
    bne .L1
    lda.w #$8C1E
.L1:
    plp
    rts

; @routine C2:03C6 BattleMagitekAtRandom
; WHAT IT DOES: Queues a beam at random for a member in Magitek armour who does not obey.
; HOW: Draws the attack and gives it command $1D.
; WAITS: no.
; Entry: X the battler. Exit: nothing.
    %at($C203C6, $C203C6)
BattleMagitekAtRandom:
    jsr.w BattleBeamAtRandom
    xba
    lda.b #$1D
    bra BattleActionAdd

; @routine C2:03CE BattleRageAct
; WHAT IT DOES: Queues the attack of a member in a rage.
; HOW: Draws one of the rage's two attacks and gives it command $10.
; WAITS: no.
; Entry: X the battler. Exit: Y the battler.
    %at($C203CE, $C203CE)
BattleRageAct:
    txy
    jsr.w BattleRageAttackAtRandom
    xba
    lda.b #$10
    bra BattleActionAdd

; @routine C2:03D7 BattleDanceAct
; WHAT IT DOES: Queues the next step of a member who dances.
; HOW: Draws one of the dance's four steps and gives it command $13.
; WAITS: no.
; Entry: X the battler. Exit: Y the battler.
    %at($C203D7, $C203D7)
BattleDanceAct:
    txy
    jsr.w BattleDanceStepAtRandom
    xba
    lda.b #$13

; @routine C2:03DE BattleActionAdd
; WHAT IT DOES: Sets an action's wait and targets and adds it to the battler's queue.
; HOW: Two calls.
; WAITS: no.
; Entry: A the command, and over it the attack; X the battler. Exit: nothing.
    %at($C203DE, $C203DE)
BattleActionAdd:
    jsr.w BattleActionWaitAndTargets
    jmp.w BattleActTurn

; @routine C2:03E4 BattleActionWaitAndTargets
; WHAT IT DOES: Gets an action ready to be queued: the battler waits longer the slower the command,
; and if no targets are chosen yet they are found.
; HOW: Stores the action at $3A7A. The command's wait from C2:067B is added to $322C, which stops at
; $FE. The attack's values are loaded, flag 4 goes out of the targeting flags at $BA, and with no
; bits at $B8 $3A4E is cleared and targets are drawn. Commands from $1E on have neither wait nor
; targets.
; WAITS: no.
; Entry: A the command, and over it the attack; X the battler. Exit: nothing.
    %at($C203E4, $C203E4)
BattleActionWaitAndTargets:
    php
    sep #$30
    sta.w action_to_queue
    xba
    sta.w action_to_queue+1
    xba
    cmp.b #$1E
    bcs .L3
    pha
    phx
    tax
    lda.l command_waits,x
    plx
    clc
    adc.w act_wait,x
    bcs .L1
    inc a
    bne .L2
.L1:
    lda.b #$FF
.L2:
    dec a
    sta.w act_wait,x
    pla
    jsr.w BattleLoadCommand
    lda.b #$04
    trb.b act_aim_bits
    rep #$20
    lda.b act_targets
    bne .L3
    stz.w targets_spare
    jsr.w BattleTargetsSettle
.L3:
    plp
    rts
