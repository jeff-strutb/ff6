; The shop: selling, from the bag's list to the money got.

; @routine C3:B616 ShopStepSellChoose
; WHAT IT DOES: Menu step $29: the player chooses in the bag what to sell.
; HOW: Turning a page comes first and ends the step. B goes back to the shop's first choice. A on
; an empty place gives the wrong sound and flickers the screen; on a thing it asks for the number and sets
; step $2A.
; WAITS: when a thing is taken, for a vertical blank and for the parts of lines outside the picture.
; Entry: nothing. Exit: nothing.
    %at($C3B616, $C3C56D)
ShopStepSellChoose:
    lda.b #$10
    tsb.b menu_mode_flags
    tdc
    sta.b menu_list_kind
    jsr.w MenuAskLayer1
    jsr.w MenuListTurnPage
    bcs .L3
    jsr.w MenuItemListMove
    lda.b menu_buttons_new+1
    bit.b #$80
    beq .L1
    jsr.w MenuSoundHandAlways
    jmp.w ShopBackToChoice
.L1:
    lda.b menu_buttons_new
    bit.b #$80
    beq .L3
    jsr.w ShopChosenInBag
    cmp.b #$FF
    beq .L2
    jsr.w MenuSoundChosen
    lda.b #$C0
    trb.b menu_hands_shown
    jsr.w MenuClearLayer1
    jsr.w MenuAskLayer1
    jsr.w MenuWaitVblank
    lda.b #$2A
    sta.b menu_step
    ldx.w #$0008
    stx.b menu_hand_place_x
    ldx.w #$0034
    stx.b menu_hand_place_y
    jsr.w ShopBeginNumberPage
    jsr.w ShopShowItemToSell
    ldy.w #ver($C3B1,$D316)
if !JP == 0
    jsr.w MenuTextHere
else
    jsr.w MenuFrameTilesOrText
endif
    jsr.w ShopTurnToNumber
    rts
.L2:
    jsr.w MenuSoundWrong
    jsr.w MenuFlickerStart
.L3:
    rts

; @routine C3:B676 ShopStepSellNumber
; WHAT IT DOES: Menu step $2A: the player sets how many to sell.
; HOW: Draws the number and what it brings, then reads the pad. B goes back to the bag's list, A
; sells with a sound of its own. The figures shown are those before the pad was read.
; WAITS: for the part of a line outside the picture.
; Entry: the number at $28, the number had at $64. Exit: nothing.
    %at($C3B676, $C3C5CD)
ShopStepSellNumber:
    jsr.w MenuShopFlagsAmount
    jsr.w MenuShopTextOfOwned
    jsr.w ShopSumToGet
    jsr.w ShopShowSumToGet
    lda.b menu_buttons_repeating+1
    bit.b #$01
    beq .L1
    jsr.w MenuSoundHand
    lda.b menu_chosen_number
    cmp.b menu_number_kept
    beq .L6
    inc.b menu_chosen_number
    bra .L6
.L1:
    lda.b menu_buttons_repeating+1
    bit.b #$02
    beq .L2
    jsr.w MenuSoundHand
    lda.b menu_chosen_number
    cmp.b #$01
    beq .L6
    dec.b menu_chosen_number
.L2:
    lda.b menu_buttons_repeating+1
    bit.b #$08
    beq .L4
    jsr.w MenuSoundHand
    lda.b #$0A
    clc
    adc.b menu_chosen_number
    cmp.b menu_number_kept
    beq .L3
    bcs .L3
    sta.b menu_chosen_number
    bra .L6
.L3:
    lda.b menu_number_kept
    sta.b menu_chosen_number
    bra .L6
.L4:
    lda.b menu_buttons_repeating+1
    bit.b #$04
    beq .L6
    jsr.w MenuSoundHand
    lda.b menu_chosen_number
    sec
    sbc.b #$0A
    bmi .L5
    cmp.b #$01
    bcc .L6
    sta.b menu_chosen_number
    bra .L6
.L5:
    lda.b #$01
    sta.b menu_chosen_number
.L6:
    lda.b menu_buttons_new+1
    bit.b #$80
    beq .L7
    jsr.w MenuSoundHandAlways
    ldx.b zero_word
    stx.b menu_layer2_across
    stx.b menu_layer2_down
    jsr.w ShopDrawHeading
    ldy.w #ver($C326,$D27E)
if !JP == 0
    jsr.w MenuTextHere
else
    jsr.w MenuFrameTilesOrText
endif
    jmp.w ShopShowBagAgain
.L7:
    lda.b menu_buttons_new
    bit.b #$80
    beq .L8
    jsr.w MenuEffectBF
    jsr.w ShopSellDo
.L8:
    rts

; @routine C3:B708 ShopSellDo
; WHAT IT DOES: Gives the money for what is sold and takes it out of the bag.
; HOW: Half the price times the number is added to the money, 24 bits, and that is held to its
; limit. If all are sold the place in the bag is emptied. Sets step $2B for 32 frames.
; WAITS: for the part of a line outside the picture.
; Entry: the number at $28, the number had at $64, the bag's place at $4B. Exit: nothing.
    %at($C3B708, $C3C65F)
ShopSellDo:
    jsr.w ShopSumToGet
    clc
    lda.w party_money
    adc.b menu_scratch_word_1
    sta.w party_money
    rep #$20
    lda.w party_money+1
    adc.b menu_scratch_word_1+1
    sta.w party_money+1
    sep #$20
    lda.b menu_number_kept
    cmp.b menu_chosen_number
    beq .L1
    jsr.w ShopChosenInBag
    lda.w bag_counts,y
    sec
    sbc.b menu_chosen_number
    sta.w bag_counts,y
    bra .L2
.L1:
    jsr.w ShopChosenInBag
    lda.b #$FF
    sta.w bag_items,y
    tdc
    sta.w bag_counts,y
.L2:
    jsr.w MenuMoneyLimit
    ldy.w #ver($C3BD,$D327)
if !JP == 0
    jsr.w MenuTextHere
else
    jsr.w MenuFrameTilesOrText
endif
    lda.b #$2B
    sta.b menu_step
    lda.b #$20
    sta.b menu_wait_frames
    rts

; @routine C3:B752 ShopStepSold
; WHAT IT DOES: Menu step $2B: leaves the shopkeeper's line on the screen for a while, then shows
; the bag again.
; HOW: The vertical blank counts $20 down; then the second layer is put back to its beginning.
; WAITS: no, but for the drawing at the end; it is run once a frame.
; Entry: nothing. Exit: nothing.
    %at($C3B752, $C3C6A9)
ShopStepSold:
    lda.b menu_wait_frames
    bne .L1
    ldx.b zero_word
    stx.b menu_layer2_across
    stx.b menu_layer2_down
    jsr.w ShopShowBagAgain
.L1:
    rts
