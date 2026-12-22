; The relic screen: opening it, its steps, and what follows when relics change the hands' use.

; @routine C3:9E0F MenuEquipSend
; WHAT IT DOES: Asks for two maps of the equipment screen to be sent at the vertical blanks.
; HOW: Sets both blocks of the sending.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C39E0F, $C3A61D)
MenuEquipSend:
    jsr.w MenuSendSecondLayer3
    bra MenuSendFirstLayer1

; @routine C3:9E14 MenuRelicSend
; WHAT IT DOES: Asks for the relic screen's maps, and by turns for the picture of the description.
; HOW: The first block is the first layer's map. The second is the third layer's map when bit 0 of
; the clock at $021E is set, else the letters of the description.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C39E14, $C3A622)
MenuRelicSend:
    jsr.w MenuSendFirstLayer1
    lda.w play_time_frames
    and.b #$01
    beq .L1
    bra MenuSendSecondLayer3
.L1:
    jmp.w MenuLetterStripAsk

; @routine C3:9E23 MenuSendSecondLayer3
; WHAT IT DOES: Makes the map at $7E:7849 the second block sent at each vertical blank.
; HOW: Goes to video address $4000, $0880 bytes of it.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C39E23, $C3A631)
MenuSendSecondLayer3:
    ldy.w #$4000
    sty.b menu_send_second_to
    ldy.w #$7849
    sty.b menu_send_second_from
    lda.b #$7E
    sta.b menu_send_second_from+2
    ldy.w #$0880
    sty.b menu_send_second_size
    rts

; @routine C3:9E37 MenuSendFirstLayer1
; WHAT IT DOES: Makes the map at $7E:3849 the first block sent at each vertical blank.
; HOW: Goes to video address 0, $0800 bytes of it.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C39E37, $C3A645)
MenuSendFirstLayer1:
    ldy.w #$0000
    sty.b menu_send_first_to
    ldy.w #$3849
    sty.b menu_send_first_from
    lda.b #$7E
    sta.b menu_send_first_from+2
    ldy.w #$0800
    sty.b menu_send_first_size
    rts

; @routine C3:9E4B MenuStepRelicOpen
; WHAT IT DOES: Menu step $58: opens the relic screen of the chosen member.
; HOW: The shared beginning and the shared end.
; WAITS: for a vertical blank, at the end.
; Entry: the member's place in the party at $28. Exit: nothing.
    %at($C39E4B, $C3A659)
MenuStepRelicOpen:
    jsr.w MenuRelicReady
    bra MenuRelicFinish

; @routine C3:9E50 MenuRelicReady
; WHAT IT DOES: Begins a relic screen: screen off, scrolling set up, the description line made
; ready, the cursor on the row of choices.
; HOW: Bit 4 of $45 keeps the description from being written for now; $99 is cleared, which later
; tells that relics have changed the use of the hands.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C39E50, $C3A65E)
MenuRelicReady:
    jsr.w MenuScreenOff
    jsr.w MenuWindowMaskStop
    stz.b menu_list_first_row
    stz.b menu_list_map_row
    lda.b #$10
    tsb.b menu_mode_flags
    stz.b menu_screen_value_1
    jsr.w MenuDescriptionReady
    jsr.w MenuGearLineSpacing
    jsr.w MenuRelicOptionsHandLayout
    jsr.w MenuRelicOptionsHandPlace
    jmp.w MenuHandTaskStart

; @routine C3:9E6F MenuRelicFinish
; WHAT IT DOES: Draws the relic screen and lets it fade in, to step $59.
; HOW: Draws, then sets the two steps.
; WAITS: for a vertical blank.
; Entry: nothing. Exit: nothing.
    %at($C39E6F, $C3A67D)
MenuRelicFinish:
    jsr.w MenuRelicScreenDraw
    lda.b #$01
    sta.b menu_step
    lda.b #$59
    sta.b menu_step_next
    jmp.w MenuScreenOn

; @routine C3:9E7D MenuStepRelicSlotsOpen
; WHAT IT DOES: Menu step $79: opens the relic screen straight at the slots, under "EQUIP".
; HOW: Used when L or R changes the member; step $5A follows.
; WAITS: for a vertical blank, at the end.
; Entry: the member's place in the party at $28. Exit: nothing.
    %at($C39E7D, $C3A68B)
MenuStepRelicSlotsOpen:
    jsr.w MenuRelicSlotsReady
    jsr.w MenuTextEquip
    jsr.w MenuRelicSlotsCursor
    lda.b #$5A
    jmp.w MenuRelicFinishOpening

; @routine C3:9E8B MenuStepRelicRemoveOpen
; WHAT IT DOES: Menu step $7A: opens the relic screen straight at the slots, under "REMOVE".
; HOW: As step $79, with step $5C to follow.
; WAITS: for a vertical blank, at the end.
; Entry: the member's place in the party at $28. Exit: nothing.
    %at($C39E8B, $C3A699)
MenuStepRelicRemoveOpen:
    jsr.w MenuRelicSlotsReady
    jsr.w MenuTextRemove
    jsr.w MenuRelicSlotsCursor
    lda.b #$5C
    jmp.w MenuRelicFinishOpening

; @routine C3:9E99 MenuRelicSlotsReady
; WHAT IT DOES: Draws the relic screen for choosing a slot: the row of choices is out of sight.
; HOW: The plain beginning and drawing, the two maps to send, then the change that hides the choices.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C39E99, $C3A6A7)
MenuRelicSlotsReady:
    jsr.w MenuRelicReady
    jsr.w MenuRelicScreenDraw
    jsr.w MenuSendFirstLayer1
    jsr.w MenuSendSecondLayer3
    jmp.w MenuGearScreenOther

; @routine C3:9EA8 MenuRelicSlotsCursor
; WHAT IT DOES: Puts the cursor on the relic slots and asks for a fade in.
; HOW: Takes in the slots' cursor data and places the cursor by them.
; WAITS: no.
; Entry: nothing. Exit: carry as the cursor routine leaves it.
    %at($C39EA8, $C3A6B6)
MenuRelicSlotsCursor:
    jsr.w MenuRelicSlotsHandLayout
    jsr.w MenuRelicSlotsHandPlace
    lda.b #$01
    sta.b menu_step
    rts

; @routine C3:9EB3 MenuRelicFinishOpening
; WHAT IT DOES: Names the step that follows the fade in and lets the picture come on.
; HOW: Sets $27.
; WAITS: for a vertical blank.
; Entry: the step. Exit: nothing.
    %at($C39EB3, $C3A6C1)
MenuRelicFinishOpening:
    sta.b menu_step_next
    jmp.w MenuScreenOn

; @routine C3:9EB8 MenuStepRelicChoices
; WHAT IT DOES: Menu step $59: the row of choices of the relic screen, equip or remove.
; HOW: A does what was chosen. B leaves the screen, by way of the check whether the equipment has
; to be changed as well; the original then goes on into the part for L and R. Those open step
; $58 for another member, after the same check.
; WAITS: for the part of a line outside the picture, if equipment is changed.
; Entry: nothing. Exit: nothing.
    %at($C39EB8, $C3A6C6)
MenuStepRelicChoices:
    jsr.w MenuSendSecondLayer3
    jsr.w MenuGearScreenTop
    jsr.w MenuRelicOptionsWrite
    jsr.w MenuRelicOptionsHandMove
    lda.b menu_buttons_new
    bit.b #$80
    beq .L1
    jsr.w MenuSoundChosen
    jmp.w MenuRelicChoice
.L1:
    lda.b menu_buttons_new+1
    bit.b #$80
    beq .L2
    jsr.w MenuSoundHandAlways
    jsr.w MenuRelicLeave
.L2:
    jsr.w MenuRelicNoteStep
    lda.b #$58
    sta.b menu_scratch_byte_1
if !JP == 0
    jmp.w MenuMemberSwitchSteady
else
    jmp.w MenuMemberSwitch
endif

; @routine C3:9EE6 MenuRelicNoteStep
; WHAT IT DOES: Notes the step the relic screen is at, for the place of the notice about equipment.
; HOW: Copies $26 to $D1.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C39EE6, $C3A6F4)
MenuRelicNoteStep:
    lda.b menu_step
    sta.b relic_step_before
    rts

; @routine C3:9EEB MenuRelicLeave
; WHAT IT DOES: Leaves a member's relics: back to the main menu, or, if a relic that changes the use
; of the hands was put on or taken off, to the notice that the equipment is changed.
; HOW: Character $0D is never asked. The notice stays for up to 240 frames, step $6C, and step
; $6D or $6E follows, which equips the best or takes all off.
; WAITS: no.
; Entry: the relics worn on opening at $B0. Exit: $99 is not 0 if the notice
; comes.
    %at($C39EEB, $C3A6F9)
MenuRelicLeave:
    jsr.w MenuGearSumsUp
    jsr.w MenuTakeUpChosenMember
    lda.w zero_word,y
    cmp.b #$0D
    beq .L1
    jsr.w MenuRelicChangeCheck
    lda.b menu_screen_value_1
    bne .L2
.L1:
    lda.b #$04
    sta.b menu_step_next
    stz.b menu_step
    rts
.L2:
    lda.b #$06
    trb.b menu_hands_shown
    jsr.w MenuSendFirstLayer1
    jsr.w MenuSendSecondLayer3
    jsr.w MenuRelicNotice
    lda.b #$F0
    sta.b menu_swap_wait
    lda.b #$6C
    sta.b menu_step
    rts

; @routine C3:9F1C MenuRelicNotice
; WHAT IT DOES: Writes the notice "Equipment changed" with "Optimum" or "Empty", and sets the step
; that does it.
; HOW: The player's setting, bit 4 of $1D4E: set, everything is taken off (step $6E); clear, the
; best is put on ($6D). The second text's place depends on the step noted at $D1: two lines
; higher from the row of choices.
; WAITS: no.
; Entry: the text's look at $29. Exit: nothing.
    %at($C39F1C, $C3A72A)
MenuRelicNotice:
    jsr.w MenuTextHeadingBlank
    ldy.w #ver($A40F,$AC33)
if !JP == 0
    jsr.w MenuTextHere
else
    jsr.w MenuFrameTilesOrText
endif
    lda.w config_display
    and.b #$10
    beq .L2
    lda.b #$6E
    sta.b menu_step_next
    lda.b relic_step_before
    cmp.b #$59
    beq .L1
    ldy.w #ver($A3FD,$AC1B)
if !JP == 0
    jsr.w MenuTextHere
else
    jsr.w MenuFrameTilesOrText
endif
    rts
.L1:
    ldy.w #ver($A3EB,$AC03)
if !JP == 0
    jsr.w MenuTextHere
else
    jsr.w MenuFrameTilesOrText
endif
    rts
.L2:
    lda.b #$6D
    sta.b menu_step_next
    lda.b relic_step_before
    cmp.b #$59
    beq .L3
    ldy.w #ver($A405,$AC26)
if !JP == 0
    jsr.w MenuTextHere
else
    jsr.w MenuFrameTilesOrText
endif
    rts
.L3:
    ldy.w #ver($A3F3,$AC0E)
if !JP == 0
    jsr.w MenuTextHere
else
    jsr.w MenuFrameTilesOrText
endif
    rts

; @routine C3:9F5C MenuRelicChangeCheck
; WHAT IT DOES: Finds out whether the change of relics means that the equipment must be changed.
; HOW: If both relics are the ones worn when the screen was opened, no. Else yes if one of the old
; or of the new ones is the Gauntlet, the Genji Glove or the Merit Award, even if that one stayed
; on. The same two relics changed about count as a change.
; WAITS: no.
; Entry: the relics worn on opening at $B0. Exit: $99 is 1 for yes, 0 for no.
    %at($C39F5C, $C3A76A)
MenuRelicChangeCheck:
    jsr.w MenuTakeUpChosenMember
    lda.w menu_blank_count,y
    cmp.b menu_relic_first_before
    bne .L1
    lda.w menu_frame_ready,y
    cmp.b menu_relic_second_before
    bne .L1
    bra .L2
.L1:
    lda.b menu_relic_first_before
    cmp.b #$D1
    beq .L3
    cmp.b #$D0
    beq .L3
    cmp.b #$DA
    beq .L3
    lda.b menu_relic_second_before
    cmp.b #$D1
    beq .L3
    cmp.b #$D0
    beq .L3
    cmp.b #$DA
    beq .L3
    lda.w menu_blank_count,y
    cmp.b #$D1
    beq .L3
    cmp.b #$D0
    beq .L3
    cmp.b #$DA
    beq .L3
    lda.w menu_frame_ready,y
    cmp.b #$D1
    beq .L3
    cmp.b #$D0
    beq .L3
    cmp.b #$DA
    beq .L3
.L2:
    stz.b menu_screen_value_1
    rts
.L3:
    lda.b #$01
    sta.b menu_screen_value_1
    rts

; @routine C3:9FB1 MenuStepRelicNotice
; WHAT IT DOES: Menu step $6C: shows the notice about the equipment until its time is up or a button
; is pressed.
; HOW: $22 counts frames. L, R or B end it early. Step 0, the fade out, comes next.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C39FB1, $C3A7BF)
MenuStepRelicNotice:
    lda.b menu_swap_wait
    bne .L1
    stz.b menu_step
    rts
.L1:
    dec.b menu_swap_wait
    lda.b menu_buttons_new
    bit.b #$10
    bne .L2
    lda.b menu_buttons_new
    bit.b #$20
    bne .L2
    lda.b menu_buttons_new+1
    bit.b #$80
    beq .L3
.L2:
    stz.b menu_step
.L3:
    rts

; @routine C3:9FCF MenuRelicChoice
; WHAT IT DOES: Does what was chosen in the row of the relic screen: equip or remove.
; HOW: Jump table by the number of the choice at $4B.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C39FCF, $C3A7DD)
MenuRelicChoice:
    tdc
    lda.b menu_hand_number
    asl a
    tax
    jmp.w (MenuRelicChoiceTable,x)

; @routine C3:9FDB MenuRelicChoiceEquip
; WHAT IT DOES: First choice: the hand goes to the slots, to put a relic on.
; HOW: Slides the row of choices away, writes the heading and goes to step $5A.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C39FDB, $C3A7E9)
MenuRelicChoiceEquip:
    jsr.w MenuGearScreenOther
    jsr.w MenuTextEquip
    jsr.w MenuRelicSlotsHandLayout
    jsr.w MenuRelicSlotsHandPlace
    lda.b #$5A
    sta.b menu_step
    rts

; @routine C3:9FEC MenuRelicChoiceRemove
; WHAT IT DOES: Second choice: the hand goes to the slots, to take a relic off.
; HOW: As the first, with the other heading and step $5C.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C39FEC, $C3A7FA)
MenuRelicChoiceRemove:
    jsr.w MenuGearScreenOther
    jsr.w MenuTextRemove
    jsr.w MenuRelicSlotsHandLayout
    jsr.w MenuRelicSlotsHandPlace
    lda.b #$5C
    sta.b menu_step
    rts

; @routine C3:9FFD MenuStepRelicSlot
; WHAT IT DOES: Menu step $5A: the player chooses the slot to put a relic in.
; HOW: A: remembers the slot at $5F, lists the relics in the bag, strongest byte first, and goes to
; step $5B; $27 says to come back here if there are none. B: back to the row of choices. L and R
; open step $79 for another member.
; WAITS: for two vertical blanks when A is pressed.
; Entry: nothing. Exit: nothing.
    %at($C39FFD, $C3A80B)
MenuStepRelicSlot:
    jsr.w MenuRelicSend
    jsr.w MenuRelicSlotsHandMove
    lda.b menu_buttons_new
    bit.b #$80
    beq .L1
    jsr.w MenuSoundChosen
    lda.b menu_hand_row
    sta.b menu_row_kept
    lda.b #$5B
    sta.b menu_step
    jsr.w MenuListRelics
    jsr.w MenuListSort
    jsr.w MenuWearListOpen
    lda.b #$5A
    sta.b menu_step_next
    jsr.w MenuClearLayer1
    jsr.w MenuWaitVblank
    jsr.w MenuWearListDraw
    jsr.w MenuGearFiguresCompare
    jsr.w MenuSendSecondLayer3
    jmp.w MenuWaitVblank
.L1:
    lda.b menu_buttons_new+1
    bit.b #$80
    beq .L2
    jsr.w MenuSoundHandAlways
    jsr.w MenuRelicOptionsHandLayout
    jsr.w MenuRelicOptionsHandPlace
    lda.b #$59
    sta.b menu_step
    rts
.L2:
    jsr.w MenuRelicNoteStep
    lda.b #$79
    sta.b menu_scratch_byte_1
if !JP == 0
    jmp.w MenuMemberSwitchSteady
else
    jmp.w MenuMemberSwitch
endif

; @routine C3:A097 MenuStepRelicItem
; WHAT IT DOES: Menu step $5B: the player chooses the relic to put on, while its description and the
; figures it would give are shown.
; HOW: Bit 4 of $45 is cleared so that the description is written. A: the relic worn before goes to
; the bag, the new one comes out of it, and all is drawn anew. After that, or with B, the list,
; the figures and the description are taken away and the hand goes back to the slot, step $5A.
; WAITS: for the part of a line outside the picture, where the multiplier may be used.
; Entry: nothing. Exit: nothing.
    %at($C3A097, $C3A8A5)
MenuStepRelicItem:
    lda.b #$10
    trb.b menu_mode_flags
    jsr.w MenuRelicSend
    jsr.w MenuWearListCursor
    jsr.w MenuGearFiguresCompare
    jsr.w MenuRelicDescribe
    lda.b menu_buttons_new
    bit.b #$80
    beq .L2
    jsr.w MenuSoundChosen
    jsr.w MenuTakeUpChosenMember
    rep #$21
    tya
    sep #$20
    adc.b menu_row_kept
    tay
    lda.w menu_blank_count,y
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
    sta.w menu_blank_count,y
    jsr.w MenuBagTake
    jsr.w MenuRelicWornDraw
    bra .L3
.L2:
    lda.b menu_buttons_new+1
    bit.b #$80
    beq .L4
    jsr.w MenuSoundHandAlways
.L3:
    lda.b #$10
    tsb.b menu_mode_flags
    jsr.w MenuNewFiguresWipe
    rep #$20
    lda.w #$0100
    sta.l menu_line_scroll_table+7
    sep #$20
    lda.b #$C1
    trb.b menu_hands_shown
    jsr.w MenuRelicSlotsHandLayout
    lda.b menu_row_kept
    sta.b menu_hand_row
    jsr.w MenuRelicSlotsHandPlace
    lda.b #$5A
    sta.b menu_step
.L4:
    rts

; @routine C3:A10A MenuStepRelicRemoveSlot
; WHAT IT DOES: Menu step $5C: the player chooses the relic to take off.
; HOW: A: what is in the slot goes back to the bag and the slots and figures are drawn anew; the
; step stays. B: back to the row of choices. L and R open step $7A for another member. An empty
; slot goes through the bag as item $FF would: see MenuBagAdd.
; WAITS: for the part of a line outside the picture when A is pressed.
; Entry: nothing. Exit: nothing.
    %at($C3A10A, $C3A918)
MenuStepRelicRemoveSlot:
    jsr.w MenuSendSecondLayer3
    jsr.w MenuRelicSlotsHandMove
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
    lda.w menu_blank_count,y
    jsr.w MenuBagAdd
    lda.b #$FF
    sta.w menu_blank_count,y
    jsr.w MenuRelicWornDraw
.L1:
    lda.b menu_buttons_new+1
    bit.b #$80
    beq .L2
    jsr.w MenuSoundHandAlways
    jsr.w MenuRelicOptionsHandLayout
    jsr.w MenuRelicOptionsHandPlace
    lda.b #$59
    sta.b menu_step
    rts
.L2:
    jsr.w MenuRelicNoteStep
    lda.b #$7A
    sta.b menu_scratch_byte_1
if !JP == 0
    jmp.w MenuMemberSwitchSteady
else
    jmp.w MenuMemberSwitch
endif

; @routine C3:A1C3 MenuRelicDescribeWorn
; WHAT IT DOES: Makes ready the description of the relic in the slot under the hand. Nothing calls it.
; HOW: Hand on 0: the first relic, else the second.
; WAITS: no.
; Entry: the member's place in the party at $28. Exit: the text at $9EC9.
    %at($C3A1C3, $C3A9D1)
MenuRelicDescribeWorn:
    jsr.w MenuItemDescriptionTables
    jsr.w MenuTakeUpChosenMember
    lda.b menu_hand_number
    bne .L1
    lda.w menu_blank_count,y
    bra .L2
.L1:
    lda.w menu_frame_ready,y
.L2:
    jmp.w MenuExplain

; @routine C3:A1D8 MenuRelicDescribe
; WHAT IT DOES: Makes ready the description of the relic under the hand in the list.
; HOW: Looks the relic up in the bag and hands its number to the common part.
; WAITS: no.
; Entry: nothing. Exit: the text at $9EC9.
    %at($C3A1D8, $C3A9E6)
MenuRelicDescribe:
    jsr.w MenuItemDescriptionTables
    tdc
    lda.b menu_hand_number
    tax
    lda.l menu_counted_list,x
    tax
    lda.w bag_items,x
    jmp.w MenuExplain

; The jump table of MenuRelicChoice.
    %at($C39FD7, $C3A7E5)
MenuRelicChoiceTable:
    dw lo16(MenuRelicChoiceEquip)
    dw lo16(MenuRelicChoiceRemove)
