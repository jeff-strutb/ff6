; Two of the ways an attack can miss, and which guard was in its way.

; @routine C2:239C BattleRollStaminaGuard
; WHAT IT DOES: Rolls whether an attack that stamina can ward off misses: a deadly blow or the like.
; HOW: The hit rate $11A8 is cut by the target's magic guard ($3B55, 255 for none) and set against a
; random number under 100. An attack that gets past that still has the target's stamina to beat.
; WAITS: no.
; Entry: the target. Exit: true when it misses.
    %at($C2239C, $C22397)
BattleRollStaminaGuard:
    lda.w magic_let_through,y
    xba
    lda.w attack_hit_rate
    jsr.w BattleMultiplyBytes
    xba
    sta.b battle_scratch_1
    lda.b #$64
    jsr.w BattleRandomBelow
    cmp.b battle_scratch_1
    bcs BattleRollStaminaEnd

; @routine C2:23B2 BattleRollStamina
; WHAT IT DOES: Rolls whether the target's stamina saves him.
; HOW: A random number from 0 to 127; stamina that is as high or higher wins.
; WAITS: no.
; Entry: the target. Exit: true when he is saved.
    %at($C223B2, $C223AD)
BattleRollStamina:
    jsr.w BattleRandomByte
    and.b #$7F
    sta.b battle_scratch_1
    lda.w fighter_stamina,y
    cmp.b battle_scratch_1

; @routine C2:23BE BattleRollStaminaEnd
; WHAT IT DOES: Nothing: the common end of the two rolls before it.
; HOW: A return.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C223BE, $C223B9)
BattleRollStaminaEnd:
    rts

; @routine C2:23BF BattlePickGuard
; WHAT IT DOES: Picks which piece of gear, or which knack, is shown warding off the blow.
; HOW: The target's bits for the kind of attack ($3CE4 physical, $3CE5 the rest) with the reasons found
; already in $FE; one of the bits set is drawn. Bits 6 and 5 stand for the two pieces that may answer
; the blow, so the place looked at is kept in $3A83 or $3A82. The number of the bit and one goes to the
; display's table at $AA, one byte per target.
; WAITS: no.
; Entry: the target. Exit: the number of the bit and one, or 0 when there was nothing to show.
    %at($C223BF, $C223BA)
BattlePickGuard:
    phy
    lda.w attack_flags_1
    lsr a
    bcs .L1
    iny
.L1:
    tdc
    lda.w block_kinds,y
    ora.b states_to_set_2
    beq .L4
    jsr.w BattlePickOneBit
    bit.b #$40
    beq .L2
    sty.w dog_shields
.L2:
    bit.b #$20
    beq .L3
    sty.w golem_shields
.L3:
    jsr.w BattleHighestBit
    tya
    lsr a
    tay
    txa
    inc a
    sta.w act_record_blocks,y
.L4:
    ply
    rts
