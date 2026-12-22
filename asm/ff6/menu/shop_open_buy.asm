; The shop: opening it, choosing between buying, selling and leaving, and the buying steps.

; @routine C3:B466 MenuStepShopOpen
; WHAT IT DOES: In the US version: the menu step that opens the shop. In the Japanese version this
; address holds the drawing of one letter that a sword technique's name can have.
; HOW: US: turns the screen off and runs on into the opening. Japanese: clears the strip, puts the pen
; to its left end and joins letter $80 plus $E4 of the font's third extra set.
; WAITS: US: for the vertical blank, once. Japanese: no.
; Entry: US: nothing. Japanese: $E4 is the letter, $F3 the strip's bytes. Exit: nothing.
    %at($C3B466, $C3C2E3)
MenuStepShopOpen:
if !JP == 0
    jsr.w MenuScreenOff
else
    jsr.w MenuLetterStripClear
    stz.b menu_letter_pen
    stz.b menu_scratch_bank_2
    stz.b menu_scratch_bank_2+1
    lda.b menu_scratch_byte_5
    clc
    adc.b #$80
    ldy.w #$3F40
    sty.b menu_scratch_address_2
    jmp.w MenuLetterJoin
endif

; @routine C3:B469 MenuShopOpen
; WHAT IT DOES: Opens the shop, with the hand on the choice between buying, selling and leaving.
; HOW: Resets scrolling and the tables that change it, starts the hand, draws the screen, and sets the
; fade in with the choosing step after it. The US version also takes the windows' limits back; the
; Japanese one turns the screen off here.
; WAITS: for the vertical blank, once.
; Entry: nothing. Exit: nothing.
    %at($C3B469, $C3C3C0)
MenuShopOpen:
if !JP == 0
    jsr.w MenuClearScroll
else
    jsr.w MenuScreenOff
endif
if !JP == 0
    jsr.w MenuWindowMaskStop
else
    jsr.w MenuClearScroll
endif
    lda.b #$03
    sta.w BG1SC
    lda.b #$C0
    trb.b menu_table_channels
    lda.b #$02
    sta.b menu_hands_shown
    stz.b menu_list_first_row
    jsr.w ShopChoiceHandLayout
    jsr.w ShopChoiceHandPlace
    jsr.w MenuHandTaskStart
    jsr.w ShopDrawScreen
    jsr.w MenuItemListEffects
    jsr.w ShopLineSpacing
    lda.b #$25
    sta.b menu_step_next
    lda.b #$01
    sta.b menu_step
    jmp.w MenuScreenOn

; @routine C3:B49B MenuStepShopChoice
; WHAT IT DOES: The menu step in which buying, selling or leaving is chosen.
; HOW: Moves the hand. A goes on by the hand's place, B leaves the shop.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3B49B, $C3C3F2)
MenuStepShopChoice:
    jsr.w ShopChoiceHandMove
    lda.b menu_buttons_new
    bit.b #$80
    beq .L1
    jsr.w MenuSoundChosen
    jmp.w ShopChoiceTaken
.L1:
    lda.b menu_buttons_new+1
    bit.b #$80
    beq MenuShopStepEnd
    jsr.w MenuSoundHandAlways

; @routine C3:B4B3 MenuShopLeave
; WHAT IT DOES: Leaves the shop.
; HOW: 0 at $0205 for the caller, and the fade out with the menu's end after it.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3B4B3, $C3C40A)
MenuShopLeave:
    stz.w menu_answer
    lda.b #$FF
    sta.b menu_step_next
    stz.b menu_step

; @routine C3:B4BC MenuShopStepEnd
; WHAT IT DOES: Nothing: the shared return of the shop's first step.
; HOW: A lone return.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3B4BC, $C3C413)
MenuShopStepEnd:
    rts

; @routine C3:B4BD MenuStepShopBuyList
; WHAT IT DOES: The menu step in which the thing to buy is chosen.
; HOW: Moves the hand and shows what is under it: how many the party has, and its text. B goes back to
; the first choice. A works out how many more fit into the bag and goes on to how many to buy.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3B4BD, $C3C414)
MenuStepShopBuyList:
    lda.b #$10
    tsb.b menu_mode_flags
    jsr.w MenuAskLayer3
    jsr.w ShopGoodsHandMove
    jsr.w ShopShowInBag
    jsr.w ShopShowWornToBuy
    lda.b menu_buttons_new+1
    bit.b #$80
    beq .L1
    jsr.w MenuSoundHandAlways
    jmp.w ShopBackToChoice
.L1:
    lda.b menu_buttons_new
    bit.b #$80
    beq .L2
    jsr.w ShopCountRoom
    jsr.w ShopTryToBuy
.L2:
    rts

; @routine C3:B4E6 MenuShopFlagsAmount
; WHAT IT DOES: Sets the menu's flags for the screens on which an amount is chosen.
; HOW: Clears bit 4 of $45 and sets bit 5.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3B4E6, $C3C43D)
MenuShopFlagsAmount:
    lda.b #$10
    trb.b menu_mode_flags
    lda.b #$20
    tsb.b menu_mode_flags
    rts

; @routine C3:B4EF MenuShopTextOfWare
; WHAT IT DOES: Reads the text about the thing under the hand in the shop's list.
; HOW: Points at the texts about items, then takes the item from the shop's list.
; WAITS: no.
; Entry: $4B is the hand's place. Exit: nothing.
    %at($C3B4EF, $C3C446)
MenuShopTextOfWare:
    jsr.w MenuItemDescriptionTables
    jsr.w ShopChosenGoods
    jmp.w MenuExplain

; @routine C3:B4F8 MenuShopTextOfOwned
; WHAT IT DOES: Reads the text about the thing under the hand in the party's bag.
; HOW: Points at the texts about items, then takes the item from the bag.
; WAITS: no.
; Entry: $4B is the hand's place. Exit: nothing.
    %at($C3B4F8, $C3C44F)
MenuShopTextOfOwned:
    jsr.w MenuItemDescriptionTables
    tdc
    lda.b menu_hand_number
    tax
    lda.w bag_items,x
    jmp.w MenuExplain

; @routine C3:B505 MenuStepShopBuyAmount
; WHAT IT DOES: The menu step in which how many to buy is chosen.
; HOW: Shows the amount and its cost. Right and left change it by one, up and down by ten, between 1
; and what fits into the bag; a step up that the money does not reach is taken back. From exactly ten
; down does nothing. B goes back to the list, A buys. After most changes the frame ends without a look
; at A and B.
; WAITS: no.
; Entry: $4B is the place in the shop's list, $28 the amount. Exit: nothing.
    %at($C3B505, $C3C45C)
MenuStepShopBuyAmount:
    jsr.w MenuShopFlagsAmount
    jsr.w MenuShopTextOfWare
    jsr.w ShopSumToPay
    jsr.w ShopShowSumToPay
    lda.b menu_buttons_repeating+1
    bit.b #$01
    beq .L2
    jsr.w MenuSoundHand
    lda.b menu_chosen_number
    cmp.b menu_party_members+1
    beq .L6
    inc.b menu_chosen_number
    jsr.w ShopSumToPay
    lda.w party_money
    cmp.b menu_scratch_word_1
    lda.w party_money+1
    sbc.b menu_scratch_word_1+1
    lda.w party_money+2
    sbc.b menu_scratch_word_2
    bcs .L1
    dec.b menu_chosen_number
.L1:
    rts
.L2:
    lda.b menu_buttons_repeating+1
    bit.b #$02
    beq .L3
    jsr.w MenuSoundHand
    lda.b menu_chosen_number
    cmp.b #$01
    beq .L10
    dec.b menu_chosen_number
.L3:
    lda.b menu_buttons_repeating+1
    bit.b #$08
    beq .L8
    jsr.w MenuSoundHand
    lda.b #$0A
    clc
    adc.b menu_chosen_number
    cmp.b menu_party_members+1
    beq .L4
    bcs .L7
.L4:
    sta.b menu_chosen_number
    jsr.w ShopSumToPay
    lda.w party_money
    cmp.b menu_scratch_word_1
    lda.w party_money+1
    sbc.b menu_scratch_word_1+1
    lda.w party_money+2
    sbc.b menu_scratch_word_2
    bcs .L5
    lda.b menu_chosen_number
    sec
    sbc.b #$0A
    sta.b menu_chosen_number
.L5:
    rts
.L6:
    jmp.w .L10
.L7:
    lda.b menu_chosen_number
    bra .L4
.L8:
    lda.b menu_buttons_repeating+1
    bit.b #$04
    beq .L10
    jsr.w MenuSoundHand
    lda.b menu_chosen_number
    sec
    sbc.b #$0A
    bmi .L9
    cmp.b #$01
    bcc .L10
    sta.b menu_chosen_number
    rts
.L9:
    lda.b #$01
    sta.b menu_chosen_number
.L10:
    lda.b menu_buttons_new+1
    bit.b #$80
    beq .L11
    jsr.w MenuSoundHandAlways
    jmp.w ShopShowGoods
.L11:
    lda.b menu_buttons_new
    bit.b #$80
    beq .L12
    jsr.w MenuEffectBF
    jsr.w ShopBuyDo
.L12:
    rts
