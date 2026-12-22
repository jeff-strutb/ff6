; A character's own values and his equipment's, summed up for battle and for the menu.

; @routine C2:0E77 BattleEquipmentSum
; WHAT IT DOES: Works out what a character is worth with everything he wears: his strengths,
; attack, defence, evasion, elements, relic effects, all at $11A0 to $11DF. It also writes in his
; record which rise of his most hit and magic points his equipment gives.
; HOW: Clears the 63 bytes; takes the record of 37 bytes at $1600 and the starting values of 22
; bytes at ED:7CA0 that belong to his kind; adds each of the six things he wears, from the last to
; the first; turns the rises asked for at $11D5 into the top two bits of the most hit points
; ($160C) and magic points ($1610); makes 0 of a strength below 0 and 255 of one past 255; lets one
; of 13 routines settle how he holds his weapons ($11CE); and, with bit 7 of $11D7, adds half of
; $11A6 to itself. Bank $7E is used and the caller's is put back. Entered with X and Y 16 bits wide
; it saves and restores them at that width, and the rest is the same. The original cuts the
; character's number to its low four bits, but loses that result at once by loading the bank, and
; goes on with the whole byte.
; WAITS: no.
; Entry: A the character's number. Exit: nothing.
    %at($C20E77, $C20E6F)
BattleEquipmentSum:
    phx
    phy
    phb
    php
    sep #$30
    pha
    and.b #$0F
    lda.b #$7E
    pha
    plb
    pla
    ldx.b #$3E
.L1:
    stz.w attack_aim,x
    dex
    bpl .L1
    inc a
    xba
    lda.b #$25
    jsr.w BattleMultiplyBytes
    rep #$10
    tax
    lda.w character_records_from_1,x
    xba
    lda.b #$16
    jsr.w BattleMultiplyBytes
    phx
    tax
    lda.l start_attack,x
    sta.w hand_attack
    sta.w hand_attack+1
    rep #$20
    lda.l start_defences,x
    sta.w worn_defence
    lda.l start_evasions,x
    sep #$20
    sta.w attack_hit_rate
    xba
    sta.w attack_states
    lda.l start_run_factor,x
    and.b #$03
    eor.b #$03
    inc a
    inc a
    sta.w worn_run_speed
    plx
    ldy.w #$0006
.L2:
    lda.w character_records_from_1+26,x
    sta.w attack_aim,y
    inx
    dey
    dey
    bpl .L2
    lda.w character_records_from_1+16,x
    sta.b states_to_set_2
    ldy.w #$0005
.L3:
    lda.w character_records_from_1+32,x
    sta.w worn_items,y
    jsr.w BattleItemAdd
    dex
    dey
    bpl .L3
    lda.w character_records_from_1+18,x
    and.b #$3F
    sta.b states_to_set_2+1
    lda.b #$40
    jsr.w BattlePointsRise
    ora.b states_to_set_2+1
    sta.w character_records_from_1+18,x
    lda.w character_records_from_1+14,x
    and.b #$3F
    sta.b states_to_set_2+1
    lda.b #$08
    jsr.w BattlePointsRise
    ora.b states_to_set_2+1
    sta.w character_records_from_1+14,x
    ldx.w #$000A
.L4:
    lda.w attack_element,x
    beq .L6
    asl a
    tdc
    bcs .L5
    lda.b #$FF
.L5:
    sta.w attack_aim,x
.L6:
    dex
    dex
    bpl .L4
    ldx.w hands_hold
    jsr.w (BattleEquipmentHandsTable,x)
    lda.w relic_effects_magic
    bpl .L7
    rep #$20
    lda.w attack_power
    lsr a
    clc
    adc.w attack_power
    sta.w attack_power
.L7:
    plp
    plb
    ply
    plx
    rtl

; @routine C2:0F61 BattleHandsLeftBare
; WHAT IT DOES: The hands hold a weapon in the second one alone: the first counts for nothing, and
; there is no holding it in both hands.
; HOW: Clears both hands' two-handed flag, then goes on.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C20F61, $C20F59)
BattleHandsLeftBare:
    jsr.w BattleHandsNotTogether

; @routine C2:0F64 BattleHandFirstNone
; WHAT IT DOES: The first hand has no attack.
; HOW: 0 at $11AC.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C20F64, $C20F5C)
BattleHandFirstNone:
    stz.w hand_attack

; @routine C2:0F67 BattleHandsAsTheyAre
; WHAT IT DOES: Nothing: what the hands hold needs no change.
; HOW: A bare return.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C20F67, $C20F5F)
BattleHandsAsTheyAre:
    rts

; @routine C2:0F68 BattleHandsRightBare
; WHAT IT DOES: The hands hold a weapon in the first one alone: the second counts for nothing, and
; there is no holding it in both hands.
; HOW: Clears both hands' two-handed flag, then goes on.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C20F68, $C20F60)
BattleHandsRightBare:
    jsr.w BattleHandsNotTogether

; @routine C2:0F6B BattleHandSecondNone
; WHAT IT DOES: The second hand has no attack.
; HOW: 0 at $11AD.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C20F6B, $C20F63)
BattleHandSecondNone:
    stz.w hand_attack+1
    rts

; @routine C2:0F6F BattleHandsBothArmed
; WHAT IT DOES: Both hands hold weapons, which is marked, and neither can be held in both hands.
; HOW: Flag $10 at $11CF, then goes on.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C20F6F, $C20F67)
BattleHandsBothArmed:
    lda.b #$10
    tsb.w hands_hold+1

; @routine C2:0F74 BattleHandsNotTogether
; WHAT IT DOES: No weapon is held in both hands.
; HOW: Flag $40 of $11DA and of $11DB off.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C20F74, $C20F6C)
BattleHandsNotTogether:
    lda.b #$40
    trb.w worn_weapon_effects
    trb.w worn_weapon_effects+1
    rts

; @routine C2:0F7D BattlePointsRise
; WHAT IT DOES: Which rise of the most hit or magic points the relics give.
; HOW: Three neighbouring flags of $11D5, looked at from the middle one: it gives $80, the one
; below $40, the one above $C0, none 0.
; WAITS: no.
; Entry: A the middle flag. Exit: A the rise.
    %at($C20F7D, $C20F75)
BattlePointsRise:
    bit.w relic_effects_figures
    beq .L1
    lda.b #$80
    rts
.L1:
    lsr a
    bit.w relic_effects_figures
    beq .L2
    lda.b #$40
    rts
.L2:
    asl a
    asl a
    bit.w relic_effects_figures
    beq .L3
    lda.b #$C0
    rts
.L3:
    tdc
    rts

; @routine C2:0F9A BattleItemAdd
; WHAT IT DOES: Adds one thing a character wears to his sums.
; HOW: The item's record has 30 bytes at D8:5000. Its flags join $11DF and $11D2 to $11D9; four
; signed nibbles go to the four strengths; two more, by the table at C2:1105 (0, 10, ... 50, -10
; ... -50), to evasion and magic evasion. The attack or defence counts only 1 when the wearer is an
; imp and the item is not an imp's, or the other way round (flag $40 of the item's third byte,
; status $20 at $FE). Then the weapon's or the armour's part. Flag 2 of $11D5 goes over to $11D7;
; from the second item that has it on it stands in $11D5 too. The last byte is what the item blocks
; with: with flags 4 and 8 the kind, one of four, is entered at $11D0 and $11D1. A weapon that is
; worn elsewhere than in a hand adds only what all items have.
; WAITS: no.
; Entry: A the item, Y the place, 0 to 5, the hands first. Exit: nothing.
    %at($C20F9A, $C20F92)
BattleItemAdd:
    phx
    phy
    xba
    lda.b #$1E
    jsr.w BattleMultiplyBytes
    tax
    lda.l item_data+5,x
    tsb.w party_worn_effects
    rep #$20
    lda.l item_data+6,x
    tsb.w worn_states_barred
    lda.l item_data+8,x
    tsb.w worn_states_given
    lda.l item_data+10,x
    tsb.w relic_effects_commands
    lda.l item_data+12,x
    tsb.w relic_effects_equipment
    lda.l item_data+16,x
    ldy.w #$0006
.L1:
    pha
    and.w #$000F
    bit.w #$0008
    beq .L2
    eor.w #$FFF7
    inc a
.L2:
    clc
    adc.w attack_aim,y
    sta.w attack_aim,y
    pla
    lsr a
    lsr a
    lsr a
    lsr a
    dey
    dey
    bpl .L1
    lda.l item_data+26,x
    phx
    pha
    and.w #$000F
    asl a
    tax
    lda.l evasion_bonuses,x
    clc
    adc.w attack_hit_rate
    sta.w attack_hit_rate
    pla
    and.w #$00F0
    lsr a
    lsr a
    lsr a
    tax
    lda.l evasion_bonuses,x
    clc
    adc.w attack_states
    sta.w attack_states
    plx
    sep #$20
    lda.l item_data+20,x
    xba
    lda.l item_data+2,x
    asl a
    asl a
    lda.b states_to_set_2
    bcs .L3
    eor.b #$20
.L3:
    bit.b #$20
    bne .L4
    lda.b #$01
    xba
.L4:
    xba
    sta.b states_to_set_1+1
    lda.l item_data,x
    and.b #$07
    dec a
    beq .L12
    lda.l item_data+25,x
    tsb.w worn_states
    lda.l item_data+15,x
    xba
    lda.l item_data+24,x
    rep #$20
    tsb.w worn_weak
    lda.l item_data+22,x
    tsb.w worn_absorbs
    sep #$20
    clc
    lda.b states_to_set_1+1
    adc.w worn_defence
    bcc .L5
    lda.b #$FF
.L5:
    sta.w worn_defence
    clc
    lda.l item_data+21,x
    adc.w worn_magic_defence
    bcc .L6
    lda.b #$FF
.L6:
    sta.w worn_magic_defence
.L7:
    ply
    lda.b #$02
    trb.w relic_effects_figures
    beq .L8
    tsb.w relic_effects_magic
    beq .L8
    tsb.w relic_effects_figures
.L8:
    tdc
    lda.l item_data+27,x
    sta.w worn_block_bytes,y
    bit.b #$0C
    beq .L11
    pha
    and.b #$03
    tax
    tdc
    sec
.L9:
    rol a
    dex
    bpl .L9
    xba
    pla
    bit.b #$04
    beq .L10
    xba
    tsb.w worn_block_kinds
    xba
.L10:
    bit.b #$08
    beq .L11
    xba
    tsb.w worn_block_kinds+1
    xba
.L11:
    plx
    rts
.L12:
    tdc
    inc a
    tay
    inc a
    sta.b states_to_set_2+1
    lda.b 1,s
    cmp.b #$02
    bcs .L7
    dec a
    beq .L13
    dey
    asl.b states_to_set_2+1
.L13:
    lda.w worn_items,y
    inc a
    bne .L14
    asl.b states_to_set_2+1
    asl.b states_to_set_2+1
.L14:
    lda.b states_to_set_2+1
    tsb.w hands_hold
    lda.l item_data+22,x
    sta.w spell_target_hp_most,y
    lda.l item_data+15,x
    sta.w attack_strength,y
    lda.b states_to_set_1+1
    adc.w hand_attack,y
    bcc .L15
    lda.b #$FF
.L15:
    sta.w hand_attack,y
    lda.l item_data+21,x
    sta.w attack_stat,y
    lda.l item_data+18,x
    sta.w hand_weapon_spell,y
    lda.l item_data+19,x
    sta.w worn_weapon_effects,y
    jmp.w .L7

; The jump table of BattleEquipmentSum.
    %at($C20F47, $C20F3F)
BattleEquipmentHandsTable:
    dw lo16(BattleHandsAsTheyAre)
    dw lo16(BattleHandsLeftBare)
    dw lo16(BattleHandsRightBare)
    dw lo16(BattleHandsBothArmed)
    dw lo16(BattleHandsLeftBare)
    dw lo16(BattleHandsAsTheyAre)
    dw lo16(BattleHandSecondNone)
    dw lo16(BattleHandsAsTheyAre)
    dw lo16(BattleHandsRightBare)
    dw lo16(BattleHandFirstNone)
    dw lo16(BattleHandsAsTheyAre)
    dw lo16(BattleHandsAsTheyAre)
    dw lo16(BattleHandsRightBare)
