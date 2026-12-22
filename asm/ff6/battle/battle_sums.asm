; The battle program's sums: products, quotients, chance, and damage for the menu.

; @routine C2:4730 BattleMenuWorkOutDamage
; WHAT IT DOES: Works out for the menu what a spell or an item does to a character.
; HOW: Loads the act by the table at C2:474B, then sorts the statuses into those that come
; and those that go. The data bank is $7E meanwhile and is put back.
; WAITS: no.
; Entry: the act's number; which kind, 0 a spell and 2 an item. Exit: the damage at attack_strength,
; the statuses at states_to_clear_1 to (states_to_set_2 + 1).
    %at($C24730, $C24718)
BattleMenuWorkOutDamage:
    phx
    phy
    phb
    php
    sep #$30
    pha
    lda.b #$7E
    pha
    plb
    pla
    clc
    jsr.w (BattleMenuDamageLoadTable,x)
    jsr.w BattleStatesOfAttack
    jsr.w BattleSumStates
    plp
    plb
    ply
    plx
    rtl

; @routine C2:474F BattleMenuSpellDamage
; WHAT IT DOES: The strength of a spell cast from the menu.
; HOW: Loads the spell. One that takes a fraction of the hit points has the fraction worked
; out of the most the target can have, no more than 9999; any other goes the way of battle.
; WAITS: no.
; Entry: the spell. Exit: the damage at attack_strength.
    %at($C2474F, $C24737)
BattleMenuSpellDamage:
    jsr.w BattleCopyAttackRecord
    lda.w attack_flags_3
    bpl .L2
    lda.w attack_power
    sta.b scaled_product
    rep #$30
    lda.w spell_target_hp_most
    jsr.w BattleAddGearBonus
    cmp.w #$2710
    bcc .L1
    lda.w #$270F
.L1:
    sep #$10
    jsr.w BattleTakeSixteenths
    sta.w attack_strength
    rts
.L2:
    jmp.w BattlePowerOfMagic

; @routine C2:4778 BattleMenuItemLoad
; WHAT IT DOES: Loads an item used from the menu.
; HOW: As in battle, then marks the act as a physical one.
; WAITS: no.
; Entry: the item; which way it is loaded and the carry with it. Exit: the act at attack_aim.
    %at($C24778, $C24760)
BattleMenuItemLoad:
    jsr.w BattleItemAsAttack
    lda.b #$01
    tsb.w attack_flags_1
    rts

; @routine C2:4781 BattleMultiplyBytes
; WHAT IT DOES: Multiplies two bytes.
; HOW: The hardware multiplier, both factors in one 16-bit write.
; WAITS: no; a few cycles for the multiplier.
; Entry: one factor in each byte. Exit: the product.
    %at($C24781, $C24769)
BattleMultiplyBytes:
    php
    rep #$20
    sta.l WRMPYA
    nop
    nop
    nop
    nop
    lda.l RDMPYL
    plp
    rts

; @routine C2:4792 BattleDivide
; WHAT IT DOES: Divides a word by a byte.
; HOW: The hardware divider. By 0 it gives $FFFF, and what is left over is the low byte of the
; number. With 16-bit registers it does the same and keeps the whole of Y.
; WAITS: no; a few cycles for the divider.
; Entry: the number; what to divide by. Exit: the quotient; what is left over in X.
    %at($C24792, $C2477A)
BattleDivide:
    phy
    php
    rep #$20
    sta.l WRDIVL
    sep #$30
    txa
    sta.l WRDIVB
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    lda.l RDMPYL
    tax
    rep #$20
    lda.l RDDIVL
    plp
    ply
    rts

; @routine C2:47B7 BattleScaleBy256th
; WHAT IT DOES: Takes so many 256ths of a word, which is most of what a damage formula does.
; HOW: Two products of bytes laid over each other. The whole 24-bit product stays at scaled_product,
; its upper two bytes at (scaled_product + 1) are the answer.
; WAITS: no.
; Entry: the word; the 256ths at scaled_product. Exit: the word times that, divided by 256.
    %at($C247B7, $C2479F)
BattleScaleBy256th:
    php
    sep #$20
    stz.b scaled_product+2
    sta.b scaled_product+1
    lda.b scaled_product
    jsr.w BattleMultiplyBytes
    rep #$21
    sta.b scaled_product_part
    lda.b scaled_product
    jsr.w BattleMultiplyBytes
    sta.b scaled_product
    lda.b scaled_product_part
    adc.b scaled_product+1
    sta.b scaled_product+1
    plp
    rts

; @routine C2:47D6 BattleHalfAsMuchAgain
; WHAT IT DOES: Half as much again: a monster's magic power is raised so from its data.
; HOW: The number and its half, no more than 255.
; WAITS: no.
; Entry: the number. Exit: the sum.
    %at($C247D6, $C247BE)
BattleHalfAsMuchAgain:
    pha
    lsr a
    clc
    adc.b 1,s
    bcc .L1
    lda.b #$FF
.L1:
    sta.b 1,s
    pla
    rts

; @routine C2:4B53 BattleTossCoin
; WHAT IT DOES: Yes or no, evenly.
; HOW: The low bit of the next random byte.
; WAITS: no.
; Entry: nothing. Exit: the bit, as the carry. A is kept.
    %at($C24B53, $C24B3B)
BattleTossCoin:
    pha
    jsr.w BattleRandomByte
    lsr a
    pla
    rts

; @routine C2:4B5A BattleRandomByte
; WHAT IT DOES: The next random byte of the battle.
; HOW: battle_random_place counts through the 256 bytes at C0:FD00. Entered with 16-bit index registers it
; takes (battle_random_place + 1) as the high byte of the place too, and so reads past the table when that is
; not 0.
; WAITS: no.
; Entry: nothing. Exit: the byte. X is kept.
    %at($C24B5A, $C24B42)
BattleRandomByte:
    phx
    inc.b battle_random_place
    ldx.b battle_random_place
    lda.l random_table,x
    plx
    rts

; @routine C2:4B65 BattleRandomBelow
; WHAT IT DOES: A random number below a given one.
; HOW: The number times a random byte, divided by 256.
; WAITS: no.
; Entry: how many numbers there are to choose from, in the low byte. Exit: 0 to one less,
; under the high byte of A as it came.
    %at($C24B65, $C24B4D)
BattleRandomBelow:
    phx
    php
    sep #$30
    xba
    pha
    inc.b battle_random_place
    ldx.b battle_random_place
    lda.l random_table,x
    jsr.w BattleMultiplyBytes
    pla
    xba
    plp
    plx
    rts

; The jump table of BattleMenuWorkOutDamage.
    %at($C2474B, $C24733)
BattleMenuDamageLoadTable:
    dw lo16(BattleMenuSpellDamage)
    dw lo16(BattleMenuItemLoad)
