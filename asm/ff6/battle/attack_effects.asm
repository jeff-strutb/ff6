; What an attack's special effect does before it strikes: once for the attack, whoever it is aimed at.

; @routine C2:3E7D BattleAttackEffect
; WHAT IT DOES: Carries out the attack's special effect that comes before the blow.
; HOW: $11A9, twice the effect's number, picks the routine from the table at C2:42E1.
; WAITS: no.
; Entry: x the attacker, c goes on to the effect. Exit: nothing.
    %at($C23E7D, $C23E65)
BattleAttackEffect:
    phx
    php
    sep #$30
    txy
    ldx.w attack_effect
    jsr.w (BattleAttackEffectTable,x)
    plp
    plx

; @routine C2:3E8A BattleAttackNoEffect
; WHAT IT DOES: Nothing: the entry for attacks without an effect before the blow.
; HOW: Returns.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C23E8A, $C23E72)
BattleAttackNoEffect:
    rts

; @routine C2:3E8B BattleAttackMaySteal
; WHAT IT DOES: Half the time the blow of this weapon also steals.
; HOW: Changes the effect to $A4, stealing, and a plain fight to command 6.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C23E8B, $C23E73)
BattleAttackMaySteal:
    jsr.w BattleTossCoin
    bcs .L1
    lda.b #$A4
    sta.w attack_effect
    lda.b act_shown_kind
    cmp.b #$00
    bne .L1
    lda.b #$06
    sta.b act_shown_kind
.L1:
    rts

; @routine C2:3EA0 BattleAttackBySteps
; WHAT IT DOES: Makes the damage the number of steps the party has walked, divided by the attack's power.
; HOW: The steps are 24 bits at $1866, so the division is done in two parts. From 65536 on
; the damage is 65535.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C23EA0, $C23E88)
BattleAttackBySteps:
    stz.w damage_varies
    rep #$20
    tdc
    dec a
    sta.w attack_strength
    lda.w party_steps+1
    ldx.w attack_power
    jsr.w BattleDivide
    sep #$20
    xba
    bne .L1
    txa
    xba
    sta.w attack_strength+1
    lda.w party_steps
    ldx.w attack_power
    jsr.w BattleDivide
    sta.w attack_strength
.L1:
    rts

; @routine C2:3ECA BattleAttackMpBlowMayBreak
; WHAT IT DOES: A weapon that spends MP for a stronger blow and may break doing it.
; HOW: A number from 0 to the last digit of the attacker's HP is drawn, and 0 breaks it, unless bit 0 of
; $B1 or bit 2 of $3AA0 forbids. A broken weapon loses its strength at $3B68; which hand it is
; goes by bit 0 of $3A70. If the hand's entry in the menu holds item $17 it is emptied, with
; message $44. The blow with MP follows either way.
; WAITS: no.
; Entry: y the attacker. Exit: nothing.
    %at($C23ECA, $C23EB2)
BattleAttackMpBlowMayBreak:
    lda.b battle_marks
    lsr a
    bcs BattleAttackMpBlow
    lda.w fighter_marks,y
    bit.b #$04
    bne BattleAttackMpBlow
    lda.w fighter_hp+1,y
    xba
    lda.w fighter_hp,y
    ldx.b #$0A
    jsr.w BattleDivide
    inx
    txa
    jsr.w BattleRandomBelow
    dec a
    bpl BattleAttackMpBlow
    tya
    lsr a
    tax
    inc.w hands_changed,x
    xba
    lda.b #$05
    jsr.w BattleMultiplyBytes
    sta.b battle_scratch_1
    tyx
    lda.w strikes_left
    lsr a
    bcs .L1
    inx
    lda.b battle_scratch_1
    adc.b #$14
    sta.b battle_scratch_1
.L1:
    stz.w weapon_power,x
    ldx.b battle_scratch_1
    lda.w right_hand_items,x
    cmp.b #$17
    bne BattleAttackMpBlow
    lda.b #$FF
    sta.w right_hand_items,x
    sta.w right_hand_items+1,x
    stz.w right_hand_items+3,x
    lda.b #$44
    sta.w act_message

; @routine C2:3F22 BattleAttackMpBlow
; WHAT IT DOES: Spends 12 to 19 MP to make the blow a mortal one.
; HOW: BattleSpendMpForBlow with 12.
; WAITS: no.
; Entry: y the attacker. Exit: nothing.
    %at($C23F22, $C23F0A)
BattleAttackMpBlow:
    lda.b #$0C

; @routine C2:3F24 BattleSpendMpForBlow
; WHAT IT DOES: Spends MP to make the blow a mortal one.
; HOW: The price is a plus 0 to 7. Nothing happens without a target, if bit 1 of $B2 is set, or if the
; attacker has too little MP. Bit 1 of $B3 is cleared for a mortal blow.
; WAITS: no.
; Entry: a the least price, y the attacker. Exit: nothing.
    %at($C23F24, $C23F0C)
BattleSpendMpForBlow:
    sta.b battle_scratch_1
    lda.b act_switches
    bit.b #$02
    bne .L1
    lda.w target_count
    beq .L1
    tdc
    jsr.w BattleRandomByte
    and.b #$07
    clc
    adc.b battle_scratch_1
    rep #$20
    sta.b battle_scratch_1
    lda.w fighter_mp,y
    cmp.b battle_scratch_1
    bcc .L1
    sbc.b battle_scratch_1
    sta.w fighter_mp,y
    lda.w #$0200
    trb.b act_switches
.L1:
    rts

; @routine C2:3F50 BattleAttackDearMpBlow
; WHAT IT DOES: Spends 28 to 35 MP to make the blow a mortal one.
; HOW: BattleSpendMpForBlow with 28.
; WAITS: no.
; Entry: y the attacker. Exit: nothing.
    %at($C23F50, $C23F38)
BattleAttackDearMpBlow:
    lda.b #$1C
    bra BattleSpendMpForBlow

; @routine C2:3F54 BattleAttackOwnHp
; WHAT IT DOES: Makes the damage the attacker's HP, whatever the target's defence.
; HOW: Sets the two bits of $11A2 and takes the damage from $3BF4.
; WAITS: no.
; Entry: y the attacker. Exit: nothing.
    %at($C23F54, $C23F3C)
BattleAttackOwnHp:
    lda.b #$60
    tsb.w attack_flags_1
    stz.w damage_varies
    rep #$20
    lda.w fighter_hp,y
    sta.w attack_strength
    rts

; @routine C2:3F65 BattleAttackOwnHpAsLimit
; WHAT IT DOES: Keeps the attacker's HP at $3A36.
; HOW: Copies the word at $3BF4. While it is not zero, plain blows at the party are blocked by it.
; WAITS: no.
; Entry: y the attacker. Exit: nothing.
    %at($C23F65, $C23F4D)
BattleAttackOwnHpAsLimit:
    rep #$20
    lda.w fighter_hp,y
    sta.w golem_hit_points
    rts

; @routine C2:3F6E BattleAttackDrainMp
; WHAT IT DOES: The blow draws MP from the target to the attacker.
; HOW: Marks the damage as MP and falls into BattleAttackDrain.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C23F6E, $C23F56)
BattleAttackDrainMp:
    lda.b #$80
    tsb.w attack_flags_2

; @routine C2:3F73 BattleAttackDrain
; WHAT IT DOES: What the blow takes from the target goes to the attacker; the undead turn it round.
; HOW: Bit 3 of $11A2 and bit 1 of $11A4.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C23F73, $C23F5B)
BattleAttackDrain:
    lda.b #$08
    tsb.w attack_flags_1
    lda.b #$02
    tsb.w attack_flags_3
    rts

; @routine C2:3F7E BattleAttackHeals
; WHAT IT DOES: The blow heals instead of hurting, whatever the target's defence.
; HOW: Bit 5 of $11A2 and bit 0 of $11A4.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C23F7E, $C23F66)
BattleAttackHeals:
    lda.b #$20
    tsb.w attack_flags_1
    lda.b #$01
    tsb.w attack_flags_3
    rts

; @routine C2:3F89 BattleAttackAddLostHp
; WHAT IT DOES: Adds the HP the attacker has lost to the damage, whatever the target's defence.
; HOW: The most he can have less what he has. The sum can pass 65535 and start over.
; WAITS: no.
; Entry: y the attacker. Exit: nothing.
    %at($C23F89, $C23F71)
BattleAttackAddLostHp:
    lda.b #$20
    tsb.w attack_flags_1
    rep #$20
    sec
    lda.w fighter_hp_most,y
    sbc.w fighter_hp,y
    clc
    adc.w attack_strength
    sta.w attack_strength
    rts

; @routine C2:3F9F BattleAttackMayRaiseWind
; WHAT IT DOES: Half the time the weapon casts attack $65 in place of its blow.
; HOW: The blow has no strength then, and the attack waits at $3400.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C23F9F, $C23F87)
BattleAttackMayRaiseWind:
    jsr.w BattleRandomByte
    cmp.b #$80
    bcs BattleAttackEffectReturn
    stz.w attack_power
    lda.b #$65
    bra BattleQueueFollowingAttack

; @routine C2:3FAD BattleAttackCallAnyEsper
; WHAT IT DOES: Calls an esper chosen by chance.
; HOW: BattleRandomEsper names it, and it waits as the next attack.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C23FAD, $C23F95)
BattleAttackCallAnyEsper:
    jsr.w BattleRandomEsper

; @routine C2:3FB0 BattleQueueFollowingAttack
; WHAT IT DOES: Makes an attack follow this one.
; HOW: Its number goes to $3400, and $3A70 counts one more blow.
; WAITS: no.
; Entry: a the attack. Exit: nothing.
    %at($C23FB0, $C23F98)
BattleQueueFollowingAttack:
    sta.w attack_waiting
    inc.w strikes_left

; @routine C2:3FB6 BattleAttackEffectReturn
; WHAT IT DOES: Nothing: the way out for the effects beside it.
; HOW: Returns.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C23FB6, $C23F9E)
BattleAttackEffectReturn:
    rts

; @routine C2:3FFC BattleAttackSacrifice
; WHAT IT DOES: The attacker gives his life in the attack: its strength is his HP, and he is himself among
; the targets.
; HOW: The attack is shown once on himself and once on the targets, by filling its record twice.
; Then his bit joins the targets at $A4.
; WAITS: no.
; Entry: y the attacker. Exit: nothing.
    %at($C23FFC, $C23FE4)
BattleAttackSacrifice:
    tyx
    stz.b strength_steps
    lda.b #$10
    tsb.b battle_start_marks
    stz.w damage_varies
    rep #$20
    lda.b act_record_hit
    pha
    lda.w battler_bit,x
    sta.b act_targets
    jsr.w BattleActRecordFill
    jsr.w BattleActRecordAdd
    lda.b 1,s
    sta.b act_targets
    jsr.w BattleActRecordFill
    pla
    ora.w battler_bit,x
    sta.b act_record_hit
    lda.w fighter_hp,x
    sta.w attack_strength
    jmp.w BattleShowAttack

; @routine C2:402C BattleAttackOneToFourStrokes
; WHAT IT DOES: The attack strikes one to four times, each time at a target drawn anew.
; HOW: The animation is that of attack $7D; the number of strokes less one goes to $3405.
; WAITS: no.
; Entry: y the attacker. Exit: nothing.
    %at($C2402C, $C24014)
BattleAttackOneToFourStrokes:
    lda.b #$7D
    sta.b act_shown_number
    jsr.w BattleRandomByte
    and.b #$03
    bra BattleAttackStrokes

; @routine C2:4037 BattleAttackEightStrokes
; WHAT IT DOES: The attack strikes eight times, each time at a target drawn anew.
; HOW: Gives 7 to BattleAttackStrokes.
; WAITS: no.
; Entry: y the attacker. Exit: nothing.
    %at($C24037, $C2401F)
BattleAttackEightStrokes:
    lda.b #$07

; @routine C2:4039 BattleAttackStrokes
; WHAT IT DOES: Sets the number of strokes of an attack that strikes several times.
; HOW: The count at $3405 and the attacker's bit at $A6, which makes BattleBounceAttack do the rest.
; WAITS: no.
; Entry: a the strokes less one, y the attacker. Exit: nothing.
    %at($C24039, $C24021)
BattleAttackStrokes:
    sta.w strokes_left
    rep #$20
    lda.w battler_bit,y
    sta.b act_record_bounced
    rts

; @routine C2:4044 BattleAttackPierce
; WHAT IT DOES: The blow is never a mortal one but the target's defence does not count.
; HOW: Bit 5 of $11A2 and bit 1 of $B2.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C24044, $C2402C)
BattleAttackPierce:
    lda.b #$20
    tsb.w attack_flags_1
    lda.b #$02
    tsb.b act_switches
    rts

; @routine C2:404E BattleAttackEscape
; WHAT IT DOES: Takes the party out of the battle.
; HOW: $3A6E gets 2, the way the battle ends. Where bit 2 of $B1 forbids it there is message $0A and no
; target.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C2404E, $C24036)
BattleAttackEscape:
    lda.b battle_marks
    bit.b #$04
    bne .L1
    lda.b #$02
    sta.w battle_end_way
    rts
.L1:
    lda.b #$0A
    sta.w act_message
    bra BattleAttackNoTargets

; @routine C2:4061 BattleAttackPickFallenMember
; WHAT IT DOES: Aims the attack at a member who is a zombie, stone or wounded. If there is none it keeps its
; target while two members or more stand, else it has none.
; HOW: The last one found counts, which is the first in order; those in the bits at $3F2C are passed over.
; WAITS: no.
; Entry: y the attacker. Exit: nothing.
    %at($C24061, $C24049)
BattleAttackPickFallenMember:
    stz.b battle_scratch_1
    ldx.b #$06
.L1:
    lda.w fighter_marks,x
    lsr a
    bcc .L2
    lda.w fighter_states_1,x
    bit.b #$C2
    beq .L2
    lda.w battler_bit,x
    bit.w battlers_off_ground
    bne .L2
    sta.b battle_scratch_1
.L2:
    dex
    dex
    bpl .L1
    lda.b battle_scratch_1
    bne .L3
    lda.w members_able_count
    cmp.b #$02
    bcs BattleAttackEffectReturnTwo
    bra BattleAttackNoTargets
.L3:
    sta.b act_targets
    stz.b act_targets+1
    tyx
    jmp.w BattleActRecordFill

; @routine C2:4095 BattleAttackMayFizzle
; WHAT IT DOES: The attack has no target in 106 of 256 cases.
; HOW: A number of 150 or more takes the targets away.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C24095, $C2407D)
BattleAttackMayFizzle:
    jsr.w BattleRandomByte
    cmp.b #$96
    bcc BattleAttackEffectReturnTwo

; @routine C2:409C BattleAttackNoTargets
; WHAT IT DOES: Takes all targets away from the attack.
; HOW: Clears $A4 and $A5.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C2409C, $C24084)
BattleAttackNoTargets:
    stz.b act_record_hit
    stz.b act_record_hit+1
    rts

; @routine C2:40BA BattleAttackEffectReturnTwo
; WHAT IT DOES: Nothing: the way out for the effects beside it.
; HOW: Returns.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C240BA, $C240A2)
BattleAttackEffectReturnTwo:
    rts

; @routine C2:40BB BattleAttackShowAsCommand22
; WHAT IT DOES: Used by a member, the attack is shown as command $22.
; HOW: Changes $B5 and sets bit 4 of the record at $A0. Enemies keep theirs.
; WAITS: no.
; Entry: y the attacker. Exit: nothing.
    %at($C240BB, $C240A3)
BattleAttackShowAsCommand22:
    cpy.b #$08
    bcs BattleAttackEffectReturnTwo
    lda.b #$22
    sta.b act_shown_kind
    lda.b #$10
    tsb.b act_record_flags
    rts

; @routine C2:40C8 BattleAttackWhereEscapeBarred
; WHAT IT DOES: In battles that cannot be left (bit 2 of $B1) the attack does nothing but give message 9.
; HOW: No targets and no second part of the effect.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C240C8, $C240B0)
BattleAttackWhereEscapeBarred:
    lda.b #$04
    bit.b battle_marks
    beq BattleAttackEffectReturnTwo
    jsr.w BattleAttackNoTargets
    stz.w attack_effect
    lda.b #$09

; @routine C2:40D6 BattleAttackMessage
; WHAT IT DOES: Sets the message to come after the attack.
; HOW: Its number goes to $3401.
; WAITS: no.
; Entry: a the message. Exit: nothing.
    %at($C240D6, $C240BE)
BattleAttackMessage:
    sta.w act_message
    rts

; @routine C2:40DA BattleAttackSwitchOffElement
; WHAT IT DOES: Switches one element off for the rest of the battle and says which.
; HOW: One of those not yet off at $3EC8, by chance; the messages are $37 and on. With all of them off the
; attack has no target.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C240DA, $C240C2)
BattleAttackSwitchOffElement:
    tdc
    lda.b #$FF
    eor.w elements_switched_off
    beq BattleAttackNoTargets
    jsr.w BattlePickOneBit
    tsb.w elements_switched_off
    jsr.w BattleHighestBit
    txa
    clc
    adc.b #$37
    bra BattleAttackMessage

; @routine C2:40F1 BattleAttackFourBlows
; WHAT IT DOES: The attacker strikes four times, each time at somebody by chance.
; HOW: Three further blows at $3A70 and bit 6 of $BA; the effect is over with that.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C240F1, $C240D9)
BattleAttackFourBlows:
    lda.b #$03
    sta.w strikes_left
    lda.b #$40
    tsb.b act_aim_bits
    stz.w attack_effect
    rts

; @routine C2:40FE BattleAttackThousand
; WHAT IT DOES: Makes the damage 1000 for every target, whatever its defence.
; HOW: Sets the two bits of $11A2 and writes the damage.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C240FE, $C240E6)
BattleAttackThousand:
    lda.b #$60
    tsb.w attack_flags_1
    stz.w damage_varies
    rep #$20
    lda.w #$03E8
    sta.w attack_strength
    rts

; @routine C2:410F BattleAttackLevelOfOne
; WHAT IT DOES: Makes the damage the level of one of the targets, by chance, times the attack's power,
; divided by the number of targets.
; HOW: One bit drawn from $A2, the level at $3B18, the power at $11A6.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C2410F, $C240F7)
BattleAttackLevelOfOne:
    stz.w damage_varies
    rep #$20
    lda.b act_record_aimed
    jsr.w BattlePickOneBit
    jsr.w BattleSlotOfBit
    lda.b act_record_aimed
    jsr.w BattleCountBits
    sep #$20
    lda.w fighter_level,y
    xba
    lda.w attack_power
    jsr.w BattleMultiplyBytes
    jsr.w BattleDivide
    rep #$20
    sta.w attack_strength
    rts

; @routine C2:4136 BattleAttackOnHp
; WHAT IT DOES: The attack works on HP and not on MP.
; HOW: Clears the top bit of $11A3.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C24136, $C2411E)
BattleAttackOnHp:
    lda.b #$80
    trb.w attack_flags_2
    rts

; @routine C2:413C BattleAttackDrawFour
; WHAT IT DOES: Draws one of the targets four times; BattleHitStatePerDraw gives a state for each draw.
; HOW: The draws are kept at $3A5C, and the same one can come up again.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C2413C, $C24124)
BattleAttackDrawFour:
    rep #$20
    ldy.b #$06
.L1:
    lda.b act_record_hit
    jsr.w BattlePickOneBit
    sta.w targets_drawn,y
    dey
    dey
    bpl .L1
    rts

; @routine C2:414D BattleAttackDropTargets
; WHAT IT DOES: Leaves out each target half the time.
; HOW: Takes the bits of two random bytes off $A4 and $A5.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C2414D, $C24135)
BattleAttackDropTargets:
    jsr.w BattleRandomByte
    trb.b act_record_hit
    jsr.w BattleRandomByte
    trb.b act_record_hit+1
    rts

; @routine C2:4158 BattleAttackDice
; WHAT IT DOES: Throws two dice, or three, and makes the damage out of the numbers.
; HOW: The numbers are multiplied, then by twice the attacker's level at $11AF. The first two come from
; one random byte and are kept in the halves of $B7; the third, for an attack with 3 or
; more at $11A8, comes from the frame counter of the game's clock and is kept at $B6, which is $0F
; without it. If all three are the same the damage is added once more for each point below that
; number, never above 65535. A plain fight is shown as command $26.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C24158, $C24140)
BattleAttackDice:
    stz.w damage_varies
    lda.b #$20
    tsb.w attack_flags_3
    lda.b #$0F
    sta.b act_shown_number
    tdc
    jsr.w BattleRandomByte
    pha
    and.b #$0F
    ldx.b #$06
    jsr.w BattleDivide
    stx.b act_shown_detail
    inx
    stx.b battle_scratch_1
    pla
    ldx.b #$60
    jsr.w BattleDivide
    txa
    and.b #$F0
    ora.b act_shown_detail
    sta.b act_shown_detail
    lsr a
    lsr a
    lsr a
    lsr a
    inc a
    xba
    lda.b battle_scratch_1
    jsr.w BattleMultiplyBytes
    sta.b battle_scratch_1
    lda.w attack_hit_rate
    cmp.b #$03
    bcc .L1
    tdc
    lda.w play_time_frames
    ldx.b #$06
    jsr.w BattleDivide
    txa
    sta.b act_shown_number
    inc a
    xba
    lda.b battle_scratch_1
    jsr.w BattleMultiplyBytes
    sta.b battle_scratch_1
.L1:
    ldx.b #$00
    lda.b act_shown_number
    asl a
    asl a
    asl a
    asl a
    ora.b act_shown_number
    cmp.b act_shown_detail
    bne .L2
    ldx.b act_shown_number
.L2:
    lda.b battle_scratch_1
    xba
    lda.w attack_level
    asl a
    jsr.w BattleMultiplyBytes
    rep #$20
    sta.b battle_scratch_1
.L3:
    clc
    sta.w attack_strength
    lda.b battle_scratch_1
    adc.w attack_strength
    bcc .L4
    tdc
    dec a
.L4:
    dex
    bpl .L3
    sep #$20
    lda.b act_shown_kind
    cmp.b #$00
    bne .L5
    lda.b #$26
.L5:
    sta.b act_shown_kind
    rts

; @routine C2:41E6 BattleAttackLostHp
; WHAT IT DOES: Makes the damage the HP the attacker has lost.
; HOW: The most he can have less what he has.
; WAITS: no.
; Entry: y the attacker. Exit: nothing.
    %at($C241E6, $C241CE)
BattleAttackLostHp:
    stz.w damage_varies
    rep #$20
    sec
    lda.w fighter_hp_most,y
    sbc.w fighter_hp,y
    sta.w attack_strength
    rts

; @routine C2:41F6 BattleAttackPassHelpless
; WHAT IT DOES: Leaves out targets who could not take part: stone, asleep, frozen, stopped or hidden ones.
; HOW: Bits $8040 of $3EE4 and $2210 of $3EF8. Also sets bit 4 of $3A46.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C241F6, $C241DE)
BattleAttackPassHelpless:
    lda.b #$10
    tsb.w aim_exceptions
    rep #$20
    ldx.b #$12
.L1:
    lda.w fighter_states_1,x
    bit.w #$8040
    bne .L2
    lda.w fighter_states_2,x
    bit.w #$2210
    beq .L3
.L2:
    lda.w battler_bit,x
    trb.b act_record_aimed
    trb.b act_record_hit
.L3:
    dex
    dex
    bpl .L1
    rts

; @routine C2:421B BattleAttackHpThenMp
; WHAT IT DOES: An attack in two parts, one on HP and one on MP.
; HOW: Each time it turns the MP bit of $11A3 over. When that makes it MP, the command becomes $12, which
; shows nothing; when it makes it HP, another blow is asked for and the power quartered.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C2421B, $C24203)
BattleAttackHpThenMp:
    lda.w attack_flags_2
    eor.b #$80
    sta.w attack_flags_2
    bpl .L1
    lda.b #$12
    sta.b act_shown_kind
    rts
.L1:
    inc.w strikes_left
    lsr.w attack_power
    lsr.w attack_power
    rts

; @routine C2:4234 BattleAttackGiveSelfForOthers
; WHAT IT DOES: The attacker gives himself up for the others: he leaves the field without HP and MP and is
; not among the targets.
; HOW: Only the low byte of his bit is used, so it is for members. He is marked to be hidden and to die.
; WAITS: no.
; Entry: y the attacker, c goes into the note of who killed him. Exit: nothing.
    %at($C24234, $C2421C)
BattleAttackGiveSelfForOthers:
    tyx
    lda.w battler_bit,x
    trb.b act_record_aimed
    trb.b act_record_hit
    tsb.w battlers_going
    jsr.w BattleTakeOutOfFight
    rep #$20
    stz.w fighter_hp,x
    stz.w fighter_mp,x

; @routine C2:424A BattleAttackEffectReturnThree
; WHAT IT DOES: Nothing: the way out for the effects beside it.
; HOW: Returns.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C2424A, $C24232)
BattleAttackEffectReturnThree:
    rts

; @routine C2:424B BattleAttackAimAtSeized
; WHAT IT DOES: Aims the attack at the member the attacker has seized, and it cannot miss. If he holds nobody
; it has no target.
; HOW: $3358 has the seized one, with the top bit set for none.
; WAITS: no.
; Entry: y the attacker. Exit: nothing.
    %at($C2424B, $C24233)
BattleAttackAimAtSeized:
    jsr.w BattleAttackNoTargets
    lda.b #$20
    tsb.w attack_flags_3
    ldx.w seized_one,y
    bmi BattleAttackEffectReturnThree
    lda.w battler_bit,x
    sta.b act_targets
    stz.b act_targets+1
    tyx
    jmp.w BattleActRecordFill

; @routine C2:4263 BattleAttackShareOwnHp
; WHAT IT DOES: Gives the others the attacker's HP, shared among them. He is not a target himself.
; HOW: His HP divided by the number of targets less one. Alone, he divides by zero; as he is
; no target then, it does no harm.
; WAITS: no.
; Entry: y the attacker. Exit: nothing.
    %at($C24263, $C2424B)
BattleAttackShareOwnHp:
    lda.b #$60
    tsb.w attack_flags_1
    stz.w damage_varies
    rep #$20
    lda.w battler_bit,y
    trb.b act_record_hit
    ldx.w target_count
    dex
    lda.w fighter_hp,y
    jsr.w BattleDivide
    sta.w attack_strength
    rts

; @routine C2:4280 BattleAttackQuarterDamage
; WHAT IT DOES: Quarters the damage.
; HOW: Halves it and falls into BattleAttackHalfDamage.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C24280, $C24268)
BattleAttackQuarterDamage:
    rep #$20
    lsr.w attack_strength

; @routine C2:4285 BattleAttackHalfDamage
; WHAT IT DOES: Halves the damage.
; HOW: One shift of $11B0.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C24285, $C2426D)
BattleAttackHalfDamage:
    rep #$20
    lsr.w attack_strength
    rts

; @routine C2:428B BattleAttackOneNotProtected
; WHAT IT DOES: Aims the attack at one of its targets by chance, if possible not at an enemy protected
; from being killed at once.
; HOW: Enemies with bit 2 of $3C80 are left out of the draw, unless there are no others.
; WAITS: no.
; Entry: y the attacker. Exit: nothing.
    %at($C2428B, $C24273)
BattleAttackOneNotProtected:
    lda.b #$10
    tsb.b battle_start_marks
    rep #$20
    lda.b act_record_aimed
    sta.b battle_scratch_1
    ldx.b #$0A
.L1:
    lda.w monster_traits+8,x
    bit.w #$0004
    beq .L2
    lda.w battler_bit+8,x
    trb.b battle_scratch_1
.L2:
    dex
    dex
    bpl .L1
    lda.b battle_scratch_1
    bne .L3
    lda.b act_record_aimed
.L3:
    jsr.w BattlePickOneBit
    sta.b act_targets
    tyx
    jmp.w BattleActRecordFill

; @routine C2:42B7 BattleAttackOnlyReflecting
; WHAT IT DOES: Leaves out every target without the state Reflect.
; HOW: The top bit of $3EF8, read as the high byte of the word one below it.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C242B7, $C2429F)
BattleAttackOnlyReflecting:
    rep #$20
    ldx.b #$12
.L1:
    lda.w fighter_states_1+19,x
    bmi .L2
    lda.w battler_bit,x
    trb.b act_record_hit
.L2:
    dex
    dex
    bpl .L1
    rts

; @routine C2:42CA BattleAttackQuick
; WHAT IT DOES: Gives the attacker two turns of his own while everybody else stands still.
; HOW: His place goes to $3404 and the turns to $3402. If this is going on already it misses him.
; WAITS: no.
; Entry: y the attacker. Exit: nothing.
    %at($C242CA, $C242B2)
BattleAttackQuick:
    lda.w quick_turns
    bpl .L1
    sty.w quick_battler
    lda.b #$02
    sta.w quick_turns
    rts
.L1:
    rep #$20
    lda.w battler_bit,y
    tsb.w targets_missed
    rts

; The jump table of BattleAttackEffect.
    %at($C242E1, $C242C9)
BattleAttackEffectTable:
    dw lo16(BattleAttackNoEffect)
    dw lo16(BattleAttackMaySteal)
    dw lo16(BattleAttackPierce)
    dw lo16(BattleAttackNoEffect)
    dw lo16(BattleAttackNoEffect)
    dw lo16(BattleAttackDrain)
    dw lo16(BattleAttackDrainMp)
    dw lo16(BattleAttackMpBlow)
    dw lo16(BattleAttackNoEffect)
    dw lo16(BattleAttackDice)
    dw lo16(BattleAttackAddLostHp)
    dw lo16(BattleAttackMayRaiseWind)
    dw lo16(BattleAttackHeals)
    dw lo16(BattleAttackNoEffect)
    dw lo16(BattleAttackMpBlowMayBreak)
    dw lo16(BattleAttackDearMpBlow)
    dw lo16(BattleAttackNoEffect)
    dw lo16(BattleAttackOwnHpAsLimit)
    dw lo16(BattleAttackNoEffect)
    dw lo16(BattleAttackPassHelpless)
    dw lo16(BattleAttackNoEffect)
    dw lo16(BattleAttackShareOwnHp)
    dw lo16(BattleAttackGiveSelfForOthers)
    dw lo16(BattleAttackNoEffect)
    dw lo16(BattleAttackEscape)
    dw lo16(BattleAttackSacrifice)
    dw lo16(BattleAttackThousand)
    dw lo16(BattleAttackOwnHp)
    dw lo16(BattleAttackOnlyReflecting)
    dw lo16(BattleEffectLastDigitOfMoney)
    dw lo16(BattleAttackBySteps)
    dw lo16(BattleAttackNoEffect)
    dw lo16(BattleAttackNoEffect)
    dw lo16(BattleAttackNoEffect)
    dw lo16(BattleAttackNoEffect)
    dw lo16(BattleAttackNoEffect)
    dw lo16(BattleAttackNoEffect)
    dw lo16(BattleAttackNoEffect)
    dw lo16(BattleAttackNoEffect)
    dw lo16(BattleAttackShowAsCommand22)
    dw lo16(BattleAttackDrawFour)
    dw lo16(BattleAttackDropTargets)
    dw lo16(BattleAttackLevelOfOne)
    dw lo16(BattleAttackNoEffect)
    dw lo16(BattleAttackEightStrokes)
    dw lo16(BattleAttackNoEffect)
    dw lo16(BattleAttackNoEffect)
    dw lo16(BattleAttackNoEffect)
    dw lo16(BattleAttackOneNotProtected)
    dw lo16(BattleAttackSwitchOffElement)
    dw lo16(BattleAttackFourBlows)
    dw lo16(BattleAttackPickFallenMember)
    dw lo16(BattleAttackNoEffect)
    dw lo16(BattleAttackNoEffect)
    dw lo16(BattleAttackHpThenMp)
    dw lo16(BattleAttackNoEffect)
    dw lo16(BattleAttackNoEffect)
    dw lo16(BattleAttackNoEffect)
    dw lo16(BattleAttackNoEffect)
    dw lo16(BattleAttackNoEffect)
    dw lo16(BattleAttackNoEffect)
    dw lo16(BattleAttackLostHp)
    dw lo16(BattleAttackNoEffect)
    dw lo16(BattleAttackNoEffect)
    dw lo16(BattleAttackNoEffect)
    dw lo16(BattleAttackHalfDamage)
    dw lo16(BattleAttackQuarterDamage)
    dw lo16(BattleAttackQuick)
    dw lo16(BattleAttackAimAtSeized)
    dw lo16(BattleAttackNoEffect)
    dw lo16(BattleAttackNoEffect)
    dw lo16(BattleAttackNoEffect)
    dw lo16(BattleAttackNoEffect)
    dw lo16(BattleAttackCallAnyEsper)
    dw lo16(BattleAttackOneToFourStrokes)
    dw lo16(BattleAttackWhereEscapeBarred)
    dw lo16(BattleAttackOnHp)
    dw lo16(BattleAttackEscape)
    dw lo16(BattleAttackNoEffect)
    dw lo16(BattleAttackNoEffect)
    dw lo16(BattleAttackMayFizzle)
    dw lo16(BattleEffectThrowMoney)
    dw lo16(BattleAttackNoEffect)
    dw lo16(BattleAttackNoEffect)
    dw lo16(BattleAttackNoEffect)
    dw lo16(BattleAttackNoEffect)
    dw lo16(BattleAttackNoEffect)
    dw lo16(BattleAttackNoEffect)
