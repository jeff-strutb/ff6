; An attack from its aim to its last strike: who is hit, what it costs, what it does.

; @routine C2:3167 BattleStrikeSelf
; WHAT IT DOES: Has a fighter carry out the loaded attack on himself.
; HOW: The target word $B8 becomes his own bit and the aiming bits in $BA keep it so; then as any attack.
; WAITS: no.
; Entry: the fighter, and Y, which goes through. Exit: Y as the last strike left it.
    %at($C23167, $C23162)
BattleStrikeSelf:
    lda.b #$80
    trb.b act_switches_2
    lda.b #$0C
    tsb.b act_aim_bits
    stz.w leave_out_off_ground
    rep #$20
    lda.w battler_bit,x
    sta.b act_targets
    sep #$20

; @routine C2:317B BattleCarryOutAttack
; WHAT IT DOES: Carries out the loaded attack, and again for every strike that is still to come.
; HOW: Each round loads what is struck with: an attack waiting in $3400, or, for a command with weapon in
; $3413, a blow with the hand whose turn it is, which is skipped when that hand holds nothing. Then
; the aim, the announcement, the strength, and the strike itself; if a spell was thrown back at some, it is
; played a second time against its casters. $3A70 counts the strikes left; while there are any, the original
; puts its own address on the stack and returns into itself. Attacks that cost magic points fail for the
; mute and for imps. An attack can come from another fighter, in $3417.
; WAITS: no.
; Entry: A, of which the high half goes on, the attacker, Y. Exit: $3A83 in the low half of A, what was
; left in the high; Y as the last strike left it.
    %at($C2317B, $C23176)
BattleCarryOutAttack:
    phx
    lda.b strength_steps+1
    sta.b strength_steps
    lda.b #$FF
    sta.w golem_shields
    sta.w dog_shields
    lda.w attack_waiting
    inc a
    bne .L2
    lda.w blow_command
    bmi .L2
    sta.b act_shown_kind
    jsr.w BattleLoadCommand
    lda.w strikes_left
    inc a
    lsr a
    jsr.w BattleLoadWeapon
    lda.w attack_power
    bne .L1
    jmp.w .L14
.L1:
    lda.b act_shown_kind
    cmp.b #$06
    bne .L2
    lda.b #$A4
    sta.w attack_effect
.L2:
    jsr.w BattleTakeFollowingSpell
    lda.b #$20
    trb.b act_switches
    beq .L3
    bit.w attack_flags_2
    bne .L4
.L3:
    lda.b #$04
    tsb.b act_aim_bits
.L4:
    lda.b act_targets
    ora.b act_targets+1
    bne .L5
    lda.b #$04
    bit.b act_switches_2
    beq .L5
    trb.b act_aim_bits
.L5:
    lda.w targets_as_aimed
    bmi .L6
    lda.b #$40
    tsb.b act_aim_bits
.L6:
    lda.b act_switches_2
    lsr a
    bcs .L7
    lda.b #$04
    tsb.b act_aim_bits
    stz.b act_targets
    stz.b act_targets+1
.L7:
    jsr.w BattleShowAttackName
    lda.w attack_lender
    bmi .L8
    tax
.L8:
    lda.w command_given
    cmp.b #$1E
    bne .L9
    stz.b act_targets
    stz.b act_targets+1
    lda.b #$04
    sta.b act_aim_bits
.L9:
    lda.w attack_mp_cost
    beq .L11
    lda.w fighter_states_1+1,x
    bit.b #$08
    bne .L10
    lda.w fighter_states_1,x
    bit.b #$20
    beq .L11
    lda.w attack_used
    cmp.b #$23
    beq .L11
.L10:
    txa
    lsr a
    xba
    lda.b #$0E
    jsr.w BattleOrderAddWord
    bra .L14
.L11:
    jsr.w BattleRunicCatchesSpell
    jsr.w BattleDoomedAttackerDies
    jsr.w BattlePowerOfAttack
    jsr.w BattleDamageRelics
    rep #$20
    jsr.w BattleStrikeTargets
    lda.w attack_flags_1
    lsr a
    bcs .L12
    lda.b act_record_bounced
    beq .L12
    jsr.w BattleBounceAttack
.L12:
    lda.w targets_kept
    sta.b act_targets
    sep #$20
    jsr.w BattleSettleStates
    jsr.w BattleWeaponSpellMayFollow
    lda.w act_message
    cmp.b #$FF
    beq .L13
    xba
    lda.b #$02
    jsr.w BattleOrderAddWord
    lda.b #$FF
    sta.w act_message
.L13:
    lda.w attack_flags_4
    bit.b #$02
    beq .L14
    cpx.b #$08
    bcc .L14
    lda.b act_shown_number
    xba
    lda.b #$02
    jsr.w BattleOrderAddWord
.L14:
    lda.b #$FF
    sta.w damage_varies
    sta.w targets_as_aimed
    sta.w misses_shown
    lda.w dog_shields
    bmi .L15
    sta.w dog_answers_for
.L15:
    plx
    dec.w strikes_left
    bmi .L16
if !JP == 0
    pea.w $317A
else
    pea.w $3175
endif
.L16:
    rts

; @routine C2:3292 BattleStrikeTargets
; WHAT IT DOES: One strike at all its targets: the cost, who is missed, how hard it is, and its effect on
; each.
; HOW: Targets are settled first, then the cost in $3A4C is paid from the attacker's magic points; if they
; do not reach, nothing happens but the failure being shown. Strength starts from $11B0: halved for more
; than one target and from the back row unless the attack takes no notice of it, then half of it on top for
; each step in $BC. Steps come from morphing (2), being berserk with a physical blow (1), a monster's
; special attack, and a hard strike (2): one in 32 for blows that can have it, always when $B3 says so
; or for a certain monster as an imp. Targets that are missed leave $A4; the rest are worked through
; one by one, and those on whom nothing took hold come back into it as if missed at the end.
; WAITS: no.
; Entry: the attacker. Exit: nothing.
    %at($C23292, $C2328D)
BattleStrikeTargets:
    stz.w targets_missed
    stz.w struck_in_back
    jsr.w BattleActRecordClear
    jsr.w BattleTargetsSettle
    phx
    lda.b act_targets
    jsr.w BattleCountBits
    stx.w target_count
    plx
    jsr.w BattleCoverPickGuard
    jsr.w BattleActRecordFill
    jsr.w BattleKeepOrTakeTargets
    lda.w act_mp_cost
    beq .L3
    sec
    lda.w fighter_mp,x
    sbc.w act_mp_cost
    stz.w act_mp_cost
    bcs .L2
    cpx.b #$08
    bcc .L1
    ldy.b #$12
    sty.b act_shown_kind
.L1:
    jsr.w BattleShowAttack
    stz.b act_record_aimed
    stz.b act_record_hit
    lda.w #$0002
    trb.w attack_flags_4
    lda.w #$2802
    jsr.w BattleOrderAddKind
    jmp.w BattleActRecordAdd
.L2:
    sta.w fighter_mp,x
    lda.w #$0080
    ora.w battler_requests,x
    sta.w battler_requests,x
.L3:
    sep #$20
    lda.w announce_kind
    cmp.b #$06
    bne .L10
    phx
    lda.b #$02
    tsb.b act_switches
    lsr a
    tsb.b act_record_flags
    lda.w special_attack_picture,x
    sta.b act_shown_detail
    lda.w special_attack,x
    pha
    asl a
    bpl .L4
    stz.w attack_power
    lda.b #$01
    tsb.w attack_flags_4
.L4:
    bcc .L5
    lda.b #$20
    tsb.w attack_flags_3
.L5:
    pla
    and.b #$3F
    cmp.b #$30
    bcc .L7
    cmp.b #$32
    bcs .L6
    lsr a
    lda.b #$02
    tsb.w attack_flags_3
    bcc .L9
    lda.b #$80
    tsb.w attack_flags_2
    bra .L9
.L6:
    lda.b #$04
    tsb.w attack_flags_3
    lda.b #$17
.L7:
    cmp.b #$20
    bcc .L8
    sbc.b #$20
    adc.b strength_steps
    sta.b strength_steps
    bra .L9
.L8:
    jsr.w BattleBitInTable
    ora.w attack_states,x
    sta.w attack_states,x
.L9:
    plx
.L10:
    lda.b #$40
    tsb.b act_switches
    bne .L11
    lda.b #$25
    xba
    lda.b #$06
    jsr.w BattleOrderAddWord
    jsr.w BattleActRecordAdd
    lda.b #$10
    trb.b act_record_flags
.L11:
    lda.b #$08
    bit.w fighter_states_2+1,x
    beq .L12
    inc.b strength_steps
    inc.b strength_steps
.L12:
    lda.w attack_flags_1
    lsr a
    bcc .L13
    lda.b #$10
    bit.w fighter_states_1+1,x
    beq .L13
    inc.b strength_steps
.L13:
    lda.w attack_flags_1
    bit.b #$40
    bne .L14
    lda.w target_count
    cmp.b #$02
    bcc .L14
    lsr.w attack_strength+1
    ror.w attack_strength
.L14:
    lda.b #$20
    bit.b act_switches_2
    bne .L15
    bit.w fighter_marks_2,x
    beq .L15
    lsr.w attack_strength+1
    ror.w attack_strength
.L15:
    jsr.w BattleMarkBacks
    jsr.w BattleAttackEffect
    rep #$20
    ldy.w strokes_left
    bmi .L16
    rts
.L16:
    ldy.b #$12
.L17:
    lda.w battler_bit,y
    bit.b act_record_hit
    beq .L18
    jsr.w BattleAttackAvoided
    bcc .L18
    trb.b act_record_hit
.L18:
    dey
    dey
    bpl .L17
    sep #$20
    lda.w misses_shown
    bmi .L19
    lda.b act_record_hit
    ora.b act_record_hit+1
    bne .L19
    lda.b #$12
    sta.b act_shown_kind
.L19:
    lda.w empty_act_shown
    bmi .L20
    lda.b act_record_aimed
    ora.b act_record_aimed+1
    bne .L20
    lda.b #$12
    sta.b act_shown_kind
.L20:
    lda.b #$40
    bit.w battler_nature,x
    beq .L21
    lsr a
    bit.w fighter_states_1,x
    bne .L22
.L21:
    lda.b #$02
    bit.b act_switches_2
    beq .L22
    bit.b act_switches
    bne .L23
    bit.b act_aim_bits
    beq .L23
    jsr.w BattleRandomByte
    cmp.b #$08
    bcs .L23
    lda.w target_count
    beq .L23
.L22:
    inc.b strength_steps
    inc.b strength_steps
    lda.b #$20
    tsb.b act_record_flags
.L23:
    jsr.w BattleShowAttack
    rep #$20
    lda.w attack_strength
    jsr.w BattleRaiseDamage
    sta.w attack_strength
    sep #$20
    lda.w attack_flags_2
    asl a
    bpl .L24
    txy
    jsr.w BattleMarkDead
.L24:
    ldy.w controlled_by,x
    bmi .L25
    phx
    tyx
    ldy.w control_whom,x
    jsr.w BattleMenuForControlled
    plx
.L25:
    rep #$20
    ldy.b #$12
.L26:
    lda.w battler_bit,y
    trb.b act_record_hit
    beq .L28
    bit.w struck_in_back
    beq .L27
    inc.b strength_steps
.L27:
    jsr.w BattleRememberAttack
    cpy.w monster_gone_inside
    beq .L28
    stz.w target_missed
    jsr.w BattleMarkStatesOfAttack
    jsr.w BattleHitEffect
    lda.w target_missed
    bne .L28
    lda.w battler_bit,y
    tsb.b act_record_hit
    jsr.w BattleDamageToTarget
.L28:
    dey
    dey
    bpl .L26
    jsr.w BattleDamageTakeAndShow
    jsr.w BattleStragoSeesLore
    lda.b act_record_hit
    bne .L29
    lda.w #$0002
    trb.w attack_flags_4
.L29:
    jmp.w BattleActRecordAdd
