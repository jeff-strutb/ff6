; The shop: buying, from the list of goods to the money paid.

; @routine C3:B5B7 ShopBuyDo
; WHAT IT DOES: Puts what was bought into the bag, takes the money and says goodbye.
; HOW: Looks for the item in the bag's 256 places; if it is there the number is added, else it
; goes into the first empty place, a search that has no end of its own. The price of one is
; multiplied by the number and taken from the money, 24 bits. The money is then held to its limit.
; WAITS: no.
; Entry: the choice at $4B, the number at $28. Exit: nothing.
    %at($C3B5B7, $C3C50E)
ShopBuyDo:
    jsr.w ShopChosenGoods
    ldy.b zero_word
.L1:
    cmp.w bag_items,y
    beq .L4
    iny
    cpy.w #$0100
    bne .L1
    ldy.b zero_word
.L2:
    lda.w bag_items,y
    cmp.b #$FF
    beq .L3
    iny
    bra .L2
.L3:
    lda.b menu_chosen_number
    sta.w bag_counts,y
    lda.l menu_list_entries,x
    sta.w bag_items,y
    bra .L5
.L4:
    lda.b menu_chosen_number
    clc
    adc.w bag_counts,y
    sta.w bag_counts,y
.L5:
    jsr.w ShopSumToPay
    sec
    lda.w party_money
    sbc.b menu_scratch_word_1
    sta.w party_money
    rep #$20
    lda.w party_money+1
    sbc.b menu_scratch_word_1+1
    sta.w party_money+1
    sep #$20
    jsr.w MenuMoneyLimit
    ldy.w #ver($C3BD,$D327)
if !JP == 0
    jsr.w MenuTextHere
else
    jsr.w MenuFrameTilesOrText
endif
    jmp.w ShopLetLineStand

; @routine C3:B60E ShopStepBought
; WHAT IT DOES: Menu step $28: leaves the shopkeeper's line on the screen for a while, then goes
; back to the goods.
; HOW: The vertical blank counts $20 down.
; WAITS: no; it is run once a frame.
; Entry: nothing. Exit: nothing.
    %at($C3B60E, $C3C565)
ShopStepBought:
    lda.b menu_wait_frames
    bne .L1
    jsr.w ShopShowGoods
.L1:
    rts

; @routine C3:B7A3 ShopOpenBuying
; WHAT IT DOES: "Buy" was chosen: starts the figures of the characters and shows the goods.
; HOW: Lays the hand out for the eight goods, clears bit 3 of $47 so that the figures move, starts
; the figures and the signs beside them, and goes on with the list.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3B7A3, $C3C6FA)
ShopOpenBuying:
    jsr.w ShopGoodsHandLayout
    jsr.w ShopGoodsHandPlace
    lda.b #$08
    trb.b ending_names_end
    jsr.w ShopStartFigures
    jsr.w ShopStartSigns

; @routine C3:B7B3 ShopShowGoods
; WHAT IT DOES: Shows the list of goods and lets the player choose.
; HOW: Turns the second layer to the windows of the goods, writes the list, finds for whom each
; thing would be better or worse, and sets step $26.
; WAITS: for the parts of lines outside the picture, where the multiplier may be used.
; Entry: nothing. Exit: nothing.
    %at($C3B7B3, $C3C70A)
ShopShowGoods:
    ldy.w #$0100
    sty.b menu_layer2_across
    ldy.b zero_word
    sty.b menu_layer2_down
    jsr.w ShopDrawGoods
    jsr.w ShopCompareGoods
    lda.b #$26
    sta.b menu_step
    rts

; @routine C3:B7E6 ShopTryToBuy
; WHAT IT DOES: A thing was chosen: asks how many, unless it cannot be bought.
; HOW: A tool, kind 0, is refused if there is one in the bag already. Then the price of one is
; compared with the money; with more than 65535 it is always enough.
; WAITS: for the part of a line outside the picture.
; Entry: the choice at $4B, the number had at $69. Exit: nothing.
    %at($C3B7E6, $C3C73D)
ShopTryToBuy:
    jsr.w ShopChosenGoods
    jsr.w MenuItemRecordOffset
    ldx.w MPYL
    lda.l item_data,x
    and.b #$07
    bne .L1
    jsr.w ShopGoodsInBag
    lda.b menu_number_kept
    beq .L1
    jsr.w MenuSoundWrong
    ldy.w #ver($C3F5,$D363)
if !JP == 0
    jsr.w MenuTextHere
else
    jsr.w MenuFrameTilesOrText
endif
    jmp.w ShopLetLineStand
.L1:
    lda.w party_money+2
    bne ShopAskNumberToBuy
    tdc
    lda.b menu_hand_number
    asl a
    tax
    rep #$20
    lda.l shop_prices,x
    cmp.w party_money
    sep #$20
    beq ShopAskNumberToBuy
    bcc ShopAskNumberToBuy
    jsr.w MenuSoundWrong
    ldy.w #ver($C3CE,$D33D)
if !JP == 0
    jsr.w MenuTextHere
else
    jsr.w MenuFrameTilesOrText
endif
    jmp.w ShopLetLineStand

; @routine C3:B82F ShopCountRoom
; WHAT IT DOES: Finds how many more of a thing the party may have.
; HOW: Those in the bag and those worn go to $69 as one sum; $6A is what is left up to 99.
; WAITS: no.
; Entry: the number in the bag at $64, the number worn at $65. Exit: nothing.
    %at($C3B82F, $C3C786)
ShopCountRoom:
    lda.b menu_number_kept
    clc
    adc.b shop_worn
    sta.b menu_party_members
    lda.b #$63
    sec
    sbc.b menu_party_members
    sta.b menu_party_members+1
    rts

; @routine C3:B83E ShopAskNumberToBuy
; WHAT IT DOES: Asks how many are to be bought, unless the party has 99.
; HOW: Puts the hand at 8, $34, draws the item with its number and price, and sets step $27.
; WAITS: for the parts of lines outside the picture.
; Entry: the choice at $4B, the number had at $69. Exit: nothing.
    %at($C3B83E, $C3C795)
ShopAskNumberToBuy:
    lda.b menu_party_members
    cmp.b #$63
    bcc .L1
    jsr.w MenuSoundWrong
    ldy.w #ver($C3E2,$D351)
if !JP == 0
    jsr.w MenuTextHere
else
    jsr.w MenuFrameTilesOrText
endif
    jmp.w ShopLetLineStand
.L1:
    jsr.w MenuSoundChosen
    ldx.w #$0008
    stx.b menu_hand_place_x
    ldx.w #$0034
    stx.b menu_hand_place_y
    lda.b #$27
    sta.b menu_step
    jsr.w ShopBeginNumberPage
    jsr.w ShopShowItemToBuy
    ldy.w #ver($C396,$D2EE)
if !JP == 0
    jsr.w MenuTextHere
else
    jsr.w MenuFrameTilesOrText
endif

; @routine C3:B87D ShopLetLineStand
; WHAT IT DOES: Leaves the shopkeeper's line on the screen for 32 frames.
; HOW: Step $28 waits for the count at $20 and shows the goods again.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3B87D, $C3C7D4)
ShopLetLineStand:
    lda.b #$28
    sta.b menu_step
    lda.b #$20
    sta.b menu_wait_frames
    rts
