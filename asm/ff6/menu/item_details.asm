; Taking an item from the bag: some are used, the others show what they are and who can use them.

; @routine C3:8497 MenuItemChosen
; WHAT IT DOES: Acts on the item picked twice in the bag. Things that are used up are used: a tent and a
; warp stone close the menu and leave the rest to the field, others ask for a member. Weapons,
; armour and relics show their details and who can use them.
; HOW: The item's record tells the kind. Bit 7 of $0201 allows sleeping here, bit 1 a way out. The
; Megalixir, tools without details and what cannot be used in the menu lead back to the list.
; WAITS: for the part of a line outside the picture.
; Entry: the hand's place in the bag at $4B. Exit: the next step at $26 and $27.
    %at($C38497, $C38C22)
MenuItemChosen:
    tdc
    lda.b menu_hand_number
    sta.b menu_chosen_number
    tay
    lda.w bag_items,y
    cmp.b #$FF
    beq .L6
    cmp.b #$EF
    beq .L6
    jsr.w MenuItemRecordOffset
    ldx.w MPYL
    lda.l item_data,x
    and.b #$07
    cmp.b #$06
    bne .L7
    lda.l item_data,x
    and.b #$40
    beq .L6
    tdc
    lda.b menu_chosen_number
    tay
    lda.w bag_items,y
    cmp.b #$F7
    beq .L4
    cmp.b #$F6
    beq .L2
    cmp.b #$FD
    beq .L3
.L1:
    ldy.b menu_hand_list_column
    sty.b menu_list_place_kept
    lda.b menu_list_first_row
    sta.b menu_list_first_row_kept
    lda.b #$6F
    sta.b menu_step_next
    stz.b menu_step
    rts
.L2:
    sta.b menu_scratch_row
    lda.w menu_operand
    bpl .L6
    bra .L1
.L3:
    sta.b menu_scratch_row
    lda.w menu_operand
    bit.b #$02
    beq .L6
    lda.b #$03
    bra .L5
.L4:
    sta.b menu_scratch_row
    lda.w menu_operand
    bpl .L6
    lda.b #$02
.L5:
    sta.w menu_answer
    lda.b menu_scratch_row
    jsr.w MenuBagTake
    lda.b #$FF
    sta.b menu_step_next
    stz.b menu_step
    rts
.L6:
    lda.b #$08
    sta.b menu_step
    rts
.L7:
    ldy.w #$9D89
    sty.w WMADDL
    cmp.b #$00
    beq .L6
    stz.b menu_scratch_byte_1
    rep #$20
    lda.l item_data+1,x
    ldx.b zero_word
.L8:
    lsr a
    bcc .L9
    pha
    sep #$20
    lda.b menu_scratch_byte_1
    sta.w WMDATA
    rep #$20
    pla
.L9:
    sep #$20
    inc.b menu_scratch_byte_1
    rep #$20
    inx
    cpx.w #$000E
    bne .L8
    sep #$20
    lda.b #$FF
    sta.w WMDATA
    rep #$20
    lda.w #$00E0
    sta.l menu_sideways_list_part
    lda.w #ver($7D8D,$7D4F)
    sta.l menu_built_text
    sep #$20
    lda.b #$04
    trb.b menu_mode_flags
    jsr.w MenuItemDetailsMarks
    jsr.w MenuItemDetailsTaskStart
    tdc
    lda.b menu_hand_number
    tay
    jsr.w MenuItemName
    jsr.w MenuItemNameThenUsers
    lda.b #$2C
    sta.b menu_text_attribute
    jsr.w MenuBuiltText
    lda.b #$20
    sta.b menu_text_attribute
    jsr.w MenuItemUsersDraw
    jsr.w MenuItemDetailsDraw
    jsr.w MenuAskLayer3Both
    jsr.w MenuAskAlsoReset
    lda.b #$64
    sta.b menu_step
    rts

; @routine C3:858C MenuItemDetailsMarks
; WHAT IT DOES: Takes the list's arrows off the screen for the item's details.
; HOW: Bits 6 and 7 of $46, the two arrows, go off; bit 4 of $45 goes on.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3858C, $C38D17)
MenuItemDetailsMarks:
    lda.b #$C0
    trb.b menu_hands_shown
    lda.b #$10
    tsb.b menu_mode_flags
    rts

; @routine C3:8595 MenuItemDetailsTaskStart
; WHAT IT DOES: Starts the task that belongs to the window with the item's details.
; HOW: A task in group 1, its sprite 128 lines down; $99 is 1 while it is wanted.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C38595, $C38D20)
MenuItemDetailsTaskStart:
    lda.b #$01
    sta.b menu_screen_value_1
    lda.b #$01
    ldy.w #lo16(MenuPageMarkTask)
    jsr.w MenuTaskStart
    lda.b #$80
    sta.l menu_task_down,x
    tdc
    sta.l menu_task_down+1,x
    rts

; @routine C3:85AD MenuItemNameThenUsers
; WHAT IT DOES: Adds the words "can be used by" to the item's name.
; HOW: The name stands at $7E:9E8B with its kind's sign first; the words go in at the first blank, or
; behind the longest name, and bring their own 0 for the end.
; WAITS: no.
; Entry: the name at $7E:9E8B. Exit: nothing.
    %at($C385AD, $C38D38)
MenuItemNameThenUsers:
    ldx.w #$0001
.L1:
    lda.l menu_built_text+2,x
    cmp.b #$FF
    bne .L4
.L2:
    ldy.b zero_word
.L3:
    phx
    tyx
    lda.l menu_text_can_be_used_by,x
    plx
    sta.l menu_built_text+2,x
    inx
    iny
    cpy.w #ver($0011,$000F)
    bne .L3
    rts
.L4:
    inx
    cpx.w #ver($000D,$0009)
    bne .L1
    bra .L2

; @routine C3:85D5 MenuItemUsersDraw
; WHAT IT DOES: Writes the names of the characters who can use the item, those who are there.
; HOW: Each number in the list at $7E:9D89 is looked for among the character records; the numbers of
; the records found, if their bit at $1EDC says the character is there, go to $7E:9E09. Then each
; name goes to its place on the screen. The Japanese version clears A only before the
; first name, so A's high byte goes on from one name to the next.
; WAITS: no.
; Entry: the characters at $7E:9D89, $FF at the end. Exit: nothing.
    %at($C385D5, $C38D60)
MenuItemUsersDraw:
    ldx.w #$9E09
    stx.w WMADDL
    ldx.b zero_word
.L1:
    lda.l menu_list_entries,x
    bmi .L5
    sta.b menu_scratch_entry
    ldy.b zero_word
    sty.b menu_scratch_address_1
.L2:
    stx.b menu_scratch_word_2
    lda.b menu_scratch_entry
    cmp.w character_number,y
    bne .L3
    rep #$20
    lda.b menu_scratch_address_1
    asl a
    tax
    lda.w event_roster_first
    and.l character_bits,x
    sep #$20
    beq .L4
    lda.b menu_scratch_address_1
    sta.w WMDATA
    bra .L4
.L3:
    rep #$21
    tya
    adc.w #$0025
    tay
    sep #$20
    inc.b menu_scratch_address_1
    lda.b menu_scratch_address_1
    cmp.b #$10
    bne .L2
.L4:
    ldx.b menu_scratch_word_2
    inx
    cpx.w #$0010
    bne .L1
.L5:
    lda.b #$FF
    sta.w WMDATA
if !JP == 0
    ldx.b zero_word
endif
.L6:
    tdc
if !JP
    tax
endif
.L7:
    lda.l menu_second_list,x
    bmi .L8
    phx
    phx
    rep #$20
    asl a
    tax
    lda.l character_record_addresses,x
    sta.b menu_member_record
    plx
    txa
    asl a
    tax
    lda.l menu_item_user_cells,x
    tay
    sep #$20
    jsr.w MenuNameDraw
    plx
    inx
    cpx.w #$000E
if !JP == 0
    bne .L6
else
    bne .L7
endif
.L8:
    rts

; @routine C3:8671 MenuItemDetailsDraw
; WHAT IT DOES: Draws the window with all the item does: what it adds to vigor, speed, stamina and magic
; power, its power or its two defences, the two evasions, the elements, for a weapon its special
; abilities and for the rest the spell it teaches.
; HOW: The item's record is read again and again through the multiplier's result, which stays until
; the next product. What is added is a nibble for each figure: 0 to 7 up, 8 to 15 down.
; WAITS: for the part of a line outside the picture.
; Entry: the item's place in the bag at $4B. Exit: nothing.
    %at($C38671, $C38DFB)
MenuItemDetailsDraw:
    jsr.w MenuClearLayer3Second
    lda.b #$2C
    sta.b menu_text_attribute
    ldx.w #ver($8D45,$94CC)
    ldy.w #$001C
    jsr.w MenuTextList
    lda.b #$2C
    sta.b menu_text_attribute
    ldx.w #ver($8D61,$94E8)
    ldy.w #$0008
if !JP == 0
    jsr.w MenuTextList
else
    jsr.w MenuTextListTall
endif
    lda.b #$20
    sta.b menu_text_attribute
    tdc
    lda.b menu_hand_number
    tay
    lda.w bag_items,y
    jsr.w MenuItemRecordOffset
    ldx.w MPYL
    tdc
    sta.l menu_built_text+4
    sta.l menu_built_text+5
    rep #$20
    lda.w #$8445
    sta.l menu_built_text
    sep #$20
    tdc
    lda.l item_data+16,x
    pha
    and.b #$0F
    asl a
    jsr.w MenuItemAddedWrite
    rep #$20
    lda.w #$84C5
    sta.l menu_built_text
    sep #$20
    tdc
    pla
    and.b #$F0
    lsr a
    lsr a
    lsr a
    jsr.w MenuItemAddedWrite
    rep #$20
    lda.w #$8545
    sta.l menu_built_text
    sep #$20
    ldx.w MPYL
    tdc
    lda.l item_data+17,x
    pha
    and.b #$0F
    asl a
    jsr.w MenuItemAddedWrite
    rep #$20
    lda.w #$85C5
    sta.l menu_built_text
    sep #$20
    tdc
    pla
    and.b #$F0
    lsr a
    lsr a
    lsr a
    jsr.w MenuItemAddedWrite
    ldx.w MPYL
    lda.l item_data,x
    and.b #$07
    cmp.b #$01
    beq .L1
    lda.l item_data+20,x
    jsr.w MenuNumberByte
    ldx.w #$86C3
    jsr.w MenuDigitsThree
    ldx.w MPYL
    lda.l item_data+21,x
    jsr.w MenuNumberByte
    ldx.w #$87C3
    jsr.w MenuDigitsThree
    jsr.w MenuItemEvasions
    jsr.w MenuItemElements
    jsr.w MenuItemElementsOther
    lda.b #$2C
    sta.b menu_text_attribute
    ldx.w #ver($8D69,$94F0)
    ldy.w #$0008
if !JP == 0
    jsr.w MenuTextList
else
    jsr.w MenuTextListTall
endif
    jmp.w MenuItemSpellTaught
.L1:
    jsr.w MenuItemWeaponPower
    jsr.w MenuItemEvasions
    lda.b #$2C
    sta.b menu_text_attribute
    ldy.w #ver($8E1D,$958A)
if !JP == 0
    jsr.w MenuTextHere
else
    jsr.w MenuFrameTilesOrText
endif
    jsr.w MenuItemElements
    lda.b #$20
    sta.b menu_text_attribute
    ldx.w MPYL
    lda.l item_data+19,x
    bpl .L2
    ldy.w #ver($8E30,$959D)
    sty.b menu_scratch_address_1
    jsr.w MenuItemAbilityWrite
.L2:
    ldx.w MPYL
    lda.l item_data+19,x
    and.b #$40
    beq .L3
    ldy.w #ver($8E38,$95A9)
    sty.b menu_scratch_address_1
    jsr.w MenuItemAbilityWrite
.L3:
    ldx.w MPYL
    lda.l item_data+19,x
    and.b #$02
    beq .L4
    ldy.w #ver($8E26,$9591)
    sty.b menu_scratch_address_1
    jsr.w MenuItemAbilityWrite
.L4:
    rts

; @routine C3:8795 MenuItemAbilityWrite
; WHAT IT DOES: Writes the text whose address in this bank is at $E7.
; HOW: Sets the pointer's bank.
; WAITS: no.
; Entry: the address at $E7. Exit: nothing.
    %at($C38795, $C38F1F)
MenuItemAbilityWrite:
    lda.b #$C3
    sta.b menu_scratch_bank_1
    jmp.w MenuText

; @routine C3:879C MenuItemWeaponPower
; WHAT IT DOES: Writes a weapon's battle power, or question marks for four weapons whose power is not a
; plain number.
; HOW: Those four are the Atma Weapon, the Soul Sabre, the Dice and the Fixed Dice, by number.
; WAITS: no.
; Entry: X is the offset of the item's record; its place in the bag at $4B. Exit: nothing.
    %at($C3879C, $C38F26)
MenuItemWeaponPower:
    tdc
    lda.b menu_hand_number
    tay
    lda.w bag_items,y
    cmp.b #$1C
    beq .L1
    cmp.b #$16
    beq .L1
    cmp.b #$51
    beq .L1
    cmp.b #$52
    beq .L1
    lda.l item_data+20,x
    jsr.w MenuNumberByte
    ldx.w #$8643
    jmp.w MenuDigitsThree
.L1:
    ldy.w #ver($8D71,$94F8)
    jsr.w MenuTextHere
    rts

; @routine C3:87C7 MenuItemSpellTaught
; WHAT IT DOES: Writes the spell that the item teaches and how fast, if it teaches one.
; HOW: Rate and spell from the record go to $E0 and $E1, for the routine that also serves the espers.
; WAITS: as that routine does.
; Entry: the item's record in MPYL. Exit: nothing.
    %at($C387C7, $C38F51)
MenuItemSpellTaught:
    lda.b #$20
    sta.b menu_text_attribute
    ldx.w MPYL
    lda.l item_data+3,x
    beq .L1
    sta.b menu_scratch_byte_1
    lda.l item_data+4,x
    sta.b menu_scratch_byte_2
    rep #$20
    lda.w #ver($832F,$82EF)
    sta.l menu_built_text
    sep #$20
    jsr.w MenuEsperSpellText
.L1:
    rts

; @routine C3:87EB MenuItemEvasions
; WHAT IT DOES: Writes what the item adds to evasion and to magic block.
; HOW: Two nibbles of the record, the low one for evasion; each picks one of eleven texts of four bytes.
; WAITS: no.
; Entry: the item's record in MPYL. Exit: carry clear, from the last shift.
    %at($C387EB, $C38F75)
MenuItemEvasions:
    rep #$20
    lda.w #$8743
    sta.l menu_built_text
    sep #$20
    ldx.w MPYL
    tdc
    lda.l item_data+26,x
    pha
    and.b #$0F
    asl a
    asl a
    jsr.w MenuItemEvasionWrite
    rep #$20
    lda.w #$8843
    sta.l menu_built_text
    sep #$20
    ldx.w MPYL
    tdc
    pla
    and.b #$F0
    lsr a
    lsr a

; @routine C3:881A MenuItemEvasionWrite
; WHAT IT DOES: Writes one change in evasion: a sign and two digits, or 0.
; HOW: Three letters from the table at C3:8854 go behind the place word at $7E:9E89.
; WAITS: no.
; Entry: A is the offset in the table; the place in the tile map at $7E:9E89. Exit: nothing.
    %at($C3881A, $C38FA4)
MenuItemEvasionWrite:
    tax
    lda.l menu_evasion_texts,x
    sta.l menu_built_text+2
    lda.l menu_evasion_texts+1,x
    sta.l menu_built_text+3
    lda.l menu_evasion_texts+2,x
    sta.l menu_built_text+4
    jmp.w MenuBuiltTextWrite

; @routine C3:8836 MenuItemAddedWrite
; WHAT IT DOES: Writes one change of a figure: a sign and a digit, or 0.
; HOW: Two letters from the table at C3:8880 go behind the place word at $7E:9E89.
; WAITS: no.
; Entry: A is the offset in the table; the place in the tile map at $7E:9E89. Exit: nothing.
    %at($C38836, $C38FC0)
MenuItemAddedWrite:
    tax
    lda.l menu_added_texts,x
    sta.l menu_built_text+2
    lda.l menu_added_texts+1,x
    sta.l menu_built_text+3

; @routine C3:8847 MenuBuiltTextWrite
; WHAT IT DOES: Writes the text put together at $7E:9E89.
; HOW: Points the text writer at it.
; WAITS: no.
; Entry: the text, its place in the tile map first. Exit: nothing.
    %at($C38847, $C38FD1)
MenuBuiltTextWrite:
    ldy.w #$9E89
    sty.b menu_scratch_address_1
    lda.b #$7E
    sta.b menu_scratch_bank_1
    jsr.w MenuText
    rts

; @routine C3:88A0 MenuItemElements
; WHAT IT DOES: Draws a weapon's elements, or those that armour halves, as small pictures.
; HOW: Byte 15 of the record holds a bit for each element.
; WAITS: no.
; Entry: the item's record in MPYL; carry. Exit: carry as the drawing leaves it.
    %at($C388A0, $C3902A)
MenuItemElements:
    ldx.w MPYL
    tdc
    lda.l item_data+15,x
    jsr.w MenuElementsList
    jmp.w MenuElementsUpperLeft

; @routine C3:88AE MenuElementsList
; WHAT IT DOES: Turns a byte of elements into a list of their numbers.
; HOW: The highest bit is number 0. The list goes to $7E:AA8D, $FF at its end.
; WAITS: no.
; Entry: A holds the bits; the carry only takes up the room of the first one shifted out. Exit: carry
; is the lowest bit.
    %at($C388AE, $C39038)
MenuElementsList:
    ldy.w #$AA8D
    sty.w WMADDL
    stz.b menu_scratch_byte_1
    ldy.w #$0008
.L1:
    rol a
    bcc .L2
    pha
    lda.b menu_scratch_byte_1
    sta.w WMDATA
    pla
.L2:
    inc.b menu_scratch_byte_1
    dey
    bne .L1
    lda.b #$FF
    sta.w WMDATA
    rts

; @routine C3:88CE MenuElementsUpperLeft
; WHAT IT DOES: Draws the listed elements at the upper left: a weapon's own, or those halved.
; HOW: Sets the place and goes on.
; WAITS: no.
; Entry: the list at $7E:AA8D; carry. Exit: carry as the drawing leaves it.
    %at($C388CE, $C39058)
MenuElementsUpperLeft:
    ldx.w #$7BCD
    stx.b menu_scratch_address_2
    lda.b #$7E
    sta.b menu_scratch_bank_2
    jmp.w MenuElementsDraw

; @routine C3:88DA MenuElementsUpperRight
; WHAT IT DOES: Draws the listed elements at the upper right: those absorbed.
; HOW: Sets the place and goes on.
; WAITS: no.
; Entry: the list at $7E:AA8D; carry. Exit: carry as the drawing leaves it.
    %at($C388DA, $C39064)
MenuElementsUpperRight:
    ldx.w #$7BE9
    stx.b menu_scratch_address_2
    lda.b #$7E
    sta.b menu_scratch_bank_2
    jmp.w MenuElementsDraw

; @routine C3:88E6 MenuElementsLowerLeft
; WHAT IT DOES: Draws the listed elements at the lower left: those without effect.
; HOW: Sets the place and goes on.
; WAITS: no.
; Entry: the list at $7E:AA8D; carry. Exit: carry as the drawing leaves it.
    %at($C388E6, $C39070)
MenuElementsLowerLeft:
    ldx.w #$7CCD
    stx.b menu_scratch_address_2
    lda.b #$7E
    sta.b menu_scratch_bank_2
    jmp.w MenuElementsDraw

; @routine C3:88F2 MenuElementsLowerRight
; WHAT IT DOES: Draws the listed elements at the lower right: those one is weak against.
; HOW: Sets the place and goes on. The original jumps to the very next instruction.
; WAITS: no.
; Entry: the list at $7E:AA8D. Exit: nothing.
    %at($C388F2, $C3907C)
MenuElementsLowerRight:
    ldx.w #$7CE9
    stx.b menu_scratch_address_2
    lda.b #$7E
    sta.b menu_scratch_bank_2
    jmp.w MenuElementsDraw

; @routine C3:88FE MenuElementsDraw
; WHAT IT DOES: Draws the listed elements side by side.
; HOW: Each is two by two tiles with consecutive numbers, the first from a table. Six fit in a row; a
; seventh or eighth would be left out.
; WAITS: no.
; Entry: the list at $7E:AA8D, the place at $EB; carry. Exit: carry set after six, clear after fewer,
; as it was if there are none.
    %at($C388FE, $C39088)
MenuElementsDraw:
    tdc
    tax
.L1:
    tdc
    lda.l menu_work_list,x
    bmi .L2
    phx
    rep #$20
    asl a
    tax
    lda.l menu_element_tiles,x
    sta.b menu_scratch_byte_1
    jsr.w MenuElementPicture
    lda.b menu_scratch_address_2
    clc
    adc.w #$0004
    sta.b menu_scratch_address_2
    sep #$20
    plx
    inx
    cpx.w #$0006
    bne .L1
.L2:
    rts

; @routine C3:8937 MenuElementPicture
; WHAT IT DOES: Draws one element's picture of two by two tiles.
; HOW: The tiles are numbered down the left side, then down the right.
; WAITS: no.
; Entry: the first tile at $E0, the place at $EB; A is 16 bits wide. Exit: the last tile at $E0.
    %at($C38937, $C390C1)
MenuElementPicture:
    tdc
    tay
    lda.b menu_scratch_byte_1
    sta.b [menu_scratch_address_2],y
    inc.b menu_scratch_byte_1
    ldy.w #$0040
    lda.b menu_scratch_byte_1
    sta.b [menu_scratch_address_2],y
    inc.b menu_scratch_byte_1
    ldy.w #$0002
    lda.b menu_scratch_byte_1
    sta.b [menu_scratch_address_2],y
    inc.b menu_scratch_byte_1
    ldy.w #$0042
    lda.b menu_scratch_byte_1
    sta.b [menu_scratch_address_2],y
    rts

; @routine C3:8959 MenuItemElementsOther
; WHAT IT DOES: Draws the elements that armour absorbs, those that do nothing to its wearer and those it
; makes him weak against.
; HOW: Bytes 22, 23 and 24 of the record, each in a corner of its own.
; WAITS: no.
; Entry: the item's record in MPYL; carry. Exit: nothing.
    %at($C38959, $C390E3)
MenuItemElementsOther:
    ldx.w MPYL
    tdc
    lda.l item_data+22,x
    jsr.w MenuElementsList
    jsr.w MenuElementsUpperRight
    ldx.w MPYL
    tdc
    lda.l item_data+23,x
    jsr.w MenuElementsList
    jsr.w MenuElementsLowerLeft
    ldx.w MPYL
    tdc
    lda.l item_data+24,x
    jsr.w MenuElementsList
    jmp.w MenuElementsLowerRight

; @routine C3:8983 MenuStepItemUsers
; WHAT IT DOES: Step $64: the names of those who can use the item are on the screen. A or left slides
; the details in, B goes back to the bag.
; HOW: The way back wipes the picture's tile map from $7E:7B49 and has it sent before the list's marks
; come on again.
; WAITS: for a vertical blank when B is pressed.
; Entry: buttons at $08 and $09. Exit: the next step at $26.
    %at($C38983, $C3910D)
MenuStepItemUsers:
    lda.b menu_buttons_new
    bit.b #$80
    bne .L1
    lda.b menu_buttons_new+1
    bit.b #$02
    beq .L2
.L1:
    jsr.w MenuSoundChosen
    lda.b #$FF
    sta.b menu_screen_value_1
    lda.b #$0A
    sta.b menu_wait_frames
    ldy.w #$FFF4
    sty.b menu_slide_speed
    lda.b #$5E
    sta.b menu_step_next
    lda.b #$65
    sta.b menu_step
    rts
.L2:
    lda.b menu_buttons_new+1
    bit.b #$80
    beq .L4
    jsr.w MenuSoundHandAlways
    lda.b #$FF
    sta.b menu_screen_value_1
    ldx.w #$7B49
    stx.w WMADDL
    ldx.w #$0280
.L3:
    stz.w WMDATA
    stz.w WMDATA
    dex
    bne .L3
    lda.b #$04
    tsb.b menu_mode_flags
    jsr.w MenuItemListMarksBack
    jsr.w MenuAskLayer3
    jsr.w MenuWaitVblank
    tdc
    sta.l menu_sideways_list_part
    lda.b #$08
    sta.b menu_step
.L4:
    rts

; @routine C3:89DE MenuItemListMarksBack
; WHAT IT DOES: Puts the arrow beside the bag's list back.
; HOW: Starts its task and takes bit 4 of $45 off again.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C389DE, $C39168)
MenuItemListMarksBack:
    jsr.w MenuListArrowStart
    lda.b #$10
    trb.b menu_mode_flags
    rts

; @routine C3:89E6 MenuStepItemDetails
; WHAT IT DOES: Step $5E: the item's details are on the screen. B or right slides back to the names of
; those who can use it.
; HOW: Ten frames of sliding the other way, and the task of the first window is started again.
; WAITS: no.
; Entry: buttons at $09. Exit: the next step at $26 and $27.
    %at($C389E6, $C39170)
MenuStepItemDetails:
    lda.b menu_buttons_new+1
    bit.b #$80
    bne .L1
    lda.b menu_buttons_new+1
    bit.b #$01
    beq .L2
.L1:
    jsr.w MenuSoundHandAlways
    lda.b #$0A
    sta.b menu_wait_frames
    ldy.w #$000C
    sty.b menu_slide_speed
    lda.b #$05
    trb.b menu_hands_shown
    lda.b #$64
    sta.b menu_step_next
    lda.b #$65
    sta.b menu_step
    jsr.w MenuItemDetailsTaskStart
.L2:
    rts
