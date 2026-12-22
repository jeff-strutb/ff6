; The spell list of the skills screen: its order, its lines, what a spell costs and who knows it.

; @routine C3:4F1C MenuMagicList
; WHAT IT DOES: Lists the spells in the order the player has chosen for the three kinds of magic.
; HOW: Fills the list at $7E:9D89 with $FF, then takes from C3:4F49 the four bytes of the order
; in the low three bits of $1D54: the first spell of each kind, ended by $FF.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C34F1C, $C355EB)
MenuMagicList:
    ldx.w #$9D89
    stx.w WMADDL
    ldx.w #ver($0036,$003C)
    lda.b #$FF
.L1:
    sta.w WMDATA
    dex
    bne .L1
    tdc
    tay
    lda.w config_other
    and.b #$07
    asl a
    asl a
    tax
.L2:
    phx
    lda.l magic_orders,x
    cmp.b #$FF
    beq .L3
    jsr.w MenuMagicListKind
    plx
    inx
    bra .L2
.L3:
    plx
    rts

; @routine C3:4F61 MenuMagicListKind
; WHAT IT DOES: Puts the spells of one kind into the list.
; HOW: Attack magic is 24 spells from 0, healing magic 9 from 45, the rest 21 from 24. The
; Japanese version, with three spells to a line, leaves a line free behind each.
; WAITS: no.
; Entry: A is the first spell, Y where the kind begins in the list. Exit: Y is where the next one
; begins.
    %at($C34F61, $C35630)
MenuMagicListKind:
    cmp.b #$00
    beq .L1
    cmp.b #$2D
    beq .L2
    ldx.w #$0015
    bra .L3
.L1:
    ldx.w #$0018
    bra .L3
.L2:
    ldx.w #$0009
    bra .L3
.L3:
    stx.b menu_scratch_byte_1
    tax
.L4:
    tyx
    sta.l menu_list_entries,x
    inc a
    iny
    dec.b menu_scratch_byte_1
    bne .L4
if !JP
    iny
    iny
    iny
endif
    rts

; @routine C3:4F87 MenuMagicLines
; WHAT IT DOES: Writes the lines of the spell list that are on the screen.
; HOW: Eight lines, Japanese nine; each is two rows of the map, which goes round after 32.
; WAITS: for the part of a line outside the picture.
; Entry: the first row at $4A. Exit: nothing.
    %at($C34F87, $C35659)
MenuMagicLines:
    jsr.w MenuListFirstRow
    ldy.w #ver($0008,$0009)
.L1:
    phy
    jsr.w MenuMagicLine
    lda.b menu_scratch_row
    inc a
    inc a
    and.b #$1F
    sta.b menu_scratch_row
    ply
    dey
    bne .L1
    rts

; @routine C3:4F9E MenuMagicLine
; WHAT IT DOES: Writes one line of the spell list: two spells, Japanese three.
; HOW: The names' table is set before each.
; WAITS: for the part of a line outside the picture.
; Entry: the entry at $E5, the map row at $E6. Exit: nothing.
    %at($C34F9E, $C35670)
MenuMagicLine:
    jsr.w MenuSpellNames
if !JP
    ldx.w #$0003
    jsr.w MenuMagicEntry
    inc.b menu_scratch_entry
    jsr.w MenuSpellNames
else
    ldx.w #$0003
endif
if !JP
    ldx.w #$000C
endif
    jsr.w MenuMagicEntry
    inc.b menu_scratch_entry
    jsr.w MenuSpellNames
    ldx.w #ver($0010,$0015)
    jsr.w MenuMagicEntry
    inc.b menu_scratch_entry
    rts

; @routine C3:4FB5 MenuSpellNames
; WHAT IT DOES: Chooses the table of spell names for the name writer.
; HOW: Letters to a name at $EB, the table's pointer at $EF.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C34FB5, $C35692)
MenuSpellNames:
    ldy.w #ver($0007,$0005)
    sty.b menu_scratch_address_2
    ldy.w #ver($F567,$7400)
    sty.b menu_scratch_address_3
if !JP == 0
    lda.b #$E6
else
    lda.b #$ED
endif
    sta.b menu_scratch_word_1
    rts

; @routine C3:4FC4 MenuMagicEntry
; WHAT IT DOES: Writes one spell of the list with its cost, or with how far it is learned.
; HOW: The player switches between the two with a button, which turns $9E over. With the cost
; only learned spells are shown, white if they can be cast now; with the progress, all that are
; begun. An entry not shown is taken out of the list and blanked.
; WAITS: for the part of a line outside the picture.
; Entry: X is the column; the entry at $E5, the map row at $E6. Exit: nothing.
    %at($C34FC4, $C356A1)
MenuMagicEntry:
    lda.b menu_scratch_row
if !JP == 0
    inc a
endif
    jsr.w MenuMapPlace
    rep #$20
    txa
    sta.l menu_built_text
    sep #$20
    lda.b menu_screen_value_2
    beq .L3
    jsr.w MenuListEntry
    jsr.w MenuSpellUsable
    jsr.w MenuListEntry
    cmp.b #$FF
    beq .L1
    jsr.w MenuSpellProgress
    cmp.b #$FF
    bne .L1
    jsr.w MenuListEntry
    jsr.w MenuBuildName
    ldx.w #ver($9E92,$9E90)
    stx.w WMADDL
    lda.b #$FF
    sta.w WMDATA
    jsr.w MenuListEntry
    jsr.w MenuAttackCost
    jsr.w MenuNumberByte
    lda.b menu_digits+1
    sta.w WMDATA
    lda.b menu_digits+2
    sta.w WMDATA
if !JP == 0
    lda.b #$FF
    sta.w WMDATA
endif
    stz.w WMDATA
    jmp.w MenuBuiltText
.L1:
    tdc
    lda.b menu_scratch_entry
    tax
    lda.b #$FF
    sta.l menu_list_entries,x
    jsr.w MenuSpellRefused
    ldy.w #ver($000B,$0008)
    ldx.w #$9E8B
    stx.w WMADDL
    lda.b #$FF
.L2:
    sta.w WMDATA
    dey
    bne .L2
    stz.w WMDATA
    jmp.w MenuBuiltText
.L3:
    jsr.w MenuListEntry
    cmp.b #$FF
    beq .L1
    jsr.w MenuSpellProgress
    cmp.b #$00
    beq .L1
    jsr.w MenuListEntry
    jsr.w MenuBuildName
    ldx.w #ver($9E92,$9E90)
    stx.w WMADDL
    jsr.w MenuListEntry
    jsr.w MenuSpellProgress
    cmp.b #$FF
    beq .L5
    pha
    jsr.w MenuSpellRefused
    lda.b #$2C
    sta.b menu_text_attribute
if !JP == 0
    lda.b #$C7
    sta.w WMDATA
endif
    pla
    jsr.w MenuNumberByte
    lda.b menu_digits+1
    sta.w WMDATA
    lda.b menu_digits+2
    sta.w WMDATA
    lda.b #$CD
    sta.w WMDATA
.L4:
    stz.w WMDATA
    jmp.w MenuBuiltText
.L5:
    lda.b #$24
    sta.b menu_text_attribute
    jsr.w MenuListEntry
    jsr.w MenuSpellUsable
    lda.b #$FF
    sta.w WMDATA
    sta.w WMDATA
    sta.w WMDATA
if !JP == 0
    sta.w WMDATA
endif
    bra .L4

; @routine C3:50A2 MenuSpellProgress
; WHAT IT DOES: Tells how far the member on view has learned a spell.
; HOW: Character 12, who learns nothing himself, knows what the others in the party know.
; WAITS: no.
; Entry: A is the spell; the member at $28. Exit: A is the progress, $FF for known.
    %at($C350A2, $C35771)
MenuSpellProgress:
    sta.b menu_scratch_byte_1
    jsr.w MenuMemberRecord
    lda.w zero_word,y
    cmp.b #$0C
    beq MenuPartyKnowsSpell

; @routine C3:50AE MenuCharacterSpell
; WHAT IT DOES: Tells how far a character has learned a spell.
; HOW: 54 bytes to a character from $1A6E. The sum takes the carry of the compare before it, so
; for a character past 12 it would look one spell further on; those have no such table.
; WAITS: no.
; Entry: A is the character, the spell at $E0, carry. Exit: A is the progress, $FF for known.
    %at($C350AE, $C3577D)
MenuCharacterSpell:
    sta.w WRMPYA
    lda.b #$36
    sta.w WRMPYB
    tdc
    lda.b menu_scratch_byte_1
    rep #$20
    adc.w RDMPYL
    tax
    sep #$20
    lda.w spells_known,x
    rts

; @routine C3:50C5 MenuPartyKnowsSpell
; WHAT IT DOES: Tells if somebody else in the party knows a spell in full.
; HOW: Asks for each of the four members but the one on view, skipping empty places and
; characters from 12 on.
; WAITS: no.
; Entry: the spell at $E0, the member on view at $28. Exit: A $FF for yes, 0 for no.
    %at($C350C5, $C35794)
MenuPartyKnowsSpell:
    stz.b menu_scratch_byte_2
.L1:
    tdc
    lda.b menu_scratch_byte_2
    cmp.b menu_chosen_number
    beq .L2
    asl a
    tax
    ldy.b menu_member_records,x
    beq .L2
    lda.w zero_word,y
    cmp.b #$0C
    bcs .L2
    jsr.w MenuCharacterSpell
    cmp.b #$FF
    beq .L3
.L2:
    inc.b menu_scratch_byte_2
    lda.b menu_scratch_byte_2
    cmp.b #$04
    bne .L1
    tdc
.L3:
    rts

; @routine C3:50EC MenuListEntry
; WHAT IT DOES: Reads the entry of the list that is being written.
; HOW: The list at $7E:9D89, the number at $E5.
; WAITS: no.
; Entry: nothing. Exit: A is the entry.
    %at($C350EC, $C357BB)
MenuListEntry:
    tdc
    lda.b menu_scratch_entry
    tax
    lda.l menu_list_entries,x
    rts

; @routine C3:50F5 MenuAttackRecord
; WHAT IT DOES: Finds an attack's record among those of 14 bytes each.
; HOW: Leaves the product in the picture chip's multiplier, which is free between lines only.
; WAITS: for the part of a line outside the picture.
; Entry: A is the attack. Exit: the offset can be read at $2134.
    %at($C350F5, $C357C4)
MenuAttackRecord:
    pha
.L1:
    lda.w HVBJOY
    and.b #$40
    beq .L1
    pla
    sta.w M7A
    stz.w M7A
    lda.b #$0E
    sta.w M7B
    sta.w M7B
    rts

; @routine C3:510D MenuAttackCost
; WHAT IT DOES: Tells how many magic points an attack costs the member on view.
; HOW: Byte 5 of the record. Lore $99 costs one point for each half hour of play instead. The
; relics' bits at $11D7 change it: bit 6 makes it 1, bit 5 halves it, rounded up.
; WAITS: for the part of a line outside the picture.
; Entry: A is the attack. Exit: A and X are the cost.
    %at($C3510D, $C357DC)
MenuAttackCost:
    pha
    jsr.w MenuAttackRecord
    ldx.w MPYL
    lda.l attack_cost,x
    sta.b menu_scratch_byte_1
    pla
    cmp.b #$99
    bne .L1
    lda.w play_time_hours
    asl a
    sta.b menu_scratch_byte_1
    lda.w play_time_minutes
    cmp.b #$1E
    bcc .L1
    inc.b menu_scratch_byte_1
.L1:
    lda.w relic_effects_magic
    bit.b #$40
    beq .L2
    tdc
    lda.b #$01
    bra .L4
.L2:
    lda.w relic_effects_magic
    bit.b #$20
    beq .L3
    tdc
    lda.b menu_scratch_byte_1
    inc a
    lsr a
    bra .L4
.L3:
    tdc
    lda.b menu_scratch_byte_1
.L4:
    tax
    rts

; @routine C3:514D MenuSpellUsable
; WHAT IT DOES: Finds out if a spell can be cast from the menu now, and marks the entry so.
; HOW: Bit 0 of byte 3 of its record must be set; X-Zone and Warp also need their bits in $0201,
; which the game sets where one may leave. A member who is an imp can cast Imp only. Last, the
; cost must not be above his magic points at $0D of the record.
; WAITS: for the part of a line outside the picture.
; Entry: A is the spell; the entry at $E5, the member at $28. Exit: carry as the last compare
; leaves it, which says nothing about the spell; the attribute at $29 and in the list $7E:9E09.
    %at($C3514D, $C3581C)
MenuSpellUsable:
    cmp.b #$2A
    beq .L4
    cmp.b #$12
    beq .L3
.L1:
    jsr.w MenuAttackRecord
    ldx.w MPYL
    lda.l attack_menu_flags,x
    and.b #$01
    beq .L2
    jsr.w MenuListEntry
    jsr.w MenuAttackCost
    jmp.w .L5
.L2:
    bra MenuSpellRefused
.L3:
    sta.b menu_scratch_byte_4
    lda.w menu_operand
    bit.b #$01
    beq .L2
    lda.b menu_scratch_byte_4
    bra .L1
.L4:
    sta.b menu_scratch_byte_4
    lda.w menu_operand
    bit.b #$02
    beq .L2
    lda.b menu_scratch_byte_4
    bra .L1
.L5:
    stx.b menu_scratch_byte_3
    jsr.w MenuMemberRecord
    lda.w menu_send_first_to,y
    and.b #$20
    beq .L6
    jsr.w MenuListEntry
    cmp.b #$23
    bne MenuSpellRefused
.L6:
    rep #$20
    lda.w menu_buttons_before+1,y
    sta.b menu_scratch_byte_1
    sep #$20
    ldx.b menu_scratch_byte_3
    cpx.b menu_scratch_byte_1
    beq .L7
    bcs MenuSpellRefused
.L7:
    tdc
    lda.b menu_scratch_entry
    tax
    lda.b #$20
    sta.b menu_text_attribute
    sta.l menu_second_list,x
    rts

; @routine C3:51B9 MenuSpellRefused
; WHAT IT DOES: Marks the entry of the spell list as one that cannot be cast now.
; HOW: Its attribute, at $29 for the text and in the list at $7E:9E09.
; WAITS: no.
; Entry: the entry at $E5. Exit: nothing.
    %at($C351B9, $C35888)
MenuSpellRefused:
    tdc
    lda.b menu_scratch_entry
    tax
    lda.b #$28
    sta.b menu_text_attribute
    sta.l menu_second_list,x
    rts

; @routine C3:51C6 MenuMagicCostNow
; WHAT IT DOES: Writes beside the heading what the spell under the hand costs.
; HOW: A text of two digits put together at $7E:9E89.
; WAITS: for the part of a line outside the picture.
; Entry: the hand's choice at $4B. Exit: nothing.
    %at($C351C6, $C35895)
MenuMagicCostNow:
    lda.b #$20
    sta.b menu_text_attribute
    rep #$20
    lda.w #ver($81BF,$80D3)
    sta.l menu_built_text
    sep #$20
    ldx.w #$9E8B
    stx.w WMADDL
    tdc
    lda.b menu_hand_number
    tax
    lda.l menu_list_entries,x
    jsr.w MenuAttackCost
    jsr.w MenuNumberByte
    lda.b menu_digits+1
    sta.w WMDATA
    lda.b menu_digits+2
    sta.w WMDATA
    stz.w WMDATA
    jmp.w MenuBuiltText
