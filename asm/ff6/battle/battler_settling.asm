; After each action: every battler's asked-for changes to his gauge, speed, queue and menu are made.

; @routine C2:083F BattleSettleAll
; WHAT IT DOES: Goes through all ten battlers and makes the changes that were asked for on each. Then,
; asked for or not, it settles whether a member may open his menu, whether the gauge may run, and
; whether the relics cast something now that he is near death.
; HOW: From the last battler to the first; those not in the battle (flag 1 of $3AA0) are passed over.
; Bit 7 of $32E0 is dropped. The dead and those with flag $40 of $3AA1 have their gauge emptied. The
; requests come next. One whom flags $50 of $3AA0 hold up is no longer defending. Of A only the high
; byte goes from step to step.
; WAITS: as the display's requests do.
; Entry: Y only carried through. Exit: Y.
    %at($C2083F, $C20837)
BattleSettleAll:
    ldx.b #$12
.L1:
    lda.w fighter_marks,x
    lsr a
    bcc .L14
    asl.w last_hit_by,x
    lsr.w last_hit_by,x
    lda.w fighter_states_1,x
    bmi .L2
    lda.w fighter_marks_2,x
    bit.b #$40
    beq .L3
.L2:
    jsr.w BattleGaugeEmpty
.L3:
    lda.w battler_requests,x
    beq .L12
    lsr a
    bcc .L4
    jsr.w BattleJumpUp
.L4:
    asl.w battler_requests,x
    bcc .L5
    jsr.w BattleSpellListDim
.L5:
    asl.w battler_requests,x
    bcc .L6
    jsr.w BattleQueueEmpty
    lda.b #$80
    jsr.w BattleTurnFlagSet
.L6:
    asl.w battler_requests,x
    bcc .L7
    jsr.w BattleCondemnedCountSet
.L7:
    asl.w battler_requests,x
    bcc .L8
    jsr.w BattleCondemnedCountClear
.L8:
    asl.w battler_requests,x
    bcc .L9
    cpx.b #$08
    bcs .L9
    jsr.w BattleMenuCommandsJudge
.L9:
    asl.w battler_requests,x
    bcc .L10
    jsr.w BattleGaugeSpeedSet
.L10:
    asl.w battler_requests,x
    bcc .L11
    jsr.w BattleMorphChange
.L11:
    asl.w battler_requests,x
.L12:
    jsr.w BattleSettleMenuReady
    jsr.w BattleSettleGaugeRuns
    lda.w fighter_marks,x
    bit.b #$50
    beq .L13
    jsr.w BattleDefendEnd
.L13:
    jsr.w BattleNearDeathRelics
.L14:
    dex
    dex
    bmi BattleSettleDone
    jmp.w .L1

; @routine C2:08C5 BattleSettleDone
; WHAT IT DOES: Nothing: the return that three routines share.
; HOW: A bare return.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C208C5, $C208BD)
BattleSettleDone:
    rts

; @routine C2:08C6 BattleSettleGaugeRuns
; WHAT IT DOES: Says whether a battler's gauge may run and whether he may act; one who was only held up
; goes back on the list he was waiting in.
; HOW: Flags $50 of $3AA0 go on. $10 comes off if nobody else has Quick and he is not dead, petrified
; or stopped; $40 as well if he is not controlled, asleep, frozen or seized. If flag $80 of $3AA1
; says he was passed over and his queue is not empty, flag 1 there chooses between the list of
; turns and the list of full gauges.
; WAITS: no.
; Entry: X the battler. Exit: nothing.
    %at($C208C6, $C208BE)
BattleSettleGaugeRuns:
    lda.b #$50
    jsr.w BattleClockSetFlags
    lda.w quick_battler
    bmi .L1
    cpx.w quick_battler
    bne BattleSettleDone
.L1:
    lda.w fighter_states_1,x
    bit.b #$C0
    bne BattleSettleDone
    lda.w fighter_states_2,x
    bit.b #$10
    bne BattleSettleDone
    lda.b #$EF
    jsr.w BattleFlagsKeep
    lda.w controlled_by,x
    bpl BattleSettleDone
    lda.w fighter_states_1+1,x
    bmi BattleSettleDone
    lda.w fighter_states_2+1,x
    bit.b #$02
    bne BattleSettleDone
    lda.w seized_by,x
    bpl BattleSettleDone
    lda.b #$BF
    jsr.w BattleFlagsKeep
    lda.w fighter_marks_2,x
    bpl BattleSettleDone
    and.b #$7F
    sta.w fighter_marks_2,x
    lda.w turn_queue,x
    inc a
    beq BattleSettleDone
    lda.w fighter_marks_2,x
    lsr a
    bcc .L2
    jmp.w BattleQueueTurn
.L2:
    jmp.w BattleQueueGetReady

; @routine C2:091F BattleSettleMenuReady
; WHAT IT DOES: Opens or shuts a party member's command menu, as his state allows.
; HOW: Not for monsters, for member number $0D, for a member with a script, or in the arena. Flag 2 of
; $3AA0 goes on, and $88 more for the one with Quick. The menu is shut if he is leaving ($2F4C),
; seized, charmed, or dead, petrified, a zombie, asleep, confused, berserk, dancing, in a rage or
; hidden. If he can choose, his gauge is full (flag $80) and nothing is queued, flag 8 is set and the
; menu asked for.
; WAITS: as the display's request does.
; Entry: X the battler, Y carried through. Exit: Y: the battler once his statuses were checked,
; else the caller's.
    %at($C2091F, $C20917)
BattleSettleMenuReady:
    cpx.b #$08
    bcs BattleSettleDone
    lda.w battler_character,x
    cmp.b #$0D
    beq BattleSettleDone
    lda.w script_start+1,x
    bpl BattleSettleDone
    lda.w colosseum_match
    bne BattleSettleDone
    lda.b #$02
    sta.b battle_scratch_1
    cpx.w quick_battler
    bne .L1
    lda.b #$88
    tsb.b battle_scratch_1
.L1:
    lda.b battle_scratch_1
    jsr.w BattleClockSetFlags
    lda.w battler_bit,x
    bit.w battlers_going
    bne BattleMenuShut
    lda.w seized_by,x
    and.w charmed_by,x
    bpl BattleMenuShut
    pea.w $B0C2
    pea.w $2101
    txy
    jsr.w BattleStatusNoneOf
    bcc BattleMenuShut
    lda.w fighter_marks,x
    bpl BattleMenuDone
    lda.w turn_queue,x
    bpl BattleMenuDone
    lda.w fighter_marks,x
    ora.b #$08
    sta.w fighter_marks,x
    jmp.w BattleClockOpenWindow

; @routine C2:0977 BattleGaugeEmpty
; WHAT IT DOES: Empties a battler's gauge and shuts his menu.
; HOW: Clears flags $2C of $3AA0 and $40 of $3AA1, both bytes at once, puts the gauge's high byte to 1,
; and goes on.
; WAITS: as the display's request does.
; Entry: X the battler. Exit: nothing.
    %at($C20977, $C2096F)
BattleGaugeEmpty:
    rep #$20
    lda.w #$BFD3
    jsr.w BattleFlagsKeep
    sep #$20
    lda.b #$01
    sta.w fighter_gauge,x

; @routine C2:0986 BattleMenuShut
; WHAT IT DOES: Shuts a battler's command menu.
; HOW: Clears flags 6 of $3AA0. If he is not hidden, not leaving, and his gauge was full (flag $80),
; that flag goes too and he waits in the list of full gauges again. For a member the display is told
; his number at $10 with request 3.
; WAITS: as the display's request does.
; Entry: X the battler. Exit: nothing.
    %at($C20986, $C2097E)
BattleMenuShut:
    lda.b #$F9
    xba
    lda.w fighter_states_2+1,x
    bit.b #$20
    bne .L1
    lda.w battler_bit,x
    bit.w battlers_going
    bne .L1
    lda.w fighter_marks,x
    bpl .L1
    lda.b #$79
    xba
    jsr.w BattleQueueGetReady
.L1:
    xba
    jsr.w BattleFlagsKeep
    cpx.b #$08
    bcs BattleMenuDone
    txa
    lsr a
    sta.b display_call_member
    lda.b #$03
    jmp.w BattleDisplayCall

; @routine C2:09B4 BattleCondemnedCountSet
; WHAT IT DOES: Sets the count a condemned battler has left.
; HOW: 81 less the attacker's level and less a random number below that level, but at least 20.
; WAITS: no.
; Entry: X the battler. Exit: nothing.
    %at($C209B4, $C209AC)
BattleCondemnedCountSet:
    lda.w attack_level
    jsr.w BattleRandomBelow
    clc
    adc.w attack_level
    sta.b battle_scratch_1
    sec
    lda.b #$3C
    sbc.b battle_scratch_1
    bcs .L1
    tdc
.L1:
    adc.b #$14
    sta.w doom_timer,x

; @routine C2:09CD BattleMenuDone
; WHAT IT DOES: Nothing: the return that three routines share.
; HOW: A bare return.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C209CD, $C209C5)
BattleMenuDone:
    rts

; @routine C2:09CE BattleCondemnedCountClear
; WHAT IT DOES: Ends a battler's count.
; HOW: 0 at $3B05.
; WAITS: no.
; Entry: X the battler. Exit: nothing.
    %at($C209CE, $C209C6)
BattleCondemnedCountClear:
    stz.w doom_timer,x
    rts

; @routine C2:09D2 BattleGaugeSpeedSet
; WHAT IT DOES: Reckons how fast a battler's gauge fills, from his speed, Haste or Slow, and for
; monsters the battle speed the player chose.
; HOW: 32 for Slow, 84 for Haste, 64 for neither; that is kept at $3ADD for the other timers. One and a
; half times that, times speed + 20, over 16. For a monster speed + 20 is first multiplied by
; $3A90 and its high byte taken.
; WAITS: no.
; Entry: X the battler. Exit: Y the 32, 64 or 84.
    %at($C209D2, $C209CA)
BattleGaugeSpeedSet:
    php
    ldy.b #$20
    lda.w fighter_states_2,x
    bit.b #$04
    bne .L1
    ldy.b #$40
    bit.b #$08
    beq .L1
    ldy.b #$54
.L1:
    tya
    sta.w battler_clock_speed,x
    tya
    pha
    clc
    lsr a
    adc.b 1,s
    sta.b 1,s
    lda.w fighter_speed,x
    adc.b #$14
    xba
    cpx.b #$08
    bcc .L2
    lda.w monster_gauge_speed
    jsr.w BattleMultiplyBytes
.L2:
    pla
    jsr.w BattleMultiplyBytes
    rep #$20
    lsr a
    lsr a
    lsr a
    lsr a
    sta.w gauge_step,x
    plp
    rts

; @routine C2:0A0F BattleQueueEmpty
; WHAT IT DOES: Throws away everything a battler has queued and takes him off the list of full gauges.
; HOW: Unlinks entries until the queue's head is $FF, and strikes his number out of $3720 between its
; two ends (the place where it ends is looked at at least once). A gauge whose high byte is 0
; becomes $FF and flags $2C of $3AA0 go. For a member command $2C is queued.
; WAITS: no.
; Entry: X the battler. Exit: Y the list's end.
    %at($C20A0F, $C20A07)
BattleQueueEmpty:
    jsr.w BattleQueueDropFirst
    lda.w turn_queue,x
    bpl BattleQueueEmpty
    ldy.w ready_list_first
.L1:
    txa
    cmp.w ready_list,y
    bne .L2
    lda.b #$FF
    sta.w ready_list,y
.L2:
    iny
    cpy.w ready_list_end
    bcc .L1
    lda.w fighter_gauge,x
    bne .L3
    dec.w fighter_gauge,x
    lda.b #$D3
    jsr.w BattleFlagsKeep
.L3:
    cpx.b #$08
    bcs BattleFlagsDone
    lda.b #$2C
    jmp.w BattleActNow

; @routine C2:0A41 BattleDefendEnd
; WHAT IT DOES: Takes flag 2 of $3AA1, defending, off a battler.
; HOW: Through the routine below.
; WAITS: no.
; Entry: X the battler. Exit: nothing.
    %at($C20A41, $C20A39)
BattleDefendEnd:
    lda.b #$FD

; @routine C2:0A43 BattleStateFlagsKeep
; WHAT IT DOES: Clears flags of a battler's second flag byte, $3AA1.
; HOW: Keeps the ones in the mask.
; WAITS: no.
; Entry: A the flags to keep, X the battler. Exit: nothing.
    %at($C20A43, $C20A3B)
BattleStateFlagsKeep:
    and.w fighter_marks_2,x
    sta.w fighter_marks_2,x

; @routine C2:0A49 BattleFlagsDone
; WHAT IT DOES: Nothing: the return that two routines share.
; HOW: A bare return.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C20A49, $C20A41)
BattleFlagsDone:
    rts

; @routine C2:0A4A BattleNearDeathRelics
; WHAT IT DOES: When a battler comes near death, casts what his relics promise: Safe, Shell,
; Reflect.
; HOW: Not with flag $10 of $3AA0. Once only: flag 2 of $3205 is spent when the near death status
; (flag 2 of $3EE5) is seen. The low three bits of $3C59 are the relics, for spells $25, $1C and
; $24, each queued at once as command $26.
; WAITS: no.
; Entry: X the battler. Exit: nothing.
    %at($C20A4A, $C20A42)
BattleNearDeathRelics:
    lda.w fighter_marks,x
    bit.b #$10
    bne .L3
    lda.b #$02
    bit.w fighter_states_1+1,x
    beq .L3
    bit.w battler_turn_bits,x
    beq .L3
    eor.w battler_turn_bits,x
    sta.w battler_turn_bits,x
    lda.w near_death_relics,x
    lsr a
    bcc .L1
    pha
    lda.b #$25
    sta.b act_targets
    lda.b #$26
    jsr.w BattleActNow
    pla
.L1:
    lsr a
    bcc .L2
    pha
    lda.b #$1C
    sta.b act_targets
    lda.b #$26
    jsr.w BattleActNow
    pla
.L2:
    lsr a
    bcc .L3
    pha
    lda.b #$24
    sta.b act_targets
    lda.b #$26
    jsr.w BattleActNow
    pla
.L3:
    rts

; @routine C2:0A91 BattlePartyQueuesEmpty
; WHAT IT DOES: Throws away what the party members who still stand have queued.
; HOW: Those whose bit is set at $3A74 and who are not up from a Jump ($3F2C).
; WAITS: no.
; Entry: Y carried through. Exit: Y.
    %at($C20A91, $C20A89)
BattlePartyQueuesEmpty:
    ldx.b #$06
.L1:
    lda.w battler_bit,x
    bit.w members_able
    beq .L2
    bit.w battlers_off_ground
    bne .L2
    jsr.w BattleQueueEmpty
.L2:
    dex
    dex
    bpl .L1
    rts
