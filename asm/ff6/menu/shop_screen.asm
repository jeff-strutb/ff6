; The shop: its windows, its headings and the ways between its pages.

; @routine C3:B760 ShopBackToChoice
; WHAT IT DOES: Goes back to the choice of buying, selling and leaving.
; HOW: Ends the list's arrow and the characters' figures by clearing their bits, lays out the
; hand, wipes the first layer, writes the heading again and sets step $25.
; WAITS: for a vertical blank, and for the parts of lines outside the picture.
; Entry: nothing. Exit: nothing.
    %at($C3B760, $C3C6B7)
ShopBackToChoice:
    lda.b #$C0
    trb.b menu_hands_shown
    stz.b ending_names_end
    jsr.w ShopChoiceHandLayout
    jsr.w ShopChoiceHandPlace
    jsr.w MenuAskLayer1
    jsr.w ShopClearLayer1
    jsr.w MenuWaitVblank
    jsr.w MenuAskLayer3
    jsr.w ShopDrawHeading
    ldy.w #ver($C326,$D27E)
if !JP == 0
    jsr.w MenuTextHere
else
    jsr.w MenuFrameTilesOrText
endif
if !JP == 0
    ldy.w #$C36F
else
    ldy.w #$D2C2
endif
if !JP == 0
    jsr.w MenuTextHere
else
    jsr.w MenuFrameTilesOrText
endif
    ldy.b zero_word
    sty.b menu_layer2_across
    sty.b menu_layer2_down
    lda.b #$25
    sta.b menu_step
    rts

; @routine C3:B792 ShopChoiceTaken
; WHAT IT DOES: Does what was chosen: buying, selling or leaving.
; HOW: Jump table by the hand's number at $4B.
; WAITS: as the page that opens does.
; Entry: nothing. Exit: nothing.
    %at($C3B792, $C3C6E9)
ShopChoiceTaken:
    tdc
    lda.b menu_hand_number
    asl a
    tax
    jmp.w (ShopChoiceTable,x)

; @routine C3:B7A0 ShopChoiceLeave
; WHAT IT DOES: "Exit" was chosen: leaves the shop.
; HOW: A jump to the common way out.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3B7A0, $C3C6F7)
ShopChoiceLeave:
    jmp.w MenuShopLeave

; @routine C3:B7C7 ShopOpenSelling
; WHAT IT DOES: "Sell" was chosen: shows the bag.
; HOW: Asks for the third layer to be sent, sets the list up with the hand in it, and goes on with the
; heading.
; WAITS: for the parts of lines outside the picture.
; Entry: nothing. Exit: nothing.
    %at($C3B7C7, $C3C71E)
ShopOpenSelling:
    jsr.w MenuAskLayer3
    jsr.w ShopSetUpBagList
    bra ShopSellHeading

; @routine C3:B7CF ShopShowBagAgain
; WHAT IT DOES: Shows the bag again after a sale or a change of mind.
; HOW: Draws the list and its arrow where they were, then the heading.
; WAITS: for the parts of lines outside the picture.
; Entry: nothing. Exit: nothing.
    %at($C3B7CF, $C3C726)
ShopShowBagAgain:
    jsr.w ShopDrawBagList

; @routine C3:B7D2 ShopSellHeading
; WHAT IT DOES: Writes the heading over the bag and lets the player choose.
; HOW: The shopkeeper asks what there is to sell; step $29 follows.
; WAITS: for the part of a line outside the picture.
; Entry: nothing. Exit: nothing.
    %at($C3B7D2, $C3C729)
ShopSellHeading:
    jsr.w ShopDrawHeading
    ldy.w #ver($C326,$D27E)
if !JP == 0
    jsr.w MenuTextHere
else
    jsr.w MenuFrameTilesOrText
endif
if !JP == 0
    ldy.w #$C3A2
else
    ldy.w #$D300
endif
if !JP == 0
    jsr.w MenuTextHere
else
    jsr.w MenuFrameTilesOrText
endif
    lda.b #$29
    sta.b menu_step
    rts

; @routine C3:B86D ShopTurnToNumber
; WHAT IT DOES: Turns the windows to the page that asks for a number, with what the item does.
; HOW: The second layer goes 256 lines down; the description's letters are wiped and its tiles
; laid out again.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3B86D, $C3C7C4)
ShopTurnToNumber:
    ldy.w #$0100
    sty.b menu_layer2_down
    ldy.b zero_word
    sty.b menu_layer2_across
    jsr.w MenuDescriptionWipe
    jsr.w MenuShopDescriptionTiles
    rts

; @routine C3:B8C4 ShopDrawScreen
; WHAT IT DOES: Draws all of the shop's windows and headings and sends them to video memory.
; HOW: Clears the second layer's maps, draws the windows from their descriptions, sends the maps,
; clears the first layer and writes the headings. The Japanese version has one window more.
; WAITS: for the part of a line outside the picture.
; Entry: nothing. Exit: nothing.
    %at($C3B8C4, $C3C81B)
ShopDrawScreen:
    jsr.w MenuClearLayer2
    jsr.w MenuClearLayer2Second
    jsr.w MenuClearLayer2Third
    ldy.w #ver($BC1B,$CB72)
    jsr.w MenuWindowHere
    ldy.w #ver($BC1F,$CB76)
    jsr.w MenuWindowHere
    ldy.w #ver($BC23,$CB7A)
    jsr.w MenuWindowHere
    ldy.w #ver($BC27,$CB7E)
    jsr.w MenuWindowHere
    ldy.w #ver($BC2B,$CB82)
    jsr.w MenuWindowHere
    ldy.w #ver($BC2F,$CB86)
    jsr.w MenuWindowHere
    ldy.w #ver($BC33,$CB8A)
    jsr.w MenuWindowHere
    ldy.w #ver($BC3B,$CB96)
    jsr.w MenuWindowHere
    ldy.w #ver($BC37,$CB8E)
    jsr.w MenuWindowHere
    ldy.w #ver($BC3F,$CB92)
    jsr.w MenuWindowHere
    ldy.w #ver($BC53,$CB9A)
    jsr.w MenuWindowHere
    ldy.w #ver($BC4B,$CBAE)
    jsr.w MenuWindowHere
    ldy.w #ver($BC43,$CBA6)
    jsr.w MenuWindowHere
    ldy.w #ver($BC4F,$CB9E)
if !JP
    jsr.w MenuWindowHere
    ldy.w #$CBAA
endif
    jsr.w MenuWindowHere
    ldy.w #ver($BC47,$CBA2)
    jsr.w MenuWindowHere
    jsr.w MenuSendLayer2
    jsr.w MenuSendLayer2Third
    jsr.w ShopClearLayer1
    jsr.w MenuSendLayer1
    jsr.w MenuSendLayer1Third
    jsr.w ShopDrawHeading
    ldy.w #ver($C326,$D27E)
if !JP == 0
    jsr.w MenuTextHere
else
    jsr.w MenuFrameTilesOrText
endif
if !JP == 0
    ldy.w #$C36F
else
    ldy.w #$D2C2
endif
if !JP == 0
    jsr.w MenuTextHere
else
    jsr.w MenuFrameTilesOrText
endif
    jsr.w MenuDescriptionReady
    jsr.w MenuSendLayer3
    jmp.w MenuSendLayer3Third

; @routine C3:B94E ShopClearLayer1
; WHAT IT DOES: Wipes all four screens of the first layer's map in work RAM.
; HOW: The four common routines, one after the other.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3B94E, $C3C8AB)
ShopClearLayer1:
    jsr.w MenuClearLayer1
    jsr.w MenuClearLayer1Second
    jsr.w MenuClearLayer1Third
    jmp.w MenuClearLayer1Fourth

; @routine C3:B95A ShopDrawHeading
; WHAT IT DOES: Writes the kind of shop and the party's money into a clean third layer.
; HOW: Clears three screens of the layer's map, then the shop's kind, the letters for the money and
; the money, seven digits.
; WAITS: for the part of a line outside the picture.
; Entry: nothing. Exit: nothing.
    %at($C3B95A, $C3C8B7)
ShopDrawHeading:
    jsr.w MenuClearLayer3
    jsr.w MenuClearLayer3Second
    jsr.w MenuClearLayer3Third
    jsr.w ShopWriteKind
    jsr.w ShopHeadingColour
    ldy.w #ver($C338,$D28B)
if !JP == 0
    jsr.w MenuTextHere
else
    jsr.w MenuFrameTilesOrText
endif
    jsr.w ShopPlainColour
    ldy.w party_money
    sty.b menu_scratch_word_1
    lda.w party_money+2
    sta.b menu_scratch_word_2
    jsr.w MenuNumberLong
    ldx.w #$7A33
    jsr.w MenuDigitsLastSevenOfEight
    rts

; @routine C3:BAA5 ShopBeginNumberPage
; WHAT IT DOES: Writes the headings of the page that asks for a number.
; HOW: Asks for the third layer to be sent, writes both headings, and begins the text at $7E:9E89 with
; the place where the item's name is to go.
; WAITS: for the part of a line outside the picture.
; Entry: nothing. Exit: nothing.
    %at($C3BAA5, $C3CA02)
ShopBeginNumberPage:
    jsr.w MenuAskLayer3
    jsr.w ShopDrawHeading
    jsr.w ShopWriteOwnedHeadings
    rep #$20
    lda.w #ver($7A0F,$79CF)
    sta.l menu_built_text
    sep #$20
    rts

; @routine C3:BBE0 ShopSetUpBagList
; WHAT IT DOES: Sets the bag's list up for selling, with the hand where it was.
; HOW: Ten rows to a page, one column (two in the Japanese version). The hand's place on the
; screen is copied to its place in the whole list, with the first row shown added.
; WAITS: for the parts of lines outside the picture.
; Entry: nothing. Exit: nothing.
    %at($C3BBE0, $C3CB37)
ShopSetUpBagList:
    lda.b #$01
    sta.w BG1SC
if !JP == 0
    lda.b #$F5
else
    lda.b #$76
endif
    sta.b menu_list_last_first_row
    lda.b #$0A
    sta.b menu_list_page_rows
if !JP == 0
    lda.b #$01
else
    lda.b #$02
endif
    sta.b menu_list_columns
    jsr.w MenuItemListLayout
    ldy.b menu_hand_column
    sty.b menu_hand_list_column
    lda.b menu_list_first_row
    clc
    adc.b menu_hand_list_row
    sta.b menu_hand_list_row
    jsr.w MenuItemListPlace

; @routine C3:BC02 ShopDrawBagList
; WHAT IT DOES: Draws the bag's list and starts the arrow beside it.
; HOW: The arrow's bar begins at line $58; the step for a row differs as the lists are of
; different length.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3BC02, $C3CB59)
ShopDrawBagList:
    jsr.w MenuItemRowsAnew
    jsr.w MenuListArrowStart
    rep #$20
    lda.w #ver($0070,$00EA)
    sta.l menu_task_bar_step,x
    lda.w #$0058
    sta.l menu_task_bar_begin,x
    sep #$20
    rts

; @routine C3:BFD3 ShopWriteKind
; WHAT IT DOES: Finds the shop's record and writes what kind of shop it is.
; HOW: The record is nine bytes at C4:7AC0, found with the screen's multiplier; its offset stays
; at $67. The low three bits of its first byte choose the text.
; WAITS: for the part of a line outside the picture.
; Entry: the shop at $0201; A's high byte goes into the index, and is 0. Exit: nothing.
    %at($C3BFD3, $C3CF2E)
ShopWriteKind:
    jsr.w ShopHeadingColour
.L1:
    lda.w HVBJOY
    and.b #$40
    beq .L1
    lda.w menu_operand
    sta.w M7A
    stz.w M7A
    lda.b #$09
    sta.w M7B
    sta.w M7B
    ldx.w MPYL
    stx.b menu_member_record
    lda.l shop_data,x
    and.b #$07
    asl a
    tax
    rep #$20
    lda.l shop_kind_texts,x
    sta.b menu_scratch_address_1
    sep #$20
    lda.b #$C3
    sta.b menu_scratch_bank_1
if !JP == 0
    jmp.w MenuText
else
    jmp.w MenuTextTall
endif

; @routine C3:C018 ShopLineSpacing
; WHAT IT DOES: Puts the lines of the third layer closer together, twelve dots a line in place of
; sixteen.
; HOW: Table channel 5 writes the layer's scroll down the screen from a table in this bank, four
; more every twelve lines.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3C018, $C3CF73)
ShopLineSpacing:
    lda.b #$02
    sta.w DMAP5
    lda.b #$12
    sta.w BBAD5
    ldy.w #ver($C037,$CF92)
    sty.w A1T5L
    lda.b #$C3
    sta.w A1B5
    lda.b #$C3
    sta.w DASB5
    lda.b #$20
    tsb.b menu_table_channels
    rts

; @routine C3:C2E1 ShopWriteOwnedHeadings
; WHAT IT DOES: Writes the headings for how many are owned and how many are worn.
; HOW: In the colour of headings; the plain colour is set again after.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3C2E1, $C3D23C)
ShopWriteOwnedHeadings:
    jsr.w ShopHeadingColour
    ldy.w #ver($C342,$D295)
if !JP == 0
    jsr.w MenuTextHere
else
    jsr.w MenuFrameTilesOrText
endif
if !JP == 0
    ldy.w #$C34B
else
    ldy.w #$D29F
endif
if !JP == 0
    jsr.w MenuTextHere
else
    jsr.w MenuFrameTilesOrText
endif
    bra ShopPlainColour

; @routine C3:C2F2 ShopPlainColour
; WHAT IT DOES: What is written next has the plain colour.
; HOW: Sets the byte that goes with each letter.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3C2F2, $C3D24D)
ShopPlainColour:
    lda.b #$20
    sta.b menu_text_attribute
    rts

; @routine C3:C2F7 ShopHeadingColour
; WHAT IT DOES: What is written next has the colour of headings.
; HOW: Sets the byte that goes with each letter.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3C2F7, $C3D252)
ShopHeadingColour:
    lda.b #$2C
    sta.b menu_text_attribute
    rts

; The jump table of ShopChoiceTaken.
    %at($C3B79A, $C3C6F1)
ShopChoiceTable:
    dw lo16(ShopOpenBuying)
    dw lo16(ShopOpenSelling)
    dw lo16(ShopChoiceLeave)
