; What a blow does to hit points and magic points, and who steps in front of whom.

; @routine C2:123B BattleCoverPickGuard
; WHAT IT DOES: Lets another battler take a blow in place of the one aimed at.
; HOW: Not when B2 has bit $0002 or nobody is aimed at. First the one that 336C names as
; the target's own guard is tried. Then, if the target is near death, not vanished and
; not held by anyone, all of its side (without itself and the attacker) who carry the
; covering relic (bit 6 of 3C58) are tried. F2 and F4 keep the best guard so far, the one
; with the most hit points; the best one becomes the target in B8. Once one has
; stepped in no other does.
; WAITS: no.
; Entry: attacker; target as the caller has it. Exit: the slot of the one first aimed at.
    %at($C2123B, $C21236)
BattleCoverPickGuard:
    phx
    php
    lda.b act_switches
    bit.w #$0002
    bne .L5
    lda.b act_targets
    beq .L5
    ldy.b #$FF
    sty.b states_to_clear_1
    jsr.w BattleSlotOfBit
    sty.b states_held_1
    stz.b battle_scratch_3
    phx
    ldx.w protected_by,y
    bmi .L1
    jsr.w BattleCoverTryGuard
    jsr.w BattleCoverStepIn
.L1:
    plx
    lda.w fighter_states_1,y
    bit.w #$0200
    beq .L5
    bit.w #$0010
    bne .L5
    lda.w seized_one,y
    bpl .L5
    lda.w #$000F
    cpy.b #$08
    bcc .L2
    lda.w #$3F00
.L2:
    sta.b battle_scratch_2
    lda.w battler_bit,y
    ora.w battler_bit,x
    trb.b battle_scratch_2
    ldx.b #$12
.L3:
    lda.w fight_relics,x
    bit.w #$0040
    beq .L4
    lda.w battler_bit,x
    bit.b battle_scratch_2
    beq .L4
    jsr.w BattleCoverTryGuard
.L4:
    dex
    dex
    bpl .L3
    lda.b battle_scratch_3
    beq .L5
    jsr.w BattleCoverStepIn
.L5:
    plp
    plx
    rts

; @routine C2:12A8 BattleCoverStepIn
; WHAT IT DOES: Puts the guard found in the target's place.
; HOW: Only if there is one and the target still stands there itself. F8 becomes the
; guard, A8 the number of the one saved, and B8 the guard's bit.
; WAITS: no.
; Entry: target, the slot of the one aimed at. Exit: nothing.
    %at($C212A8, $C212A3)
BattleCoverStepIn:
    ldx.b states_to_clear_1
    bmi .L1
    cpy.b states_held_1
    bne .L1
    stx.b states_held_1
    sty.b act_record_covered
    lsr.b act_record_covered
    php
    rep #$20
    lda.w battler_bit,x
    sta.b act_targets
    plp
.L1:
    rts

; @routine C2:12C0 BattleCoverTryGuard
; WHAT IT DOES: Sees whether a battler can stand in for another, and keeps it if it is the best yet.
; HOW: It must be in play, neither hold nor be held by anybody (32B8 and 3358), and be free
; of the states that stop it (wound, stone, vanish, zombie, sleep, muddle, stop, freeze,
; control, hidden). It is then marked in A6, and kept in F2 and F4 if its hit points are at
; least those of the best so far.
; WAITS: no.
; Entry: guard, its slot. Exit: nothing.
    %at($C212C0, $C212BB)
BattleCoverTryGuard:
    php
    rep #$20
    lda.w fighter_marks,x
    lsr a
    bcc .L1
    lda.w control_whom,x
    bpl .L1
    lda.w seized_one,x
    bpl .L1
    lda.w fighter_states_1,x
    bit.w #$A0D2
    bne .L1
    lda.w fighter_states_2,x
    bit.w #$3210
    bne .L1
    lda.w battler_bit,x
    tsb.b act_record_bounced
    lda.w fighter_hp,x
    cmp.b battle_scratch_3
    bcc .L1
    sta.b battle_scratch_3
    stx.b states_to_clear_1
.L1:
    plp
    rts

; @routine C2:12F5 BattleApplyDamage
; WHAT IT DOES: Takes the damage a battler was dealt off its hit points or magic points, or adds the cure.
; HOW: Bit 15 of 11A2 chooses magic points. If something was lost, the attacker is noted
; as the last to hurt this one (32E0 and 327C) unless it was itself, and the target's bit
; leaves 3419.
; WAITS: no.
; Entry: attacker and target, their slots. Exit: nothing.
    %at($C212F5, $C212F0)
BattleApplyDamage:
    phx
    php
    ldx.b #$02
    lda.w attack_flags_1
    bmi .L1
    ldx.b #$00
.L1:
    jsr.w (BattleApplyDamageTable,x)
    sep #$20
    bcc .L2
    lda.b 2,s
    tax
    stx.b battle_scratch_1
    jsr.w BattleRememberAttackerIfNone
    cpy.b battle_scratch_1
    beq .L2
    sta.w hurt_by,y
    lda.w battler_bit,y
    trb.w members_unhurt
.L2:
    plp
    plx
    rts

; @routine C2:1323 BattleChangeHitPoints
; WHAT IT DOES: Changes a battler's hit points by the damage and cure of this act.
; HOW: A gain is added and held to the most it can have; a loss goes on to the next routine.
; WAITS: no.
; Entry: target, its slot. Exit: true if hit points were lost.
    %at($C21323, $C2131E)
BattleChangeHitPoints:
    jsr.w BattleNetChange
    beq BattleNothingLost
    bcc BattleLoseHitPoints
    clc
    adc.w fighter_hp,y
    bcs .L1
    cmp.w fighter_hp_most,y
    bcc .L2
.L1:
    lda.w fighter_hp_most,y
.L2:
    sta.w fighter_hp,y

; @routine C2:133B BattleNothingLost
; WHAT IT DOES: Tells that nothing was lost.
; HOW: Clears the carry and returns.
; WAITS: no.
; Entry: nothing. Exit: false.
    %at($C2133B, $C21336)
BattleNothingLost:
    clc

; @routine C2:133C BattleDamageReturn
; WHAT IT DOES: Nothing: the return that the damage routines share.
; HOW: Returns.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C2133C, $C21337)
BattleDamageReturn:
    rts

; @routine C2:133D BattleLoseHitPoints
; WHAT IT DOES: Takes a loss off a battler's hit points, and lets it fall at nothing.
; HOW: The loss comes as a negative number; its complement, one less than the loss, and
; the borrow that comes in make up the whole loss again.
; WAITS: no.
; Entry: change, the negative change; target, its slot; no_borrow, false from the one
; place that comes here. Exit: true.
    %at($C2133D, $C21338)
BattleLoseHitPoints:
    eor.w #$FFFF
    sta.b battle_scratch_1
    lda.w fighter_hp,y
    sbc.b battle_scratch_1
    sta.w fighter_hp,y
    beq BattleFall
    bcs BattleDamageReturn
    bra BattleFall

; @routine C2:1350 BattleChangeMagicPoints
; WHAT IT DOES: Changes a battler's magic points by the damage and cure of this act.
; HOW: A gain is held to the most it can have, a loss to nothing. One that dies without
; magic points (bit 0 of 3C95) falls when they are gone. Bit 7 of 3204 is set for the
; target when there was any change.
; WAITS: no.
; Entry: target, its slot. Exit: true if magic points were lost.
    %at($C21350, $C2134B)
BattleChangeMagicPoints:
    jsr.w BattleNetChange
    beq BattleNothingLost
    bcc .L3
    clc
    adc.w fighter_mp,y
    bcs .L1
    cmp.w fighter_mp_most,y
    bcc .L2
.L1:
    lda.w fighter_mp_most,y
.L2:
    sta.w fighter_mp,y
    clc
    bra .L6
.L3:
    eor.w #$FFFF
    sta.b battle_scratch_1
    lda.w fighter_mp,y
    sbc.b battle_scratch_1
    sta.w fighter_mp,y
    beq .L4
    bcs .L6
.L4:
    tdc
    sta.w fighter_mp,y
    lda.w battler_nature,y
    lsr a
    bcc .L5
    jsr.w BattleFall
.L5:
    sec
.L6:
    lda.w #$0080
    jmp.w BattlePutRightLater

; @routine C2:1390 BattleFall
; WHAT IT DOES: Makes a battler fall: no hit points, and the wound state to be set.
; HOW: 3A89 (the weapon's own spell) is emptied too. A zombie is only left without hit points.
; WAITS: no.
; Entry: target, its slot. Exit: true.
    %at($C21390, $C2138B)
BattleFall:
    sec
    tdc
    tax
    stx.w blow_spell
    sta.w fighter_hp,y
    lda.w fighter_states_1,y
    bit.w #$0002
    bne BattleDamageReturn
    lda.w #$0080
    jmp.w BattleStatusGive

; @routine C2:13A7 BattleNetChange
; WHAT IT DOES: Works out a battler's cure less its damage.
; HOW: 33D0 holds the damage and 33E4 the cure, $FFFF meaning none. Damage to one that
; 3A3C protects is made nothing, in the table too. Unless bit 7 of both 3A82 and 3A83 is
; set, the blow landed on something else and no damage counts.
; WAITS: no.
; Entry: target, its slot. Exit: a the change; c true if it is not a loss; z true if it is none.
    %at($C213A7, $C213A2)
BattleNetChange:
    lda.w damage_waiting,y
    inc a
    beq .L2
    lda.w battler_bit,y
    bit.w safe_from_damage
    beq .L1
    tdc
    sta.w damage_waiting,y
.L1:
    lda.w damage_waiting,y
.L2:
    sta.b battle_scratch_1
    lda.w unused_before_golem_shields
    and.w golem_shields
    bmi .L3
    stz.b battle_scratch_1
.L3:
    lda.w healing_waiting,y
    inc a
    beq .L4
    dec a
.L4:
    sec
    sbc.b battle_scratch_1
    rts

; @routine C2:14AD BattleMarkBacks
; WHAT IT DOES: Marks whom a physical blow would strike in the back.
; HOW: Only for physical attacks, and only in the two formations where one side stands on
; both sides of the other: 3 for an attacking character, 2 for an attacking monster. 2F50
; and 2F51 say which way each character and monster looks. A target is marked in 3A55
; (monsters) or 3A54 (characters) when the attacker's bit and its own make nothing left.
; WAITS: no.
; Entry: attacker, its slot. Exit: the carry as the last compare left it.
    %at($C214AD, $C214A8)
BattleMarkBacks:
    lda.w attack_flags_1
    lsr a
    bcc .L8
    cpx.b #$08
    bcs .L4
    lda.w sides_stand
    cmp.b #$03
    bne .L8
    lda.w battler_bit,x
    and.w members_facing_bits
    sta.b battle_scratch_1
    ldy.b #$0A
.L1:
    lda.b battle_scratch_1
    xba
    lda.w battler_bit+9,y
    bit.w enemies_facing_bits
    beq .L2
    xba
    eor.w battler_bit,x
    xba
.L2:
    xba
    bne .L3
    xba
    tsb.w struck_in_back+1
.L3:
    dey
    dey
    bpl .L1
    bra .L8
.L4:
    lda.w sides_stand
    cmp.b #$02
    bne .L8
    lda.w battler_bit+1,x
    and.w enemies_facing_bits
    sta.b battle_scratch_1
    ldy.b #$06
.L5:
    lda.b battle_scratch_1
    xba
    lda.w battler_bit,y
    bit.w members_facing_bits
    beq .L6
    xba
    eor.w battler_bit+1,x
    xba
.L6:
    xba
    bne .L7
    xba
    tsb.w struck_in_back
.L7:
    dey
    dey
    bpl .L5
.L8:
    rts

; The jump table of BattleApplyDamage.
    %at($C2131F, $C2131A)
BattleApplyDamageTable:
    dw lo16(BattleChangeHitPoints)
    dw lo16(BattleChangeMagicPoints)
