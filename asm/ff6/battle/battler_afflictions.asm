; What a battler's new statuses do to him and to those he is tied to: death, zombies, Control, charm.

; @routine C2:069B BattleAfflictionsSettle
; WHAT IT DOES: Goes through all ten battlers after an action and settles what their statuses mean:
; who no longer controls whom, whose hit points are gone, who has fallen, who comes back by Life 3.
; HOW: Only battlers in the battle (flag 1 of $3AA0) and not among those still to come ($2F4E). The
; dead and zombies have 0 hit points. The dead, petrified and zombies are entered at $3A3A and lose
; their ties. A dead member who is number $0E sets $3A6E to 6. Those who died in the air, and
; zombies, are not dead after all. The dead with flag 4 of $3EF9 are brought back. Then the ties of
; Control that were marked are cut, and the party's values are copied for the display.
; WAITS: no.
; Entry: nothing. Exit: Y as the copying leaves it.
    %at($C2069B, $C2069B)
BattleAfflictionsSettle:
    ldx.b #$12
.L1:
    lda.w fighter_marks,x
    lsr a
    bcc .L6
    rep #$20
    lda.w battler_bit,x
    bit.w battlers_coming
    sep #$20
    bne .L6
    jsr.w BattleControlMarkBroken
    lda.w fighter_states_1,x
    bit.b #$82
    beq .L2
    stz.w fighter_hp,x
    stz.w fighter_hp+1,x
.L2:
    lda.w fighter_states_1,x
    bit.b #$C2
    beq .L3
    lda.w battler_bit+1,x
    tsb.w monsters_fallen
    jsr.w BattleTiesEnd
.L3:
    lda.w fighter_states_1,x
    bpl .L6
    cpx.b #$08
    bcs .L4
    lda.w battler_character,x
    cmp.b #$0E
    bne .L4
    lda.b #$06
    sta.w battle_end_way
.L4:
    jsr.w BattleDeathInTheAir
    lda.w fighter_states_1,x
    bit.b #$02
    beq .L5
    jsr.w BattleDeathTakeBack
.L5:
    lda.w fighter_states_1,x
    bpl .L6
    lda.w fighter_states_2+1,x
    bit.b #$04
    beq .L6
    jsr.w BattleLifeThreeRaise
.L6:
    dex
    dex
    bpl .L1
    ldx.b #$12
.L7:
    jsr.w BattleControlCutMarked
    dex
    dex
    bpl .L7
    jmp.w BattlePanelVitals

; @routine C2:0710 BattleDeathInTheAir
; WHAT IT DOES: A battler who falls while he is up from a Jump is not dead yet.
; HOW: If either of his bits is in the set at $3F2C, the death is taken back and flag 4 of $3205 goes.
; WAITS: no.
; Entry: X the battler. Exit: nothing.
    %at($C20710, $C20710)
BattleDeathInTheAir:
    rep #$20
    lda.w battler_bit,x
    bit.w battlers_off_ground
    sep #$20
    beq .L1
    jsr.w BattleDeathTakeBack
    lda.w battler_turn_bits,x
    and.b #$FB
    sta.w battler_turn_bits,x
.L1:
    rts

; @routine C2:0728 BattleDeathTakeBack
; WHAT IT DOES: Takes the dead status off a battler before it has had any effect.
; HOW: Bit 7 of $3EE4, and flag $40 of $3204, which asks for what follows a death.
; WAITS: no.
; Entry: X the battler. Exit: nothing.
    %at($C20728, $C20728)
BattleDeathTakeBack:
    lda.w fighter_states_1,x
    and.b #$7F
    sta.w fighter_states_1,x
    lda.w battler_requests,x
    and.b #$BF
    sta.w battler_requests,x
    rts

; @routine C2:0739 BattleControlCutMarked
; WHAT IT DOES: Ends Control between a battler and the one who controls him, or the one he controls,
; where it was marked to end.
; HOW: The two ties are at $32B9 and $32B8; bit 7 on one that is not $FF is the mark. The test is
; made on the difference to $FF, so $7F would count as marked too; no slot has that number.
; WAITS: no.
; Entry: X the battler. Exit: nothing.
    %at($C20739, $C20739)
BattleControlCutMarked:
    lda.w controlled_by,x
    cmp.b #$FF
    beq .L1
    bpl .L1
    and.b #$7F
    tay
    jsr.w BattleControlEnd
.L1:
    lda.w control_whom,x
    cmp.b #$FF
    beq .L2
    bpl .L2
    and.b #$7F
    phx
    txy
    tax
    jsr.w BattleControlEnd
    plx
.L2:
    rts

; @routine C2:075B BattleControlEnd
; WHAT IT DOES: Ends the Control of one battler over another; both start their gauges again.
; HOW: The master loses flag $10 of $3EF9 (and in the US version flag 1 of $3E4D, which that version
; keeps besides), both ties become $FF, and the controlled one leaves the set at $2F54.
; WAITS: no.
; Entry: X the one controlled, Y his master. Exit: nothing.
    %at($C2075B, $C2075B)
BattleControlEnd:
if !JP == 0
    lda.w battler_lasting_marks,y
else
    lda.w fighter_states_2+1,y
endif
if !JP == 0
    and.b #$FE
    sta.w battler_lasting_marks,y
    lda.w fighter_states_2+1,y
endif
    and.b #$EF
    sta.w fighter_states_2+1,y
    lda.b #$FF
    sta.w controlled_by,x
    sta.w control_whom,y
    lda.w battler_bit+1,x
    trb.w battlers_turned_round+1
    phx
    jsr.w BattleGaugeAskRestart
    tyx
    jsr.w BattleGaugeAskRestart
    plx
    rts

; @routine C2:0783 BattleGaugeAskRestart
; WHAT IT DOES: Has a battler's gauge emptied and started again at the next settling.
; HOW: Flag $40 of $3AA1 and of $3204 on, flag $80 of $3AA0 off.
; WAITS: no.
; Entry: X the battler. Exit: nothing.
    %at($C20783, $C2077B)
BattleGaugeAskRestart:
    lda.b #$40
    jsr.w BattleTurnFlagSet
    lda.w battler_requests,x
    ora.b #$40
    sta.w battler_requests,x
    lda.b #$7F

; @routine C2:0792 BattleFlagsKeep
; WHAT IT DOES: Clears flags of a battler's first flag byte, $3AA0.
; HOW: Keeps the ones in the mask. With A 16 bits wide its high byte does the same to the second flag
; byte, $3AA1.
; WAITS: no.
; Entry: A the flags to keep, X the battler. Exit: nothing.
    %at($C20792, $C2078A)
BattleFlagsKeep:
    and.w fighter_marks,x
    sta.w fighter_marks,x
    rts

; @routine C2:0799 BattleLifeThreeRaise
; WHAT IT DOES: Brings back a dead battler who had Life 3.
; HOW: Spends flag 4 of $3EF9, takes him off the monsters still standing at $2F2F, and queues attack
; $30 with command $26 at once.
; WAITS: no.
; Entry: A the byte at $3EF9, X the battler. Exit: nothing.
    %at($C20799, $C20791)
BattleLifeThreeRaise:
    and.b #$FB
    sta.w fighter_states_2+1,x
    lda.w battler_bit+1,x
    trb.w enemies_left
    lda.b #$30
    sta.b act_targets
    lda.b #$26
    jmp.w BattleActNow

; @routine C2:07AD BattleControlMarkBroken
; WHAT IT DOES: Marks a battler's ties of Control to be ended when he can no longer hold or be held.
; HOW: The statuses are dead, petrified, zombie, asleep, confused, berserk ($B0C2 of $3EE4), and
; stopped, dancing, frozen, in a rage ($0311 of $3EF8). Bit 7 of both ties is the mark; one
; that is $FF stays $FF.
; WAITS: no.
; Entry: X the battler. Exit: nothing.
    %at($C207AD, $C207A5)
BattleControlMarkBroken:
    pea.w $B0C2
    pea.w $0311
    txy
    jsr.w BattleStatusNoneOf
    bcs .L1
    asl.w control_whom,x
    sec
    ror.w control_whom,x
    asl.w controlled_by,x
    sec
    ror.w controlled_by,x
.L1:
    rts

; @routine C2:07C8 BattleTiesEnd
; WHAT IT DOES: Ends whatever ties a battler has to others, and his Quick, when he falls or leaves.
; HOW: If he is the one at $33F9, whom the monster at $33F8 has gone into, that monster comes out:
; command $24 twice, with 4 at $B8 and battler 0, then with 2 and battler 8, and both places become
; $FF. Then two kinds of ties are cut in both directions: $336C and $336D (who takes blows for
; whom, by a love token) and $3394 and $3395 (whom he charmed, who charmed him). If he is the one
; with Quick, $3404 and $3402 become $FF.
; WAITS: no.
; Entry: X the battler, A and Y carried through. Exit: A's high byte, and Y the last battler named
; to a cut.
    %at($C207C8, $C207C0)
BattleTiesEnd:
    cpx.w member_entered
    bne .L1
    phx
    ldx.w monster_gone_inside
    lda.w battler_bit+1,x
    sta.b act_targets+1
    lda.b #$04
    sta.b act_targets
    ldx.b #$00
    lda.b #$24
    jsr.w BattleActNow
    lda.b #$02
    sta.b act_targets
    ldx.b #$08
    lda.b #$24
    jsr.w BattleActNow
    lda.b #$FF
    sta.w monster_gone_inside
    sta.w member_entered
    plx
.L1:
    lda.w protected_by,x
    bmi .L2
    tay
    jsr.w BattleTokenTieCut
.L2:
    lda.w protected_one,x
    bmi .L3
    phx
    txy
    tax
    jsr.w BattleTokenTieCut
    plx
.L3:
    lda.w charmed_one,x
    bmi .L4
    tay
    jsr.w BattleCharmTieCut
.L4:
    lda.w charmed_by,x
    bmi .L5
    phx
    txy
    tax
    jsr.w BattleCharmTieCut
    plx
.L5:
    cpx.w quick_battler
    bne .L6
    lda.b #$FF
    sta.w quick_battler
    sta.w quick_turns
.L6:
    rts

; @routine C2:082D BattleTokenTieCut
; WHAT IT DOES: Cuts one tie between a battler and the one who takes blows for him.
; HOW: $FF for both.
; WAITS: no.
; Entry: X the one guarded, Y the guard. Exit: nothing.
    %at($C2082D, $C20825)
BattleTokenTieCut:
    lda.b #$FF
    sta.w protected_by,x
    sta.w protected_one,y
    rts

; @routine C2:0836 BattleCharmTieCut
; WHAT IT DOES: Cuts one tie of charm.
; HOW: $FF for both.
; WAITS: no.
; Entry: X the one who charmed, Y the one charmed. Exit: nothing.
    %at($C20836, $C2082E)
BattleCharmTieCut:
    lda.b #$FF
    sta.w charmed_one,x
    sta.w charmed_by,y
    rts
