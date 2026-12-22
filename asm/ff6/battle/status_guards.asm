; Which bad states a fighter can take at all.

; @routine C2:2650 BattleSetDeathAndPoisonGuards
; WHAT IT DOES: Sorts out the guards against sudden death and poison.
; HOW: A clear bit in $331C means the state cannot be laid on the fighter. Guarded against wounds (bit 7)
; he gets the mark against deadly blows (bit 2 of $3AA1) instead, and the bit is set again, so that he can
; still fall. One who takes in or shrugs off poison as an element ($3BCD bit 3) cannot be poisoned.
; WAITS: no.
; Entry: the fighter. Exit: nothing.
    %at($C22650, $C2264B)
BattleSetDeathAndPoisonGuards:
    lda.w fighter_marks_2,x
    and.b #$FB
    xba
    lda.w open_states_1,x
    bmi .L1
    ora.b #$80
    xba
    ora.b #$04
    xba
.L1:
    xba
    sta.w fighter_marks_2,x
    lda.w elements_without_effect,x
    bit.b #$08
    beq .L2
    xba
    and.b #$FB
    xba
.L2:
    xba
    sta.w open_states_1,x
    rts

; @routine C2:2675 BattleSetPairedGuards
; WHAT IT DOES: Closes the states that a fighter has for good, and those that would undo them.
; HOW: States his gear gives ($3C6C, $3C6D) are taken out of the open ones. States that push each other
; out go in pairs: bits 3 and 2 of $3330, and bit 1 of it with bit 6 of $331D; if one of a pair is closed
; so is the other. Bit 7 of $3331 closes with bit 0 of $3C6D, bit 3 of it when the event byte $3EBB
; has bit 2.
; WAITS: no.
; Entry: the fighter. Exit: his byte of $331D in the high half, of $3330 in the low;
; true when his gear gives him the state of bit 0 of $3C6D.
    %at($C22675, $C22670)
BattleSetPairedGuards:
    lda.w open_states_2+1,x
    xba
    lda.w lasting_states+1,x
    lsr a
    bcc .L1
    xba
    and.b #$7F
    xba
.L1:
    lda.w script_variables+11
    bit.b #$04
    beq .L2
    xba
    and.b #$F7
    xba
.L2:
    xba
    sta.w open_states_2+1,x
    lda.w open_states_2,x
    xba
    lda.w open_states_1+1,x
    rep #$20
    sta.b battle_scratch_1
    lda.w lasting_states,x
    and.w #$EE78
    eor.w #$FFFF
    and.b battle_scratch_1
    bit.w #$0200
    beq .L3
    bit.w #$0040
    bne .L4
.L3:
    and.w #$FDBF
.L4:
    sep #$20
    sta.w open_states_1+1,x
    xba
    bit.b #$04
    beq .L5
    bit.b #$08
    bne .L6
.L5:
    and.b #$F3
.L6:
    sta.w open_states_2,x
    rts

; @routine C2:26C9 BattleSetAllPairedGuards
; WHAT IT DOES: Does the paired guards for all ten fighters.
; HOW: From the last to the first.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C226C9, $C226C4)
BattleSetAllPairedGuards:
    ldx.b #$12
.L1:
    jsr.w BattleSetPairedGuards
    dex
    dex
    bpl .L1
    rts
