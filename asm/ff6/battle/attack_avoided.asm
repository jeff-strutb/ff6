; Whether an attack misses the battler it is aimed at.

; @routine C2:220D BattleAttackAvoided
; WHAT IT DOES: Decides whether an attack misses one battler.
; HOW: In turn: one who has vanished is missed by blows and never by magic, unless the
; attack goes by level, which ends the state; Reflect throws back what can be thrown back;
; instant death fails against the protected, and some attacks against the undead; a plain
; Fight or Capture at one single character may be taken by his dog (even chance) or by
; the golem; attacks that never miss hit; those by level hit when the level divides evenly
; by the hit rate; those by stamina have their own roll; the rest set hit rate times block
; against a number up to 99, with a rate of $FF, a blow in the back, and a target asleep,
; stopped, stone or frozen always hit. Images take a blow and go in one case of four.
; An original bug: the carry that should tell a blow from magic is lost on the way, so
; the block against magic is always the one used, and blindness and the like never count.
; WAITS: no.
; Entry: attacker, its slot; target. Exit: true if it misses.
    %at($C2220D, $C22208)
BattleAttackAvoided:
    pha
    phx
    clc
    php
    sep #$20
    stz.b states_to_set_2
    lda.b act_switches_2
    bpl .L2
    lda.w fighter_states_1,y
    bit.b #$10
    beq .L2
    lda.w attack_flags_3
    asl a
    bmi .L1
    lda.w attack_flags_1
    lsr a
    jmp.w .L9
.L1:
    lda.w states_clear_marked_1,y
    ora.b #$10
    sta.w states_clear_marked_1,y
.L2:
    lda.w attack_flags_2
    bit.b #$02
    bne .L3
    lda.w fighter_states_2,y
    bpl .L3
    rep #$20
    lda.w battler_bit,y
    tsb.b act_record_bounced
    jmp.w .L13
.L3:
    lda.w attack_flags_1
    bit.b #$02
    beq .L4
    lda.w fighter_marks_2,y
    bit.b #$04
    bne .L10
.L4:
    lda.w attack_flags_1
    bit.b #$04
    beq .L5
    lda.w fighter_states_1,y
    eor.w battler_nature,y
    bpl .L10
.L5:
    lda.b act_shown_kind
    cmp.b #$00
    beq .L6
    cmp.b #$06
    bne .L8
.L6:
    lda.w attack_effect
    bne .L8
    lda.w target_count
    cmp.b #$01
    bne .L8
    cpy.b #$08
    bcs .L8
    lda.w fighter_states_2+1,y
    asl a
    bpl .L7
    jsr.w BattleTossCoin
    bcc .L7
    lda.b #$40
    sta.b states_to_set_2
    bra .L10
.L7:
    lda.w golem_hit_points
    ora.w golem_hit_points+1
    beq .L8
    lda.b #$20
    sta.b states_to_set_2
    bra .L10
.L8:
    lda.w attack_flags_3
    bit.b #$20
    bne .L14
    bit.b #$40
    bne .L15
    bit.b #$10
    beq .L16
    jsr.w BattleRollStaminaGuard
.L9:
    bcc .L14
.L10:
    lda.w fighter_states_1,y
    bit.b #$1A
    bne .L12
    cpy.b #$08
    bcs .L12
    jsr.w BattlePickGuard
    cmp.b #$06
    bcc .L12
    ldx.b #$03
.L11:
    stz.w attack_states,x
    dex
    bpl .L11
    bra .L14
.L12:
    lda.b #$02
    tsb.b act_switches
    stz.w blow_spell
    lda.w misses_shown
    beq .L13
    rep #$20
    lda.w battler_bit,y
    tsb.w targets_missed
.L13:
    plp
    sec
    php
.L14:
    plp
    plx
    pla
    rts
.L15:
    ldx.w attack_hit_rate
    tdc
    lda.w fighter_level,y
    jsr.w BattleDivide
    txa
    bne .L12
    bra .L14
.L16:
    pea.w $8040
    pea.w $0210
    jsr.w BattleStatusNoneOf
    bcc .L14
    rep #$20
    lda.w battler_bit,y
    bit.w struck_in_back
    sep #$20
    bne .L14
    lda.w attack_hit_rate
    cmp.b #$FF
    beq .L14
    sta.b battle_scratch_1
    lda.w attack_flags_1
    lsr a
    bcc .L17
    lda.w battler_act_marks,y
    lsr a
    bcs .L14
    lda.w fighter_states_1+1,y
    bit.b #$04
    beq .L17
    jsr.w BattleRandomByte
    cmp.b #$40
    bcs .L12
    lda.w states_clear_marked_1+1,y
    ora.b #$04
    sta.w states_clear_marked_1+1,y
    bra .L12
.L17:
    lda.w evasion_let_through,y
    bcs .L18
    lda.w magic_let_through,y
.L18:
    pha
    bcc .L23
    lda.w fighter_states_1,x
    lsr a
    bcc .L19
    lsr.b battle_scratch_1
.L19:
    lda.w fight_relics,y
    bit.b #$04
    beq .L20
    lsr.b battle_scratch_1
.L20:
    pea.w $2003
    pea.w $0404
    jsr.w BattleStatusNoneOf
    bcs .L22
    lda.b battle_scratch_1
    lsr a
    lsr a
    adc.b battle_scratch_1
    bcc .L21
    lda.b #$FF
.L21:
    sta.b battle_scratch_1
.L22:
    pea.w $4204
    pea.w $0008
    jsr.w BattleStatusNoneOf
    bcs .L23
    lda.b battle_scratch_1
    lsr.b battle_scratch_1
    lsr.b battle_scratch_1
    sec
    sbc.b battle_scratch_1
    sta.b battle_scratch_1
.L23:
    pla
    xba
    lda.b battle_scratch_1
    jsr.w BattleMultiplyBytes
    xba
    sta.b battle_scratch_1
    lda.b #$64
    jsr.w BattleRandomBelow
    cmp.b battle_scratch_1
    jmp.w .L9
