; What a monster's script keeps and changes: its variables, their bits, and the various small acts.

; @routine C2:1DFA BattleVariableChange
; WHAT IT DOES: Sets, raises or lowers one of the script's variables (act $2E).
; HOW: The top two bits of the value in B8 tell how: 00 and 01 set it, 10 adds to it, 11
; takes away from it. They are taken off as they are looked at.
; WAITS: no.
; Entry: monster. Exit: the variable's number.
    %at($C21DFA, $C21DF5)
BattleVariableChange:
    ldx.b act_shown_number
    jsr.w BattleVariableRead
    lda.b #$80
    trb.b act_targets
    bne .L1
    lsr a
    trb.b act_targets
    stz.b battle_scratch_1
.L1:
    lda.b act_targets
    bit.b #$40
    beq .L2
    eor.b #$BF
    inc a
.L2:
    adc.b battle_scratch_1
    sta.b battle_scratch_1
    jmp.w BattleVariableWrite

; @routine C2:1E1A BattleVariableBitChange
; WHAT IT DOES: Turns over, sets or clears one bit of a script variable (act $2F).
; HOW: B6 tells which: 0 turns the bit over, 1 sets it, anything more clears it; it is
; counted down on the way. B8 is the variable, B9 the bit's number.
; WAITS: no.
; Entry: monster. Exit: the variable's number.
    %at($C21E1A, $C21E15)
BattleVariableBitChange:
    ldx.b act_targets+1
    jsr.w BattleBitOfNumber
    ldx.b act_targets
    jsr.w BattleVariableRead
    dec.b act_shown_number
    bpl .L1
    eor.b battle_scratch_1
    bra BattleVariableWrite
.L1:
    dec.b act_shown_number
    bpl .L2
    ora.b battle_scratch_1
    bra BattleVariableWrite
.L2:
    eor.b #$FF
    and.b battle_scratch_1

; @routine C2:1E38 BattleVariableWrite
; WHAT IT DOES: Writes a script variable.
; HOW: Below $24 it is one that all monsters share, at 3EB0; from there on the monster's own, at 3DAC.
; WAITS: no.
; Entry: value; variable, its number; monster. Exit: nothing.
    %at($C21E38, $C21E33)
BattleVariableWrite:
    cpx.b #$24
    bcs .L1
    sta.w script_variables,x
    bra .L2
.L1:
    sta.w script_own_variable,y
.L2:
    rts

; @routine C2:1E45 BattleVariableRead
; WHAT IT DOES: Reads a script variable into EE.
; HOW: The same places as for writing.
; WAITS: no.
; Entry: variable, its number; monster. Exit: false.
    %at($C21E45, $C21E40)
BattleVariableRead:
    pha
    cpx.b #$24
    bcs .L1
    lda.w script_variables,x
    bra .L2
.L1:
    lda.w script_own_variable,y
.L2:
    sta.b battle_scratch_1
    pla
    clc
    rts

; @routine C2:1E57 BattleBitOfNumber
; WHAT IT DOES: Makes the value that has one bit set, bit 0 for number 0.
; HOW: Turns a carry through an 8-bit value, number + 1 times. Nine turns bring it all the
; way round, so 8 gives 0 and 9 gives bit 0 again.
; WAITS: no.
; Entry: number of the bit. Exit: the value.
    %at($C21E57, $C21E52)
BattleBitOfNumber:
    tdc
    sec
.L1:
    rol a
    dex
    bpl .L1
    rts

; @routine C2:1E5E BattleActVarious
; WHAT IT DOES: Does one of the various small acts of a script (act $30).
; HOW: B6 picks it from the table at C2:1F09; B8 goes with it.
; WAITS: no.
; Entry: a, its high byte handed on; monster. Exit: x and y as the act leaves them.
    %at($C21E5E, $C21E59)
BattleActVarious:
    lda.b act_shown_number
    asl a
    tax
    lda.b act_targets
    jmp.w (BattleActVariousTable,x)

; @routine C2:1E67 BattleActResetTimer
; WHAT IT DOES: Starts the monster's own timer again.
; HOW: The 16-bit count at 3DC0 becomes 0.
; WAITS: no.
; Entry: monster. Exit: nothing.
    %at($C21E67, $C21E62)
BattleActResetTimer:
    tdc
    sta.w battler_time,y
    sta.w battler_time+1,y
    rts

; @routine C2:1E6F BattleActEndKindTen
; WHAT IT DOES: Notes $0A at 3A6E.
; HOW: 3A6E picks from the table at C2:48F5 what is done when the battle ends.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C21E6F, $C21E6A)
BattleActEndKindTen:
    lda.b #$0A
    bra BattleNoteEnd

; @routine C2:1E73 BattleActEndKindEight
; WHAT IT DOES: Notes 8 at 3A6E.
; HOW: The same place as the one before.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C21E73, $C21E6E)
BattleActEndKindEight:
    lda.b #$08

; @routine C2:1E75 BattleNoteEnd
; WHAT IT DOES: Writes 3A6E.
; HOW: One store.
; WAITS: no.
; Entry: kind. Exit: nothing.
    %at($C21E75, $C21E70)
BattleNoteEnd:
    sta.w battle_end_way
    rts

; @routine C2:1E79 BattleActProtect
; WHAT IT DOES: Makes battlers safe from damage.
; HOW: Those named are marked in 3A3C, for which damage counts as nothing.
; WAITS: no.
; Entry: whom, as the scripts name targets; monster. Exit: nothing.
    %at($C21E79, $C21E74)
BattleActProtect:
    php
    sec
    jsr.w BattleScriptTargets
    rep #$20
    lda.b act_targets
    tsb.w safe_from_damage
    plp
    rts

; @routine C2:1E87 BattleActProtectNoMore
; WHAT IT DOES: Lets battlers be hurt again.
; HOW: Takes those named out of 3A3C.
; WAITS: no.
; Entry: whom, as the scripts name targets; monster. Exit: nothing.
    %at($C21E87, $C21E82)
BattleActProtectNoMore:
    php
    sec
    jsr.w BattleScriptTargets
    rep #$20
    lda.b act_targets
    trb.w safe_from_damage
    plp
    rts

; @routine C2:1E95 BattleActLetAimAt
; WHAT IT DOES: Lets the monsters named be seen and aimed at.
; HOW: The monsters' half of the targets is added to 2F46, which every choice of targets is held against.
; WAITS: no.
; Entry: whom, as the scripts name targets; monster. Exit: nothing.
    %at($C21E95, $C21E90)
BattleActLetAimAt:
    sec
    jsr.w BattleScriptTargets
    lda.b act_targets+1
    tsb.w monsters_in_reach
    rts

; @routine C2:1E9F BattleActNoLongerAimAt
; WHAT IT DOES: Keeps the monsters named from being seen and aimed at.
; HOW: The monsters' half of the targets is taken out of 2F46.
; WAITS: no.
; Entry: whom, as the scripts name targets; monster. Exit: nothing.
    %at($C21E9F, $C21E9A)
BattleActNoLongerAimAt:
    sec
    jsr.w BattleScriptTargets
    lda.b act_targets+1
    trb.w monsters_in_reach
    rts

; @routine C2:1EA9 BattleActJoinParty
; WHAT IT DOES: Makes the one who acts a member of the player's party for good.
; HOW: Sets bit 3 of 1EDF. The character's entry at 1850 gets bit 6 (there to be used), the
; party's number from 1A6D and his place in it; only the row and what is above it stay.
; WAITS: no.
; Entry: member, his slot. Exit: the character's number in 1850.
    %at($C21EA9, $C21EA4)
BattleActJoinParty:
    lda.b #$08
    tsb.w battler_joined_marks
    lda.w place_record,y
    tax
    lda.w character_flags,x
    ora.b #$40
    and.b #$E0
    ora.w party_number
    sta.b battle_scratch_1
    tya
    asl a
    asl a
    ora.b battle_scratch_1
    sta.w character_flags,x
    rts

; @routine C2:1EC7 BattleActResetBattleTimer
; WHAT IT DOES: Starts the battle's own timer again.
; HOW: The 16-bit count at 3A44 becomes 0.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C21EC7, $C21EC2)
BattleActResetBattleTimer:
    stz.w battle_time
    stz.w battle_time+1
    rts

; @routine C2:1ECE BattleActFastGauge
; WHAT IT DOES: Makes the monster's time gauge fill at once, if those named are there.
; HOW: The high byte of its speed at 3AC8 becomes $FF.
; WAITS: no.
; Entry: whom, as the scripts name targets; monster. Exit: nothing.
    %at($C21ECE, $C21EC9)
BattleActFastGauge:
    sec
    jsr.w BattleScriptTargets
    bcc .L1
    lda.b #$FF
    sta.w gauge_step+1,y
.L1:
    rts

; @routine C2:1EDA BattleActLoseState
; WHAT IT DOES: Takes a state off the monster itself.
; HOW: Sets out the state named in B8, with bit 2 of 11A4 for taking away.
; WAITS: no.
; Entry: a; monster. Exit: x the monster, y as the act leaves it.
    %at($C21EDA, $C21ED5)
BattleActLoseState:
    jsr.w BattleActSetOutState
    lda.b #$04
    tsb.w attack_flags_3
    jmp.w BattleStrikeSelf

; @routine C2:1EE5 BattleActGainState
; WHAT IT DOES: Gives the monster itself a state.
; HOW: Sets out the state named in B8.
; WAITS: no.
; Entry: a; monster. Exit: x the monster, y as the act leaves it.
    %at($C21EE5, $C21EE0)
BattleActGainState:
    jsr.w BattleActSetOutState
    jmp.w BattleStrikeSelf

; @routine C2:1EEB BattleActSetOutState
; WHAT IT DOES: Sets out an act that changes one state.
; HOW: The plain settings of a command, then the bit for the state numbered in B8 among
; the four bytes at 11AA. The act passes as command $12.
; WAITS: no.
; Entry: a; monster. Exit: the monster.
    %at($C21EEB, $C21EE6)
BattleActSetOutState:
    jsr.w BattleLoadBareCommand
    clc
    lda.b act_targets
    jsr.w BattleBitInTable
    ora.w attack_states,x
    sta.w attack_states,x
    tyx
    lda.b #$12
    sta.b act_shown_kind
    rts

; @routine C2:1F00 BattleActHide
; WHAT IT DOES: Takes the monster off the field.
; HOW: Sets bit 5 of 3EF9.
; WAITS: no.
; Entry: monster. Exit: nothing.
    %at($C21F00, $C21EFB)
BattleActHide:
    lda.w fighter_states_2+1,y
    ora.b #$20
    sta.w fighter_states_2+1,y

; @routine C2:1F08 BattleActNothing
; WHAT IT DOES: Nothing.
; HOW: Returns.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C21F08, $C21F03)
BattleActNothing:
    rts

; The jump table of BattleActVarious.
    %at($C21F09, $C21F04)
BattleActVariousTable:
    dw lo16(BattleActResetTimer)
    dw lo16(BattleActProtect)
    dw lo16(BattleActEndKindEight)
    dw lo16(BattleActJoinParty)
    dw lo16(BattleActResetBattleTimer)
    dw lo16(BattleActProtectNoMore)
    dw lo16(BattleActLetAimAt)
    dw lo16(BattleActNoLongerAimAt)
    dw lo16(BattleActFastGauge)
    dw lo16(BattleActEndKindTen)
    dw lo16(BattleActNothing)
    dw lo16(BattleActGainState)
    dw lo16(BattleActLoseState)
    dw lo16(BattleActHide)
