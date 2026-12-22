; The order screen before the last battle: up to 12 characters are put in the order they fight in.

; @routine C3:A9F8 MenuStepLastOrderOpen
; WHAT IT DOES: The menu step that opens the order screen of the last battle.
; HOW: Clears tasks and scrolling, starts the hand, forgets the lists, draws the screen, and sets the
; fade in with the choosing step after it.
; WAITS: for the vertical blank, once.
; Entry: nothing. Exit: nothing.
    %at($C3A9F8, $C3B368)
MenuStepLastOrderOpen:
    jsr.w MenuScreenOff
    jsr.w MenuClearScroll
    lda.b #$02
    sta.b menu_hands_shown
    jsr.w MenuLastOrderHandData
    jsr.w MenuLastOrderHandPlace
    jsr.w MenuHandTaskStart
    jsr.w MenuLastOrderListClear
    jsr.w MenuLastOrderReset
    jsr.w MenuLastOrderDraw
    jsr.w MenuGearOfAllLineSpacing
    lda.b #$74
    sta.b menu_step_next
    lda.b #$01
    sta.b menu_step
    jsr.w MenuAskLayer1
    jmp.w MenuScreenOn

; @routine C3:AA25 MenuStepLastOrder
; WHAT IT DOES: The menu step in which the order for the last battle is chosen.
; HOW: Draws both lists again and moves the hand. B takes the last one back. START ends it. A on a
; character puts him next in the order, on the first line begins again, on the last line ends it; when
; all 12 are placed the hand goes to the last line. Ending with the button on the last line makes the
; chosen sound twice.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3AA25, $C3B395)
MenuStepLastOrder:
    jsr.w MenuLastOrderDrawList
    jsr.w MenuLastOrderDrawOrder
    jsr.w MenuLastOrderHandMove
    jsr.w MenuAskLayer1
    lda.b menu_buttons_new+1
    bit.b #$80
    beq .L3
    jsr.w MenuSoundHandAlways
    lda.b menu_list_first_row
    beq .L5
    dec.b menu_list_first_row
    tdc
    lda.b menu_list_first_row
    tax
    lda.w menu_answer,x
    pha
    lda.b #$FF
    sta.w menu_answer,x
    ldx.b zero_word
    pla
.L1:
    cmp.l menu_counted_list,x
    beq .L2
    inx
    cpx.w #$000C
    bne .L1
.L2:
    lda.b #$20
    sta.l menu_work_list,x
    rts
.L3:
    lda.b menu_buttons_new+1
    bit.b #$10
    bne .L4
    lda.b menu_buttons_new
    bit.b #$80
    beq .L5
    jsr.w MenuSoundChosen
    tdc
    lda.b menu_hand_number
    beq .L6
    cmp.b #$0D
    beq .L4
    tax
    lda.l menu_list_entries,x
    bmi .L5
    tdc
    lda.b menu_hand_number
    dec a
    tax
    lda.l menu_work_list,x
    cmp.b #$20
    bne .L5
    jsr.w MenuLastOrderAdd
    lda.b menu_list_first_row
    cmp.b #$0C
    beq .L7
    rts
.L4:
    jsr.w MenuSoundChosen
    jsr.w MenuLastOrderAddRest
    lda.b #$FF
    sta.b menu_step_next
    stz.b menu_step
    rts
.L5:
    rts
.L6:
    jsr.w MenuLastOrderReset
    inc.b menu_hand_row
    rts
.L7:
    lda.b #$0D
    sta.b menu_hand_row
    rts

; @routine C3:AAB2 MenuLastOrderAdd
; WHAT IT DOES: Puts the character under the hand next in the order.
; HOW: His line turns grey, his number goes to the end of $0205, and $4A counts him.
; WAITS: no.
; Entry: $4B is the hand's place, 1 to 12. Exit: nothing.
    %at($C3AAB2, $C3B422)
MenuLastOrderAdd:
    tdc
    lda.b menu_list_first_row
    tay
    lda.b menu_hand_number
    tax
    lda.b #$28
    sta.l menu_party_at_opening+3,x
    lda.l menu_list_entries,x
    tyx
    sta.w menu_answer,x
    inc.b menu_list_first_row
    rts

; @routine C3:AACA MenuLastOrderAddRest
; WHAT IT DOES: Puts everyone not chosen yet behind the ones that are.
; HOW: Each line still white is taken, from the top; empty lines too, so the order's end is filled
; with $FF. Nothing happens if all 12 places are taken already.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3AACA, $C3B43A)
MenuLastOrderAddRest:
    lda.b menu_list_first_row
    cmp.b #$0C
    beq .L3
    tdc
    tax
.L1:
    lda.l menu_work_list,x
    cmp.b #$20
    bne .L2
    tdc
    lda.b menu_list_first_row
    tay
    lda.l menu_counted_list,x
    sta.w menu_answer,y
    inc.b menu_list_first_row
.L2:
    inx
    cpx.w #$000C
    bne .L1
.L3:
    rts

; @routine C3:AAEE MenuLastOrderListClear
; WHAT IT DOES: Empties the list of characters to choose from.
; HOW: 16 bytes of $FF from $7E:9D89 on.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3AAEE, $C3B45E)
MenuLastOrderListClear:
    tdc
    tax
.L1:
    lda.b #$FF
    sta.l menu_list_entries,x
    inx
    cpx.w #$0010
    bne .L1
    rts

; @routine C3:AAFD MenuLastOrderReset
; WHAT IT DOES: Begins the order again.
; HOW: The 12 places at $0205 are emptied, the 12 lines turned white and the count set to 0.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3AAFD, $C3B46D)
MenuLastOrderReset:
    tdc
    tax
.L1:
    lda.b #$FF
    sta.w menu_answer,x
    lda.b #$20
    sta.l menu_work_list,x
    inx
    cpx.w #$000C
    bne .L1
    stz.b menu_list_first_row
    rts

; @routine C3:AB13 MenuLastOrderDraw
; WHAT IT DOES: Draws the order screen: its window, its texts, the numbers and the characters.
; HOW: Clears the tile maps, writes the texts of the list in this bank, fills the list of characters
; and draws it, and sends the first layer.
; WAITS: no.
; Entry: nothing. Exit: true, the carry the list's drawing ends with.
    %at($C3AB13, $C3B483)
MenuLastOrderDraw:
    lda.b #$02
    sta.w BG1SC
    ldy.w #ver($AB49,$B4B9)
    jsr.w MenuWindowHere
    jsr.w MenuSendLayer2
    jsr.w MenuClearLayer3
    jsr.w MenuSendLayer3
    jsr.w MenuClearLayer1
    jsr.w MenuClearLayer1Second
    lda.b #$20
    sta.b menu_text_attribute
    ldx.w #ver($AC84,$B5F4)
    ldy.w #$0006
if !JP == 0
    jsr.w MenuTextList
else
    jsr.w MenuTextListTall
endif
    jsr.w MenuLastOrderNumbers
    jsr.w MenuLastOrderList
    jsr.w MenuLastOrderDrawList
    jsr.w MenuSendLayer1
    jmp.w MenuSendLayer1Second

; @routine C3:AB4D MenuLastOrderList
; WHAT IT DOES: Lists the characters who can go into the last battle.
; HOW: Goes through the 16 bytes at $1850 and takes those who have joined and stand in some party,
; unless the first byte of their record, the kind of actor, is $0E or more. Their numbers go to $9D8A.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3AB4D, $C3B4BD)
MenuLastOrderList:
    stz.b menu_scratch_row
    tdc
    tax
.L1:
    phx
    lda.w character_flags,x
    and.b #$40
    beq .L2
    lda.w character_flags,x
    and.b #$07
    beq .L2
    stx.b menu_scratch_address_1
    rep #$20
    txa
    asl a
    tax
    lda.l character_record_addresses,x
    tay
    sep #$20
    lda.w zero_word,y
    cmp.b #$0E
    bcs .L2
    tdc
    lda.b menu_scratch_row
    tax
    lda.b menu_scratch_address_1
    sta.l menu_counted_list,x
    inc.b menu_scratch_row
.L2:
    plx
    inx
    cpx.w #$0010
    bne .L1
    rts

; @routine C3:AB89 MenuLastOrderDrawList
; WHAT IT DOES: Draws the names to choose from.
; HOW: 12 lines, each in its own look from $AA8D, blanks where the list is empty.
; WAITS: no.
; Entry: nothing. Exit: true.
    %at($C3AB89, $C3B4F9)
MenuLastOrderDrawList:
    ldy.w #ver($3A15,$39D5)
    sty.b menu_scratch_word_3
    tdc
    tax
.L1:
    jsr.w MenuLastOrderTextBegin
    phx
    tdc
    lda.l menu_work_list,x
    sta.b menu_text_attribute
    lda.l menu_counted_list,x
    bmi .L2
    jsr.w MenuLastOrderName
    bra .L3
.L2:
    jsr.w MenuLastOrderNoName
.L3:
    jsr.w MenuLastOrderNextLine
    plx
    inx
    cpx.w #$000C
    bne .L1
    rts

; @routine C3:ABB4 MenuLastOrderDrawOrder
; WHAT IT DOES: Draws the names in the order made so far.
; HOW: 12 white lines from $0205, blanks where nobody is yet.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3ABB4, $C3B524)
MenuLastOrderDrawOrder:
    lda.b #$20
    sta.b menu_text_attribute
    ldy.w #ver($3A31,$39F1)
    sty.b menu_scratch_word_3
    tdc
    tax
.L1:
    jsr.w MenuLastOrderTextBegin
    phx
    tdc
    lda.w menu_answer,x
    bmi .L2
    jsr.w MenuLastOrderName
    bra .L3
.L2:
    jsr.w MenuLastOrderNoName
.L3:
    jsr.w MenuLastOrderNextLine
    plx
    inx
    cpx.w #$000C
    bne .L1
    rts

; @routine C3:ABDC MenuLastOrderTextBegin
; WHAT IT DOES: Begins a line's text at $7E:9E89 with its place in the tile map.
; HOW: Points the work RAM door there and writes the word at $F5 through it.
; WAITS: no.
; Entry: $F5 is the place. Exit: the door stands after the place.
    %at($C3ABDC, $C3B54C)
MenuLastOrderTextBegin:
    ldy.w #$9E89
    sty.w WMADDL
    rep #$20
    lda.b menu_scratch_word_3
    sep #$20
    sta.w WMDATA
    xba
    sta.w WMDATA
    rts

; @routine C3:ABF0 MenuLastOrderName
; WHAT IT DOES: Writes a character's name after the place and draws the text.
; HOW: The record's address comes from the table at C3:6969.
; WAITS: no.
; Entry: A is the character. Exit: nothing.
    %at($C3ABF0, $C3B560)
MenuLastOrderName:
    asl a
    rep #$20
    tax
    lda.l character_record_addresses,x
    tay
    sep #$20
    jmp.w MenuNameDrawOf

; @routine C3:ABFE MenuLastOrderNextLine
; WHAT IT DOES: Moves the place at $F5 two rows of the tile map down.
; HOW: Adds $80.
; WAITS: no.
; Entry: nothing. Exit: the new place at $F5.
    %at($C3ABFE, $C3B56E)
MenuLastOrderNextLine:
    rep #$20
    lda.b menu_scratch_word_3
    clc
    adc.w #$0080
    sta.b menu_scratch_word_3
    sep #$20
    rts

; @routine C3:AC0B MenuLastOrderNoName
; WHAT IT DOES: Writes six blanks after the place and draws the text.
; HOW: $FF through the work RAM door. The text's end is the 0 that an earlier one left.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3AC0B, $C3B57B)
MenuLastOrderNoName:
    ldx.w #$0006
    lda.b #$FF
.L1:
    sta.w WMDATA
    dex
    bne .L1
    jmp.w MenuBuiltText

; @routine C3:AC19 MenuLastOrderNumbers
; WHAT IT DOES: Writes the numbers 1 to 12 beside both lists.
; HOW: One column of 12, twice, the second time by running on into it.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3AC19, $C3B589)
MenuLastOrderNumbers:
    lda.b #$01
    sta.b menu_scratch_row
    ldy.w #$3A0F
    sty.b menu_scratch_word_3
    ldx.w #$000C
    stx.b menu_scratch_word_1
    jsr.w MenuNumberColumn
    lda.b #$01
    sta.b menu_scratch_row
    ldy.w #$3A2B
    sty.b menu_scratch_word_3
    ldx.w #$000C
    stx.b menu_scratch_word_1
    jmp.w MenuNumberColumn

; @routine C3:AC3B MenuNumberColumn
; WHAT IT DOES: Writes a column of rising numbers, two digits each.
; HOW: Each is made into digits, drawn at $F5 and followed by the next, two rows down.
; WAITS: no.
; Entry: $E6 is the first number, $F5 its place, $F1 how many, not 0. Exit: nothing.
    %at($C3AC3B, $C3B5AB)
MenuNumberColumn:
    tdc
    tax
.L1:
    phx
    lda.b menu_scratch_row
    jsr.w MenuNumberByte
    ldx.b menu_scratch_word_3
    jsr.w MenuDigitsLastTwoOfThree
    inc.b menu_scratch_row
    jsr.w MenuLastOrderNextLine
    plx
    inx
    cpx.b menu_scratch_word_1
    bne .L1
    rts

; @routine C3:AC54 MenuLastOrderHandData
; WHAT IT DOES: Gives the hand the layout of the order screen.
; HOW: Points at the five bytes in this bank.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3AC54, $C3B5C4)
MenuLastOrderHandData:
    ldy.w #ver($AC63,$B5D3)
    jmp.w MenuHandLayoutHere

; @routine C3:AC5A MenuLastOrderHandMove
; WHAT IT DOES: Moves the hand on the order screen by the buttons and puts it in its place.
; HOW: The move, then on into the placing.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3AC5A, $C3B5CA)
MenuLastOrderHandMove:
    jsr.w MenuHandMove

; @routine C3:AC5D MenuLastOrderHandPlace
; WHAT IT DOES: Puts the hand where its row on the order screen says.
; HOW: Points at the 14 places in this bank.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3AC5D, $C3B5CD)
MenuLastOrderHandPlace:
    ldy.w #ver($AC68,$B5D8)
    jmp.w MenuHandPlaceAcrossFirst
