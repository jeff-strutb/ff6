; From an attack's damage to what one target takes: defence, elements, draining, and the sums.

; @routine C2:0B83 BattleDamageToTarget
; WHAT IT DOES: Works out what an attack does to one target and adds it to what he takes or gets
; back.
; HOW: Nothing for an attack without strength ($11A6). The damage goes to $F0 and is changed by the
; target's elements; bit 0 of $F2 says that it heals. A petrified target takes 0. An attack with
; flag 8 of $11A2 acts otherwise on the undead: on those who are so by nature (bit 7 of $3C95)
; nothing at all comes of it if it brings death or zombies, and it does not heal; and on them and
; on zombies a drain is turned round. With special effect 4 at $11A9 the damage also depends on the
; attacker's hit points.
; WAITS: no.
; Entry: X the attacker, Y the target. Exit: nothing.
    %at($C20B83, $C20B7B)
BattleDamageToTarget:
    php
    sep #$20
    lda.w attack_power
    bne .L1
    jmp.w .L13
.L1:
    lda.w attack_flags_3
    bmi .L2
    jsr.w BattleDamageDefended
    bra .L3
.L2:
    jsr.w BattleDamageFraction
.L3:
    stz.b battle_scratch_3
    lda.w fighter_states_1,y
    asl a
    bmi .L8
    lda.w attack_flags_3
    sta.b battle_scratch_3
    lda.w attack_flags_1
    bit.b #$08
    beq .L6
    lda.w battler_nature,y
    bpl .L4
    lda.w attack_states
    bit.b #$82
    bne .L13
    stz.b battle_scratch_3
    bra .L5
.L4:
    lda.w fighter_states_1,y
    bit.b #$02
    beq .L6
.L5:
    lda.w attack_flags_3
    bit.b #$02
    beq .L6
    lda.b battle_scratch_3
    eor.b #$01
    sta.b battle_scratch_3
.L6:
    lda.w attack_element
    beq .L11
    lda.w elements_switched_off
    eor.b #$FF
    and.w attack_element
    beq .L8
    lda.w elements_absorbed,y
    bit.w attack_element
    beq .L7
    lda.b battle_scratch_3
    eor.b #$01
    sta.b battle_scratch_3
    bra .L11
.L7:
    lda.w elements_without_effect,y
    bit.w attack_element
    beq .L9
.L8:
    stz.b battle_scratch_2
    stz.b battle_scratch_2+1
    bra .L11
.L9:
    lda.w elements_halved,y
    bit.w attack_element
    beq .L10
    lsr.b battle_scratch_2+1
    ror.b battle_scratch_2
    bra .L11
.L10:
    lda.w elements_doubled,y
    bit.w attack_element
    beq .L11
    lda.b battle_scratch_2+1
    bmi .L11
    asl.b battle_scratch_2
    rol.b battle_scratch_2+1
.L11:
    lda.w attack_effect
    cmp.b #$04
    bne .L12
    jsr.w BattleDamageByHealth
.L12:
    jsr.w BattleDamageCount
.L13:
    plp
    rts

; @routine C2:0C2D BattleDamageCount
; WHAT IT DOES: Enters the damage for the target, and for a drain the other way round for the
; attacker. A weapon's blow also wakes and clears the head of the one it hits.
; HOW: Only if no guard ($3A82, $3A83) stands before the target does a blow end sleep and
; confusion, by putting those he has into $3DFD (unless the attack itself gives them), and mark his
; Control to end; a zombie's blow may poison or darken. The carry that comes to the mark for the
; attacker's last target is whether the attack is a blow, or after a zombie's blow whether that
; gave neither poison nor darkness: nobody made it for this purpose.
; WAITS: no.
; Entry: X the attacker, Y the target. Exit: nothing.
    %at($C20C2D, $C20C25)
BattleDamageCount:
    lda.w attack_flags_1
    lsr a
    bcc .L2
    lda.w golem_shields
    and.w dog_shields
    bpl .L2
    lda.w fighter_states_1,x
    bit.b #$02
    beq .L1
    jsr.w BattleZombieTouch
.L1:
    lda.w attack_states+1
    eor.b #$A0
    and.b #$A0
    and.w fighter_states_1+1,y
    ora.w states_clear_marked_1+1,y
    sta.w states_clear_marked_1+1,y
    lda.w controlled_by,y
    ora.b #$80
    sta.w controlled_by,y
.L2:
    lda.w attack_flags_3
    bit.b #$02
    beq .L3
    jsr.w BattleDrainLimit
    phx
    phy
    phy
    txy
    plx
    jsr.w BattleRememberAttackerIfNone
    sec
    jsr.w BattleDamageAdd
    ply
    plx
.L3:
    clc

; @routine C2:0C76 BattleDamageAdd
; WHAT IT DOES: Adds the damage at $F0 to what a battler takes, or to what he gets back.
; HOW: The two sums are at $33D0 and 20 bytes on; $FFFF stands for none yet, and 9999 is the most. The
; carry turns the meaning round: with it set (the attacker's side of a drain) what harms the target
; heals.
; WAITS: no.
; Entry: Y the battler, the carry as said; A only its other bits, which do nothing. Exit: A's low byte
; the sum's.
    %at($C20C76, $C20C6E)
BattleDamageAdd:
    phy
    php
    rol a
    eor.b battle_scratch_3
    lsr a
    bcc .L1
    tya
    adc.b #$13
    tay
.L1:
    rep #$20
    lda.w damage_waiting,y
    inc a
    beq .L2
    dec a
.L2:
    clc
    adc.b battle_scratch_2
    bcs .L3
    cmp.w #$2710
    bcc .L4
.L3:
    lda.w #$270F
.L4:
    sta.w damage_waiting,y
    plp
    ply
    rts

; @routine C2:0C9E BattleDamageDefended
; WHAT IT DOES: The damage that is left after chance, the target's defence, and his state.
; HOW: Starts from $11B0; with $3414 at 0 nothing more is done. Each step is damage * factor / 256
; + 1: a random one from 224 to 255; then, unless the attack ignores defence, 255 less the defence
; ($3BB8 for blows, $3BB9 for magic; behind a guard 192 counts as the defence); then 170 for Safe
; against blows or Shell against magic. A blow is halved for one who defends and halved again for
; one in the back row, magic for one who is morphed. Members halve what they do to members, except
; by healing. Last comes the attacker's rise for each step of $BC. An attack on magic points ($11A3
; bit 7) counts as magic.
; WAITS: no.
; Entry: X the attacker, Y the target. Exit: nothing; the damage at $F0.
    %at($C20C9E, $C20C96)
BattleDamageDefended:
    php
    rep #$20
    lda.w attack_strength
    sta.b battle_scratch_2
    sep #$20
    lda.w damage_varies
    bne .L1
    jmp.w .L12
.L1:
    jsr.w BattleRandomByte
    ora.b #$E0
    sta.b scaled_product
    jsr.w BattleDamageScale
    clc
    lda.w attack_flags_2
    bmi .L2
    lda.w attack_flags_1
    lsr a
.L2:
    lda.w attack_flags_1
    bit.b #$20
    bne .L10
    php
    lda.w fighter_defences+1,y
    bcc .L3
    lda.w fighter_defences,y
.L3:
    inc a
    beq .L5
    xba
    lda.w golem_shields
    and.w dog_shields
    bmi .L4
    lda.b #$C1
    xba
.L4:
    xba
    dec a
    eor.b #$FF
.L5:
    sta.b scaled_product
    jsr.w BattleDamageScale
    lda.b 1,s
    lsr a
    lda.w fighter_states_2,y
    bcs .L6
    asl a
.L6:
    asl a
    bpl .L7
    lda.b #$AA
    sta.b scaled_product
    jsr.w BattleDamageScale
.L7:
    plp
    bcc .L9
    lda.w fighter_marks_2,y
    bit.b #$02
    beq .L8
    lsr.b battle_scratch_2+1
    ror.b battle_scratch_2
.L8:
    bit.b #$20
    beq .L10
    lsr.b battle_scratch_2+1
    ror.b battle_scratch_2
    bra .L10
.L9:
    lda.w fighter_states_2+1,y
    bit.b #$08
    beq .L10
    lsr.b battle_scratch_2+1
    ror.b battle_scratch_2
.L10:
    rep #$20
    lda.w attack_flags_3
    lsr a
    bcs .L11
    cpy.b #$08
    bcs .L11
    cpx.b #$08
    bcs .L11
    lsr.b battle_scratch_2
.L11:
    lda.b battle_scratch_2
    jsr.w BattleRaiseDamage
    sta.b battle_scratch_2
.L12:
    plp
    rts

; @routine C2:0D3D BattleDamageScale
; WHAT IT DOES: Multiplies the damage at $F0 by a fraction of 256 and adds 1.
; HOW: The factor is at $E8.
; WAITS: no.
; Entry: nothing. Exit: nothing; the damage at $F0.
    %at($C20D3D, $C20D35)
BattleDamageScale:
    php
    rep #$20
    lda.b battle_scratch_2
    jsr.w BattleScaleBy256th
    inc a
    sta.b battle_scratch_2
    plp
    rts

; @routine C2:0D4A BattleDamageRelics
; WHAT IT DOES: Adds what the attacker's relics give to the damage: a quarter or a half more.
; HOW: Not when healing. The flags are the word at $3C44. For a blow, flag 1 of its low byte gives a
; quarter; for magic, flag 2 of the low byte gives a half, or else flag 2 of the high byte a quarter.
; $FFFF is the most. An attack on magic points counts as magic.
; WAITS: no.
; Entry: X the attacker. Exit: nothing.
    %at($C20D4A, $C20D42)
BattleDamageRelics:
    php
    lda.w attack_flags_3
    lsr a
    bcs .L5
    lda.w attack_flags_2
    bmi .L1
    lda.w attack_flags_1
    lsr a
.L1:
    rep #$20
    lda.w attack_strength
    sta.b battle_scratch_1
    lda.w damage_relics,x
    sep #$20
    bcs .L2
    bit.b #$02
    bne .L3
    xba
    lsr a
.L2:
    lsr a
    bcc .L5
    lsr.b battle_scratch_1+1
    ror.b battle_scratch_1
.L3:
    rep #$20
    lda.b battle_scratch_1
    lsr a
    clc
    adc.w attack_strength
    bcc .L4
    tdc
    dec a
.L4:
    sta.w attack_strength
.L5:
    plp
    rts

; @routine C2:0D87 BattleDamageFraction
; WHAT IT DOES: The damage of an attack that takes a share of the target's hit or magic points.
; HOW: The share is $11A6 sixteenths, of what the target has less what he is already taking, or,
; for command 1 and attacks with flag 4 of $11A2, of the most he can have. It is at least 1.
; WAITS: no.
; Entry: Y the target. Exit: nothing; the damage at $F0.
    %at($C20D87, $C20D7F)
BattleDamageFraction:
    phx
    phy
    php
    rep #$20
    lda.w damage_waiting,y
    inc a
    beq .L1
    dec a
.L1:
    sta.b battle_scratch_1
    sep #$20
    jsr.w BattleRowsForPoints
    lda.w attack_power
    sta.b scaled_product
    lda.b act_shown_kind
    cmp.b #$01
    beq .L2
    lda.w attack_flags_1
    lsr a
    lsr a
    lsr a
.L2:
    rep #$20
    bcs .L3
    sec
    lda.w fighter_hp,y
    sbc.b battle_scratch_1
    bcs .L4
    tdc
    bra .L4
.L3:
    lda.w fighter_hp_most,y
.L4:
    jsr.w BattleTakeSixteenths
    pha
    pla
    bne .L5
    inc a
.L5:
    sta.b battle_scratch_2
    plp
    ply
    plx
    rts

; @routine C2:0DCB BattleTakeSixteenths
; WHAT IT DOES: A number of sixteenths of a value.
; HOW: The 24-bit product with $E8, shifted right four times.
; WAITS: no.
; Entry: A the value, $E8 how many sixteenths. Exit: A.
    %at($C20DCB, $C20DC3)
BattleTakeSixteenths:
    jsr.w BattleScaleBy256th
    lda.w #$0003

; @routine C2:0DD1 BattleProductShift
; WHAT IT DOES: Divides the last 24-bit product by a power of two.
; HOW: Shifts $EA into the word at $E8, one time more than asked; only $EA is written back.
; WAITS: no.
; Entry: A how many shifts less one. Exit: A the low word.
    %at($C20DD1, $C20DC9)
BattleProductShift:
    phx
    tax
    lda.b scaled_product
.L1:
    lsr.b scaled_product+2
    ror a
    dex
    bpl .L1
    plx
    rts

; @routine C2:0DDD BattleRowsForPoints
; WHAT IT DOES: Points attacker and target at their magic points instead of their hit points, if
; that is what the attack is after.
; HOW: The tables lie 20 bytes apart; bit 7 of $11A3 is the flag.
; WAITS: no.
; Entry: X and Y two battlers. Exit: X and Y their rows.
    %at($C20DDD, $C20DD5)
BattleRowsForPoints:
    lda.w attack_flags_2
    bpl .L1
    tya
    clc
    adc.b #$14
    tay
    txa
    clc
    adc.b #$14
    tax
.L1:
    rts

; @routine C2:0DED BattleDrainLimit
; WHAT IT DOES: Limits a drain to what the one drained has, and, with bit 15 of the word at $B1
; set, to what the other can still take.
; HOW: Not if bit 7 of $3414 is clear. Bit 0 of $F2 turns the two round.
; WAITS: no.
; Entry: X the attacker, Y the target. Exit: A the last byte looked at.
    %at($C20DED, $C20DE5)
BattleDrainLimit:
    phx
    phy
    php
    jsr.w BattleRowsForPoints
    lda.w damage_varies
    bpl .L3
    rep #$20
    lda.b battle_scratch_3
    lsr a
    bcc .L1
    phx
    tyx
    ply
.L1:
    lda.w fighter_hp,y
    cmp.b battle_scratch_2
    bcs .L2
    sta.b battle_scratch_2
.L2:
    lda.b battle_marks
    bpl .L3
    txy
    sec
    lda.w fighter_hp_most,y
    sbc.w fighter_hp,y
    cmp.b battle_scratch_2
    bcs .L3
    sta.b battle_scratch_2
.L3:
    plp
    ply
    plx

; @routine C2:0E20 BattleDrainDone
; WHAT IT DOES: Nothing: the return that two routines share.
; HOW: A bare return.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C20E20, $C20E18)
BattleDrainDone:
    rts

; @routine C2:0E21 BattleZombieTouch
; WHAT IT DOES: A zombie's blow may poison the one it hits, or darken his eyes.
; HOW: One time in 16 poison, one time in 16 darkness.
; WAITS: no.
; Entry: Y the target. Exit: the carry set when he got neither.
    %at($C20E21, $C20E19)
BattleZombieTouch:
    jsr.w BattleRandomByte
    cmp.b #$10
    bcs .L1
    lda.b #$04
    bra BattleStatusGive
.L1:
    cmp.b #$20
    bcs BattleDrainDone
    lda.b #$01

; @routine C2:0E32 BattleStatusGive
; WHAT IT DOES: Enters statuses that a battler is to get from this attack.
; HOW: Adds the bits to $3DD4, the first of the four bytes; with A 16 bits wide, to the first two.
; WAITS: no.
; Entry: A the statuses, Y the battler. Exit: nothing.
    %at($C20E32, $C20E2A)
BattleStatusGive:
    ora.w states_set_marked_1,y
    sta.w states_set_marked_1,y
    rts

; @routine C2:0E39 BattleDamageByHealth
; WHAT IT DOES: The damage of a weapon that is the stronger the more hit points its bearer has, and
; which look the blow has.
; HOW: The factor is (hit points / 256 + 1) * level / (most hit points / 256 + 1), its low byte;
; the damage is multiplied by it, divided by 64, and 1 added. From 501 on the blow's picture at $B7
; is $5B, from 1001 on $5C, and the display's line is written.
; WAITS: no.
; Entry: X the attacker. Exit: nothing; the damage at $F0.
    %at($C20E39, $C20E31)
BattleDamageByHealth:
    php
    phx
    phy
    txy
    lda.w fighter_hp+1,y
    inc a
    xba
    lda.w fighter_level,y
    jsr.w BattleMultiplyBytes
    ldx.w fighter_hp_most+1,y
    inx
    jsr.w BattleDivide
    sta.b scaled_product
    rep #$20
    lda.b battle_scratch_2
    jsr.w BattleScaleBy256th
    lda.w #$0005
    jsr.w BattleProductShift
    inc a
    sta.b battle_scratch_2
    cmp.w #$01F5
    bcc .L2
    ldx.b #$5B
    cmp.w #$03E9
    bcc .L1
    inx
.L1:
    stx.b act_shown_detail
    jsr.w BattleShowAttackInstead
.L2:
    ply
    plx
    plp
    rts
