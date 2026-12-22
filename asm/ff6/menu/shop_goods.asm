; The shop: the list of goods, what is known of one of them, and how many the party has.

; @routine C3:B986 ShopDrawGoods
; WHAT IT DOES: Writes the list of goods with their prices.
; HOW: For each of eight: the place in the map comes from a list in this bank, the item from the
; shop's record. An item goes to $7E:9D89 on, its price to $7E:9F09 on. $FF is an empty place. The
; number of goods becomes the number of rows for the hand. Then what the party has of them is counted
; and that of the chosen one shown.
; WAITS: for the parts of lines outside the picture.
; Entry: nothing. Exit: nothing.
    %at($C3B986, $C3C8E3)
ShopDrawGoods:
    jsr.w ShopDrawHeading
    ldy.w #ver($C385,$D2D8)
if !JP == 0
    jsr.w MenuTextHere
else
    jsr.w MenuFrameTilesOrText
endif
    jsr.w ShopWriteOwnedHeadings
    ldy.b zero_word
    sty.b menu_scratch_word_1
    stz.b menu_scratch_row
.L1:
    rep #$20
    lda.b menu_scratch_word_1
    asl a
    tax
    lda.l shop_goods_lines,x
    sta.l menu_built_text
    lda.b menu_scratch_word_1
    clc
    adc.b menu_member_record
    inc a
    tax
    sep #$20
    lda.l shop_data,x
    ldx.b menu_scratch_word_1
    sta.l menu_list_entries,x
    cmp.b #$FF
    beq .L2
    jsr.w ShopCopyItemName
    jsr.w MenuBuiltText
    ldx.b menu_scratch_word_1
    lda.l menu_list_entries,x
    jsr.w MenuItemRecordOffset
    jsr.w ShopFindPrice
    jsr.w MenuNumberWord
    rep #$20
    lda.l menu_built_text
    clc
    adc.w #ver($001A,$0056)
    tax
    sep #$20
    jsr.w MenuDigitsFive
    inc.b menu_scratch_row
.L2:
    ldy.b menu_scratch_word_1
    iny
    sty.b menu_scratch_word_1
    cpy.w #$0008
    bne .L1
    lda.b menu_scratch_row
    sta.b menu_hand_rows
    jsr.w ShopCountGoodsInBag
    jsr.w ShopShowInBag
    jsr.w ShopShowWornToBuy
    rts

; @routine C3:BABA ShopShowItemToBuy
; WHAT IT DOES: Fills the page that asks how many to buy.
; HOW: The item's strength, how many are in the bag and how many worn, its name, and a number that
; begins at 1 with what it costs.
; WAITS: for the parts of lines outside the picture.
; Entry: the choice at $4B; the place of the name begun at $7E:9E89. Exit: nothing.
    %at($C3BABA, $C3CA17)
ShopShowItemToBuy:
    jsr.w ShopStrengthToBuy
    jsr.w ShopShowInBag
    jsr.w ShopShowWornToBuy
    jsr.w ShopChosenGoods
    jsr.w ShopCopyItemName
    jsr.w MenuBuiltText
    lda.b #$01
    sta.b menu_chosen_number
    jmp.w ShopShowSumToPay

; @routine C3:BAD3 ShopShowItemToSell
; WHAT IT DOES: Fills the page that asks how many to sell.
; HOW: As the page for buying, but the item and its number come from the bag, and the money
; is what the item brings.
; WAITS: for the parts of lines outside the picture.
; Entry: the bag's place at $4B; the place of the name begun at $7E:9E89. Exit: nothing.
    %at($C3BAD3, $C3CA30)
ShopShowItemToSell:
    jsr.w ShopShowBagNumber
    jsr.w ShopShowWornToSell
    jsr.w ShopStrengthToSell
    jsr.w ShopChosenInBag
    jsr.w ShopCopyItemName
    jsr.w MenuBuiltText
    lda.b #$01
    sta.b menu_chosen_number
    jmp.w ShopShowSumToGet

; @routine C3:BAEC ShopStrengthToBuy
; WHAT IT DOES: Shows the strength of the chosen one of the goods.
; HOW: Finds the item and goes on.
; WAITS: for the part of a line outside the picture.
; Entry: the choice at $4B. Exit: nothing.
    %at($C3BAEC, $C3CA49)
ShopStrengthToBuy:
    jsr.w ShopChosenGoods
    jmp.w ShopWriteStrength

; @routine C3:BAF2 ShopStrengthToSell
; WHAT IT DOES: Shows the strength of the chosen thing in the bag.
; HOW: Finds the item and goes on.
; WAITS: for the part of a line outside the picture.
; Entry: the bag's place at $4B. Exit: nothing.
    %at($C3BAF2, $C3CA4F)
ShopStrengthToSell:
    jsr.w ShopChosenInBag
    jmp.w ShopWriteStrength

; @routine C3:BAF8 ShopWriteStrength
; WHAT IT DOES: Shows how strong a weapon is or how well a piece of armour guards.
; HOW: Byte $14 of the item's record, three digits. Tools and things that are used up have
; none. The Japanese version writes no further mark for a weapon.
; WAITS: for the part of a line outside the picture.
; Entry: A is the item. Exit: nothing.
    %at($C3BAF8, $C3CA55)
ShopWriteStrength:
    jsr.w MenuItemRecordOffset
    ldx.w MPYL
    lda.l item_data,x
    and.b #$07
    beq .L2
    cmp.b #$06
    beq .L2
    cmp.b #$01
    beq .L1
    jsr.w ShopPlainColour
    lda.l item_data+20,x
    jsr.w MenuNumberByte
    ldx.w #$7BA9
    jsr.w MenuDigitsThree
    jsr.w ShopHeadingColour
    ldy.w #ver($C361,$D2B7)
if !JP == 0
    jsr.w MenuTextHere
else
    jsr.w MenuFrameTilesOrText
endif
if !JP == 0
    ldy.w #$C36B
else
    ldy.w #$D2BE
endif
    jsr.w MenuTextHere
    jmp.w ShopPlainColour
.L1:
    jsr.w ShopPlainColour
    lda.l item_data+20,x
    jsr.w MenuNumberByte
    ldx.w #$7BA9
    jsr.w MenuDigitsThree
    jsr.w ShopHeadingColour
    ldy.w #ver($C357,$D2AB)
if !JP == 0
    jsr.w MenuTextHere
else
    jsr.w MenuFrameTilesOrText
endif
if !JP == 0
    ldy.w #$C36B
    jsr.w MenuTextHere
endif
    jsr.w ShopPlainColour
.L2:
    rts

; @routine C3:BC57 ShopCountGoodsInBag
; WHAT IT DOES: Finds how many of each of the goods are in the bag.
; HOW: Looks for each through all 256 places and puts the number, or 0, at $7E:9DC9 on. For
; an empty place among the goods it finds the bag's first empty place and that one's number.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3BC57, $C3CBB2)
ShopCountGoodsInBag:
    ldx.w #$9DC9
    stx.w WMADDL
    tdc
    tax
.L1:
    phx
    ldy.b zero_word
    lda.l menu_list_entries,x
.L2:
    cmp.w bag_items,y
    beq .L3
    iny
    cpy.w #$0100
    bne .L2
    stz.w WMDATA
    bra .L4
.L3:
    lda.w bag_counts,y
    sta.w WMDATA
.L4:
    plx
    inx
    cpx.w #$0008
    bne .L1
    rts

; @routine C3:BC84 ShopShowInBag
; WHAT IT DOES: Shows how many of the chosen one of the goods are in the bag.
; HOW: Finds the number and goes on.
; WAITS: no.
; Entry: the choice at $4B. Exit: nothing.
    %at($C3BC84, $C3CBDF)
ShopShowInBag:
    jsr.w ShopGoodsInBag

; @routine C3:BC87 ShopWriteInBag
; WHAT IT DOES: Writes the number of an item that is in the bag.
; HOW: Two digits.
; WAITS: no.
; Entry: the number at $64. Exit: nothing.
    %at($C3BC87, $C3CBE2)
ShopWriteInBag:
    lda.b menu_number_kept
    jsr.w MenuNumberByte
    ldx.w #$7B3F
    jmp.w MenuDigitsLastTwoOfThree

; @routine C3:BC92 ShopGoodsInBag
; WHAT IT DOES: Takes the number in the bag of the chosen one of the goods.
; HOW: From the numbers counted at $7E:9DC9; it goes to $64.
; WAITS: no.
; Entry: the choice at $4B. Exit: the number at $64.
    %at($C3BC92, $C3CBED)
ShopGoodsInBag:
    tdc
    lda.b menu_hand_number
    tax
    lda.l shop_goods_in_bag,x
    sta.b menu_number_kept
    rts

; @routine C3:BC9D ShopShowBagNumber
; WHAT IT DOES: Shows how many there are of the chosen thing in the bag.
; HOW: The number goes to $64 and is written.
; WAITS: no.
; Entry: the bag's place at $4B. Exit: nothing.
    %at($C3BC9D, $C3CBF8)
ShopShowBagNumber:
    tdc
    lda.b menu_hand_number
    tay
    lda.w bag_counts,y
    sta.b menu_number_kept
    bra ShopWriteInBag

; @routine C3:BCA8 ShopShowWornToBuy
; WHAT IT DOES: Shows how many of the chosen one of the goods the characters wear.
; HOW: Finds the item and goes on.
; WAITS: no.
; Entry: the choice at $4B. Exit: nothing.
    %at($C3BCA8, $C3CC03)
ShopShowWornToBuy:
    jsr.w ShopChosenGoods
    jmp.w ShopWriteWorn

; @routine C3:BF66 ShopShowWornToSell
; WHAT IT DOES: Shows how many of the chosen thing in the bag the characters wear as well.
; HOW: Finds the item and goes on.
; WAITS: no.
; Entry: the bag's place at $4B. Exit: nothing.
    %at($C3BF66, $C3CEC1)
ShopShowWornToSell:
    jsr.w ShopChosenInBag

; @routine C3:BF69 ShopWriteWorn
; WHAT IT DOES: Counts how many of an item the characters wear and writes the number.
; HOW: Goes through sixteen records of 37 bytes. One counts if the roster at $1EDC has him and his
; number is below 14; each of his six places for gear is compared. The sum is at $65.
; WAITS: no.
; Entry: A is the item. Exit: nothing.
    %at($C3BF69, $C3CEC4)
ShopWriteWorn:
    sta.b menu_scratch_byte_1
    stz.b shop_worn
    ldx.w #$161F
    stx.b menu_scratch_address_1
    lda.b #$00
    sta.b menu_scratch_bank_1
    ldx.b zero_word
.L1:
    phx
    rep #$20
    txa
    asl a
    tax
    lda.w event_roster_first
    and.l character_bits,x
    beq .L4
    lda.l character_record_addresses,x
    tax
    sep #$20
    lda.w zero_word,x
    cmp.b #$0E
    bcs .L4
    ldy.b zero_word
.L2:
    lda.b [menu_scratch_address_1],y
    cmp.b menu_scratch_byte_1
    bne .L3
    inc.b shop_worn
.L3:
    iny
    cpy.w #$0006
    bne .L2
.L4:
    rep #$21
    lda.w #$0025
    adc.b menu_scratch_address_1
    sta.b menu_scratch_address_1
    sep #$20
    plx
    inx
    cpx.w #$0010
    bne .L1
    lda.b shop_worn
    jsr.w MenuNumberByte
    ldx.w #$7C3F
    jmp.w MenuDigitsLastTwoOfThree

; @routine C3:BFC2 ShopChosenGoods
; WHAT IT DOES: Tells which item is under the hand in the list of goods.
; HOW: The hand's number at $4B is the place in $7E:9D89 on.
; WAITS: no.
; Entry: nothing. Exit: A is the item, its high byte 0; X is the choice.
    %at($C3BFC2, $C3CF1D)
ShopChosenGoods:
    tdc
    lda.b menu_hand_number
    tax
    lda.l menu_list_entries,x
    rts

; @routine C3:BFCB ShopChosenInBag
; WHAT IT DOES: Tells which item is under the hand in the bag's list.
; HOW: The hand's number at $4B is the place in the bag.
; WAITS: no.
; Entry: nothing. Exit: A is the item, Y the place.
    %at($C3BFCB, $C3CF26)
ShopChosenInBag:
    tdc
    lda.b menu_hand_number
    tay
    lda.w bag_items,y
    rts

; @routine C3:C068 ShopCopyItemName
; WHAT IT DOES: Copies an item's name behind the place word of the text at $7E:9E89.
; HOW: The names are thirteen letters each, nine in the Japanese version, and are found with
; the screen's multiplier; a 0 ends the text.
; WAITS: for the part of a line outside the picture.
; Entry: A is the item. Exit: nothing.
    %at($C3C068, $C3CFC3)
ShopCopyItemName:
    pha
    ldx.w #$9E8B
    stx.w WMADDL
.L1:
    lda.w HVBJOY
    and.b #$40
    beq .L1
    pla
    sta.w M7A
    stz.w M7A
if !JP == 0
    lda.b #$0D
else
    lda.b #$09
endif
    sta.w M7B
    sta.w M7B
    ldx.w MPYL
    ldy.w #ver($000D,$0009)
.L2:
    lda.l item_names,x
    sta.w WMDATA
    inx
    dey
    bne .L2
    stz.w WMDATA
    rts
