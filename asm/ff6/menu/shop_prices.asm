; The shop: what things cost here, and to whom.

; @routine C3:BA0C ShopFindPrice
; WHAT IT DOES: Finds what an item costs in this shop.
; HOW: The price in the item's record, changed as the shop does; it goes to $F3 for writing and to
; the list at $7E:9F09.
; WAITS: no.
; Entry: the item's record in the multiplier's result, the place in the list at $F1. Exit: nothing.
    %at($C3BA0C, $C3C969)
ShopFindPrice:
    rep #$20
    lda.w MPYL
    clc
    adc.w #$001C
    tax
    lda.l item_data,x
    jsr.w ShopChangePrice
    sta.b menu_scratch_word_2
    lda.b menu_scratch_word_1
    asl a
    tax
    lda.b menu_scratch_word_2
    sta.l shop_prices,x
    sep #$20
    rts

; @routine C3:BA2C ShopChangePrice
; WHAT IT DOES: Changes a price as this shop does.
; HOW: Bits 3 to 5 of the shop's first byte choose from a jump table of seven rules.
; WAITS: no.
; Entry: A is the price. Exit: A is the changed price.
    %at($C3BA2C, $C3C989)
ShopChangePrice:
    pha
    ldx.b menu_member_record
    tdc
    sep #$20
    lda.l shop_data,x
    and.b #$38
    rep #$20
    lsr a
    lsr a
    tax
    pla
    jmp.w (ShopPriceTable,x)

; @routine C3:BA4F ShopPriceHalfMore
; WHAT IT DOES: Price rule 1: half as much again.
; HOW: The price and its half are added, 16 bits.
; WAITS: no.
; Entry: A is the price. Exit: A is the changed price.
    %at($C3BA4F, $C3C9AC)
ShopPriceHalfMore:
    sta.b menu_scratch_address_1
    lsr a
    clc
    adc.b menu_scratch_address_1

; @routine C3:BA55 ShopPriceSame
; WHAT IT DOES: Price rule 0: the price stays.
; HOW: Returns at once; the price stays in A.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3BA55, $C3C9B2)
ShopPriceSame:
    rts

; @routine C3:BA56 ShopPriceDouble
; WHAT IT DOES: Price rule 2: twice as much.
; HOW: 16 bits.
; WAITS: no.
; Entry: A is the price. Exit: A is the changed price.
    %at($C3BA56, $C3C9B3)
ShopPriceDouble:
    asl a
    rts

; @routine C3:BA58 ShopPriceHalf
; WHAT IT DOES: Price rule 3: half.
; HOW: Rounded down.
; WAITS: no.
; Entry: A is the price. Exit: A is the changed price.
    %at($C3BA58, $C3C9B5)
ShopPriceHalf:
    lsr a
    rts

; @routine C3:BA5A ShopPriceKindToWomen
; WHAT IT DOES: Price rule 4: half for a woman, half as much again for a man.
; HOW: Characters 0, 6 and 8 at the head of the party pay half.
; WAITS: no.
; Entry: A is the price, the buyer at $0202. Exit: A is the changed price.
    %at($C3BA5A, $C3C9B7)
ShopPriceKindToWomen:
    pha
    sep #$20
    lda.w menu_operand_second
    cmp.b #$06
    beq .L1
    cmp.b #$08
    beq .L1
    cmp.b #$00
    beq .L1
    rep #$20
    pla
    bra ShopPriceHalfMore
.L1:
    rep #$20
    pla
    bra ShopPriceHalf

; @routine C3:BA76 ShopPriceKindToMen
; WHAT IT DOES: Price rule 5: half for a man, half as much again for a woman.
; HOW: The other way round from rule 4.
; WAITS: no.
; Entry: A is the price, the buyer at $0202. Exit: A is the changed price.
    %at($C3BA76, $C3C9D3)
ShopPriceKindToMen:
    pha
    sep #$20
    lda.w menu_operand_second
    cmp.b #$06
    beq .L1
    cmp.b #$08
    beq .L1
    cmp.b #$00
    beq .L1
    rep #$20
    pla
    bra ShopPriceHalf
.L1:
    rep #$20
    pla
    bra ShopPriceHalfMore

; @routine C3:BA92 ShopPriceForEdgar
; WHAT IT DOES: Price rule 6: half for character 4, the full price for all others.
; HOW: Compares the buyer's number.
; WAITS: no.
; Entry: A is the price, the buyer at $0202. Exit: A is the changed price.
    %at($C3BA92, $C3C9EF)
ShopPriceForEdgar:
    pha
    sep #$20
    lda.w menu_operand_second
    cmp.b #$04
    beq .L1
    rep #$20
    pla
    rts
.L1:
    rep #$20
    pla
    bra ShopPriceHalf

; @routine C3:BB53 ShopSumToPay
; WHAT IT DOES: Finds what the chosen number of the chosen goods costs.
; HOW: Takes the price of one from the list at $7E:9F09 and goes on with the multiplication.
; WAITS: no.
; Entry: the choice at $4B, the number at $28. Exit: the sum at $F1, 24 bits.
    %at($C3BB53, $C3CAAA)
ShopSumToPay:
    tdc
    lda.b menu_hand_number
    asl a
    tax
    rep #$20
    lda.l shop_prices,x
    sta.b menu_scratch_word_1
    sep #$20
    jmp.w ShopMultiply

; @routine C3:BB65 ShopSumToGet
; WHAT IT DOES: Finds what the chosen number of a thing from the bag brings.
; HOW: Half the price in the item's record, whatever the shop's own rule, times the number.
; WAITS: for the part of a line outside the picture.
; Entry: the bag's place at $4B, the number at $28. Exit: the sum at $F1, 24 bits.
    %at($C3BB65, $C3CABC)
ShopSumToGet:
    jsr.w ShopChosenInBag
    jsr.w MenuItemRecordOffset
    rep #$20
    lda.w MPYL
    clc
    adc.w #$001C
    tax
    lda.l item_data,x
    lsr a
    sta.b menu_scratch_word_1
    sep #$20
    jmp.w ShopMultiply

; @routine C3:BB81 ShopMultiply
; WHAT IT DOES: Multiplies a price by a number.
; HOW: Two 8 by 8 multiplications: the first product goes to $ED with a 0 above it, and the second
; is added from its second byte on.
; WAITS: no.
; Entry: the price at $F1, 16 bits; the number at $28. Exit: the product at $F1, 24 bits.
    %at($C3BB81, $C3CAD8)
ShopMultiply:
    lda.b menu_scratch_word_1
    sta.w WRMPYA
    lda.b menu_chosen_number
    sta.w WRMPYB
    stz.b menu_scratch_address_3
    nop
    nop
    ldx.w RDMPYL
    stx.b menu_scratch_bank_2
    lda.b menu_scratch_word_1+1
    sta.w WRMPYA
    lda.b menu_chosen_number
    sta.w WRMPYB
    rep #$21
    lda.b menu_scratch_bank_2+1
    adc.w RDMPYL
    sta.b menu_scratch_word_1+1
    sep #$20
    lda.b menu_scratch_bank_2
    sta.b menu_scratch_word_1
    rts

; @routine C3:BBAE ShopShowSumToPay
; WHAT IT DOES: Shows the number to buy and what it costs.
; HOW: The number, then the sum.
; WAITS: no.
; Entry: the choice at $4B, the number at $28. Exit: nothing.
    %at($C3BBAE, $C3CB05)
ShopShowSumToPay:
    jsr.w ShopWriteNumber
    jsr.w ShopSumToPay
    jmp.w ShopWriteSum

; @routine C3:BBB7 ShopShowSumToGet
; WHAT IT DOES: Shows the number to sell and what it brings.
; HOW: The number, then the sum.
; WAITS: for the part of a line outside the picture.
; Entry: the bag's place at $4B, the number at $28. Exit: nothing.
    %at($C3BBB7, $C3CB0E)
ShopShowSumToGet:
    jsr.w ShopWriteNumber
    jsr.w ShopSumToGet
    jmp.w ShopWriteSum

; @routine C3:BBC0 ShopWriteNumber
; WHAT IT DOES: Writes the number being asked for, and the letters for money beside the sum.
; HOW: Two digits.
; WAITS: no.
; Entry: the number at $28. Exit: nothing.
    %at($C3BBC0, $C3CB17)
ShopWriteNumber:
    jsr.w ShopHeadingColour
    ldy.w #ver($C33D,$D290)
if !JP == 0
    jsr.w MenuTextHere
else
    jsr.w MenuFrameTilesOrText
endif
    jsr.w ShopPlainColour
    lda.b menu_chosen_number
    jsr.w MenuNumberByte
    ldx.w #$7A2B
    jmp.w MenuDigitsLastTwoOfThree

; @routine C3:BBD7 ShopWriteSum
; WHAT IT DOES: Writes a sum of money.
; HOW: Seven digits.
; WAITS: no.
; Entry: the sum at $F1, used up. Exit: nothing.
    %at($C3BBD7, $C3CB2E)
ShopWriteSum:
    jsr.w MenuNumberLong
    ldx.w #$7AA1
    jmp.w MenuDigitsLastSevenOfEight

; The jump table of ShopChangePrice.
    %at($C3BA41, $C3C99E)
ShopPriceTable:
    dw lo16(ShopPriceSame)
    dw lo16(ShopPriceHalfMore)
    dw lo16(ShopPriceDouble)
    dw lo16(ShopPriceHalf)
    dw lo16(ShopPriceKindToWomen)
    dw lo16(ShopPriceKindToMen)
    dw lo16(ShopPriceForEdgar)
