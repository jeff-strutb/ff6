; Stealing, throwing money, and the party's purse in battle.

; @routine C2:37B6 BattleTakeMoney
; WHAT IT DOES: Takes money out of the party's purse, or all there is if it holds less.
; HOW: A 24-bit subtraction at $1860. $EE is left with the low word of the money there was.
; WAITS: no.
; Entry: the sum wanted. Exit: the sum taken; true if that is nothing.
    %at($C237B6, $C237B1)
BattleTakeMoney:
    pha
    sec
    lda.w party_money
    sta.b battle_scratch_1
    sbc.b 1,s
    sta.w party_money
    sep #$20
    lda.w party_money+2
    sbc.b #$00
    sta.w party_money+2
    rep #$20
    bcs .L1
    lda.b battle_scratch_1
    sta.b 1,s
    stz.w party_money
    stz.w party_money+1
.L1:
    pla
    rts

; @routine C2:399E BattleEffectSteal
; WHAT IT DOES: The theft itself. A party member takes one of the two things an enemy carries; an
; enemy takes money from the party.
; HOW: The message at $3401 is 1 nothing to steal, 2 failed, 3 stolen, $3F money stolen. The chance for
; a member is his level plus 50 less the target's in a hundred, twice that with bit 0 of the relic
; effects at $3C45; from 128 on he cannot fail. An enemy succeeds three times in four and asks for
; 256 times its level plus 20. The money goes to what the enemy leaves behind at $3D98.
; WAITS: no.
; Entry: y the target, the thief from the stack. Exit: nothing.
    %at($C2399E, $C2398E)
BattleEffectSteal:
    lda.b 5,s
    tax
    lda.b #$01
    sta.w act_message
    cpx.b #$08
    bcs .L5
    rep #$20
    lda.w rare_loot,y
    inc a
    sep #$21
    beq .L4
    inc.w act_message
    lda.w fighter_level,x
    adc.b #$32
    bcs .L2
    sbc.w fighter_level,y
    bcc .L4
    bmi .L2
    sta.b battle_scratch_1
    lda.w damage_relics+1,x
    lsr a
    bcc .L1
    asl.b battle_scratch_1
.L1:
    lda.b #$64
    jsr.w BattleRandomBelow
    cmp.b battle_scratch_1
    bcs .L4
.L2:
    phy
    jsr.w BattleRandomByte
    cmp.b #$20
    bcc .L3
    iny
.L3:
    lda.w rare_loot,y
    ply
    cmp.b #$FF
    beq .L4
    sta.w message_values
    sta.w battler_item_held,x
    lda.w battler_bit,x
    tsb.w items_to_hand_back
    lda.b #$FF
    sta.w rare_loot,y
    sta.w common_loot,y
    inc.w act_message
    rts
.L4:
    sep #$20
    lda.b #$00
    sta.w suffered_command,y
    rts
.L5:
    stz.w message_values+5
    inc.w act_message
    jsr.w BattleRandomByte
    cmp.b #$C0
    bcs .L4
    dec.w act_message
    lda.w fighter_level,x
    xba
    lda.b #$14
    rep #$20
    jsr.w BattleTakeMoney
    beq .L4
    sta.w message_values+3
    clc
    adc.w battler_money,x
    bcc .L6
    tdc
    dec a
.L6:
    sta.w battler_money,x
    sep #$20
    lda.b #$3F
    sta.w act_message
    rts

; @routine C2:3FB7 BattleEffectThrowMoney
; WHAT IT DOES: An attack paid for with money: thirty for each level of the attacker. The damage is
; twice the sum, shared among the targets. With no money it misses everybody, with message 8.
; HOW: Members pay from the party's purse, enemies from what they carry at $3D98.
; WAITS: no.
; Entry: y the attacker. Exit: nothing.
    %at($C23FB7, $C23F9F)
BattleEffectThrowMoney:
    lda.w fighter_level,y
    xba
    lda.b #$1E
    jsr.w BattleMultiplyBytes
    rep #$20
    cpy.b #$08
    bcs .L2
    jsr.w BattleTakeMoney
    bne .L4
.L1:
    stz.b act_record_hit
    ldx.b #$08
    stx.w act_message
    rts
.L2:
    sta.b battle_scratch_1
    lda.w battler_money,y
    beq .L1
    sbc.b battle_scratch_1
    bcs .L3
    lda.w battler_money,y
    sta.b battle_scratch_1
    tdc
.L3:
    sta.w battler_money,y
    lda.b battle_scratch_1
.L4:
    ldx.b #$02
    stx.b scaled_product
    jsr.w BattleScaleBy256th
    lda.b scaled_product
    ldx.w target_count
    jsr.w BattleDivide
    sta.w attack_strength
    rts

; @routine C2:40A1 BattleEffectLastDigitOfMoney
; WHAT IT DOES: Makes the last digit of the party's money the number of the attack at $11A8, which
; for attacks on levels is the number a level must divide by.
; HOW: Two divisions by ten, the second with the first one's remainder in front.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C240A1, $C24089)
BattleEffectLastDigitOfMoney:
    lda.w party_money+2
    xba
    lda.w party_money+1
    ldx.b #$0A
    jsr.w BattleDivide
    txa
    xba
    lda.w party_money
    ldx.b #$0A
    jsr.w BattleDivide
    stx.w attack_hit_rate
