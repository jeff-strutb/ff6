; The description of the item under the hand, and the count of different items beside it.

; @routine C3:82F1 MenuItemDescribe
; WHAT IT DOES: Gets the description of the item under the hand ready and writes how many different
; items the bag holds.
; HOW: The description's letters go to work RAM, from where a task draws them.
; WAITS: no.
; Entry: the hand's place in the bag at $4B. Exit: carry as the digits leave it.
    %at($C382F1, $C38A72)
MenuItemDescribe:
    jsr.w MenuItemDescriptionTables
    tdc
    lda.b menu_hand_number
    tay
    lda.w bag_items,y
    jsr.w MenuExplain
    jsr.w MenuItemKindsCount
    lda.b #$20
    sta.b menu_text_attribute
    jmp.w MenuItemKindsWrite

; @routine C3:8308 MenuItemDescriptionTables
; WHAT IT DOES: Points at the descriptions of items and at the place in work RAM they are built in.
; HOW: The list of offsets at $E7, the texts at $EB, the work RAM port at $7E:9EC9.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C38308, $C38A89)
MenuItemDescriptionTables:
    ldx.w #ver($7AA0,$6E00)
    stx.b menu_scratch_address_1
    ldx.w #$6400
    stx.b menu_scratch_address_2
if !JP == 0
    lda.b #$ED
else
    lda.b #$D8
endif
    sta.b menu_scratch_bank_1
    lda.b #$ED
    sta.b menu_scratch_bank_2
    ldx.w #$9EC9
    stx.w WMADDL
    rts

; @routine C3:8321 MenuItemRecordOffset
; WHAT IT DOES: Finds an item's record among the item data.
; HOW: The picture chip multiplies the number by 30, the size of a record; callers read the product
; from its result register, some of them several times.
; WAITS: for the part of a line outside the picture.
; Entry: A is the item. Exit: the offset in MPYL.
    %at($C38321, $C38AA2)
MenuItemRecordOffset:
    pha
.L1:
    lda.w HVBJOY
    and.b #$40
    beq .L1
    pla
    sta.w M7A
    stz.w M7A
    lda.b #$1E
    sta.w M7B
    sta.w M7B
    rts

; @routine C3:8339 MenuRareItemDescribe
; WHAT IT DOES: Gets the description of the rare item under the hand ready and writes how many rare
; items the party has.
; HOW: As for the bag, with the rare items' own tables in bank $CE.
; WAITS: no.
; Entry: the hand's place at $4B, the list of rare items at $7E:9D89. Exit: nothing.
    %at($C38339, $C38ABA)
MenuRareItemDescribe:
    ldx.w #$FB60
    stx.b menu_scratch_address_1
    ldx.w #ver($FCB0,$FC90)
    stx.b menu_scratch_address_2
    lda.b #$CE
    sta.b menu_scratch_bank_1
    sta.b menu_scratch_bank_2
    jsr.w MenuExplainListed
    jsr.w MenuRareItemsCount
    lda.b #$20
    sta.b menu_text_attribute
    jmp.w MenuItemKindsWrite

; @routine C3:8356 MenuItemKindsCount
; WHAT IT DOES: Counts the places of the bag that are taken.
; HOW: Goes through all 256; a full bag would count as 0.
; WAITS: no.
; Entry: nothing. Exit: the count at $64.
    %at($C38356, $C38AD7)
MenuItemKindsCount:
    tdc
    tax
    tay
.L1:
    lda.w bag_items,x
    cmp.b #$FF
    beq .L2
    iny
.L2:
    inx
    cpx.w #$0100
    bne .L1
    tya
    sta.b menu_number_kept
    rts

; @routine C3:836B MenuRareItemsCount
; WHAT IT DOES: Counts the rare items in the list at $7E:9D89.
; HOW: Up to the first entry with its top bit set.
; WAITS: no.
; Entry: nothing. Exit: the count at $64.
    %at($C3836B, $C38AEC)
MenuRareItemsCount:
    tdc
    tax
.L1:
    lda.l menu_list_entries,x
    bmi .L2
    inx
    bra .L1
.L2:
    txa
    sta.b menu_number_kept
    rts

; @routine C3:837A MenuItemKindsWrite
; WHAT IT DOES: Writes the count of different items.
; HOW: Three digits, blanks for leading zeros.
; WAITS: no.
; Entry: the count at $64, the colour at $29. Exit: carry as the digits leave it.
    %at($C3837A, $C38AFB)
MenuItemKindsWrite:
    lda.b menu_number_kept
    jsr.w MenuNumberByte
    ldx.w #$7ABF
    jmp.w MenuDigitsThree

; @routine C3:8385 MenuItemKindsBlank
; WHAT IT DOES: Wipes the count of different items off the screen.
; HOW: Writes a text of blanks over it.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C38385, $C38B06)
MenuItemKindsBlank:
    ldy.w #ver($8E4A,$95BF)
    jmp.w MenuTextHere
