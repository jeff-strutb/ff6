; Which entry of a battle menu's list the cursor is on: from the top row, the row and the column
; to the entry's place in memory.

; @routine C1:8298 BattleGfxEsperBarred
; WHAT IT DOES: Finds a member's esper and tells whether it cannot be called.
; HOW: Bit 7 of the entry's flags at $208F, the first entry of the member's lists.
; WAITS: no.
; Entry: the high byte of A goes into the index. Exit: A the flags, X the member's lists, carry set
; when the esper is barred or there is none.
    %at($C18298, $C18230)
BattleGfxEsperBarred:
    lda.w menu_member
    asl a
    tax
    rep #$20
    lda.l member_spells_at,x
    tax
    tdc
    sep #$20
    lda.w member_spell_lists+1,x
    bmi .L1
    clc
    rts
.L1:
    sec
    rts

; @routine C1:83F4 BattleGfxPlaceOfLore
; WHAT IT DOES: Finds the lore the cursor is on.
; HOW: One lore a row in the US version, two in the Japanese one; four bytes each, added to
; the member's lists.
; WAITS: no.
; Entry: the high byte of A goes into the sums. Exit: A 0, X the place, counted from $216A, and the
; carry of the last sum.
    %at($C183F4, $C18393)
BattleGfxPlaceOfLore:
    phy
    lda.w menu_member
    tay
    asl a
    tax
    lda.w lore_list_top,y
    clc
    adc.w lore_list_row,y
if !JP
    asl a
    clc
    adc.w lore_list_column,y
endif
    rep #$20
    asl a
    asl a
    clc
    adc.l member_spells_at,x
    tax
    tdc
    sep #$20
    ply
    rts

; @routine C1:8411 BattleGfxPlaceOfSpell
; WHAT IT DOES: Finds the spell the cursor is on.
; HOW: Two spells a row in the US version, three in the Japanese one; four bytes each, added
; to the member's lists.
; WAITS: no.
; Entry: the high byte of A goes into the sums. Exit: A 0, X the place, counted from $2092, and the
; carry of the last sum.
    %at($C18411, $C183B5)
BattleGfxPlaceOfSpell:
    phy
    lda.w menu_member
    tay
    asl a
    tax
    lda.w spell_list_top,y
    clc
    adc.w spell_list_row,y
    sta.b battle_nmi_scratch_11
    asl a
    clc
if !JP
    adc.b battle_nmi_scratch_11
    clc
endif
    adc.w spell_list_column,y
    rep #$20
    asl a
    asl a
    clc
    adc.l member_spells_at,x
    tax
    tdc
    sep #$20
    ply
    rts

; @routine C1:8435 BattleGfxPlaceOfRage
; WHAT IT DOES: Finds the rage the cursor is on.
; HOW: Two a row, one byte each. The row is doubled at 16 bits.
; WAITS: no.
; Entry: the high byte of A goes into the sum. Exit: A 0, X the place, counted from $257E.
    %at($C18435, $C183DC)
BattleGfxPlaceOfRage:
    ldx.w menu_member
    lda.w rage_list_column,x
    sta.b battle_nmi_scratch_11
    stz.b battle_nmi_scratch_11+1
    lda.w rage_list_top,x
    clc
    adc.w rage_list_row,x
    rep #$20
    asl a
    clc
    adc.b battle_nmi_scratch_11
    tax
    tdc
    sep #$20
    rts

; @routine C1:8451 BattleGfxPlaceOfThrow
; WHAT IT DOES: Finds the thing to throw the cursor is on.
; HOW: One a row in the US version, two in the Japanese one; three bytes each.
; WAITS: no.
; Entry: the high byte of A goes into the sum. Exit: A 0, X the place, counted from $4005.
    %at($C18451, $C183F8)
BattleGfxPlaceOfThrow:
    phy
    lda.w menu_member
    tay
    asl a
    tax
    lda.w throw_list_top,y
    clc
    adc.w throw_list_row,y
if !JP
    asl a
    clc
    adc.w throw_list_column,y
endif
    rep #$20
    sta.b battle_nmi_scratch_11
    asl a
    clc
    adc.b battle_nmi_scratch_11
    tax
    tdc
    sep #$20
    ply
    rts

; @routine C1:846D BattleGfxPlaceOfTool
; WHAT IT DOES: Finds the tool the cursor is on.
; HOW: Two a row, three bytes each.
; WAITS: no.
; Entry: the high byte of A goes into the sum. Exit: A 0, X the place, counted from $4005.
    %at($C1846D, $C18419)
BattleGfxPlaceOfTool:
    phy
    lda.w menu_member
    tay
    asl a
    tax
    lda.w tools_list_top,y
    clc
    adc.w tool_list_row,y
    asl a
    clc
    adc.w tool_list_column,y
    rep #$20
    sta.b battle_nmi_scratch_11
    asl a
    clc
    adc.b battle_nmi_scratch_11
    tax
    tdc
    sep #$20
    ply
    rts

; @routine C1:848E BattleGfxPlaceOfMagitek
; WHAT IT DOES: Finds the Magitek attack the cursor is on.
; HOW: Two a row, no scrolling.
; WAITS: no.
; Entry: the high byte of A is kept. Exit: the attack's number in the list.
    %at($C1848E, $C1843A)
BattleGfxPlaceOfMagitek:
    ldx.w menu_member
    lda.w magitek_list_row,x
    asl a
    clc
    adc.w magitek_list_column,x
    tax
    rts

; @routine C1:849B BattleGfxPlaceOfDance
; WHAT IT DOES: Finds the dance the cursor is on.
; HOW: Two a row, no scrolling.
; WAITS: no.
; Entry: the high byte of A is kept. Exit: X the dance's number in the list, and the sum's carry,
; always clear.
    %at($C1849B, $C18447)
BattleGfxPlaceOfDance:
    ldx.w menu_member
    lda.w dance_list_row,x
    asl a
    clc
    adc.w dance_list_column,x
    tax
    rts
