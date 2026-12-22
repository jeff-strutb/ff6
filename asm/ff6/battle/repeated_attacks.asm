; Attacks that turn out otherwise than ordered: bounced, caught, followed by a second one, or fatal.

; @routine C2:3483 BattleBounceAttack
; WHAT IT DOES: Lets every battler whose Reflect turned the attack back throw it at somebody else.
; It also carries the further strokes of attacks that hit several times.
; HOW: The battlers to act are the bits of $A6. The caller hands them over, for the record at $A0
; is wiped here. The damage is halved. Each of them picks a target, and hit, status, special effect
; and damage run as for a first attack. The record at $A0 gets the target of each battler, or of each
; stroke while the counter at $3405 is running; a battler goes again until that counter is below zero.
; WAITS: no.
; Entry: the battlers who throw it back, x the battler whose attack it was. Exit: nothing.
    %at($C23483, $C2347E)
BattleBounceAttack:
    phx
    pha
    jsr.w BattleActRecordClear
    stz.w targets_missed
    sep #$20
    lda.b #$22
    tsb.w attack_flags_2
    lda.b #$40
    sta.b act_aim
    lda.b #$50
    tsb.b act_aim_bits
    lda.b act_shown_number
    sta.w display_order+2
    ldx.w strokes_left
    bmi .L1
    lda.b #$10
    trb.b act_aim_bits
    lda.b #$15
    bra .L2
.L1:
    lda.b #$09
.L2:
    jsr.w BattleOrderAddKind
    lda.b #$FF
    ldy.b #$09
.L3:
    sta.w act_record_flags,y
    dey
    bpl .L3
    rep #$20
    lsr.w attack_strength
    ldy.b #$12
.L4:
    lda.w battler_bit,y
    and.b 1,s
    beq .L7
    tyx
    jsr.w BattleTargetsSettle
    lda.b act_targets
    beq .L7
    phy
    jsr.w BattleSlotOfBit
    phx
    sep #$20
    txa
    lsr a
    tax
    lda.w strokes_left
    bmi .L5
    dec.w strokes_left
    tax
.L5:
    tya
    lsr a
    sta.b act_record_flags,x
    rep #$20
    plx
    jsr.w BattleAttackAvoided
    bcs .L6
    stz.w target_missed
    jsr.w BattleRememberAttack
    jsr.w BattleMarkStatesOfAttack
    jsr.w BattleHitEffect
    lda.w target_missed
    bne .L6
    lda.w battler_bit,x
    tsb.b act_record_throwers
    jsr.w BattleDamageToTarget
.L6:
    ply
    ldx.w strokes_left
    bpl .L4
.L7:
    dey
    dey
    bpl .L4
    pla
    plx
    lda.w #$0010
    bit.b act_aim_bits
    bne .L8
    lda.w battler_bit,x
    sta.b act_record_throwers
    stz.b act_record_blocks
    stz.b act_record_blocks+2
.L8:
    jsr.w BattleDamageTakeAndShow
    jmp.w BattleActRecordAdd

; @routine C2:352B BattleRunicCatchesSpell
; WHAT IT DOES: For attacks with bit 3 of $11A3: looks for battlers who stand ready to catch a spell
; (bits 1 or 2 at $3E4C) and, if any can still act, makes them the targets in place of the chosen ones.
; HOW: Bit 2 of each is taken off, and those free of the bad states are gathered in $EE. The
; attack then only gives them MP: it sets no status and has no special effect, and its power is
; the MP cost at $11A5 divided by their number.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C2352B, $C23526)
BattleRunicCatchesSpell:
    lda.w attack_flags_2
    bit.b #$08
    beq .L3
    stz.b battle_scratch_1
    stz.b battle_scratch_1+1
    ldy.b #$12
.L1:
    lda.w fighter_marks,y
    lsr a
    bcc .L2
    lda.w battler_act_marks,y
    bit.b #$06
    beq .L2
    and.b #$FB
    sta.w battler_act_marks,y
    pea.w $80C0
    pea.w $2210
    jsr.w BattleStatusNoneOf
    bcc .L2
    rep #$20
    lda.w battler_bit,y
    tsb.b battle_scratch_1
    sep #$20
.L2:
    dey
    dey
    bpl .L1
    lda.b battle_scratch_1
    ora.b battle_scratch_1+1
    beq .L3
    phx
    jsr.w BattleKeepOrTakeTargets
    stz.w targets_as_aimed
    rep #$20
    lda.b battle_scratch_1
    sta.b act_targets
    jsr.w BattleCountBits
    stz.w attack_states
    stz.w hand_attack
    lda.w #$2182
    sta.w attack_flags_2
    sep #$20
    lda.b #$60
    sta.w attack_flags_1
    tdc
    lda.w attack_mp_cost
    jsr.w BattleDivide
    sta.w attack_power
    jsr.w BattleClearCasterStrength
    stz.w damage_varies
    lda.b #$40
    trb.b act_switches
    lda.b #$04
    sta.b act_aim_bits
    lda.b #$03
    trb.w attack_flags_4
    stz.w attack_effect
    plx
.L3:
    rts

; @routine C2:363E BattleWeaponSpellMayFollow
; WHAT IT DOES: One time in four, a weapon that can cast a spell gets to cast it after the blow.
; HOW: Bit 6 of $3A89 says the weapon has a spell, its low six bits which one. Not when command
; $16 still has blows to come. The spell's number goes to $3400 and one more blow to $3A70.
; WAITS: no.
; Entry: a, of which only the high byte lives on. Exit: what the last test left in A.
    %at($C2363E, $C23639)
BattleWeaponSpellMayFollow:
    lda.b act_shown_kind
    cmp.b #$16
    bne .L1
    lda.w strikes_left
    bne BattleAttackReturn
.L1:
    lda.w blow_spell
    bit.b #$40
    beq BattleAttackReturn
    xba
    jsr.w BattleRandomByte
    cmp.b #$40
    bcs BattleAttackReturn
    xba
    and.b #$3F
    sta.w attack_waiting
    lda.b #$10
    trb.b act_switches
    inc.w strikes_left

; @routine C2:3665 BattleAttackReturn
; WHAT IT DOES: Nothing: the way out for the routines around it, and the entry in the table of
; attack messages of a kind that is not used.
; HOW: Returns.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C23665, $C23660)
BattleAttackReturn:
    rts

; @routine C2:37EB BattleTakeFollowingSpell
; WHAT IT DOES: If a spell waits at $3400 (cast by a weapon, a Rage, a sketch or an effect), makes
; it the attack to be carried out now.
; HOW: Finds the command the spell belongs to, loads the spell and its caster's strength, and frees
; the waiting place. A spell from a weapon (bit 4 of $B2 clear) keeps its target and can be
; followed whether or not the target lives; unless its data has bit 4 of $11A4 it cannot miss.
; WAITS: no.
; Entry: x the attacker. Exit: nothing.
    %at($C237EB, $C237E6)
BattleTakeFollowingSpell:
    lda.w attack_waiting
    cmp.b #$FF
    beq .L4
    sta.b act_shown_number
    jsr.w BattleCommandOfAttack
    sta.b act_shown_kind
    jsr.w BattleLoadCommand
    jsr.w BattleTakeAttackerStrength
    stz.w attack_mp_cost
    lda.b #$FF
    sta.w attack_waiting
    lda.b #$02
    tsb.b act_switches
    lda.b #$10
    bit.b act_switches
    beq .L1
    stz.w targets_as_aimed
.L1:
    bne .L2
    lda.b #$0C
    trb.w attack_flags_2
    tsb.b act_aim_bits
    lda.b #$40
    sta.b act_aim
    lda.b #$10
    bit.w attack_flags_3
    beq .L2
    stz.w misses_shown
    bra .L3
.L2:
    lda.b #$20
    tsb.w attack_flags_3
.L3:
    lda.b #$02
    tsb.w attack_flags_2
.L4:
    rts

; @routine C2:3838 BattleDoomedAttackerDies
; WHAT IT DOES: Makes this attack the last one of an attacker who is to fall apart when he next moves.
; HOW: Bit 2 of $3205 is clear for such a one. It is set again, and bit 6 of $11A3 tells the attack to
; kill the attacker afterwards.
; WAITS: no.
; Entry: x the attacker. Exit: nothing.
    %at($C23838, $C23833)
BattleDoomedAttackerDies:
    lda.w battler_turn_bits,x
    bit.b #$04
    bne .L1
    ora.b #$04
    sta.w battler_turn_bits,x
    lda.b #$40
    tsb.w attack_flags_2
.L1:
    rts

; @routine C2:385E BattleClearCasterStrength
; WHAT IT DOES: Sets the caster's level and power to zero, so that only the attack's own power counts.
; HOW: Clears $11AF, then $11AE.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C2385E, $C23859)
BattleClearCasterStrength:
    stz.w attack_level
    stz.w attack_stat
    rts

; @routine C2:3865 BattleKeepOrTakeTargets
; WHAT IT DOES: Keeps the targets of an attack for a second one, or takes the kept ones back.
; HOW: With the top bit of $3415 set, the targets at $B8 are kept at $3A30 and added to $3A4E;
; without it, those at $3A30 are the targets again.
; WAITS: no.
; Entry: nothing. Exit: the targets.
    %at($C23865, $C23860)
BattleKeepOrTakeTargets:
    php
    rep #$20
    lda.w damage_varies
    bmi .L1
    lda.w targets_kept
    sta.b act_targets
    bra .L2
.L1:
    lda.b act_targets
    sta.w targets_kept
    tsb.w targets_spare
.L2:
    plp
    rts
