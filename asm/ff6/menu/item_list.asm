; The list of items as the menu draws it: the whole screen, its rows, names, kinds and counts.

; @routine C3:7DA3 MenuItemScreenDraw
; WHAT IT DOES: Draws the item screen and sends it to video memory.
; HOW: Windows on layer 2, the title and the three words on layer 3, the first rows of the list and
; the description on layer 1.
; WAITS: for the part of a line outside the picture, in the rows' routines.
; Entry: first row at $4A. Exit: nothing.
    %at($C37DA3, $C38552)
MenuItemScreenDraw:
    lda.b #$01
    sta.w BG1SC
    ldy.w #ver($7E23,$85D2)
    jsr.w MenuWindowHere
    ldy.w #ver($7E27,$85D6)
    jsr.w MenuWindowHere
    ldy.w #ver($7E17,$85C6)
    jsr.w MenuWindowHere
    ldy.w #ver($7E13,$85C2)
    jsr.w MenuWindowHere
    ldy.w #ver($7E1B,$85CA)
    jsr.w MenuWindowHere
    ldy.w #ver($7E1F,$85CE)
    jsr.w MenuWindowHere
    jsr.w MenuSendLayer2
    jsr.w MenuClearLayer3
    jsr.w MenuClearLayer3Second
    jsr.w MenuClearLayer3Third
    jsr.w MenuClearLayer3Fourth
    lda.b #$2C
    sta.b menu_text_attribute
    ldy.w #ver($8D16,$94A0)
if !JP == 0
    jsr.w MenuTextHere
else
    jsr.w MenuFrameTilesOrText
endif
    lda.b #$20
    sta.b menu_text_attribute
    ldx.w #ver($8D10,$949A)
    ldy.w #$0006
if !JP == 0
    jsr.w MenuTextList
else
    jsr.w MenuTextListTall
endif
    jsr.w MenuItemDescriptionTiles
    jsr.w MenuOwnedLettersSend
    jsr.w MenuClearLayer1Second
    jsr.w MenuItemRowsAnew
    jsr.w MenuItemDescribe
    jsr.w MenuSendLayer1
    jsr.w MenuSendLayer1Second
    jsr.w MenuSendLayer3
    jmp.w MenuSendLayer3Third

; @routine C3:7E0D MenuItemRowsAnew
; WHAT IT DOES: Clears layer 1's first map screen and draws the rows of the item list.
; HOW: The two parts one after the other.
; WAITS: for the part of a line outside the picture.
; Entry: first row at $4A. Exit: nothing.
    %at($C37E0D, $C385BC)
MenuItemRowsAnew:
    jsr.w MenuClearLayer1
    jmp.w MenuItemRows

; @routine C3:7F88 MenuItemRows
; WHAT IT DOES: Draws the ten rows of the item list that the window shows.
; HOW: $E5 is the place in the bag, $E6 the line of the tile map, two to a row and wrapping
; after 32. The Japanese version has two items to a row.
; WAITS: for the part of a line outside the picture, before each multiplication.
; Entry: first row at $4A, scroll at $49. Exit: nothing.
    %at($C37F88, $C38737)
MenuItemRows:
    jsr.w MenuListFirstRow
    ldy.w #$000A
.L1:
    phy
    jsr.w MenuItemRow
    inc.b menu_scratch_entry
if !JP
    inc.b menu_scratch_entry
endif
    lda.b menu_scratch_row
    inc a
    inc a
    and.b #$1F
    sta.b menu_scratch_row
    ply
    dey
    bne .L1
    rts

; @routine C3:7FA1 MenuItemRow
; WHAT IT DOES: Draws one row of the item list: name and count, in the US version also the kind
; of item. The Japanese version draws two items side by side.
; HOW: The text colour says whether the item can be used here. The name is put together at $7E:9E89,
; behind the word with its place.
; WAITS: for the part of a line outside the picture, before the multiplication.
; Entry: the place in the bag at $E5, the line at $E6. Exit: nothing.
    %at($C37FA1, $C38752)
MenuItemRow:
    tdc
    lda.b menu_scratch_entry
    tay
    jsr.w MenuItemColour
    lda.w bag_counts,y
    jsr.w MenuNumberByte
    lda.b menu_scratch_row
    inc a
    ldx.w #ver($0011,$000D)
    jsr.w MenuMapPlace
    jsr.w MenuDigitsLastTwoOfThree
    lda.b menu_scratch_row
if !JP == 0
    inc a
endif
    ldx.w #$0003
    jsr.w MenuMapPlace
    rep #$20
    txa
    sta.l menu_built_text
    sep #$20
    tdc
    lda.b menu_scratch_entry
    tay
    jsr.w MenuItemName
    jsr.w MenuBuiltText
if !JP == 0
    jmp.w MenuItemKind
else
    tdc
    lda.b menu_scratch_entry
    tay
    iny
    jsr.w MenuItemColour
    lda.w bag_counts,y
    jsr.w MenuNumberByte
    lda.b menu_scratch_row
    inc a
    ldx.w #$001B
    jsr.w MenuMapPlace
    jsr.w MenuDigitsLastTwoOfThree
    lda.b menu_scratch_row
    ldx.w #$0011
    jsr.w MenuMapPlace
    rep #$20
    txa
    sta.l menu_built_text
    sep #$20
    tdc
    lda.b menu_scratch_entry
    tay
    iny
    jsr.w MenuItemName
endif

; @routine C3:7FD9 MenuBuiltText
; WHAT IT DOES: Writes the text that was put together at $7E:9E89.
; HOW: The one tile writer in the US version, the two tile one in the Japanese.
; WAITS: no.
; Entry: carry as the caller has it. Exit: as the text's writer; the US one leaves the
; carry alone, and A's high byte is that of the text's place.
    %at($C37FD9, $C387B9)
MenuBuiltText:
    ldy.w #$9E89
    sty.b menu_scratch_address_1
    lda.b #$7E
    sta.b menu_scratch_bank_1
if !JP == 0
    jsr.w MenuText
else
    jsr.w MenuTextTall
endif
    rts

if !JP == 0
; @routine C3:7FE6 MenuItemKind
; WHAT IT DOES: Writes an item's kind behind its name, as "DIRK"; the Japanese version has no
; room for it.
; HOW: The first letter of a name is the picture of its kind, from $D8 on; seven letters for
; each are at D2:6F00. An item without a picture gets seven blanks. The product by seven is made
; from shifts and sums of eight bits.
; WAITS: no.
; Entry: the name's text at $7E:9E89; X is not used. Exit: nothing.
    %at($C37FE6, $C37FE6)
MenuItemKind:
    rep #$20
    lda.l menu_built_text
    clc
    adc.w #$0024
    sta.l menu_built_text
    sep #$20
    tdc
    lda.l menu_built_text+2
    cmp.b #$FF
    beq .L2
    sec
    sbc.b #$D8
    sta.b menu_scratch_byte_1
    asl a
    asl a
    sta.b menu_scratch_byte_3
    lda.b menu_scratch_byte_1
    asl a
    clc
    adc.b menu_scratch_byte_3
    adc.b menu_scratch_byte_1
    tax
    ldy.w #$9E8B
    sty.w WMADDL
    ldy.w #$0007
.L1:
    lda.l item_kind_names,x
    sta.w WMDATA
    inx
    dey
    bne .L1
    tdc
    sta.w WMDATA
    jmp.w MenuBuiltText
.L2:
    ldy.w #$9E8B
    sty.w WMADDL
    ldy.w #$0007
    lda.b #$FF
.L3:
    sta.w WMDATA
    inx
    dey
    bne .L3
    tdc
    sta.w WMDATA
    jmp.w MenuBuiltText
endif

; @routine C3:8045 MenuItemColour
; WHAT IT DOES: Chooses the text colour for an item in a list.
; HOW: In menu modes 3 and 7 every item is white, otherwise only what can be used.
; WAITS: for the part of a line outside the picture.
; Entry: Y is the place in the bag. Exit: nothing; the colour is at $29.
    %at($C38045, $C387C6)
MenuItemColour:
    lda.w menu_request
    cmp.b #$03
    beq MenuTextWhite
    cmp.b #$07
    beq MenuTextWhite
    bra MenuItemColourByUse

; @routine C3:8052 MenuItemColourAtHand
; WHAT IT DOES: Chooses the text colour for the item under the cursor.
; HOW: Takes its place from $4B and goes on. Nothing calls it.
; WAITS: for the part of a line outside the picture.
; Entry: the cursor's number at $4B. Exit: nothing.
    %at($C38052, $C387D3)
MenuItemColourAtHand:
    tdc
    lda.b menu_hand_number
    tay

; @routine C3:8056 MenuItemColourByUse
; WHAT IT DOES: White for an item that can be used from the menu here, grey for any other.
; HOW: Items $F6, $F7 and $FD depend on where the party is, $EF is always grey, an empty place
; white. For the rest the item's record at D8:5000 decides: its kind has to be 6 and bit 6 set.
; WAITS: for the part of a line outside the picture, before the multiplication.
; Entry: Y is the place in the bag. Exit: nothing; the colour is at $29.
    %at($C38056, $C387D7)
MenuItemColourByUse:
    lda.w bag_items,y
    cmp.b #$EF
    beq MenuTextGrey
    cmp.b #$FF
    beq MenuTextWhite
    cmp.b #$F7
    beq MenuItemColourSavePoint
    cmp.b #$F6
    beq MenuItemColourSavePoint
    cmp.b #$FD
    beq MenuItemColourWayOut
    jsr.w MenuItemRecordOffset
    ldx.w MPYL
    lda.l item_data,x
    and.b #$07
    cmp.b #$06
    bne MenuTextGrey
    lda.l item_data,x
    and.b #$40
    beq MenuTextGrey

; @routine C3:8085 MenuTextWhite
; WHAT IT DOES: Text from here on is white.
; HOW: Attribute byte $20 at $29.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C38085, $C38806)
MenuTextWhite:
    lda.b #$20
    sta.b menu_text_attribute
    rts

; @routine C3:808A MenuTextGrey
; WHAT IT DOES: Text from here on is grey.
; HOW: Attribute byte $28 at $29.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3808A, $C3880B)
MenuTextGrey:
    lda.b #$28
    sta.b menu_text_attribute
    rts

; @routine C3:808F MenuItemColourSavePoint
; WHAT IT DOES: White for items $F6 and $F7 where the party can rest, grey elsewhere.
; HOW: Bit 7 of $0201, which the field sets.
; WAITS: no.
; Entry: nothing. Exit: nothing; the colour is at $29.
    %at($C3808F, $C38810)
MenuItemColourSavePoint:
    lda.w menu_operand
    bmi MenuTextWhite
    bra MenuTextGrey

; @routine C3:8096 MenuItemColourWayOut
; WHAT IT DOES: White for item $FD where the party can leave with it, grey elsewhere.
; HOW: Bit 1 of $0201, which the field takes from the map.
; WAITS: no.
; Entry: nothing. Exit: nothing; the colour is at $29.
    %at($C38096, $C38817)
MenuItemColourWayOut:
    lda.w menu_operand
    bit.b #$02
    bne MenuTextWhite
    bra MenuTextGrey

; @routine C3:809F MenuMapPlace
; WHAT IT DOES: Gives the address of a line and column in layer 1's tile map in work RAM.
; HOW: 64 bytes to a line, two to a column, from $3849 on. $E7 is used on the way.
; WAITS: no.
; Entry: A is the line, X the column. Exit: X is the address.
    %at($C3809F, $C38820)
MenuMapPlace:
    xba
    lda.b zero_word
    xba
    rep #$20
    asl a
    asl a
    asl a
    asl a
    asl a
    asl a
    sta.b menu_scratch_address_1
    txa
    asl a
    clc
    adc.b menu_scratch_address_1
    adc.w #$3849
    tax
    sep #$20
    rts

; @routine C3:80B9 MenuItemName
; WHAT IT DOES: Puts the name of the item in one place of the bag together at $7E:9E8B.
; HOW: By the item's number, or blanks for an empty place.
; WAITS: for the part of a line outside the picture.
; Entry: Y is the place in the bag. Exit: carry set if the place is empty.
    %at($C380B9, $C3883A)
MenuItemName:
    ldx.w #$9E8B
    stx.w WMADDL
.L1:
    lda.w HVBJOY
    and.b #$40
    beq .L1
    tdc
    lda.w bag_items,y
    cmp.b #$FF
    beq MenuItemNameBlank

; @routine C3:80CE MenuItemNameLetters
; WHAT IT DOES: Writes an item's name with a colon behind it through the work RAM port.
; HOW: The names have 13 letters each at D2:B300, nine at E6:F700 in the Japanese version. The
; picture chip multiplies.
; WAITS: no; the caller has waited for the multiplier to be free.
; Entry: A is the item, the port stands where the text goes. Exit: nothing.
    %at($C380CE, $C3884F)
MenuItemNameLetters:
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
.L1:
    lda.l item_names,x
    sta.w WMDATA
    inx
    dey
    bne .L1
if !JP == 0
    lda.b #$C1
else
    lda.b #$CF
endif
    sta.w WMDATA
    stz.w WMDATA
    rts

; @routine C3:80F6 MenuItemNameBlank
; WHAT IT DOES: Writes blanks over the name, colon and count of an item.
; HOW: Sixteen blanks through the work RAM port, twelve in the Japanese version.
; WAITS: no.
; Entry: the port stands where the text goes. Exit: nothing.
    %at($C380F6, $C38877)
MenuItemNameBlank:
    ldy.w #ver($0010,$000C)
    lda.b #$FF
.L1:
    sta.w WMDATA
    dey
    bne .L1
    stz.w WMDATA
    rts
