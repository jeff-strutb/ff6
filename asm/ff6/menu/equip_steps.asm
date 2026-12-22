; The equipment screen's steps: the row of choices, taking a slot, taking an item, taking off.

; @routine C3:964F MenuTextEquip
; WHAT IT DOES: Writes the heading "EQUIP" in the bar at the top of the equipment and relic screens.
; HOW: A text of this bank, with the look at $29.
; WAITS: no.
; Entry: the text's look at $29. Exit: nothing.
    %at($C3964F, $C39E3E)
MenuTextEquip:
    ldy.w #ver($A309,$AB0E)
if !JP == 0
    jsr.w MenuTextHere
else
    jsr.w MenuFrameTilesOrText
endif
    rts

; @routine C3:9656 MenuTextRemove
; WHAT IT DOES: Writes the heading "REMOVE" in the same bar.
; HOW: A text of this bank, with the look at $29.
; WAITS: no.
; Entry: the text's look at $29. Exit: nothing.
    %at($C39656, $C39E45)
MenuTextRemove:
    ldy.w #ver($A311,$AB14)
if !JP == 0
    jsr.w MenuTextHere
else
    jsr.w MenuFrameTilesOrText
endif
    rts

; @routine C3:965D MenuTextHeadingBlank
; WHAT IT DOES: Wipes the bar the headings stand in.
; HOW: A text of this bank made of blanks.
; WAITS: no.
; Entry: the text's look at $29. Exit: nothing.
    %at($C3965D, $C39E4C)
MenuTextHeadingBlank:
    ldy.w #ver($A2EA,$AAF1)
if !JP == 0
    jsr.w MenuTextHere
else
    jsr.w MenuFrameTilesOrText
endif
    rts

; @routine C3:9664 MenuEquipChoice
; WHAT IT DOES: Does what was chosen in the row of the equipment screen: equip, optimum, remove, empty.
; HOW: Jump table by the number of the choice at $4B.
; WAITS: as the choice does.
; Entry: nothing. Exit: nothing.
    %at($C39664, $C39E53)
MenuEquipChoice:
    tdc
    lda.b menu_hand_number
    asl a
    tax
    jmp.w (MenuEquipChoiceTable,x)

; @routine C3:9674 MenuEquipChoiceEquip
; WHAT IT DOES: First choice: the hand goes to the slots, to put something on.
; HOW: Slides the row of choices away, writes the heading and goes to step $55.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C39674, $C39E63)
MenuEquipChoiceEquip:
    jsr.w MenuGearScreenOther
    jsr.w MenuTextEquip
    jsr.w MenuEquipSlotsHandLayout
    jsr.w MenuEquipSlotsHandPlace
    lda.b #$55
    sta.b menu_step
    rts

; @routine C3:9685 MenuEquipChoiceOptimum
; WHAT IT DOES: Second choice: puts the best equipment on.
; HOW: Chooses it, draws the slots and figures anew, and puts the hand back on the first choice's
; column by clearing $4D.
; WAITS: for the part of a line outside the picture, where the multiplier may be used.
; Entry: nothing. Exit: nothing.
    %at($C39685, $C39E74)
MenuEquipChoiceOptimum:
    jsr.w MenuEquipBest
    jsr.w MenuEquipWornDraw
    stz.b menu_hand_column
    rts

; @routine C3:968E MenuEquipChoiceRemove
; WHAT IT DOES: Third choice: the hand goes to the slots, to take something off.
; HOW: As the first choice, with the other heading and step $56.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3968E, $C39E7D)
MenuEquipChoiceRemove:
    jsr.w MenuGearScreenOther
    jsr.w MenuTextRemove
    jsr.w MenuEquipSlotsHandLayout
    jsr.w MenuEquipSlotsHandPlace
    lda.b #$56
    sta.b menu_step
    rts

; @routine C3:969F MenuEquipChoiceEmpty
; WHAT IT DOES: Fourth choice: takes everything off.
; HOW: Empties the four slots into the bag, draws anew, and clears the hand's column at $4D.
; WAITS: for the part of a line outside the picture, where the multiplier may be used.
; Entry: nothing. Exit: nothing.
    %at($C3969F, $C39E8E)
MenuEquipChoiceEmpty:
    jsr.w MenuEquipTakeAllOff
    jsr.w MenuEquipWornDraw
    stz.b menu_hand_column
    rts

; @routine C3:9884 MenuStepEquipSlot
; WHAT IT DOES: Menu step $55: the player chooses the slot to put something in.
; HOW: A: remembers the slot at $5F, lists what the bag has for it, best first, and goes to step
; $57; $27 says to come back here if the list is empty. B: back to the row of choices. L and R
; open the same screen (step $7E) for another member.
; WAITS: for a vertical blank when A is pressed.
; Entry: nothing. Exit: nothing.
    %at($C39884, $C3A073)
MenuStepEquipSlot:
    jsr.w MenuEquipSlotsHandMove
    jsr.w MenuEquipHandNames
    lda.b menu_buttons_new
    bit.b #$80
    beq .L1
    jsr.w MenuSoundChosen
    lda.b menu_hand_row
    sta.b menu_row_kept
    lda.b #$57
    sta.b menu_step
    jsr.w MenuListForSlot
    jsr.w MenuListSort
    jsr.w MenuWearListOpen
    lda.b #$55
    sta.b menu_step_next
    jsr.w MenuGearFiguresCompare
    jsr.w MenuClearLayer1
    jsr.w MenuWaitVblank
    jmp.w MenuWearListDraw
.L1:
    lda.b menu_buttons_new+1
    bit.b #$80
    beq .L2
    jsr.w MenuSoundHandAlways
    jsr.w MenuEquipOptionsHandLayout
    jsr.w MenuEquipOptionsHandPlace
    lda.b #$36
    sta.b menu_step
    rts
.L2:
    lda.b #$7E
    sta.b menu_scratch_byte_1
if !JP == 0
    jmp.w MenuMemberSwitchSteady
else
    jmp.w MenuMemberSwitch
endif

; @routine C3:98CF MenuStepRemoveSlot
; WHAT IT DOES: Menu step $56: the player chooses the slot to empty.
; HOW: A: what is in the slot goes back to the bag and the slots and figures are drawn anew; the
; step stays. B: back to the row of choices. L and R open step $7F for another member. The
; slot's address is the member's record plus the slot's number, added to its low byte alone.
; Taking off an empty slot goes through the bag as item $FF would: see MenuBagAdd.
; WAITS: for the part of a line outside the picture when A is pressed.
; Entry: nothing. Exit: nothing.
    %at($C398CF, $C3A0BE)
MenuStepRemoveSlot:
    jsr.w MenuEquipSlotsHandMove
    lda.b menu_buttons_new
    bit.b #$80
    beq .L1
    jsr.w MenuSoundChosen
    jsr.w MenuTakeUpChosenMember
    rep #$21
    tya
    sep #$20
    adc.b menu_hand_number
    tay
    lda.w menu_send_second_from+2,y
    jsr.w MenuBagAdd
    lda.b #$FF
    sta.w menu_send_second_from+2,y
    jsr.w MenuEquipWornDraw
.L1:
    lda.b menu_buttons_new+1
    bit.b #$80
    beq .L2
    jsr.w MenuSoundHandAlways
    jsr.w MenuEquipOptionsHandLayout
    jsr.w MenuEquipOptionsHandPlace
    lda.b #$36
    sta.b menu_step
    rts
.L2:
    lda.b #$7F
    sta.b menu_scratch_byte_1
if !JP == 0
    jmp.w MenuMemberSwitchSteady
else
    jmp.w MenuMemberSwitch
endif

; @routine C3:990F MenuStepEquipItem
; WHAT IT DOES: Menu step $57: the player chooses the item to put on, while the figures it would
; give are shown.
; HOW: A: if the item does not go with what the other hand holds, the wrong sound and the mosaic.
; Else what was worn goes to the bag, the new item comes out of it, and all is drawn anew.
; After that, or with B, the list and the new figures are taken away and the hand goes back to
; the slot it came from, step $55.
; WAITS: for the part of a line outside the picture, where the multiplier may be used.
; Entry: nothing. Exit: nothing.
    %at($C3990F, $C3A0FE)
MenuStepEquipItem:
    jsr.w MenuWearListCursor
    jsr.w MenuGearFiguresCompare
    lda.b menu_buttons_new
    bit.b #$80
    beq .L2
    jsr.w MenuEquipMayTakeChosen
    bcc .L5
    jsr.w MenuSoundChosen
    lda.w menu_send_second_from+2,y
    cmp.b #$FF
    beq .L1
    jsr.w MenuBagAdd
.L1:
    tdc
    lda.b menu_hand_number
    tax
    lda.l menu_counted_list,x
    tax
    lda.w bag_items,x
    sta.w menu_send_second_from+2,y
    jsr.w MenuBagTake
    jsr.w MenuEquipWornDraw
    bra .L3
.L2:
    lda.b menu_buttons_new+1
    bit.b #$80
    beq .L4
    jsr.w MenuSoundHandAlways
.L3:
    jsr.w MenuNewFiguresWipe
    rep #$20
    lda.w #$0100
    sta.l menu_line_scroll_table+7
    sep #$20
    lda.b #$C1
    trb.b menu_hands_shown
    jsr.w MenuEquipSlotsHandLayout
    lda.b menu_row_kept
    sta.b menu_hand_row
    jsr.w MenuEquipSlotsHandPlace
    lda.b #$55
    sta.b menu_step
.L4:
    rts
.L5:
    jsr.w MenuSoundWrong
    jsr.w MenuFlickerStart
    rts

; The jump table of MenuEquipChoice.
    %at($C3966C, $C39E5B)
MenuEquipChoiceTable:
    dw lo16(MenuEquipChoiceEquip)
    dw lo16(MenuEquipChoiceOptimum)
    dw lo16(MenuEquipChoiceRemove)
    dw lo16(MenuEquipChoiceEmpty)
