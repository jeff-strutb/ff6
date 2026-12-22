; What an attack's special effect does to each target it hits.
; 
; BattleHitEffect calls one of these routines for every target. Some need the
; attacker too, and find it on the stack, where BattleHitEffect pushed it.

; @routine C2:387E BattleHitEffect
; WHAT IT DOES: Carries out the attack's special effect on one target.
; HOW: $11A9, twice the effect's number, picks the routine from the table at C2:3DCD. The attacker
; is pushed first, and those routines that need him read him off the stack.
; WAITS: no.
; Entry: x the attacker, y the target, c goes on to the effect. Exit: nothing.
    %at($C2387E, $C23879)
BattleHitEffect:
    phx
    phy
    php
    sep #$30
    ldx.w attack_effect
    jsr.w (BattleHitEffectTable,x)
    plp
    ply
    plx

; @routine C2:388C BattleHitNoEffect
; WHAT IT DOES: Nothing: the entry for attacks without an effect on their targets.
; HOW: Returns.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C2388C, $C23887)
BattleHitNoEffect:
    rts

; @routine C2:388D BattleHitCleave
; WHAT IT DOES: May kill the target outright, with the animation $EE of a body cut in two.
; HOW: BattleKillOutright with the carry set, so the undead have no worse a chance.
; WAITS: no.
; Entry: y the target. Exit: nothing.
    %at($C2388D, $C23888)
BattleHitCleave:
    sec
    lda.b #$EE

; @routine C2:3890 BattleKillOutright
; WHAT IT DOES: One time in four, and if the target's stamina does not save it, kills the target at once.
; HOW: Not for those protected from it (bit 2 of $3AA1). With c clear the undead are hit every time. The
; US version does nothing while a jump has further blows to come. The target leaves the
; attack's targets and is marked to be wounded; the animation is queued. An enemy
; killed by animation $EE is also marked to be hidden.
; WAITS: no.
; Entry: a the animation, y the target, c clear if the undead cannot escape. Exit: nothing.
    %at($C23890, $C2388B)
BattleKillOutright:
    xba
    lda.w fighter_marks_2,y
    bit.b #$04
    bne BattleHitNoEffect
    bcs .L1
    lda.w battler_nature,y
if !JP == 0
    bmi .L2
else
    bmi .L3
endif
.L1:
    jsr.w BattleRandomByte
    cmp.b #$40
    bcs BattleHitNoEffect
    jsr.w BattleRollStamina
    bcs BattleHitNoEffect
if !JP == 0
.L2:
    lda.w strikes_left
    beq .L3
    lda.b act_shown_kind
    cmp.b #$16
    beq BattleHitNoEffect
endif
.L3:
    lda.w battler_bit,y
    tsb.b act_record_hit
    trb.w targets_spare
    lda.w battler_bit+1,y
    tsb.b act_record_hit+1
    trb.w targets_spare+1
    lda.b #$10
    tsb.b act_record_flags
    lda.b #$80
    jsr.w BattleStatusGive
    stz.w empty_act_shown
    stz.w attack_power
    lda.b #$02
    sta.b act_shown_kind
    xba
    sta.b act_shown_number
    cmp.b #$EE
    bne .L4
    cpy.b #$08
    bcc .L4
    lda.w states_set_marked_2+1,y
    ora.b #$20
    sta.w states_set_marked_2+1,y
.L4:
    jsr.w BattleShowAttack
    jmp.w BattleActRecordAdd

; @routine C2:38F2 BattleHitManEater
; WHAT IT DOES: Doubles the damage to human targets.
; HOW: Bit 4 of $3C95 marks a human; the count of halves at $BC goes up by two.
; WAITS: no.
; Entry: y the target. Exit: nothing.
    %at($C238F2, $C238E2)
BattleHitManEater:
    lda.w battler_nature,y
    bit.b #$10
    beq BattleHitReturn
    inc.b strength_steps
    inc.b strength_steps

; @routine C2:38FD BattleHitReturn
; WHAT IT DOES: Nothing: the way out for the two effects beside it.
; HOW: Returns.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C238FD, $C238ED)
BattleHitReturn:
    rts

; @routine C2:38FE BattleHitSniper
; WHAT IT DOES: Half the time the blow is stronger by a half; against a floating target it is then
; much stronger still, with another animation.
; HOW: One more at $BC, and three more if the target floats (top bit of $3EF9) and the command is a
; plain fight. The entry shown for the attack is rewritten as command 8, throwing the weapon.
; WAITS: no.
; Entry: y the target. Exit: nothing.
    %at($C238FE, $C238EE)
BattleHitSniper:
    jsr.w BattleTossCoin
    bcc BattleHitReturn
    inc.b strength_steps
    lda.w fighter_states_2+1,y
    bpl BattleHitReturn
    lda.b act_shown_kind
    cmp.b #$00
    bne BattleHitReturn
    inc.b strength_steps
    inc.b strength_steps
    inc.b strength_steps
    lda.b #$08
    sta.b act_shown_kind
    lda.b act_shown_detail
    dec a
    sta.b act_shown_number
    jmp.w BattleShowAttackInstead

; @routine C2:3922 BattleHitSameLevel
; WHAT IT DOES: Eight times the damage if the attacker and the target have the same level.
; HOW: Fourteen more halves at $BC: $0D and the carry, which the equal compare has set.
; WAITS: no.
; Entry: y the target, the attacker from the stack. Exit: nothing.
    %at($C23922, $C23912)
BattleHitSameLevel:
    lda.b 5,s
    tax
    lda.w fighter_level,x
    cmp.w fighter_level,y
    bne .L1
    lda.b #$0D
    adc.b strength_steps
    sta.b strength_steps
.L1:
    rts

; @routine C2:3934 BattleHitMakeJump
; WHAT IT DOES: Makes the target jump at once: command $16, with no attack and no target chosen.
; HOW: A new place in the list of waiting actions is put in front of the target's own: $32CC is the head
; and $3184 the next one of each. Bit 0 of $3204 is set too.
; WAITS: no.
; Entry: y the target. Exit: nothing.
    %at($C23934, $C23924)
BattleHitMakeJump:
    lda.b #$01
    jsr.w BattlePutRightLater
    lda.w turn_queue,y
    pha
    jsr.w BattleEntryNew
    sta.w turn_queue,y
    tay
    asl a
    tax
    pla
    cmp.b #$FF
    beq .L1
    sta.w action_next,y
.L1:
    tdc
    sta.w action_mp_cost,x
    rep #$20
    sta.w action_targets,x
    lda.w #$0016
    sta.w action_command,x
    rts

; @routine C2:395E BattleHitSendAwayKept
; WHAT IT DOES: Sends the target out of the battle and marks it at $3A8A.
; HOW: The low byte of its bit only, so the mark is for party members.
; WAITS: no.
; Entry: y the target. Exit: nothing.
    %at($C2395E, $C2394E)
BattleHitSendAwayKept:
    lda.w battler_bit,y
    tsb.w members_swallowed
    bra BattleHitSendAway

; @routine C2:3966 BattleHitSendAwayForGood
; WHAT IT DOES: Sends the target out of the battle and marks it at $3A88.
; HOW: The low byte of its bit only, so the mark is for party members.
; WAITS: no.
; Entry: y the target. Exit: nothing.
    %at($C23966, $C23956)
BattleHitSendAwayForGood:
    lda.w battler_bit,y
    tsb.w members_lost_for_good

; @routine C2:396C BattleHitSendAway
; WHAT IT DOES: Sends the target out of the battle.
; HOW: Adds its bit to those to be taken off the field at $2F4C and to those escaped at $3A39.
; WAITS: no.
; Entry: y the target. Exit: nothing.
    %at($C2396C, $C2395C)
BattleHitSendAway:
    rep #$20
    lda.w battler_bit,y
    tsb.w battlers_going
    tsb.w members_gone
    rts

; @routine C2:3978 BattleHitHalveLevel
; WHAT IT DOES: Halves the target's level, rounding up.
; HOW: Adds one and shifts, so level 255 becomes 0.
; WAITS: no.
; Entry: y the target. Exit: nothing.
    %at($C23978, $C23968)
BattleHitHalveLevel:
    tyx
    inc.w fighter_level,x
    lsr.w fighter_level,x
    rts

; @routine C2:3980 BattleHitChangeRow
; WHAT IT DOES: Sends the target to the other row.
; HOW: Turns bit 5 of $3AA1 over.
; WAITS: no.
; Entry: y the target. Exit: nothing.
    %at($C23980, $C23970)
BattleHitChangeRow:
    lda.w fighter_marks_2,y
    eor.b #$20
    sta.w fighter_marks_2,y
    rts

; @routine C2:3989 BattleHitNewWeakness
; WHAT IT DOES: Gives the target one weak element by chance, and one it absorbs. All but the weak
; one do nothing to it.
; HOW: The weak element goes to $3BE0, the others to $3BCD, and one of the others to $3BCC.
; WAITS: no.
; Entry: y the target. Exit: nothing.
    %at($C23989, $C23979)
BattleHitNewWeakness:
    tdc
    lda.b #$FF
    jsr.w BattlePickOneBit
    sta.w elements_doubled,y
    eor.b #$FF
    sta.w elements_without_effect,y
    jsr.w BattlePickOneBit
    sta.w elements_absorbed,y
    rts

; @routine C2:3A3C BattleHitTurnIntoItem
; WHAT IT DOES: Tries to change an enemy into an item for the attacker.
; HOW: The low five bits of $3C94 choose a group of four items at C4:7F40, and two coins one of the
; four. The entry shown for the attack is rewritten to name the item, and the attack is
; shown after it. The top three bits choose the chance from the table at C2:3DC5. A changed enemy
; is marked to die, and the item waits at $32F4 for its new owner.
; WAITS: no.
; Entry: y the target, the attacker from the stack. Exit: nothing.
    %at($C23A3C, $C23A2C)
BattleHitTurnIntoItem:
    cpy.b #$08
    bcc BattleHitMissNear
    lda.w change_item_kind,y
    pha
    and.b #$1F
    jsr.w BattleTossCoin
    rol a
    jsr.w BattleTossCoin
    rol a
    tax
    lda.l change_to_items,x
    sta.w message_values
    lda.b #$02
    sta.w display_order
    lda.b #$1D
    sta.w display_order+1
    jsr.w BattleRewriteShown
    jsr.w BattleShowAttack
    pla
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    tax
    jsr.w BattleRandomByte
    cmp.l change_to_item_chances,x
    bcs BattleHitMissNear
    lda.b 5,s
    tax
    lda.w message_values
    sta.w battler_item_held,x
    lda.w battler_bit,x
    tsb.w items_to_hand_back
    lda.b #$80
    jmp.w BattleStatusGive

; @routine C2:3A8A BattleHitMissNear
; WHAT IT DOES: The attack misses this target.
; HOW: A stepping stone to BattleHitMiss, which is too far for a branch.
; WAITS: no.
; Entry: y the target. Exit: nothing.
    %at($C23A8A, $C23A7A)
BattleHitMissNear:
    jmp.w BattleHitMiss

; @routine C2:3A8D BattleHitAddWeakness
; WHAT IT DOES: Makes the target weak to one more element, and says which.
; HOW: One is picked among those it is not weak to and which have not been switched off for the whole
; battle at $3EC8; if there are none it misses. The element is taken out of those it halves, absorbs
; and is immune to. The messages for the eight elements are $0B and on.
; WAITS: no.
; Entry: y the target. Exit: nothing.
    %at($C23A8D, $C23A7D)
BattleHitAddWeakness:
    tdc
    lda.w elements_doubled,y
    ora.w elements_switched_off
    eor.b #$FF
if !JP == 0
    beq BattleHitMissNear
else
    beq BattleHitMiss
endif
    jsr.w BattlePickOneBit
    pha
    jsr.w BattleHighestBit
    txa
    clc
    adc.b #$0B
    sta.w act_message
    lda.b 1,s
    ora.w elements_doubled,y
    sta.w elements_doubled,y
    pla
    eor.b #$FF
    pha
    and.w elements_halved,y
    sta.w elements_halved,y
    lda.b 1,s
    xba
    pla
    rep #$20
    and.w elements_absorbed,y
    sta.w elements_absorbed,y
    rts

; @routine C2:3AC5 BattleHitControl
; WHAT IT DOES: Puts an enemy under the attacker's control, if it can be done and the level contest allows.
; HOW: Not with members, with enemies protected from it (top bit of $3C80), with those who are
; already controlled, or in one of the states tested; those misses give message 4. The two of
; them are tied together at $32B8 and $32B9, and the member's menu is filled with the enemy's
; attacks. The US version has a flag of its own for the member at $3E4D; both set bit 4 of $3EF9.
; WAITS: no.
; Entry: y the target, the attacker from the stack. Exit: nothing.
    %at($C23AC5, $C23AB5)
BattleHitControl:
    cpy.b #$08
    bcc .L1
    lda.w monster_traits,y
    bmi .L1
    pea.w $B0D2
    pea.w $2900
    jsr.w BattleStatusNoneOf
    bcc .L1
    lda.w controlled_by,y
    bpl .L1
    lda.b 5,s
    tax
    lda.w damage_relics+1,x
    lsr a
    lsr a
    lsr a
    lsr a
    jsr.w BattleLevelContest
    bcs BattleHitMiss
    tya
    sta.w control_whom,x
    txa
    sta.w controlled_by,y
    lda.w battler_bit+1,y
    tsb.w battlers_turned_round+1
if !JP == 0
    lda.w battler_lasting_marks,x
else
    lda.w fighter_states_2+1,x
endif
if !JP == 0
    ora.b #$01
    sta.w battler_lasting_marks,x
    lda.w fighter_states_2+1,x
endif
    ora.b #$10
    sta.w fighter_states_2+1,x
    lda.w fighter_marks_2,y
    ora.b #$40
    sta.w fighter_marks_2,y
    jmp.w BattleMenuForControlled
.L1:
    lda.b #$04
    sta.w act_message

; @routine C2:3B1B BattleHitMiss
; WHAT IT DOES: Turns the hit on this target into a miss.
; HOW: Marks it at $3A48, which stops the damage, adds it to those missed at $3A5A and takes it off
; the attack's targets.
; WAITS: no.
; Entry: y the target. Exit: nothing.
    %at($C23B1B, $C23B03)
BattleHitMiss:
    rep #$20
    lda.w battler_bit,y
    sta.w target_missed
    tsb.w targets_missed
    trb.b act_record_hit
    rts

; @routine C2:3B29 BattleHitSketch
; WHAT IT DOES: Sketches an enemy: one of its two attacks for this is used at once.
; HOW: Not with members, nor with enemies protected from it (bit 5 of $3C80), which give message $1F.
; If the level contest allows it, $3417 names the enemy whose strength the attack will have, the entry
; shown is rewritten with its number, and the attack goes to $3400. The first of the two at
; CF:4300 comes up one time in four.
; WAITS: no.
; Entry: y the target, the attacker from the stack. Exit: nothing.
    %at($C23B29, $C23B11)
BattleHitSketch:
    cpy.b #$08
    bcc BattleHitMiss
    lda.w monster_traits,y
    bit.b #$20
    bne .L1
    lda.b 5,s
    tax
    lda.w damage_relics+1,x
    lsr a
    lsr a
    lsr a
    jsr.w BattleLevelContest
    bcs BattleHitMiss
    sty.w attack_lender
    tya
    sbc.b #$07
    lsr a
    sta.b act_shown_detail
    jsr.w BattleShowAttackInstead
    jsr.w BattleRandomByte
    cmp.b #$40
    rep #$30
    lda.w monster_number_by_slot,y
    rol a
    tax
    lda.l sketch_attacks,x
    sep #$30
    sta.w attack_waiting
    rts
.L1:
    lda.b #$1F
    sta.w act_message
    bra BattleHitMiss

; @routine C2:3B6B BattleHitNotFloating
; WHAT IT DOES: Misses targets that float.
; HOW: The top bit of $3EF9.
; WAITS: no.
; Entry: y the target. Exit: nothing.
    %at($C23B6B, $C23B53)
BattleHitNotFloating:
    lda.w fighter_states_2+1,y
    bmi BattleHitMiss
    rts

; @routine C2:3B71 BattleHitLeap
; WHAT IT DOES: The attacker leaps after the enemies, which ends the battle for the party.
; HOW: Only where bit 3 of $2F49 allows it and with two members or more on their feet; otherwise it
; misses with message 5. The attacker is marked to be hidden, and $3A6E is the way the battle ends.
; WAITS: no.
; Entry: y the target, the attacker from the stack. Exit: nothing.
    %at($C23B71, $C23B59)
BattleHitLeap:
    lda.w battle_options
    bit.b #$08
    bne .L1
    lda.w members_able_count
    cmp.b #$02
    bcc .L1
    lda.b 5,s
    tax
    lda.w states_set_marked_2+1,x
    ora.b #$20
    sta.w states_set_marked_2+1,x
    lda.b #$04
    sta.w battle_end_way
    rts
.L1:
    lda.b #$05
    sta.w act_message
    jmp.w BattleHitMiss

; @routine C2:3B98 BattleHitTakeAlong
; WHAT IT DOES: The attacker, a party member, leaves the battle for good and takes the target with him.
; HOW: Both are marked to be hidden and to die, and each is noted as the other's attacker.
; WAITS: no.
; Entry: y the target, c goes into the notes, the attacker from the stack. Exit: nothing.
    %at($C23B98, $C23B80)
BattleHitTakeAlong:
    lda.b 5,s
    tax
    lda.w battler_bit,x
    tsb.w battlers_going
    tsb.w members_lost_for_good
    jsr.w BattleTakeOutOfFight
    phx
    tyx
    jsr.w BattleTakeOutOfFight
    ply
    jmp.w BattleRememberAttacker

; @routine C2:3BB0 BattleHitStatePerDraw
; WHAT IT DOES: Gives the target one state by chance for each time it was drawn as a target.
; HOW: The four draws are at $3A5C. The states the attack would have set together are forgotten first.
; WAITS: no.
; Entry: y the target. Exit: nothing.
    %at($C23BB0, $C23B98)
BattleHitStatePerDraw:
    rep #$20
    jsr.w BattleForgetMarkedStates
    lda.w battler_bit,y
    ldx.b #$06
.L1:
    bit.w targets_drawn,x
    beq .L2
    pha
    phx
    jsr.w BattleGiveOneState
    plx
    pla
.L2:
    dex
    dex
    bpl .L1
    rts

; @routine C2:3BCB BattleHitOneState
; WHAT IT DOES: Gives the target just one of the attack's states, by chance.
; HOW: Forgets the states the attack would have set together, then falls into the choice.
; WAITS: no.
; Entry: y the target. Exit: nothing.
    %at($C23BCB, $C23BB3)
BattleHitOneState:
    rep #$20
    jsr.w BattleForgetMarkedStates

; @routine C2:3BD0 BattleGiveOneState
; WHAT IT DOES: Marks one of the attack's states, by chance, to be set on the target.
; HOW: The states are two words at $11AA. Their bits are counted, and a number below the sum of both
; says which word is drawn from, so that every state is as likely as the others.
; WAITS: no.
; Entry: y the target. Exit: nothing.
    %at($C23BD0, $C23BB8)
BattleGiveOneState:
    lda.w attack_states
    jsr.w BattleCountBits
    stx.b battle_scratch_1
    lda.w hand_attack
    jsr.w BattleCountBits
    sep #$20
    txa
    clc
    adc.b battle_scratch_1
    jsr.w BattleRandomBelow
    cmp.b battle_scratch_1
    rep #$20
    php
    lda.w attack_states
    bcc .L1
    lda.w hand_attack
.L1:
    jsr.w BattlePickOneBit
    plp
    bcs .L2
    jmp.w BattleStatusGive
.L2:
    ora.w states_set_marked_2,y
    sta.w states_set_marked_2,y
    rts

; @routine C2:3C04 BattleHitExchangeStates
; WHAT IT DOES: The attacker and the target exchange their states.
; HOW: What both have stays. Of the rest, what one has is set on the other at $3DD4 or $3DE8 and taken
; off himself at $3DFC or $3E10; it all comes into force when the states are next settled.
; WAITS: no.
; Entry: y the target, the attacker from the stack. Exit: nothing.
    %at($C23C04, $C23BEC)
BattleHitExchangeStates:
    lda.b 5,s
    tax
    rep #$20
    lda.w fighter_states_1,x
    and.w fighter_states_1,y
    eor.w #$FFFF
    sta.b battle_scratch_1
    lda.w fighter_states_1,x
    and.b battle_scratch_1
    sta.w states_set_marked_1,y
    sta.w states_clear_marked_1,x
    lda.w fighter_states_1,y
    and.b battle_scratch_1
    sta.w states_set_marked_1,x
    sta.w states_clear_marked_1,y
    lda.w fighter_states_2,x
    and.w fighter_states_2,y
    eor.w #$FFFF
    sta.b battle_scratch_1
    lda.w fighter_states_2,x
    and.b battle_scratch_1
    sta.w states_set_marked_2,y
    sta.w states_clear_marked_2,x
    lda.w fighter_states_2,y
    and.b battle_scratch_1
    sta.w states_set_marked_2,x
    sta.w states_clear_marked_2,y
    rts

; @routine C2:3C4C BattleHitNotOnSelf
; WHAT IT DOES: When the attacker is his own target, sets the target aside from those the attack is
; shown on.
; HOW: Takes the low byte of his bit off $A4.
; WAITS: no.
; Entry: y the target, the attacker from the stack. Exit: nothing.
    %at($C23C4C, $C23C34)
BattleHitNotOnSelf:
    lda.b 5,s
    tax
    stx.b battle_scratch_1
    cpy.b battle_scratch_1
    bne BattleHitReturnTwo
    lda.w battler_bit,x
    trb.b act_record_hit

; @routine C2:3C5A BattleHitReturnTwo
; WHAT IT DOES: Nothing: the way out for two effects beside it.
; HOW: Returns.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C23C5A, $C23C42)
BattleHitReturnTwo:
    rts

; @routine C2:3C5B BattleHitScan
; WHAT IT DOES: Shows what there is to know about the target.
; HOW: Queues command $27 for the target, which prints it. Enemies protected from it (bit 4 of $3C80)
; give message $2C instead.
; WAITS: no.
; Entry: y the target. Exit: nothing.
    %at($C23C5B, $C23C43)
BattleHitScan:
    lda.w monster_traits,y
    bit.b #$10
    bne .L1
    tyx
    lda.b #$27
    jmp.w BattleActNow
.L1:
    lda.b #$2C
    sta.w act_message
    rts

; @routine C2:3C6E BattleHitUnlessProtected
; WHAT IT DOES: Misses targets that have bit 2 of $3C80.
; HOW: Tests it and falls into the miss.
; WAITS: no.
; Entry: y the target. Exit: nothing.
    %at($C23C6E, $C23C56)
BattleHitUnlessProtected:
    lda.w monster_traits,y
    bit.b #$04
    beq BattleHitReturnTwo

; @routine C2:3C75 BattleHitMissNearTwo
; WHAT IT DOES: The attack misses this target.
; HOW: A stepping stone to BattleHitMiss.
; WAITS: no.
; Entry: y the target. Exit: nothing.
    %at($C23C75, $C23C5D)
BattleHitMissNearTwo:
    jmp.w BattleHitMiss

; @routine C2:3C78 BattleHitDoom
; WHAT IT DOES: The target will fall apart when it next moves.
; HOW: Misses those protected from death (bit 2 of $3AA1). Clears bit 2 of $3205, which
; BattleDoomedAttackerDies looks at, and gives message $13.
; WAITS: no.
; Entry: y the target. Exit: nothing.
    %at($C23C78, $C23C60)
BattleHitDoom:
    lda.w fighter_marks_2,y
    bit.b #$04
    bne BattleHitMissNearTwo
    lda.b #$13
    sta.w act_message
    lda.w battler_turn_bits,y
    and.b #$FB
    sta.w battler_turn_bits,y

; @routine C2:3C8C BattleHitClearMark
; WHAT IT DOES: Sets the mark at $341A to zero.
; HOW: One store.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C23C8C, $C23C74)
BattleHitClearMark:
    stz.w answers_allowed
    rts

; @routine C2:3C90 BattleHitNothing
; WHAT IT DOES: Nothing: an effect that was emptied.
; HOW: Returns.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C23C90, $C23C78)
BattleHitNothing:
    rts

; @routine C2:3C91 BattleHitCharm
; WHAT IT DOES: The attacker charms the target, if he has not charmed anybody else.
; HOW: $3394 has the one charmed by a battler and $3395 the one a battler is charmed by.
; WAITS: no.
; Entry: y the target, the attacker from the stack. Exit: nothing.
    %at($C23C91, $C23C79)
BattleHitCharm:
    lda.b 5,s
    tax
    lda.w charmed_one,x
    bpl BattleHitMissNearTwo
    tya
    sta.w charmed_one,x
    txa
    sta.w charmed_by,y
    rts

; @routine C2:3CA2 BattleHitRest
; WHAT IT DOES: Gives a sleeping target all its HP and MP back. Misses those who are awake.
; HOW: The top bit of $3EE5 is sleep.
; WAITS: no.
; Entry: y the target. Exit: nothing.
    %at($C23CA2, $C23C8A)
BattleHitRest:
    lda.w fighter_states_1+1,y
    bpl BattleHitMissNearTwo
    rep #$20
    lda.w fighter_hp_most,y
    sta.w fighter_hp,y

; @routine C2:3CAF BattleHitFillMp
; WHAT IT DOES: Gives the target all its MP back.
; HOW: Copies the greatest MP at $3C30 to the MP at $3C08.
; WAITS: no.
; Entry: y the target. Exit: nothing.
    %at($C23CAF, $C23C97)
BattleHitFillMp:
    rep #$20
    lda.w fighter_mp_most,y
    sta.w fighter_mp,y
    rts

; @routine C2:3CB8 BattleHitGiveSelfUp
; WHAT IT DOES: The attacker gives himself up and leaves the field, and the target has all its MP back.
; HOW: The attacker is marked to be hidden and to die and has no HP and MP left.
; WAITS: no.
; Entry: y the target, c goes into the note of the attacker, the attacker from the stack. Exit: nothing.
    %at($C23CB8, $C23CA0)
BattleHitGiveSelfUp:
    lda.b 5,s
    tax
    jsr.w BattleTakeOutOfFight
    rep #$20
    lda.w battler_bit,x
    tsb.w battlers_going
    stz.w fighter_hp,x
    stz.w fighter_mp,x
    bra BattleHitFillMp

; @routine C2:3CCE BattleHitSeize
; WHAT IT DOES: An enemy seizes a party member, who can do nothing until he is let go.
; HOW: Misses if the attacker holds somebody already or the target is an enemy. $3358 has the one a
; battler holds and $3359 the one who holds him; the top bit of $3DAC marks the holder. The member
; is taken off $3403, loses the top bit of $3AA0, and has bit 6 of $3204 set.
; WAITS: no.
; Entry: y the target, the attacker from the stack. Exit: nothing.
    %at($C23CCE, $C23CB6)
BattleHitSeize:
    lda.b 5,s
    tax
    lda.w seized_one,x
    bpl BattleHitMissNearTwo
    cpy.b #$08
    bcs BattleHitMissNearTwo
    tya
    sta.w seized_one,x
    txa
    sta.w seized_by,y
    lda.w script_own_variable,x
    ora.b #$80
    sta.w script_own_variable,x
    lda.w battler_bit,y
    trb.w members_in_reach
    lda.w fighter_marks,y
    and.b #$7F
    sta.w fighter_marks,y
    lda.b #$40
    jmp.w BattlePutRightLater

; @routine C2:3CFD BattleHitLetGo
; WHAT IT DOES: The attacker lets go of the member he has seized.
; HOW: Undoes the marks of BattleHitSeize.
; WAITS: no.
; Entry: y the target, the attacker from the stack. Exit: nothing.
    %at($C23CFD, $C23CE5)
BattleHitLetGo:
    lda.b 5,s
    tax
    lda.w script_own_variable,x
    and.b #$7F
    sta.w script_own_variable,x
    lda.b #$FF
    sta.w seized_one,x
    sta.w seized_by,y
    lda.w battler_bit,y
    tsb.w members_in_reach
    rts

; @routine C2:3D17 BattleHitFillBoth
; WHAT IT DOES: Gives the target all its MP back and marks it at $3204, as things that change HP do.
; HOW: Bit 7 of $3204, then BattleHitFillMp.
; WAITS: no.
; Entry: y the target. Exit: nothing.
    %at($C23D17, $C23CFF)
BattleHitFillBoth:
    lda.b #$80
    jsr.w BattlePutRightLater
    bra BattleHitFillMp

; @routine C2:3D1E BattleHitZombieWhenDead
; WHAT IT DOES: From now on the target becomes a zombie when it would be wounded.
; HOW: Sets bit 1 of $3E4D, which the settling of states looks at.
; WAITS: no.
; Entry: y the target. Exit: nothing.
    %at($C23D1E, $C23D06)
BattleHitZombieWhenDead:
    lda.w battler_lasting_marks,y
    ora.b #$02
    sta.w battler_lasting_marks,y
    rts

; @routine C2:3D27 BattleHitHideInTarget
; WHAT IT DOES: The attacker, an enemy, goes into the target and vanishes from the field.
; HOW: $33F8 has the attacker, $33F9 the target; the enemy's bit goes to those to be taken off at $2F4D.
; WAITS: no.
; Entry: y the target, the attacker from the stack. Exit: nothing.
    %at($C23D27, $C23D0F)
BattleHitHideInTarget:
    lda.b 5,s
    tax
    stx.w monster_gone_inside
    sty.w member_entered
    lda.w battler_bit+1,x
    tsb.w battlers_going+1
    rts

; @routine C2:3D37 BattleHitBindProtector
; WHAT IT DOES: Binds the target to the attacker, whom it then protects.
; HOW: $336C has the protector of a battler, $336D the one a battler protects.
; WAITS: no.
; Entry: y the target, the attacker from the stack. Exit: nothing.
    %at($C23D37, $C23D1F)
BattleHitBindProtector:
    lda.b 5,s
    tax
    tya
    sta.w protected_by,x
    txa
    sta.w protected_one,y
    rts

; @routine C2:3D43 BattleHitDeathBlow
; WHAT IT DOES: May kill the target outright, the undead every time; undead members have their HP filled.
; HOW: BattleKillOutright with animation $7E and the carry clear, then BattleHitUndeadTurn.
; WAITS: no.
; Entry: y the target. Exit: nothing.
    %at($C23D43, $C23D2B)
BattleHitDeathBlow:
    clc
    lda.b #$7E
    jsr.w BattleKillOutright

; @routine C2:3D49 BattleHitUndeadTurn
; WHAT IT DOES: What death does to the undead: a member is healed, an enemy goes off and comes back.
; HOW: Bit 7 of $3C95 is undead. A member's mark to be wounded is taken off and his HP filled. An enemy
; is marked to be hidden, and command $24 is queued to bring it on again, with its bit as target.
; WAITS: no.
; Entry: y the target. Exit: nothing.
    %at($C23D49, $C23D31)
BattleHitUndeadTurn:
    lda.w battler_nature,y
    bpl .L1
    cpy.b #$08
    bcs .L2
    lda.w states_set_marked_1,y
    and.b #$7F
    sta.w states_set_marked_1,y
    rep #$20
    lda.w fighter_hp_most,y
    sta.w fighter_hp,y
.L1:
    rts
.L2:
    tdc
    lda.w states_set_marked_2+1,y
    ora.b #$20
    sta.w states_set_marked_2+1,y
    lda.w battler_bit+1,y
    xba
    rep #$20
    sta.b act_targets
    ldx.b #$0A
    lda.w #$0024
    jmp.w BattleActNow

; @routine C2:3D7C BattleHitSetFlagSix
; WHAT IT DOES: Sets bit 6 of the target's flags at $3E4D.
; HOW: Reads, sets, writes.
; WAITS: no.
; Entry: y the target. Exit: nothing.
    %at($C23D7C, $C23D64)
BattleHitSetFlagSix:
    lda.w battler_lasting_marks,y
    ora.b #$40
    sta.w battler_lasting_marks,y
    rts

; @routine C2:3D85 BattleHitStatesMayFail
; WHAT IT DOES: The damage is certain but the attack's states are not: they take only with the attack's
; chance.
; HOW: A number of 0 to 255 at or above the chance at $11A8 takes the attack's states out of those to be set.
; WAITS: no.
; Entry: y the target. Exit: nothing.
    %at($C23D85, $C23D6D)
BattleHitStatesMayFail:
    jsr.w BattleRandomByte
    cmp.w attack_hit_rate
    bcc .L1
    rep #$20
    lda.w attack_states
    eor.w #$FFFF
    and.w states_set_marked_1,y
    sta.w states_set_marked_1,y
    lda.w hand_attack
    eor.w #$FFFF
    and.w states_set_marked_2,y
    sta.w states_set_marked_2,y
.L1:
    rts

; @routine C2:3DA8 BattleHitMarkTarget
; WHAT IT DOES: The attacker takes the target as his mark for later attacks.
; HOW: Keeps the target's place at $32F5.
; WAITS: no.
; Entry: y the target, the attacker from the stack. Exit: nothing.
    %at($C23DA8, $C23D90)
BattleHitMarkTarget:
    lda.b 5,s
    tax
    tya
    sta.w marked_target,x
    rts

; @routine C2:3DB0 BattleHitLeaveOneHp
; WHAT IT DOES: Leaves the target with one HP.
; HOW: Writes 1 to $3BF4.
; WAITS: no.
; Entry: y the target. Exit: nothing.
    %at($C23DB0, $C23D98)
BattleHitLeaveOneHp:
    rep #$20
    tdc
    inc a
    sta.w fighter_hp,y
    rts

; @routine C2:3DB8 BattleHitRandomDamage
; WHAT IT DOES: Makes the damage 256 times a number from 1 to 8.
; HOW: The number is the high byte of $11B0, the low byte is zero.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C23DB8, $C23DA0)
BattleHitRandomDamage:
    jsr.w BattleRandomByte
    and.b #$07
    inc a
    sta.w attack_strength+1
    stz.w attack_strength
    rts

; The jump table of BattleHitEffect.
    %at($C23DCD, $C23DB5)
BattleHitEffectTable:
    dw lo16(BattleHitNoEffect)
    dw lo16(BattleHitNoEffect)
    dw lo16(BattleHitNoEffect)
    dw lo16(BattleHitDeathBlow)
    dw lo16(BattleHitManEater)
    dw lo16(BattleHitNoEffect)
    dw lo16(BattleHitNoEffect)
    dw lo16(BattleHitNoEffect)
    dw lo16(BattleHitSniper)
    dw lo16(BattleHitNoEffect)
    dw lo16(BattleHitNoEffect)
    dw lo16(BattleHitNoEffect)
    dw lo16(BattleHitNoEffect)
    dw lo16(BattleHitCleave)
    dw lo16(BattleHitNoEffect)
    dw lo16(BattleHitNoEffect)
    dw lo16(BattleHitScan)
    dw lo16(BattleHitNoEffect)
    dw lo16(BattleHitTurnIntoItem)
    dw lo16(BattleHitMakeJump)
    dw lo16(BattleHitNoEffect)
    dw lo16(BattleHitNoEffect)
    dw lo16(BattleHitNoEffect)
    dw lo16(BattleHitRest)
    dw lo16(BattleHitNoEffect)
    dw lo16(BattleHitNotOnSelf)
    dw lo16(BattleHitNoEffect)
    dw lo16(BattleHitNoEffect)
    dw lo16(BattleHitNothing)
    dw lo16(BattleHitNoEffect)
    dw lo16(BattleHitNoEffect)
    dw lo16(BattleHitHalveLevel)
    dw lo16(BattleHitGiveSelfUp)
    dw lo16(BattleHitExchangeStates)
    dw lo16(BattleHitSameLevel)
    dw lo16(BattleHitClearMark)
    dw lo16(BattleHitNoEffect)
    dw lo16(BattleHitNotFloating)
    dw lo16(BattleHitNewWeakness)
    dw lo16(BattleHitSendAway)
    dw lo16(BattleHitStatePerDraw)
    dw lo16(BattleHitNoEffect)
    dw lo16(BattleHitNoEffect)
    dw lo16(BattleHitChangeRow)
    dw lo16(BattleHitNoEffect)
    dw lo16(BattleHitBindProtector)
    dw lo16(BattleHitSeize)
    dw lo16(BattleHitMarkTarget)
    dw lo16(BattleHitUnlessProtected)
    dw lo16(BattleHitNoEffect)
    dw lo16(BattleHitNoEffect)
    dw lo16(BattleHitSendAwayForGood)
    dw lo16(BattleHitCharm)
    dw lo16(BattleHitUndeadTurn)
    dw lo16(BattleHitNoEffect)
    dw lo16(BattleHitZombieWhenDead)
    dw lo16(BattleHitSendAway)
    dw lo16(BattleHitSendAwayKept)
    dw lo16(BattleHitHideInTarget)
    dw lo16(BattleHitOneState)
    dw lo16(BattleHitNoEffect)
    dw lo16(BattleHitNoEffect)
    dw lo16(BattleHitSetFlagSix)
    dw lo16(BattleHitStatesMayFail)
    dw lo16(BattleHitLeaveOneHp)
    dw lo16(BattleHitNoEffect)
    dw lo16(BattleHitNoEffect)
    dw lo16(BattleHitNoEffect)
    dw lo16(BattleHitLetGo)
    dw lo16(BattleHitNoEffect)
    dw lo16(BattleHitNoEffect)
    dw lo16(BattleHitNoEffect)
    dw lo16(BattleHitNoEffect)
    dw lo16(BattleHitNoEffect)
    dw lo16(BattleHitRandomDamage)
    dw lo16(BattleHitSendAway)
    dw lo16(BattleHitFillBoth)
    dw lo16(BattleHitNoEffect)
    dw lo16(BattleHitNoEffect)
    dw lo16(BattleHitNoEffect)
    dw lo16(BattleHitTakeAlong)
    dw lo16(BattleHitNoEffect)
    dw lo16(BattleEffectSteal)
    dw lo16(BattleHitControl)
    dw lo16(BattleHitLeap)
    dw lo16(BattleHitSketch)
    dw lo16(BattleHitAddWeakness)
    dw lo16(BattleHitDoom)
