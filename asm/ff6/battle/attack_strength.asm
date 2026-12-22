; Raised damage, contests of level, an esper by chance, and the attacks of a controlled enemy.

; @routine C2:370B BattleRaiseDamage
; WHAT IT DOES: Makes damage half as much again for each point counted at $BC.
; HOW: Half of the damage as given is added $BC times, never above 65535, and the count is used up.
; Left alone when bit 5 of $11A2 (defence does not count) and bit 4 of $B3 are both set.
; WAITS: no.
; Entry: a the damage. Exit: the raised damage.
    %at($C2370B, $C23706)
BattleRaiseDamage:
    phy
    ldy.b strength_steps
    beq .L3
    pha
    lda.b act_switches
    asl a
    and.w attack_element
    asl a
    asl a
    asl a
    pla
    bcs .L3
    sta.b battle_scratch_1
    lsr.b battle_scratch_1
.L1:
    clc
    adc.b battle_scratch_1
    bcc .L2
    tdc
    dec a
.L2:
    dey
    bne .L1
    sty.b strength_steps
.L3:
    ply
    rts

; @routine C2:372F BattleMenuForControlled
; WHAT IT DOES: Fills the member's menu with the four attacks of the enemy he controls.
; HOW: The list goes to work RAM through WMDATA, 48 bytes into the member's menu, whose address the
; table at C2:544A gives. Three bytes to an attack: its number from CF:3D00, a byte whose top bit
; says that it cannot be chosen, and how it is aimed. It cannot be chosen when it costs more MP
; than the enemy has. Costs and aims are in the attack data at C4:6AC0, 14 bytes to an attack.
; WAITS: no.
; Entry: x the member, y the enemy. Exit: nothing.
    %at($C2372F, $C2372A)
BattleMenuForControlled:
    phx
    phy
    php
    rep #$31
    lda.l member_menu_places,x
    adc.w #$0030
    sta.l WMADDL
    tyx
    lda.w fighter_mp,x
    inc a
    sta.b battle_scratch_1
    lda.w monster_number_by_slot,x
    asl a
    asl a
    tax
    sep #$20
    tdc
    sta.l WMADDH
    ldy.w #$0004
.L1:
    tdc
    pha
    lda.l control_attacks,x
    sta.l WMDATA
    cmp.b #$FF
    beq .L2
    xba
    lda.b #$0E
    jsr.w BattleMultiplyBytes
    phx
    tax
    lda.l attack_cost,x
    xba
    lda.l attack_records,x
    plx
    sta.b 1,s
    clc
    lda.b battle_scratch_1+1
    bne .L2
    xba
    cmp.b battle_scratch_1
.L2:
    ror a
    sta.l WMDATA
    pla
    sta.l WMDATA
    inx
    dey
    bne .L1
    plp
    ply
    plx
    rts

; @routine C2:3792 BattleLevelContest
; WHAT IT DOES: Decides whether an attack that sets level against level fails, as a sketch or a
; taking of control does.
; HOW: 256 times the attacker's level divided by the target's. Below 256 that is the chance in 256
; to succeed, above it is certain. With c set the target's level counts for two thirds only.
; WAITS: no.
; Entry: x the attacker, y the target, c the relic that helps. Exit: true for a failure.
    %at($C23792, $C2378D)
BattleLevelContest:
    phx
    lda.w fighter_level,y
    bcc .L1
    xba
    lda.b #$AA
    jsr.w BattleMultiplyBytes
    xba
.L1:
    pha
    tdc
    lda.w fighter_level,x
    xba
    plx
    jsr.w BattleDivide
    pha
    clc
    xba
    bne .L2
    jsr.w BattleRandomByte
    cmp.b 1,s
.L2:
    pla
    plx
    rts

; @routine C2:37DC BattleRandomEsper
; WHAT IT DOES: Picks one of the espers' attacks by chance.
; HOW: They are $36 and on. Two of them, $41 and $42, are never picked.
; WAITS: no.
; Entry: nothing. Exit: the attack.
    %at($C237DC, $C237D7)
BattleRandomEsper:
    lda.b #$19
    jsr.w BattleRandomBelow
    cmp.b #$0B
    bcc .L1
    inc a
    inc a
.L1:
    clc
    adc.b #$36
    rts
