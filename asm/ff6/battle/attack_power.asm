; How hard an attack is before its target's defence comes in.

; @routine C2:2951 BattleTakeAttackerStrength
; WHAT IT DOES: Takes the figure an attack grows with from the attacker, and his level.
; HOW: Doubled strength ($3B2C) for a physical attack, magic power ($3B41) for the rest. The weapon spell
; byte $3A89 is cleared.
; WAITS: no.
; Entry: the attacker. Exit: nothing; $11AE and $11AF are set.
    %at($C22951, $C2294C)
BattleTakeAttackerStrength:
    lda.w attack_flags_1
    lsr a
    lda.w fighter_magic,x
    bcc .L1
    lda.w fighter_strength,x
.L1:
    sta.w attack_stat
    stz.w blow_spell
    jmp.w BattleTakeAttackerLevel

; @routine C2:299F BattleLoadWeapon
; WHAT IT DOES: Makes the attack a blow with what the attacker holds in one of his hands.
; HOW: Every weapon table has the two hands' bytes side by side. The hand comes in with the carry, which
; also becomes the top bit of $B6 (the rest of it moves down one) for the display. From the weapon come
; power, element, hit rate, special effect, the spell it may cast and its marks. Bit 4 of $3C45, or the
; bit that lets one strike four times, makes the blow sure to hit; the latter also puts out the weapon's
; spell. A monster that is an imp hits with power 1, unless it is one of those with bit 6 of $3C95.
; WAITS: no.
; Entry: the attacker, true for his second hand. Exit: nothing.
    %at($C2299F, $C2299A)
BattleLoadWeapon:
    php
    lda.w fighter_strength,x
    sta.w attack_stat
    jsr.w BattleTakeAttackerLevel
    lda.w damage_relics+1,x
    bit.b #$10
    beq .L1
    lda.b #$20
    tsb.w attack_flags_3
.L1:
    lda.b act_shown_number
    cmp.b #$EF
    bne .L2
    lda.w fighter_states_1,x
    bit.b #$20
    bne .L2
    lda.b #$06
    sta.w announce_kind
.L2:
    plp
    phx
    ror.b act_shown_number
    bpl .L3
    inx
.L3:
    lda.w weapon_power,x
    sta.w attack_power
    lda.b #$62
    tsb.b act_switches_2
    lda.w weapon_abilities,x
    and.b #$60
    eor.b #$20
    trb.b act_switches_2
    lda.w weapon_element,x
    sta.w attack_element
    lda.w weapon_hit_rate,x
    sta.w attack_hit_rate
    lda.w weapon_spell,x
    sta.w blow_spell
    lda.w weapon_effect,x
    and.b #$F0
    lsr a
    lsr a
    lsr a
    sta.w attack_effect
    lda.w weapon_held,x
    inc a
    sta.b act_shown_detail
    plx
    lda.w fight_relics,x
    lsr a
    bcc .L4
    lda.b #$20
    tsb.w attack_flags_3
    lda.b #$40
    tsb.b act_aim_bits
    lda.b #$02
    tsb.b act_switches
    stz.w blow_spell
.L4:
    lda.w attack_power
    beq .L5
    cpx.b #$08
    bcc .L5
    lda.b #$20
    bit.w fighter_states_1,x
    beq .L5
    asl a
    bit.w battler_nature,x
    bne .L5
    lda.b #$01
    sta.w attack_power
.L5:
    rts

; @routine C2:2B69 BattlePowerOfMagic
; WHAT IT DOES: The strength of an attack that is not physical.
; HOW: Four times its power, and power x magic power x level / 32. At level 0, which stands for an attack
; nobody's strength is behind, the power is not made fourfold and the rest is 0.
; WAITS: no.
; Entry: the attack at $11A0. Exit: nothing; the strength is in $11B0.
    %at($C22B69, $C22B64)
BattlePowerOfMagic:
    lda.w attack_level
    sta.b scaled_product
    cmp.b #$01
    tdc
    lda.w attack_power
    rep #$20
    bcc .L1
    asl a
    asl a
.L1:
    sta.w attack_strength
    sep #$20
    lda.w attack_stat
    xba
    lda.w attack_power
    jsr.w BattleMultiplyBytes
    jsr.w BattleScaleBy256th
    lda.b #$04
    rep #$20
    jsr.w BattleProductShift
    clc
    adc.w attack_strength
    sta.w attack_strength
    sep #$20
    rts

; @routine C2:2B9D BattlePowerOfAttack
; WHAT IT DOES: The strength of an attack, physical or not.
; HOW: A physical one has (power + strength) x level x level / 256, where a monster's power counts four
; times and all power counts 1.75 times, but not when bit 6 of $B3 is set. The party then gets
; half of that and the power on top; striking four times (bit 0 of $3C58) halves the sum, and bit 4 of
; it, the mark for two weapons, takes a quarter off.
; WAITS: no.
; Entry: the attacker, the attack at $11A0. Exit: nothing; the strength is in $11B0.
    %at($C22B9D, $C22B98)
BattlePowerOfAttack:
    lda.w attack_flags_1
    lsr a
    bcs .L1
    jmp.w BattlePowerOfMagic
.L1:
    php
    lda.w attack_level
    pha
    sta.b scaled_product
    tdc
    lda.w attack_power
    rep #$20
    cpx.b #$08
    bcc .L2
    asl a
    asl a
.L2:
    pha
    lda.b act_switches
    bit.w #$4000
    bne .L3
    lda.b 1,s
    lsr a
    clc
    adc.b 1,s
    lsr a
    clc
    adc.b 1,s
    sta.b 1,s
.L3:
    pla
    sep #$20
    adc.w attack_stat
    xba
    adc.b #$00
    xba
    jsr.w BattleScaleBy256th
    lda.b scaled_product
    sta.b scaled_product+2
    pla
    sta.b scaled_product
    rep #$20
    lda.b scaled_product+1
    xba
    jsr.w BattleScaleBy256th
    sta.w attack_strength
    cpx.b #$08
    bcs .L5
    lda.w attack_power
    and.w #$00FF
    asl a
    adc.w attack_strength
    lsr a
    clc
    adc.w attack_strength
    sta.w attack_strength
    lda.w fight_relics,x
    lsr a
    bcc .L4
    lsr.w attack_strength
.L4:
    bit.w #$0008
    beq .L5
    lda.w attack_strength
    lsr a
    lsr a
    eor.w #$FFFF
    sec
    adc.w attack_strength
    sta.w attack_strength
.L5:
    plp
    rts

; @routine C2:2C21 BattleTakeAttackerLevel
; WHAT IT DOES: Takes the level an attack grows with.
; HOW: The attacker's, or that of the one in $3417 when an attack is borrowed from him.
; WAITS: no.
; Entry: the attacker. Exit: nothing; $11AF is set.
    %at($C22C21, $C22C1C)
BattleTakeAttackerLevel:
    phx
    lda.w attack_lender
    bmi .L1
    tax
.L1:
    lda.w fighter_level,x
    sta.w attack_level
    plx
    rts
