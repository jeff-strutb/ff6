; Using or throwing an item: its record turned into an attack, and what each tool adds.

; @routine C2:2A37 BattleItemAsAttack
; WHAT IT DOES: Makes an attack at $11A0 out of an item that is used, thrown or fired.
; HOW: Power and element come from the item's record. Thrown, it is a physical blow with the thrower's
; strength. Used, it is not physical, cures or lays on the states of its record, and its flags say whether
; it works by shares, heals, or goes for magic points; its special effect goes to the upper part of the
; effect numbers, from $90. Items $AE and $AF get one more state each. A tool (item type 0) can miss, by
; the record's rate, and the eight from $A3 each have a routine of their own.
; WAITS: no.
; Entry: the item, who uses it, true when it is thrown. Exit: the item in the low half,
; a left over byte in the high.
    %at($C22A37, $C22A32)
BattleItemAsAttack:
    phx
    php
    pha
    phx
    ldx.b #$0F
.L1:
    stz.w attack_aim,x
    dex
    bpl .L1
    plx
    lda.b #$21
    sta.w attack_flags_1
    lda.b #$22
    sta.w attack_flags_2
    lda.b #$20
    sta.w attack_flags_3
    bcc .L2
    lda.w fighter_strength,x
    sta.w attack_stat
    jsr.w BattleTakeAttackerLevel
.L2:
    lda.b 1,s
    jsr.w BattleItemRecordOffset
    rep #$10
    tax
    lda.l item_data+20,x
    sta.w attack_power
    lda.l item_data+15,x
    sta.w attack_element
    bcs .L9
    lda.b #$01
    trb.w attack_flags_1
    lda.l item_data+27,x
    asl a
    bcs .L3
    adc.b #$90
    sta.w attack_effect
.L3:
    rep #$20
    lda.l item_data+21,x
    sta.w attack_states
    lda.l item_data+23,x
    sta.w hand_attack
    sep #$20
    lda.l item_data+19,x
    sta.b states_to_set_2
    asl.b states_to_set_2
    bcc .L4
    lda.b #$80
    tsb.w attack_flags_3
.L4:
    asl.b states_to_set_2
    asl.b states_to_set_2
    bcc .L5
    lda.b #$04
    tsb.w attack_flags_3
.L5:
    asl.b states_to_set_2
    bcc .L6
    lda.b #$80
    tsb.w attack_flags_2
    tsb.b states_to_set_2
.L6:
    asl.b states_to_set_2
    bcc .L7
    lda.b #$01
    tsb.w attack_flags_3
.L7:
    asl.b states_to_set_2
    asl.b states_to_set_2
    bcc .L8
    lda.b #$08
    tsb.w attack_flags_1
.L8:
    lda.w attack_states
    bpl .L9
    lda.b #$0C
    tsb.w attack_flags_1
.L9:
    lda.b 1,s
    cmp.b #$AE
    bne .L10
    lda.b #$10
    tsb.w attack_states
    bra .L11
.L10:
    cmp.b #$AF
    bne .L11
    lda.b #$04
    tsb.w attack_states+1
.L11:
    lda.l item_data,x
    and.b #$07
    bne .L12
    lda.b #$20
    trb.w attack_flags_1
    trb.w attack_flags_3
    lda.l item_data+21,x
    sta.w attack_hit_rate
    tdc
    lda.b 1,s
    sec
    sbc.b #$A3
    and.b #$07
    asl a
    tax
    jsr.w (BattleToolEffectTable,x)
.L12:
    pla
    plp
    plx
    rts

; @routine C2:2B2A BattleToolConfuse
; WHAT IT DOES: The first tool, $A3: lays on state $20 of the second state byte.
; HOW: Writes it into the attack.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C22B2A, $C22B25)
BattleToolConfuse:
    lda.b #$20
    sta.w attack_states+1

; @routine C2:2B2F BattleToolPlain
; WHAT IT DOES: Tools $A4 and $A5: nothing to add.
; HOW: A return.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C22B2F, $C22B2A)
BattleToolPlain:
    rts

; @routine C2:2B30 BattleToolSaw
; WHAT IT DOES: Tool $A6: once in four times it kills at a stroke, else it cuts through defence.
; HOW: The deadly stroke has picture 8, no power, the state of wounds, and is warded off by stamina.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C22B30, $C22B2B)
BattleToolSaw:
    jsr.w BattleRandomByte
    and.b #$03
    bne BattleToolPierce
    lda.b #$08
    sta.b act_shown_number
    stz.w attack_power
    lda.b #$80
    tsb.w attack_states
    lda.b #$10
    sta.w attack_flags_3
    lda.b #$02
    tsb.w attack_flags_1

; @routine C2:2B4D BattleToolPierce
; WHAT IT DOES: Tool $A8, and the saw: the blow takes no notice of defence.
; HOW: Bit 5 of $11A2.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C22B4D, $C22B48)
BattleToolPierce:
    lda.b #$20
    tsb.w attack_flags_1
    rts

; @routine C2:2B53 BattleToolWeakness
; WHAT IT DOES: Tool $A7: gives the attack special effect $AC.
; HOW: Through the common end.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C22B53, $C22B4E)
BattleToolWeakness:
    lda.b #$AC
    bra BattleToolSetEffect

; @routine C2:2B57 BattleToolAnchor
; WHAT IT DOES: Tool $A9: gives the attack special effect $AE.
; HOW: Through the common end.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C22B57, $C22B52)
BattleToolAnchor:
    lda.b #$AE

; @routine C2:2B59 BattleToolSetEffect
; WHAT IT DOES: Sets the attack's special effect.
; HOW: The number is an even one, as the effect tables' index.
; WAITS: no.
; Entry: the effect. Exit: nothing.
    %at($C22B59, $C22B54)
BattleToolSetEffect:
    sta.w attack_effect
    rts

; @routine C2:2B5D BattleToolSpread
; WHAT IT DOES: Tool $AA: the blow is not made weaker by having many targets.
; HOW: Bit 6 of $11A2.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C22B5D, $C22B58)
BattleToolSpread:
    lda.b #$40
    tsb.w attack_flags_1
    rts

; @routine C2:2B63 BattleItemRecordOffset
; WHAT IT DOES: Finds an item's record.
; HOW: Its number times 30, by the hardware multiplier.
; WAITS: no.
; Entry: the item. Exit: the offset from D8:5000.
    %at($C22B63, $C22B5E)
BattleItemRecordOffset:
    xba
    lda.b #$1E
    jmp.w BattleMultiplyBytes

; The jump table of BattleItemAsAttack.
    %at($C22B1A, $C22B15)
BattleToolEffectTable:
    dw lo16(BattleToolConfuse)
    dw lo16(BattleToolPlain)
    dw lo16(BattleToolPlain)
    dw lo16(BattleToolSaw)
    dw lo16(BattleToolWeakness)
    dw lo16(BattleToolPierce)
    dw lo16(BattleToolAnchor)
    dw lo16(BattleToolSpread)
