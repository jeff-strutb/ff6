; Putting states in force. Attacks only mark what they would set and clear;
; after the attack it is all settled for every battler at once.
; 
; The states of a battler are two words, at $3EE4 and $3EF8. While they are
; worked out: $F8 and $FA the states as they are, $FC and $FE those to set,
; $F4 and $F6 those to clear, the first word and the second of each.

; @routine C2:4391 BattleSettleStates
; WHAT IT DOES: Puts all marked states in force, for every battler who is there.
; HOW: For each, the changes are worked out, and each state set or cleared runs its own routine from four
; tables: set and clear, first word and second. States a battler cannot have changed are left
; out. Then the new states are stored and the marks wiped.
; WAITS: no.
; Entry: nothing. Exit: a what the last battler left there, y is $FE.
    %at($C24391, $C24379)
BattleSettleStates:
    phx
    php
    rep #$20
    ldy.b #$12
.L1:
    lda.w fighter_marks,y
    lsr a
    bcc .L14
    jsr.w BattleGatherStates
    lda.b states_to_set_1
    beq .L4
    sta.b battle_scratch_2
    ldx.b #$1E
.L2:
    asl.b battle_scratch_2
    bcc .L3
    jsr.w (BattleStatusSetFirstTable,x)
.L3:
    dex
    dex
    bpl .L2
.L4:
    lda.b states_to_set_2
    beq .L7
    sta.b battle_scratch_2
    ldx.b #$1E
.L5:
    asl.b battle_scratch_2
    bcc .L6
    jsr.w (BattleStatusSetSecondTable,x)
.L6:
    dex
    dex
    bpl .L5
.L7:
    lda.b states_to_clear_1
    and.w open_states_1,y
    sta.b states_to_clear_1
    beq .L10
    sta.b battle_scratch_2
    ldx.b #$1E
.L8:
    asl.b battle_scratch_2
    bcc .L9
    jsr.w (BattleStatusClearFirstTable,x)
.L9:
    dex
    dex
    bpl .L8
.L10:
    lda.b states_to_clear_2
    and.w open_states_2,y
    sta.b states_to_clear_2
    beq .L13
    sta.b battle_scratch_2
    ldx.b #$1E
.L11:
    asl.b battle_scratch_2
    bcc .L12
    jsr.w (BattleStatusClearSecondTable,x)
.L12:
    dex
    dex
    bpl .L11
.L13:
    jsr.w BattleSumStates
    jsr.w BattleStoreStates
    jsr.w BattleForgetMarkedStates
.L14:
    dey
    dey
    bpl .L1
    plp
    plx
    rts

; @routine C2:4406 BattleMarkStatesOfAttack
; WHAT IT DOES: Marks on a target the states the attack sets, clears or turns over.
; HOW: BattleStatesOfAttack works them out. Unless the top bit of $B3 is set, Vanish is not cleared. An
; attack that drains and has the wound or the zombie state kills the undead for certain. The marks
; are added to those at $3DD4, $3DE8, $3DFC and $3E10. If the attack does nothing but
; set states (bit 0 of $11A7) and the target can have none of them, it misses.
; WAITS: no.
; Entry: y the target. Exit: nothing.
    %at($C24406, $C243EE)
BattleMarkStatesOfAttack:
    php
    rep #$20
    lda.w fighter_states_1,y
    sta.b states_held_1
    lda.w fighter_states_2,y
    sta.b states_held_2
    jsr.w BattleStatesOfAttack
    sep #$20
    lda.b act_switches_2
    bmi .L1
    lda.b #$10
    trb.b states_to_clear_1
.L1:
    lda.w battler_nature,y
    bpl .L2
    lda.b #$08
    bit.w attack_flags_1
    beq .L2
    lsr a
    bit.w attack_flags_3
    beq .L2
    lda.w attack_states
    bit.b #$82
    beq .L2
    lda.b #$80
    tsb.b states_to_set_1
.L2:
    rep #$20
    lda.b states_to_set_1
    jsr.w BattleStatusGive
    lda.b states_to_set_2
    ora.w states_set_marked_2,y
    sta.w states_set_marked_2,y
    lda.b states_to_clear_1
    ora.w states_clear_marked_1,y
    sta.w states_clear_marked_1,y
    lda.b states_to_clear_2
    ora.w states_clear_marked_2,y
    sta.w states_clear_marked_2,y
    lda.w attack_flags_4
    lsr a
    bcc .L3
    lda.b states_to_set_1
    ora.b states_to_clear_1
    and.w open_states_1,y
    bne .L3
    lda.b states_to_set_2
    ora.b states_to_clear_2
    and.w open_states_2,y
    bne .L3
    lda.w battler_bit,y
    sta.w target_missed
    tsb.w targets_missed
.L3:
    plp
    rts

; @routine C2:447F BattleSumStates
; WHAT IT DOES: Works out what a battler's states will be: those he has and those to set, less those to
; clear.
; HOW: Leaves the two words at $FC and $FE.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C2447F, $C24467)
BattleSumStates:
    lda.b states_held_1
    tsb.b states_to_set_1
    lda.b states_to_clear_1
    trb.b states_to_set_1
    lda.b states_held_2
    tsb.b states_to_set_2
    lda.b states_to_clear_2
    trb.b states_to_set_2
    rts

; @routine C2:4490 BattleStatesOfAttack
; WHAT IT DOES: Works out which states an attack sets and which it clears on a target.
; HOW: Bits 2 and 3 of $11A4 say how it treats its states at $11AA: sets, clears or turns over. Besides,
; magic makes the vanished seen again and fire thaws the frozen, unless the attack sets that state itself.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C24490, $C24478)
BattleStatesOfAttack:
    phx
    sep #$20
    lda.w attack_flags_3
    and.b #$0C
    lsr a
    tax
    rep #$20
    stz.b states_to_set_1
    stz.b states_to_set_2
    stz.b states_to_clear_1
    stz.b states_to_clear_2
    jsr.w (BattleStatesOfAttackTable,x)
    lda.w attack_flags_1
    lsr a
    bcs .L1
    lda.w #$0010
    bit.b states_held_1
    beq .L1
    bit.w attack_states
    bne .L1
    tsb.b states_to_clear_1
.L1:
    lda.w attack_element
    lsr a
    bcc .L2
    lda.w #$0200
    bit.b states_held_2
    beq .L2
    bit.w hand_attack
    bne .L2
    tsb.b states_to_clear_2
.L2:
    plx
    rts

; @routine C2:44D7 BattleAttackSetsStates
; WHAT IT DOES: The attack sets the states it has that the target has not.
; HOW: $FC and $FE from $11AA and $11AC, less $F8 and $FA.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C244D7, $C244BF)
BattleAttackSetsStates:
    lda.w attack_states
    sta.b states_to_set_1
    lda.b states_held_1
    trb.b states_to_set_1
    lda.w hand_attack
    sta.b states_to_set_2
    lda.b states_held_2
    trb.b states_to_set_2
    rts

; @routine C2:44EA BattleAttackClearsStates
; WHAT IT DOES: The attack clears the states it has that the target has too.
; HOW: $F4 and $F6 from what $11AA and $11AC share with $F8 and $FA.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C244EA, $C244D2)
BattleAttackClearsStates:
    lda.w attack_states
    and.b states_held_1
    sta.b states_to_clear_1
    lda.w hand_attack
    and.b states_held_2
    sta.b states_to_clear_2
    rts

; @routine C2:44F9 BattleAttackTurnsStates
; WHAT IT DOES: The attack turns its states over: those the target has are cleared, the others set.
; HOW: Does the two routines before it.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C244F9, $C244E1)
BattleAttackTurnsStates:
    jsr.w BattleAttackSetsStates
    jmp.w BattleAttackClearsStates

; @routine C2:44FF BattleForgetMarkedStates
; WHAT IT DOES: Wipes the states marked to be set or cleared on a battler.
; HOW: Four words, $3DD4, $3DE8, $3DFC and $3E10.
; WAITS: no.
; Entry: y the battler. Exit: 0.
    %at($C244FF, $C244E7)
BattleForgetMarkedStates:
    tdc
    sta.w states_set_marked_1,y
    sta.w states_set_marked_2,y
    sta.w states_clear_marked_1,y
    sta.w states_clear_marked_2,y
    rts

; @routine C2:450D BattleGatherStates
; WHAT IT DOES: Gathers a battler's states and the marked changes, and adds those that follow from his HP.
; HOW: Only states he can have (the masks at $331C and $3330) are set. Near death is set at an eighth of the
; greatest HP or less and cleared above. Stone goes through its routine again every time. One who becomes
; a zombie instead of dying (bit 1 of $3E4D) has the wound changed to that, and loses the state condemned.
; If somebody attacked him (top bit of $32E0) the states to come are kept at $3E60 and $3E74 for the
; scripts that answer attacks.
; WAITS: no.
; Entry: y the battler. Exit: nothing.
    %at($C2450D, $C244F5)
BattleGatherStates:
    lda.w states_clear_marked_1,y
    sta.b states_to_clear_1
    lda.w states_clear_marked_2,y
    sta.b states_to_clear_2
    lda.w states_set_marked_1,y
    and.w open_states_1,y
    sta.b states_to_set_1
    lda.w states_set_marked_2,y
    and.w open_states_2,y
    sta.b states_to_set_2
    lda.w fighter_states_1,y
    sta.b states_held_1
    and.w #$0040
    tsb.b states_to_set_1
    lda.w fighter_states_2,y
    sta.b states_held_2
    lda.w fighter_hp_most,y
    lsr a
    lsr a
    lsr a
    cmp.w fighter_hp,y
    lda.w #$0200
    bit.b states_held_1
    bne .L1
    bcc .L2
    tsb.b states_to_set_1
.L1:
    bcs .L2
    tsb.b states_to_clear_1
.L2:
    lda.b states_held_2+1
    bpl .L3
    lda.w battler_lasting_marks,y
    and.w #$0002
    beq .L3
    ora.b states_to_set_1
    and.w #$FF7F
    sta.b states_to_set_1
    lda.w #$0100
    tsb.b states_to_clear_1
.L3:
    lda.w turn_queue+19,y
    bpl .L4
    lda.b states_to_set_1
    pha
    lda.b states_to_set_2
    pha
    jsr.w BattleSumStates
    lda.b states_to_set_1
    sta.w states_answered_1,y
    lda.b states_to_set_2
    sta.w states_answered_2,y
    pla
    sta.b states_to_set_2
    pla
    sta.b states_to_set_1
.L4:
    rts

; @routine C2:4585 BattleStoreStates
; WHAT IT DOES: Stores a battler's new states.
; HOW: A zombie has none of the states $B205 of the first word beside it.
; WAITS: no.
; Entry: y the battler. Exit: nothing.
    %at($C24585, $C2456D)
BattleStoreStates:
    lda.b states_to_set_1
    bit.w #$0002
    beq .L1
    and.w #$4DFA
.L1:
    sta.w fighter_states_1,y
    lda.b states_to_set_2
    sta.w fighter_states_2,y
    rts

; @routine C2:4598 BattleMeetOpposites
; WHAT IT DOES: Marks states to be cleared, as far as the battler has them or is about to have them.
; HOW: Those among $F8 and $FC go to $F4.
; WAITS: no.
; Entry: the states. Exit: nothing.
    %at($C24598, $C24580)
BattleMeetOpposites:
    pha
    lda.b states_held_1
    ora.b states_to_set_1
    and.b 1,s
    tsb.b states_to_clear_1
    pla
    rts

; @routine C2:45A3 BattleZombieBegins
; WHAT IT DOES: What goes with becoming a zombie: the wound goes away, and the battler counts as changed.
; HOW: Clears the wound, adds the battler to $3A56 as the wounded are, and marks him at $3A4A.
; WAITS: no.
; Entry: y the battler. Exit: nothing.
    %at($C245A3, $C2458B)
BattleZombieBegins:
    lda.w #$0080
    jsr.w BattleMeetOpposites
    jsr.w BattleNoteFallen
    bra BattleMarkChangedMember

; @routine C2:45AE BattleZombieEnds
; WHAT IT DOES: What goes with ceasing to be a zombie.
; HOW: Does C2:469C, which puts an enemy back among the living, and marks the battler at $3A4A.
; WAITS: no.
; Entry: y the battler. Exit: nothing.
    %at($C245AE, $C24596)
BattleZombieEnds:
    jsr.w BattleMonsterStandsAgain
    bra BattleMarkChangedMember

; @routine C2:45B3 BattleMuddleBegins
; WHAT IT DOES: What goes with becoming muddled: the battler is shown facing his own side.
; HOW: Adds his bit to those at $2F53 and marks him at $3A4A.
; WAITS: no.
; Entry: y the battler. Exit: nothing.
    %at($C245B3, $C2459B)
BattleMuddleBegins:
    lda.w battler_bit,y
    tsb.w battlers_turned_round
    bra BattleMarkChangedMember

; @routine C2:45BB BattleMuddleEnds
; WHAT IT DOES: What goes with coming to one's senses: the battler faces the other side again.
; HOW: Takes his bit off $2F53 and marks him at $3A4A.
; WAITS: no.
; Entry: y the battler. Exit: nothing.
    %at($C245BB, $C245A3)
BattleMuddleEnds:
    lda.w battler_bit,y
    trb.w battlers_turned_round

; @routine C2:45C1 BattleMarkChangedMember
; WHAT IT DOES: Marks a member at $3A4A as one whose way of choosing commands has changed.
; HOW: Only the low byte of his bit, so nothing is marked for an enemy.
; WAITS: no.
; Entry: y the battler. Exit: nothing.
    %at($C245C1, $C245A9)
BattleMarkChangedMember:
    phx
    ldx.w battler_bit,y
    txa
    tsb.w members_changed
    plx
    rts

; The jump table of BattleStatesOfAttack.
    %at($C244D1, $C244B9)
BattleStatesOfAttackTable:
    dw lo16(BattleAttackSetsStates)
    dw lo16(BattleAttackClearsStates)
    dw lo16(BattleAttackTurnsStates)

; The jump table of BattleSettleStates.
    %at($C246B0, $C24698)
BattleStatusSetFirstTable:
    dw lo16(BattleStatusNothingMore)
    dw lo16(BattleZombieBegins)
    dw lo16(BattleStatusNothingMore)
    dw lo16(BattleStatusNothingMore)
    dw lo16(BattleStatusVanishSet)
    dw lo16(BattleStatusImpChanged)
    dw lo16(BattleStatusPetrifySet)
    dw lo16(BattleStatusWoundSet)
    dw lo16(BattleStatusCondemnedSet)
    dw lo16(BattleStatusNothingMore)
    dw lo16(BattleStatusNothingMore)
    dw lo16(BattleStatusMuteChanged)
    dw lo16(BattleStatusNothingMore)
    dw lo16(BattleMuddleBegins)
    dw lo16(BattleStatusSeizureSet)
    dw lo16(BattleStatusSleepSet)

; The jump table of BattleSettleStates.
    %at($C246D0, $C246B8)
BattleStatusSetSecondTable:
    dw lo16(BattleStatusNothingMore)
    dw lo16(BattleStatusRegenSet)
    dw lo16(BattleStatusSlowSet)
    dw lo16(BattleStatusHasteSet)
    dw lo16(BattleStatusStopSet)
    dw lo16(BattleStatusNothingMore)
    dw lo16(BattleStatusNothingMore)
    dw lo16(BattleStatusReflectSet)
    dw lo16(BattleStatusNothingMore)
    dw lo16(BattleStatusFrozenSet)
    dw lo16(BattleStatusNothingMore)
    dw lo16(BattleStatusMorphChanged)
    dw lo16(BattleStatusNothingMore)
    dw lo16(BattleStatusNothingMore)
    dw lo16(BattleStatusNothingMore)
    dw lo16(BattleStatusNothingMore)

; The jump table of BattleSettleStates.
    %at($C246F0, $C246D8)
BattleStatusClearFirstTable:
    dw lo16(BattleStatusNothingMore)
    dw lo16(BattleZombieEnds)
    dw lo16(BattleStatusNothingMore)
    dw lo16(BattleStatusNothingMore)
    dw lo16(BattleStatusVanishCleared)
    dw lo16(BattleStatusImpChanged)
    dw lo16(BattleStatusFallenCleared)
    dw lo16(BattleStatusFallenCleared)
    dw lo16(BattleStatusCondemnedCleared)
    dw lo16(BattleStatusNothingMore)
    dw lo16(BattleStatusNothingMore)
    dw lo16(BattleStatusMuteChanged)
    dw lo16(BattleStatusNothingMore)
    dw lo16(BattleMuddleEnds)
    dw lo16(BattleStatusNothingMore)
    dw lo16(BattleStatusSleepCleared)

; The jump table of BattleSettleStates.
    %at($C24710, $C246F8)
BattleStatusClearSecondTable:
    dw lo16(BattleStatusNothingMore)
    dw lo16(BattleStatusNothingMore)
    dw lo16(BattleStatusSpeedChanged)
    dw lo16(BattleStatusSpeedChanged)
    dw lo16(BattleStatusNothingMore)
    dw lo16(BattleStatusNothingMore)
    dw lo16(BattleStatusNothingMore)
    dw lo16(BattleStatusNothingMore)
    dw lo16(BattleStatusEquipmentAnew)
    dw lo16(BattleStatusNothingMore)
    dw lo16(BattleStatusNothingMore)
    dw lo16(BattleStatusMorphChanged)
    dw lo16(BattleStatusNothingMore)
    dw lo16(BattleStatusNothingMore)
    dw lo16(BattleStatusNothingMore)
    dw lo16(BattleStatusNothingMore)
