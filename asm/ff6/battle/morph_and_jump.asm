; Morph, its supply and its end, and the battler who jumps up out of reach.

; @routine C2:0AA8 BattleMorphChange
; WHAT IT DOES: Follows a Morph, or its end: the menu's Morph becomes Revert or the other way
; round, and the time that Morph lasts begins or ends.
; HOW: Flag 8 of $3EF9 says which. An empty gauge, unless flag 1 of $B1 is set, first sets flags
; $88 of $3AA0. At the end the supply is paid, nobody is marked as morphed and the commands are
; looked over again. At the beginning, if nobody else is morphed and flag 4 of $3EBB is clear, the
; time at $3F30 starts at $FFFF and goes down each step by $FFFF / supply / 8 + 1, at most $800;
; with flag 2 of $3EBB by half as much.
; WAITS: no.
; Entry: X the battler. Exit: Y: 0, or as looking over the commands leaves it.
    %at($C20AA8, $C20AA0)
BattleMorphChange:
    lda.b battle_marks
    lsr a
    bcs .L1
    lda.w fighter_gauge,x
    bne .L1
    lda.b #$88
    jsr.w BattleClockSetFlags
.L1:
    phx
    lda.w fighter_states_2+1,x
    eor.b #$08
    lsr a
    lsr a
    lsr a
    lsr a
    php
    tdc
    adc.b #$03
    sta.b battle_scratch_1
    txa
    xba
    lda.b #$06
    jsr.w BattleMultiplyBytes
    tax
    ldy.b #$04
.L2:
    lda.w member_commands,x
    cmp.b battle_scratch_1
    bne .L3
    eor.b #$07
    sta.w member_commands,x
.L3:
    inx
    inx
    inx
    dey
    bne .L2
    plp
    plx
    bcc .L5
    php
    jsr.w BattleMorphSupplyPay
    lda.b #$FF
    sta.w morphed_battler
    stz.w member_morph_left,x
    cpx.b #$08
    bcs .L4
    jsr.w BattleMenuCommandsJudge
.L4:
    rep #$20
    stz.w battle_morph_time
    plp
    rts
.L5:
    phx
    php
    lda.w morphed_battler
    bpl .L8
    lda.w script_variables+11
    lsr a
    lsr a
    ror a
    bcs .L8
    asl a
    stx.w morphed_battler
    tdc
    rep #$20
    dec a
    sta.w battle_morph_time
    ldx.w morph_time
    jsr.w BattleDivide
    bcc .L6
    lsr a
.L6:
    lsr a
    lsr a
    lsr a
    cmp.w #$0800
    bcc .L7
    lda.w #$07FF
.L7:
    inc a
    sta.w morph_time_step
.L8:
    plp
    plx
    rts

; @routine C2:0B36 BattleMorphSupplyPay
; WHAT IT DOES: Takes the supply of Morph that was used up out of the store.
; HOW: The store becomes its product with what is left of the time (its high byte), over 256. Nothing
; when nobody is morphed.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C20B36, $C20B2E)
BattleMorphSupplyPay:
    lda.w morphed_battler
    bmi .L1
    lda.w morph_time
    xba
    lda.w battle_morph_time+1
    jsr.w BattleMultiplyBytes
    xba
    sta.w morph_time
.L1:
    rts

; @routine C2:0B4A BattleJumpUp
; WHAT IT DOES: A battler jumps: he is out of reach, and comes down after a wait.
; HOW: Both his bits go into the set at $3F2C. In $3AA0 flag 8 goes on and $64 off. His number is
; struck out of the list of turns at $3820 (the place where it ends is looked at at least once),
; flag $80 of $3205 goes, and the wait is $E0.
; WAITS: no.
; Entry: X the battler. Exit: Y the list's end.
    %at($C20B4A, $C20B42)
BattleJumpUp:
    rep #$20
    lda.w battler_bit,x
    tsb.w battlers_off_ground
    sep #$20
    lda.w fighter_marks,x
    and.b #$9B
    ora.b #$08
    sta.w fighter_marks,x
    ldy.w turn_list_first
.L1:
    txa
    cmp.w turn_list,y
    bne .L2
    lda.b #$FF
    sta.w turn_list,y
.L2:
    iny
    cpy.w turn_list_end
    bcc .L1
    lda.w battler_turn_bits,x
    and.b #$7F
    sta.w battler_turn_bits,x
    stz.w turn_wait,x
    lda.b #$E0
    sta.w act_wait,x
    rts
