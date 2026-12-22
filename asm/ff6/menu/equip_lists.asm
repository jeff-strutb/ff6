; The list of things in the bag that a member can put in a slot, and its order by strength.

; @routine C3:9795 MenuListWeapons
; WHAT IT DOES: Lists the weapons in the bag that the member can hold.
; HOW: Goes through the item records. The bag's last place, 255, is never looked at.
; WAITS: for the part of a line outside the picture, where the multiplier may be used.
; Entry: the member's place in the party at $28. Exit: the list at $9D8A, its length at $9D89.
    %at($C39795, $C39F84)
MenuListWeapons:
    jsr.w MenuListBegin
    jsr.w MenuWearerBitOfMember
    ldx.b zero_word
    txy
.L1:
    tdc
    lda.w bag_items,y
    cmp.b #$FF
    beq .L2
    jsr.w MenuItemRecordOffset
    ldx.w MPYL
    lda.l item_data,x
    and.b #$07
    cmp.b #$01
    bne .L2
    rep #$20
    lda.l item_data+1,x
    bit.b menu_scratch_address_1
    beq .L2
    sep #$20
    tya
    sta.w WMDATA
    inc.b menu_scratch_byte_1
.L2:
    sep #$20
    iny
    cpy.w #$00FF
    bne .L1
    lda.b menu_scratch_byte_1
    sta.l menu_list_entries
    rts

; @routine C3:97D7 MenuListShields
; WHAT IT DOES: Lists the shields in the bag that the member can hold.
; HOW: As with the weapons.
; WAITS: for the part of a line outside the picture, where the multiplier may be used.
; Entry: the member's place in the party at $28. Exit: the list at $9D8A, its length at $9D89.
    %at($C397D7, $C39FC6)
MenuListShields:
    jsr.w MenuListBegin
    jsr.w MenuWearerBitOfMember
    ldx.b zero_word
    txy
.L1:
    tdc
    lda.w bag_items,y
    cmp.b #$FF
    beq .L2
    jsr.w MenuItemRecordOffset
    ldx.w MPYL
    lda.l item_data,x
    and.b #$07
    cmp.b #$03
    bne .L2
    rep #$20
    lda.l item_data+1,x
    bit.b menu_scratch_address_1
    beq .L2
    sep #$20
    tya
    sta.w WMDATA
    inc.b menu_scratch_byte_1
.L2:
    sep #$20
    iny
    cpy.w #$00FF
    bne .L1
    lda.b menu_scratch_byte_1
    sta.l menu_list_entries
    rts

; @routine C3:9B59 MenuListForSlot
; WHAT IT DOES: Lists the things in the bag that the member can put in the slot under the hand.
; HOW: Slots 0 and 1, the hands: weapons and shields. 2: things for the head. 3: for the body.
; The bag's last place, 255, is never looked at.
; WAITS: for the part of a line outside the picture, where the multiplier may be used.
; Entry: the slot at $4B, the member's place in the party at $28. Exit: the list at $9D8A, its
; length at $9D89.
    %at($C39B59, $C3A348)
MenuListForSlot:
    jsr.w MenuListBegin
    jsr.w MenuWearerBitOfMember
    lda.b #$20
    sta.b menu_text_attribute
    lda.b menu_hand_number
    cmp.b #$02
    beq .L6
    cmp.b #$03
    beq .L1
    bra .L2
.L1:
    jmp.w .L9
.L2:
    ldx.b zero_word
    txy
.L3:
    tdc
    lda.w bag_items,y
    cmp.b #$FF
    beq .L5
    jsr.w MenuItemRecordOffset
    ldx.w MPYL
    lda.l item_data,x
    and.b #$07
    cmp.b #$01
    beq .L4
    cmp.b #$03
    bne .L5
.L4:
    rep #$20
    lda.l item_data+1,x
    bit.b menu_scratch_address_1
    beq .L5
    sep #$20
    tya
    sta.w WMDATA
    inc.b menu_scratch_byte_1
.L5:
    sep #$20
    iny
    cpy.w #$00FF
    bne .L3
    lda.b menu_scratch_byte_1
    sta.l menu_list_entries
    rts
.L6:
    ldx.b zero_word
    txy
.L7:
    tdc
    lda.w bag_items,y
    cmp.b #$FF
    beq .L8
    jsr.w MenuItemRecordOffset
    ldx.w MPYL
    lda.l item_data,x
    and.b #$07
    cmp.b #$04
    bne .L8
    rep #$20
    lda.l item_data+1,x
    bit.b menu_scratch_address_1
    beq .L8
    sep #$20
    tya
    sta.w WMDATA
    inc.b menu_scratch_byte_1
.L8:
    sep #$20
    iny
    cpy.w #$00FF
    bne .L7
    lda.b menu_scratch_byte_1
    sta.l menu_list_entries
    rts
.L9:
    ldx.b zero_word
    txy
.L10:
    tdc
    lda.w bag_items,y
    cmp.b #$FF
    beq .L11
    jsr.w MenuItemRecordOffset
    ldx.w MPYL
    lda.l item_data,x
    and.b #$07
    cmp.b #$02
    bne .L11
    rep #$20
    lda.l item_data+1,x
    bit.b menu_scratch_address_1
    beq .L11
    sep #$20
    tya
    sta.w WMDATA
    inc.b menu_scratch_byte_1
.L11:
    sep #$20
    iny
    cpy.w #$00FF
    bne .L10
    lda.b menu_scratch_byte_1
    sta.l menu_list_entries
    rts

; @routine C3:9C2A MenuListBegin
; WHAT IT DOES: Empties the list of things to wear.
; HOW: Marks its first nine places $FF, points the work RAM port at it, and sets the count at
; $E0 to 0.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C39C2A, $C3A419)
MenuListBegin:
    ldx.b zero_word
    lda.b #$FF
.L1:
    sta.l menu_counted_list,x
    inx
    cpx.w #$0009
    bne .L1
    ldx.w #$9D8A
    stx.w WMADDL
    stz.b menu_scratch_byte_1
    rts

; @routine C3:9C41 MenuWearerBitOfMember
; WHAT IT DOES: Finds the bit that stands for the shown member in the items' list of wearers.
; HOW: Takes the character's number from the record and goes on with the common part.
; WAITS: no.
; Entry: the member's place in the party at $28. Exit: the bits at $E7.
    %at($C39C41, $C3A430)
MenuWearerBitOfMember:
    jsr.w MenuTakeUpChosenMember
    tdc
    lda.w zero_word,y

; @routine C3:9C48 MenuWearerBit
; WHAT IT DOES: Finds the bit that stands for a character in the items' list of wearers.
; HOW: One word for each character at C3:9C67. With the relic that allows heavy things
; ($11D8 bit 5) bit 15 is set too.
; WAITS: no.
; Entry: A's low byte is the character's number, its high byte 0. Exit: the bits at $E7.
    %at($C39C48, $C3A437)
MenuWearerBit:
    asl a
    tax
    rep #$20
    lda.l character_bits,x
    sta.b menu_scratch_address_1
    sep #$20
    lda.w relic_effects_equipment
    and.b #$20
    beq .L1
    rep #$20
    lda.b menu_scratch_address_1
    ora.w #$8000
    sta.b menu_scratch_address_1
    sep #$20
.L1:
    rts

; @routine C3:A051 MenuListRelics
; WHAT IT DOES: Lists the relics in the bag that the member can wear.
; HOW: As with the weapons. The US version looks at all 256 places of the bag, the Japanese one
; leaves the last out.
; WAITS: for the part of a line outside the picture, where the multiplier may be used.
; Entry: the member's place in the party at $28. Exit: the list at $9D8A, its length at $9D89.
    %at($C3A051, $C3A85F)
MenuListRelics:
    jsr.w MenuListBegin
    jsr.w MenuWearerBitOfMember
    lda.b #$20
    sta.b menu_text_attribute
    ldx.b zero_word
    txy
.L1:
    tdc
    lda.w bag_items,y
    cmp.b #$FF
    beq .L2
    jsr.w MenuItemRecordOffset
    ldx.w MPYL
    lda.l item_data,x
    and.b #$07
    cmp.b #$05
    bne .L2
    rep #$20
    lda.l item_data+1,x
    bit.b menu_scratch_address_1
    beq .L2
    sep #$20
    tya
    sta.w WMDATA
    inc.b menu_scratch_byte_1
.L2:
    sep #$20
    iny
    cpy.w #ver($0100,$00FF)
    bne .L1
    lda.b menu_scratch_byte_1
    sta.l menu_list_entries
    rts

; @routine C3:A150 MenuListSort
; WHAT IT DOES: Puts the list of things to wear in order, the strongest first.
; HOW: Writes each item's strength, byte $14 of its record, to $AC8D and has both lists sorted.
; A list of none or one is left as it is.
; WAITS: for the part of a line outside the picture, where the multiplier may be used.
; Entry: the list at $9D8A, its length at $9D89. Exit: the list in order.
    %at($C3A150, $C3A95E)
MenuListSort:
    ldx.w #$AC8D
    stx.w WMADDL
    lda.l menu_list_entries
    beq .L2
    cmp.b #$01
    beq .L2
    sta.b menu_scratch_address_1
    stz.b menu_scratch_address_1+1
    tdc
    tax
    tay
.L1:
    lda.l menu_counted_list,x
    phx
    tay
    lda.w bag_items,y
    jsr.w MenuItemRecordOffset
    ldx.w MPYL
    lda.l item_data+20,x
    sta.w WMDATA
    plx
    inx
    cpx.b menu_scratch_address_1
    bne .L1
    jsr.w MenuListSortPasses
.L2:
    rts

; @routine C3:A187 MenuListSortPasses
; WHAT IT DOES: Sorts the strengths and the list along with them, greatest first.
; HOW: Bubble sort: as many passes as there are pairs, each over the whole list.
; WAITS: no.
; Entry: the strengths at $AC8D, the list at $9D8A, the length at $E7, 2 or more. Exit: $E7 is one
; less.
    %at($C3A187, $C3A995)
MenuListSortPasses:
    dec.b menu_scratch_address_1
    phb
    lda.b #$7E
    pha
    plb
    tdc
    tay
.L1:
    tdc
    tax
.L2:
    lda.w menu_work_area,x
    cmp.w menu_work_area+1,x
    bcs .L3
    sta.b menu_scratch_byte_1
    lda.w menu_counted_list,x
    sta.b menu_scratch_byte_2
    lda.w menu_work_area+1,x
    sta.w menu_work_area,x
    lda.w menu_counted_list+1,x
    sta.w menu_counted_list,x
    lda.b menu_scratch_byte_1
    sta.w menu_work_area+1,x
    lda.b menu_scratch_byte_2
    sta.w menu_counted_list+1,x
.L3:
    inx
    cpx.b menu_scratch_address_1
    bne .L2
    iny
    cpy.b menu_scratch_address_1
    bne .L1
    plb
    rts
