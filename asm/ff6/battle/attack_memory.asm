; What battlers remember of who struck them and with what, and what Strago learns from it.

; @routine C2:35E3 BattleRememberAttack
; WHAT IT DOES: Writes down for a target who attacked it and how, for scripts that answer attacks.
; HOW: For each thing that counts there is a byte with the thing at $3D48 and on, and one with the
; attacker at $3290 and on: the command, the spell and the item if there were any, the element.
; WAITS: no.
; Entry: x the attacker, y the target. Exit: nothing.
    %at($C235E3, $C235DE)
BattleRememberAttack:
    php
    sep #$30
    jsr.w BattleRememberAttacker
    txa
    sta.w attacked_by,y
    lda.w command_given
    sta.w suffered_command,y
    lda.w attack_used
    cmp.b #$FF
    beq .L1
    sta.w suffered_attack,y
    txa
    sta.w spelled_by,y
.L1:
    lda.w item_used
    cmp.b #$FF
    beq .L2
    sta.w suffered_item,y
    txa
    sta.w item_used_by,y
.L2:
    lda.w attack_element
    sta.w suffered_element,y
    txa
    sta.w element_used_by,y
    plp
    rts

; @routine C2:361B BattleRememberAttacker
; WHAT IT DOES: Notes who attacked a battler last in this turn; if somebody is noted already, a coin
; decides between them.
; HOW: $32E0 holds the attacker's place with the top bit set.
; WAITS: no.
; Entry: x the attacker, y the target. Exit: nothing.
    %at($C2361B, $C23616)
BattleRememberAttacker:
    php
    sep #$21
    lda.w last_hit_by,y
    bpl .L1
    jsr.w BattleTossCoin
    bcc .L2
.L1:
    txa
    ror a
    sta.w last_hit_by,y
.L2:
    plp
    rts

; @routine C2:362F BattleRememberAttackerIfNone
; WHAT IT DOES: Notes who attacked a battler, unless somebody is noted already.
; HOW: The carry goes into the top bit of $32E0: set, it is a note like that of BattleRememberAttacker,
; clear, the place is only a hint that a later one replaces.
; WAITS: no.
; Entry: x the attacker, y the target, c the top bit. Exit: nothing.
    %at($C2362F, $C2362A)
BattleRememberAttackerIfNone:
    pha
    php
    lda.w last_hit_by,y
    bmi .L1
    txa
    ror a
    sta.w last_hit_by,y
.L1:
    plp
    pla
    rts

; @routine C2:36D6 BattleStragoSeesLore
; WHAT IT DOES: Lets Strago learn a lore he has just seen used.
; HOW: The attack must be one he can learn (bit 2 of $11A3), and he must be there and able to see
; and think. The lores begin at attack $8B; those not known yet are put on the list at $3A84, which
; the end of the battle works through.
; WAITS: no.
; Entry: y anything. Exit: Strago's place if it was looked up, else y as it came.
    %at($C236D6, $C236D1)
BattleStragoSeesLore:
    phx
    php
    sep #$20
    lda.w attack_flags_2
    bit.b #$04
    beq .L1
    ldy.w slot_of_character+7
    bmi .L1
    pea.w $B0C3
    pea.w $2310
    jsr.w BattleStatusNoneOf
    bcc .L1
    lda.b act_shown_number
    sbc.b #$8B
    clc
    jsr.w BattleBitInTable
    cpx.b #$03
    bcs .L1
    bit.w lores_known,x
    bne .L1
    ora.w lores_seen,x
    sta.w lores_seen,x
.L1:
    plp
    plx
    rts

; @routine C2:384A BattleTakeOutOfFight
; WHAT IT DOES: Marks a battler to be hidden and to die, and notes who did it.
; HOW: Bit 5 of the states to set at $3DE9 hides it; the rest is BattleMarkDead.
; WAITS: no.
; Entry: x the battler, y the one whose note is made, c goes into the note. Exit: nothing.
    %at($C2384A, $C23845)
BattleTakeOutOfFight:
    lda.w states_set_marked_2+1,x
    ora.b #$20
    sta.w states_set_marked_2+1,x

; @routine C2:3852 BattleMarkDead
; WHAT IT DOES: Marks a battler to be wounded when the states are next put in force.
; HOW: Notes it as the attacker of y if y has none, and sets bit 7 of the states to set at $3DD4.
; WAITS: no.
; Entry: x the battler, y the one whose note is made, c goes into the note. Exit: nothing.
    %at($C23852, $C2384D)
BattleMarkDead:
    jsr.w BattleRememberAttackerIfNone
    lda.b #$80
    ora.w states_set_marked_1,x
    sta.w states_set_marked_1,x
    rts
