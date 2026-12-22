; The rows of the battle's lists: items, hands, tools, magic, lores, rages, dances, Magitek.

; @routine C1:4B68 BattleGfxGrayBit
; WHAT IT DOES: Turns the flag for what cannot be used into the attribute bit for gray.
; HOW: Bit 7 becomes bit 2.
; WAITS: no.
; Entry: the flags. Exit: 4 or 0.
    %at($C14B68, $C14B07)
BattleGfxGrayBit:
    and.b #$80
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    rts

; @routine C1:4B70 BattleGfxHandItemColor
; WHAT IT DOES: While one item is picked out for a member's hands: says whether an item of
; the list could change places with it.
; HOW: Gray for what the member cannot take. Empty places are always allowed. What the
; other hand ($890D, flags $890E) and the item hold is told by bits 3 and 4 of their
; flags. Without the relic for two weapons ($2E6E) the two together need both bits; with
; it they only may not both have bit 3.
; WAITS: no.
; Entry: A the bits of who cannot take the item, $0040 the member's bit, $002C the item,
; $002D its flags. Exit: 4 for gray, 8 for allowed.
    %at($C14B70, $C14B0F)
BattleGfxHandItemColor:
    and.b battle_nmi_scratch_11
    beq .L2
.L1:
    lda.b #$04
    rts
.L2:
    lda.w list_pair_item
    cmp.b #$FF
    beq .L4
    lda.b battle_nmi_scratch_1
    cmp.b #$FF
    beq .L4
    ldx.w menu_member
    lda.w two_weapons_allowed,x
    beq .L3
    lda.w hand_swap_other_flags
    and.b #$08
    beq .L4
    lda.b battle_nmi_scratch_1+1
    and.b #$08
    bne .L1
    bra .L4
.L3:
    lda.b battle_nmi_scratch_1+1
    ora.w hand_swap_other_flags
    and.b #$18
    cmp.b #$18
    bne .L1
.L4:
    lda.b #$08
    rts

; @routine C1:4BB7 BattleGfxDrawHandsRow
; WHAT IT DOES: Draws the names of what the member with the open menu has in his hands.
; HOW: The hands are two inventory entries of five bytes for each member, at $2B86 and
; $2B9A. The Japanese version shares the item row's codes and blanks its counts.
; WAITS: no.
; Entry: nothing. Exit: A as the drawing left it.
    %at($C14BB7, $C14B48)
BattleGfxDrawHandsRow:
    tdc
    tax
.L1:
    lda.l hands_row_text,x
    sta.w list_row_codes,x
    inx
    cpx.w #$0013
    bne .L1
    ldx.w menu_member
    lda.l member_hands_at,x
    tay
    lda.l number_bits,x
    sta.b battle_nmi_scratch_11
if !JP
    tdc
    sta.w list_row_codes+8
    sta.w list_row_codes+17
    lda.b #$FF
    sta.w list_row_codes+6
    sta.w list_row_codes+15
endif
    lda.w right_hand_items,y
    sta.w list_row_codes+5
    lda.w left_hand_items,y
if !JP == 0
    sta.w list_row_codes+11
else
    sta.w list_row_codes+14
endif
    jsr.w BattleGfxAimRow
if !JP == 0
    jmp.w BattleGfxRowTextWrite
else
    jsr.w BattleGfxRowTextWrite
    rts
endif

; @routine C1:4BF4 BattleGfxDrawToolPairRow
; WHAT IT DOES: Draws a row of the list at $4005 with two names; the Japanese version has
; their counts too.
; HOW: The list's entries are three bytes, item and count first, two to a row.
; WAITS: no.
; Entry: the row, all 16 bits. Exit: A as the drawing left it. Y is kept.
    %at($C14BF4, $C14B87)
BattleGfxDrawToolPairRow:
    phy
    rep #$20
    asl a
    sta.b battle_nmi_scratch_11
    asl a
    clc
    adc.b battle_nmi_scratch_11
    tay
    tdc
    sep #$20
    tax
.L1:
    lda.l tool_pair_row_text,x
if !JP == 0
    sta.w list_row_codes,x
    inx
    cpx.w #$0013
    bne .L1
    lda.w picked_items,y
    sta.w list_row_codes+5
    lda.w picked_items+3,y
    sta.w list_row_codes+11
    jsr.w BattleGfxAimRow
    jsr.w BattleGfxRowTextWrite
    ply
    rts
else
    sta.w list_row_codes,x
    inx
    cpx.w #$0013
    bne .L1
    lda.w picked_items,y
    cmp.b #$FF
    beq .J1
    lda.w picked_items+1,y
    sta.w list_row_codes+8
    bne .J2
.J1:
    tdc
    sta.w list_row_codes+8
    lda.b #$FF
    sta.w list_row_codes+6
.J2:
    lda.w picked_items+3,y
    cmp.b #$FF
    beq .J3
    lda.w picked_items+4,y
    sta.w list_row_codes+17
    bne .J4
.J3:
    tdc
    sta.w list_row_codes+17
    lda.b #$FF
    sta.w list_row_codes+15
.J4:
    lda.w picked_items,y
    sta.w list_row_codes+5
    lda.w picked_items+3,y
    sta.w list_row_codes+14
    jsr.w BattleGfxAimRow
    jsr.w BattleGfxRowTextWrite
    ply
    rts
endif

if !JP == 0
; @routine C1:4C24 BattleGfxDrawCountedRow
; WHAT IT DOES: Draws a row of the list at $4005 with one name, its count and its kind.
; HOW: As a row of the item list. The Japanese version shows this list two to a row.
; WAITS: no.
; Entry: the row, all 16 bits. Exit: A as the drawing left it. Y is kept.
    %at($C14C24, $C14C24)
BattleGfxDrawCountedRow:
    phy
    rep #$20
    sta.b battle_nmi_scratch_11
    asl a
    clc
    adc.b battle_nmi_scratch_11
    tay
    tdc
    sep #$20
    tax
.L1:
    lda.l item_row_text,x
    sta.w list_row_codes,x
    inx
    cpx.w #$0013
    bne .L1
    lda.w picked_items,y
    cmp.b #$FF
    beq .L2
    lda.w picked_items+1,y
    sta.w list_row_codes+8
    bne .L3
.L2:
    tdc
    sta.w list_row_codes+8
    lda.b #$FF
    sta.w list_row_codes+6
.L3:
    lda.w picked_items,y
    sta.w list_row_codes+5
    sta.w list_row_codes+12
    jsr.w BattleGfxAimRow
    jsr.w BattleGfxRowTextWrite
    ply
    rts
endif

; @routine C1:4C68 BattleGfxDrawItemRow
; WHAT IT DOES: Draws a row of the battle's item list: name, count and, in the US version,
; the kind. The Japanese list has two items to a row.
; HOW: Inventory entries at $2686 are five bytes: item, flags, aim, count, who cannot take
; it. What cannot be used is gray; while an item is picked out for a hand ($890C) the
; color says whether they could change places.
; WAITS: no.
; Entry: the row, all 16 bits. Exit: A as the drawing left it. Y is kept.
    %at($C14C68, $C14BE7)
BattleGfxDrawItemRow:
    phy
    rep #$20
if !JP
    asl a
endif
    sta.b battle_nmi_scratch_11
    asl a
    asl a
    clc
    adc.b battle_nmi_scratch_11
    tay
    tdc
    sep #$20
    tax
.L1:
    lda.l item_row_text,x
    sta.w list_row_codes,x
    inx
    cpx.w #$0013
    bne .L1
    ldx.w menu_member
    lda.l number_bits,x
    sta.b battle_nmi_scratch_11
    lda.w battle_inventory,y
    cmp.b #$FF
    beq .L2
    lda.w battle_inventory+3,y
    sta.w list_row_codes+8
if !JP == 0
    bne .L3
else
    bne .J1
endif
.L2:
    tdc
    sta.w list_row_codes+8
    lda.b #$FF
if !JP
    sta.w list_row_codes+6
.J1:
    lda.w battle_inventory+5,y
    cmp.b #$FF
    beq .J2
    lda.w battle_inventory+8,y
    sta.w list_row_codes+17
    bne .L3
.J2:
    tdc
    sta.w list_row_codes+17
    lda.b #$FF
else
    sta.w list_row_codes+6
endif
if !JP
    sta.w list_row_codes+15
endif
.L3:
    lda.w battle_inventory,y
    sta.w list_row_codes+5
if !JP
    lda.w battle_inventory+5,y
else
    sta.w list_row_codes+12
endif
if !JP
    sta.w list_row_codes+14
endif
    lda.w list_shows_pairs
    beq .L4
    lda.w battle_inventory,y
    sta.b battle_nmi_scratch_1
    lda.w battle_inventory+1,y
    sta.b battle_nmi_scratch_1+1
    lda.w battle_inventory+4,y
    jsr.w BattleGfxHandItemColor
    ora.w list_row_codes+3
    sta.w list_row_codes+3
if !JP
    lda.w battle_inventory+5,y
    sta.b battle_nmi_scratch_1
    lda.w battle_inventory+6,y
    sta.b battle_nmi_scratch_1+1
    lda.w battle_inventory+9,y
    jsr.w BattleGfxHandItemColor
    ora.w list_row_codes+12
    sta.w list_row_codes+12
endif
    bra .L5
.L4:
    lda.w battle_inventory+1,y
    jsr.w BattleGfxGrayBit
    ora.w list_row_codes+3
    sta.w list_row_codes+3
if !JP
    lda.w battle_inventory+6,y
    jsr.w BattleGfxGrayBit
    ora.w list_row_codes+12
    sta.w list_row_codes+12
endif
.L5:
    jsr.w BattleGfxAimRow
    jsr.w BattleGfxRowTextWrite
    ply
    rts

; @routine C1:4CDF BattleGfxDrawRageRow
; WHAT IT DOES: Draws a row of the rage list, two names.
; HOW: The list at $257E is the enemies' numbers, one byte each.
; WAITS: no.
; Entry: the row; the high byte of A is 0. Exit: A as the drawing left it. Y is kept.
    %at($C14CDF, $C14C9C)
BattleGfxDrawRageRow:
    phy
    asl a
    tay
    tdc
    tax
.L1:
    lda.l rage_row_text,x
    sta.w list_row_codes,x
    inx
    cpx.w #$000D
    bne .L1
    lda.w rage_list,y
    sta.w list_row_codes+5
    lda.w rage_list+1,y
    sta.w list_row_codes+11
    jsr.w BattleGfxAimRow
    jsr.w BattleGfxRowTextWrite
    ply
    rts

; @routine C1:4D05 BattleGfxDrawDanceRow
; WHAT IT DOES: Draws a row of the dance list, two names.
; HOW: The list at $267E is the dances' numbers, one byte each.
; WAITS: no.
; Entry: the row; the high byte of A is 0. Exit: A as the drawing left it. Y is kept.
    %at($C14D05, $C14CC2)
BattleGfxDrawDanceRow:
    phy
    asl a
    tay
    tdc
    tax
.L1:
    lda.l dance_row_text,x
    sta.w list_row_codes,x
    inx
    cpx.w #$000D
    bne .L1
    lda.w dance_list,y
    sta.w list_row_codes+5
    lda.w dance_list+1,y
    sta.w list_row_codes+11
    jsr.w BattleGfxAimRow
    jsr.w BattleGfxRowTextWrite
    ply
    rts

; @routine C1:4D2B BattleGfxDrawMagitekRow
; WHAT IT DOES: Draws a row of the Magitek list, two names.
; HOW: The lists are in ROM. Character 0, Terra, has all eight at C1:9109, everybody else
; the shorter list at C1:9111.
; WAITS: no.
; Entry: the row. Exit: A as the drawing left it. Y is kept.
    %at($C14D2B, $C14CE8)
BattleGfxDrawMagitekRow:
    phy
    asl a
    tay
    tdc
    tax
.L1:
    lda.l magitek_row_text,x
    sta.w list_row_codes,x
    inx
    cpx.w #$000D
    bne .L1
    tya
    tax
    lda.w menu_member
    asl a
    asl a
    asl a
    asl a
    asl a
    tay
    lda.w party_display_records,y
    bne .L2
    lda.l magitek_attacks_full,x
    sta.w list_row_codes+5
    lda.l magitek_attacks_full+1,x
    sta.w list_row_codes+11
    bra .L3
.L2:
    lda.l magitek_attacks_short,x
    sta.w list_row_codes+5
    lda.l magitek_attacks_short+1,x
    sta.w list_row_codes+11
.L3:
    jsr.w BattleGfxAimRow
    jsr.w BattleGfxRowTextWrite
    ply
    rts

; @routine C1:4D73 BattleGfxDrawLoreRow
; WHAT IT DOES: Draws a row of the lore list: one name in the US version, two in the
; Japanese.
; HOW: Entries of four bytes, number and flags first, from $216A on; gray for what cannot
; be cast.
; WAITS: no.
; Entry: the row; the high byte of A is 0. Exit: A as the drawing left it. Y is kept.
    %at($C14D73, $C14D30)
BattleGfxDrawLoreRow:
    phy
if !JP == 0
    sta.b battle_nmi_scratch_11
    lda.w menu_member
    asl a
    tax
    lda.b battle_nmi_scratch_11
    rep #$20
    asl a
    asl a
    clc
    adc.l member_spells_at,x
    tay
    tdc
    sep #$20
    tax
.L1:
    lda.l lore_row_text,x
    sta.w list_row_codes,x
    inx
    cpx.w #$000E
    bne .L1
    lda.w lore_entries,y
    sta.w list_row_codes+6
    lda.w lore_entries+1,y
    jsr.w BattleGfxGrayBit
    ora.w list_row_codes+4
    sta.w list_row_codes+4
    jsr.w BattleGfxAimRow
    jsr.w BattleGfxRowTextWrite
    ply
    rts
else
    asl a
    sta.b battle_nmi_scratch_11
    lda.w menu_member
    asl a
    tax
    lda.b battle_nmi_scratch_11
    rep #$20
    asl a
    asl a
    clc
    adc.l member_spells_at,x
    tay
    tdc
    sep #$20
    tax
.J1:
    lda.l spell_row_text,x
    sta.w list_row_codes,x
    inx
    cpx.w #$000E
    bne .J1
    lda.w spell_entries,y
    sta.w list_row_codes+6
    lda.w spell_entries+4,y
    sta.w list_row_codes+12
    lda.w spell_entries+1,y
    jsr.w BattleGfxGrayBit
    ora.w list_row_codes+4
    sta.w list_row_codes+4
    lda.w spell_entries+5,y
    jsr.w BattleGfxGrayBit
    ora.w list_row_codes+10
    sta.w list_row_codes+10
    jsr.w BattleGfxAimRow
    jsr.w BattleGfxRowTextWrite
    ply
    rts
endif

if !JP
; @routine_jp C1:4D82 BattleGfxDrawSpellTripleRow
; WHAT IT DOES: Draws a row of the magic list, three names.
; HOW: Entries of four bytes, number and flags first, from $2092 on; gray for what cannot
; be cast.
; WAITS: no.
; Entry: the row; the high byte of A is 0. Exit: A as the drawing left it. Y is kept.
    %at($C14D82, $C14D82)
BattleGfxDrawSpellTripleRow:
    phy
    sta.b battle_nmi_scratch_11
    asl a
    clc
    adc.b battle_nmi_scratch_11
    sta.b battle_nmi_scratch_11
    lda.w menu_member
    asl a
    tax
    lda.b battle_nmi_scratch_11
    rep #$20
    asl a
    asl a
    clc
    adc.l member_spells_at,x
    tay
    tdc
    sep #$20
    tax
.J1:
    lda.l text_blocks+152,x
    sta.w list_row_codes,x
    inx
    cpx.w #$0015
    bne .J1
    lda.w jp_spell_entries,y
    sta.w list_row_codes+5
    lda.w jp_spell_entries+4,y
    sta.w list_row_codes+11
    lda.w jp_spell_entries+8,y
    sta.w list_row_codes+17
    lda.w jp_spell_entries+1,y
    jsr.w BattleGfxGrayBit
    ora.w list_row_codes+3
    sta.w list_row_codes+3
    lda.w jp_spell_entries+5,y
    jsr.w BattleGfxGrayBit
    ora.w list_row_codes+9
    sta.w list_row_codes+9
    lda.w jp_spell_entries+9,y
    jsr.w BattleGfxGrayBit
    ora.w list_row_codes+15
    sta.w list_row_codes+15
    jsr.w BattleGfxAimRow
    jsr.w BattleGfxRowTextWrite
    ply
    rts
endif

if !JP == 0
; @routine C1:4DB2 BattleGfxDrawSpellRow
; WHAT IT DOES: Draws a row of the magic list, two names.
; HOW: Entries of four bytes, number and flags first, from $2092 on; gray for what cannot
; be cast.
; WAITS: no.
; Entry: the row; the high byte of A is 0. Exit: A as the drawing left it. Y is kept.
    %at($C14DB2, $C14DB2)
BattleGfxDrawSpellRow:
    phy
    asl a
    sta.b battle_nmi_scratch_11
    lda.w menu_member
    asl a
    tax
    lda.b battle_nmi_scratch_11
    rep #$20
    asl a
    asl a
    clc
    adc.l member_spells_at,x
    tay
    tdc
    sep #$20
    tax
.L1:
    lda.l spell_row_text,x
    sta.w list_row_codes,x
    inx
    cpx.w #$0010
    bne .L1
    lda.w spell_entries,y
    sta.w list_row_codes+5
    lda.w spell_entries+4,y
    sta.w list_row_codes+11
    lda.w spell_entries+1,y
    jsr.w BattleGfxGrayBit
    ora.w list_row_codes+3
    sta.w list_row_codes+3
    lda.w spell_entries+5,y
    jsr.w BattleGfxGrayBit
    ora.w list_row_codes+9
    sta.w list_row_codes+9
    jsr.w BattleGfxAimRow
    jsr.w BattleGfxRowTextWrite
    ply
    rts
endif

; @routine C1:4E04 BattleGfxAimRow
; WHAT IT DOES: Points the drawing at the row at $5755 and at where its letters go.
; HOW: Text address, target $5E4D, width of 32 tiles and attributes $21 go to $88DD.
; WAITS: no.
; Entry: nothing. Exit: nothing; the low byte of A is left $21.
    %at($C14E04, $C14DEB)
BattleGfxAimRow:
    ldx.w #$5755
    stx.w list_row_text_address
    ldx.w #$5E4D
    stx.w list_row_map_place
    lda.b #$20
    sta.w list_row_width
    lda.b #$21
    sta.w list_row_attributes
    rts

; @routine C1:4E1B BattleGfxDrawEsperRow
; WHAT IT DOES: Draws the esper of the member with the open menu, with what it costs.
; HOW: The first entry of the member's spell lists: number, flags and, last, the cost.
; WAITS: no.
; Entry: nothing. Exit: A as the drawing left it.
    %at($C14E1B, $C14E02)
BattleGfxDrawEsperRow:
    tdc
    tax
.L1:
    lda.l esper_row_text,x
    sta.w list_row_codes,x
    inx
    cpx.w #$0017
    bne .L1
    lda.w menu_member
    asl a
    tax
    rep #$20
    lda.l member_spells_at,x
    tax
    tdc
    sep #$20
    lda.w member_spell_lists,x
    sta.w list_row_codes+12
    lda.w member_spell_lists+3,x
    sta.w list_row_codes+21
    lda.w member_spell_lists+1,x
    jsr.w BattleGfxGrayBit
    ora.w list_row_codes+10
    sta.w list_row_codes+10
    jsr.w BattleGfxAimRow
    jmp.w BattleGfxRowTextWrite
