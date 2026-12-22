; The lists a battle's menus work from: the items at hand, and the spells and espers.

; @routine C2:546E BattleItemListBuild
; WHAT IT DOES: Makes the battle's list of items: the bag, and before it what the four
; characters hold in either hand.
; HOW: Filled from the end, five bytes an item: the shields' and the weapons' hands first, one of
; each, then the 256 places of the bag. The word for the count also covers the byte after
; it, which is set again by the item's own description. The eight tools in the bag, items $A3 to
; $AA, set their bits at tools_owned.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C2546E, $C25456)
BattleItemListBuild:
    php
    rep #$30
    ldy.w #$2BAD
    lda.w #$0001
    sta.w item_described+3
    ldx.w #$0006
.L1:
    phy
    ldy.w member_record,x
    lda.w character_gear+1,y
    ply
    jsr.w BattleItemListAdd
    dex
    dex
    bpl .L1
    ldx.w #$0006
.L2:
    phy
    ldy.w member_record,x
    lda.w character_gear,y
    ply
    jsr.w BattleItemListAdd
    dex
    dex
    bpl .L2
    ldx.w #$00FF
.L3:
    lda.w bag_counts,x
    sta.w item_described+3
    lda.w bag_items,x
    jsr.w BattleItemListAdd
    dex
    bpl .L3
    sep #$30
    tdc
    tay
.L4:
    lda.w bag_items,y
    cmp.b #$A3
    bcc .L5
    sbc.b #$A3
    cmp.b #$08
    bcs .L5
    tax
    jsr.w BattleBitOfNumber
    tsb.w tools_owned
.L5:
    iny
    bne .L4
    plp
    rts

; @routine C2:54CD BattleItemListAdd
; WHAT IT DOES: Puts one item into the battle's list, before those already there.
; HOW: Has it described at item_described and copies the five bytes down from the last one.
; WAITS: no.
; Entry: the item; where its last byte goes. Exit: where the last byte
; of the next one goes.
    %at($C254CD, $C254B5)
BattleItemListAdd:
    phx
    jsr.w BattleItemDescribe
    ldx.w #$2E76
    lda.w #$0004
    mvp $7E,$7E
    plx
    rts

; @routine C2:54DC BattleItemDescribe
; WHAT IT DOES: Describes an item for the battle's list: which it is, what can be done with it,
; how it is aimed and who cannot hold it.
; HOW: item_described the item; (item_described + 1) flags, $80 it cannot be used in battle, $20 it can be thrown,
; the rest by its type (C2:5549); (item_described + 2) how it is aimed; (item_described + 4) a bit for each of the four
; characters who cannot equip it, or $FF when that means nothing. From the item's 30 bytes of
; data at D8:5000. With wide registers it does the same.
; WAITS: no.
; Entry: the item. Exit: nothing.
    %at($C254DC, $C254C4)
BattleItemDescribe:
    phx
    php
    rep #$10
    sep #$20
    pha
    lda.b #$80
    sta.w item_described+1
    lda.b #$FF
    sta.w item_described+4
    pla
    sta.w item_described
    cmp.b #$FF
    beq .L3
    xba
    lda.b #$1E
    jsr.w BattleMultiplyBytes
    tax
    lda.l item_data+14,x
    sta.w item_described+2
    lda.l item_data,x
    pha
    pha
    asl a
    asl a
    and.b #$80
    trb.w item_described+1
    pla
    asl a
    and.b #$20
    tsb.w item_described+1
    tdc
    pla
    and.b #$07
    phx
    tax
    lda.l item_type_flags,x
    plx
    asl a
    tsb.w item_described+1
    bcs .L3
    rep #$21
    stz.b battle_scratch_1
    lda.l item_data+1,x
    ldx.w #$0006
.L1:
    bit.w member_character_bit,x
    bne .L2
    sec
.L2:
    rol.b battle_scratch_1
    dex
    dex
    bpl .L1
    sep #$20
    lda.b battle_scratch_1
    sta.w item_described+4
.L3:
    plp
    plx
    rts

; @routine C2:5551 BattleSpellListsSetUp
; WHAT IT DOES: Lays out the battle's spell lists: every spell that anybody in the party
; knows, in the order the player has set, then the lores that are known.
; HOW: The 24 lores that are known (bits at lores_known) are counted at lores_known_count and noted by
; their places. Of the 54 spells those known to one of the party ($FF) are put into the chosen
; order of the three schools (config_other, tables at C2:574B, 5751 and 5757) and closed up in
; rows of three, a row falling away only when all of it is empty. spell_place then has each spell's
; place, and the four characters' lists get number (lores count from 0 again), aim and cost of
; each. The entry at $44, the lore whose cost goes by the clock, costs
; twice the hours played, and one more past the half hour.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C25551, $C25539)
BattleSpellListsSetUp:
    php
    ldx.b #$1A
.L1:
    stz.w spell_place+54,x
    dex
    bpl .L1
    lda.b #$FF
    ldx.b #$35
.L2:
    sta.w attack_aim,x
    dex
    bpl .L2
    ldy.b #$17
    ldx.b #$02
    tdc
    sec
.L3:
    ror a
    bcc .L4
    ror a
    dex
.L4:
    bit.w lores_known,x
    beq .L5
    inc.w lores_known_count
    pha
    tya
    adc.b #$37
    sta.w spell_place+139,y
    adc.b #$54
    sta.w spell_order+54,y
    pla
.L5:
    dey
    bpl .L3
    ldx.b #$06
.L6:
    lda.w battler_character,x
    cmp.b #$0C
    bcs .L9
    xba
    lda.b #$36
    jsr.w BattleMultiplyBytes
    rep #$21
    adc.w #$1A6E
    sta.b battle_scratch_2
    sep #$20
    ldy.b #$35
.L7:
    lda.b (battle_scratch_2),y
    cmp.b #$FF
    bne .L8
    tya
    sta.w spell_order,y
.L8:
    dey
    bpl .L7
.L9:
    dex
    dex
    bpl .L6
    lda.w config_other
    and.b #$07
    tax
    ldy.b #$35
.L10:
    lda.w spell_order,y
    cmp.b #$18
    bcs .L11
    adc.l spells_first_moved,x
    bra .L13
.L11:
    cmp.b #$2D
    bcs .L12
    adc.l spells_second_moved,x
    bra .L13
.L12:
    cmp.b #$36
    bcs .L14
    adc.l spells_third_moved,x
.L13:
    phx
    tax
    tya
    sta.w attack_aim,x
    plx
.L14:
    dey
    bpl .L10
    lda.b #$FF
    ldx.b #$35
.L15:
    sta.w spell_order,x
    dex
    bpl .L15
    tdc
    tax
    tay
.L16:
    lda.w attack_aim,x
    inc a
    bne .L17
    lda.w attack_element,x
    inc a
    bne .L17
    lda.w attack_flags_1,x
    inc a
    beq .L18
.L17:
    lda.w attack_aim,x
    sta.w spell_order,y
    lda.w attack_element,x
    sta.w spell_order+1,y
    lda.w attack_flags_1,x
    sta.w spell_order+2,y
    iny
    iny
    iny
.L18:
    inx
    inx
    inx
    cpx.b #$36
    bcc .L16
    ldx.b #$35
.L19:
    lda.w spell_order,x
    cmp.b #$FF
    beq .L20
    tay
    txa
    inc a
    sta.w spell_place,y
.L20:
    dex
    bpl .L19
    rep #$10
    ldx.w #$004D
.L21:
    tdc
    lda.w spell_order,x
    cmp.b #$FF
    beq .L24
    pha
    tay
    lda.w spell_place,y
    rep #$20
    asl a
    asl a
    sep #$20
    tay
    lda.b 1,s
    cmp.b #$8B
    bcc .L22
    sbc.b #$8B
.L22:
    sta.w spell_list_first,y
    sta.w spell_list_second,y
    sta.w spell_list_third,y
    sta.w spell_list_fourth,y
    pla
    jsr.w BattleSpellAimAndCost
    sta.w spell_list_first+2,y
    sta.w spell_list_second+2,y
    sta.w spell_list_third+2,y
    sta.w spell_list_fourth+2,y
    xba
    cpx.w #$0044
    bne .L23
    lda.w minutes_played
    cmp.b #$1E
    lda.w hours_played
    rol a
.L23:
    sta.w spell_list_first+3,y
    sta.w spell_list_second+3,y
    sta.w spell_list_third+3,y
    sta.w spell_list_fourth+3,y
.L24:
    dex
    bpl .L21
    plp
    rts
