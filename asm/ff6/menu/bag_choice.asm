; The bag's screen: Use, Arrange and Rare, sorting the bag, and changing two items round.

; @routine C3:25F4 MenuStepBagOptions
; WHAT IT DOES: Step $17: the player picks Use, Arrange or Rare at the top of the bag's screen.
; B goes back to the main menu.
; HOW: Moves the hand; the choice runs through a table. B and A are both looked at, so with both
; at once the choice's step runs after the way back is set.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C325F4, $C32667)
MenuStepBagOptions:
    lda.b #$C0
    trb.b menu_hands_shown
    lda.b #$10
    tsb.b menu_mode_flags
    jsr.w MenuAskLayer1
    jsr.w MenuItemChoiceMove
    lda.b menu_buttons_new+1
    bit.b #$80
    beq .L1
    jsr.w MenuSoundHandAlways
    lda.b #$04
    sta.b menu_step_next
    stz.b menu_step
.L1:
    lda.b menu_buttons_new
    bit.b #$80
    beq .L2
    jsr.w MenuSoundChosen
    jsr.w MenuBagOptionChoose
.L2:
    rts

; @routine C3:261E MenuBagOptionChoose
; WHAT IT DOES: Does what the choice under the hand at the top of the bag's screen asks for.
; HOW: Jump table of three.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3261E, $C32691)
MenuBagOptionChoose:
    tdc
    lda.b menu_hand_number
    asl a
    tax
    jmp.w (MenuBagOptionTable,x)

; @routine C3:262C MenuBagUse
; WHAT IT DOES: Use: the hand goes down into the bag's list.
; HOW: With the cursor setting on memory the hand and the list's first row come back as they
; were; otherwise the list stays where it is and the hand starts on its first row. Draws the
; list and the item's description, starts the arrow beside the list, whose step for each row is
; the word at $354A, and starts the task at C3:A80E.
; WAITS: one vertical blank, when the new screen is sent.
; Entry: nothing. Exit: nothing.
    %at($C3262C, $C3269F)
MenuBagUse:
    jsr.w MenuItemListLayout
    lda.w config_display
    and.b #$40
    beq .L1
    jsr.w MenuHandRecallShared
    bra .L2
.L1:
    lda.w item_top_kept
    sta.b menu_list_first_row
    ldy.b menu_hand_column
    sty.b menu_hand_list_column
    lda.b menu_list_first_row
    clc
    adc.b menu_hand_list_row
    sta.b menu_hand_list_row
.L2:
    jsr.w MenuItemListPlace
    jsr.w MenuItemRowsAnew
    jsr.w MenuItemDescribe
    jsr.w MenuAskLayer3
    jsr.w MenuWaitVblank
    jsr.w MenuListArrowStart
    rep #$20
    lda.w #ver($0070,$00EA)
    sta.l menu_task_bar_step,x
    lda.w #$0058
    sta.l menu_task_bar_begin,x
    sep #$20
    lda.b #$08
    sta.b menu_step
    lda.b #$00
    ldy.w #lo16(MenuDescriptionTask)
    jsr.w MenuTaskStart
    rts

; @routine C3:267C MenuBagArrange
; WHAT IT DOES: Arrange: sorts the bag by kind of item and shows it anew.
; HOW: Copies the bag aside, puts the items back kind by kind, draws the list, and puts the
; hand at the top again.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3267C, $C326EF)
MenuBagArrange:
    jsr.w MenuClearLayer1
    jsr.w MenuBagSetAside
    jsr.w MenuBagSort
    jsr.w MenuItemRows
    jsr.w MenuItemChoiceLayout
    jmp.w MenuItemChoicesBegin

; @routine C3:268E MenuBagRare
; WHAT IT DOES: Rare: shows the list of rare items and moves the hand into it.
; HOW: With the cursor setting on memory the hand goes where it last stood ($0232). No arrow
; beside this list.
; WAITS: one vertical blank, when the new screen is sent.
; Entry: nothing. Exit: nothing.
    %at($C3268E, $C32701)
MenuBagRare:
    jsr.w MenuRareItemsLayout
    lda.w config_display
    and.b #$40
    beq .L1
    ldy.w menu_rare_hand_place
    sty.b menu_hand_column
.L1:
    jsr.w MenuRareItemsPlace
    jsr.w MenuRareListShow
    jsr.w MenuDescriptionReady
    jsr.w MenuRareItemDescribe
    jsr.w MenuAskLayer3
    jsr.w MenuWaitVblank
    lda.b #$C0
    trb.b menu_hands_shown
    lda.b #$18
    sta.b menu_step
    rts

; @routine C3:26B8 MenuBagSetAside
; WHAT IT DOES: Copies the bag to work space and empties it.
; HOW: 256 item numbers from $1869 to $AA8D, 256 counts from $1969 to $AB8D; the bag is left
; with $FF for every item and 0 for every count.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C326B8, $C3272B)
MenuBagSetAside:
    tdc
    tax
.L1:
    lda.w bag_items,x
    sta.l menu_work_list,x
    lda.b #$FF
    sta.w bag_items,x
    inx
    cpx.w #$0100
    bne .L1
    tdc
    tax
.L2:
    lda.w bag_counts,x
    sta.l arrange_counts,x
    tdc
    sta.w bag_counts,x
    inx
    cpx.w #$0100
    bne .L2
    rts

; @routine C3:26E0 MenuBagSort
; WHAT IT DOES: Fills the bag again from the copy, one kind of item after the other.
; HOW: The table at C3:26F5 lists the kinds by the picture that stands before their names, plain
; items first.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C326E0, $C32753)
MenuBagSort:
    tdc
    tay
    tax
.L1:
    lda.l arrange_kinds,x
    phx
    sta.b menu_scratch_byte_1
    jsr.w MenuBagTakeKind
    plx
    inx
    cpx.w #$0011
    bne .L1
    rts

; @routine C3:2706 MenuBagTakeKind
; WHAT IT DOES: Puts all items of one kind back into the bag.
; HOW: Goes through the copy in its old order. An item's kind is the first letter of its name,
; found with the hardware's multiplication: 13 letters to a name, 9 in the Japanese version.
; WAITS: no.
; Entry: the kind at $E0; Y is the next free place in the bag. Exit: Y, moved on.
    %at($C32706, $C32779)
MenuBagTakeKind:
    tdc
    tax
.L1:
    phx
    lda.l menu_work_list,x
    cmp.b #$FF
    beq .L2
    sta.w WRMPYA
if !JP == 0
    lda.b #$0D
else
    lda.b #$09
endif
    sta.w WRMPYB
    nop
    nop
    nop
    ldx.w RDMPYL
    lda.l item_names,x
    cmp.b menu_scratch_byte_1
    bne .L2
    plx
    lda.l menu_work_list,x
    sta.w bag_items,y
    lda.l arrange_counts,x
    sta.w bag_counts,y
    iny
    bra .L3
.L2:
    plx
.L3:
    inx
    cpx.w #$0100
    bne .L1
    rts

; @routine C3:2741 MenuStepRareList
; WHAT IT DOES: Step $18: the player looks through the rare items; B goes back up to Use,
; Arrange and Rare.
; HOW: Moves the hand and draws the description. Going back notes the hand's place at $0232 and
; brings the one of the choices back from $0234 when the cursor setting is on memory.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C32741, $C327B4)
MenuStepRareList:
    lda.b #$10
    trb.b menu_mode_flags
    jsr.w MenuAskLayer1
    jsr.w MenuRareItemsMove
    jsr.w MenuRareItemDescribe
    lda.b menu_buttons_new+1
    bit.b #$80
    beq .L2
    jsr.w MenuSoundHandAlways
    lda.b #$17
    sta.b menu_step
    ldy.b menu_hand_column
    sty.w menu_rare_hand_place
    jsr.w MenuItemChoiceLayout
    lda.w config_display
    and.b #$40
    beq .L1
    ldy.w menu_bag_option_place
    sty.b menu_hand_column
.L1:
    jsr.w MenuItemChoicePlace
    jsr.w MenuItemKindsBlank
    jmp.w MenuAskLayer3
.L2:
    rts

; @routine C3:2779 MenuStepBagSecond
; WHAT IT DOES: Step $19: an item was picked in the bag; the player picks a second place. The
; same one again uses the item; another one changes the two round; B takes the choice back.
; HOW: Item number and count change round, by way of $E0 and $E1, and the list is drawn again.
; WAITS: no.
; Entry: A's high byte as the caller has it; the first place at $28. Exit: nothing.
    %at($C32779, $C327EC)
MenuStepBagSecond:
    jsr.w MenuAskLayer1
    jsr.w MenuItemListMove
    jsr.w MenuItemDescribe
    lda.b menu_buttons_new+1
    bit.b #$80
    beq .L1
    jsr.w MenuSoundHandAlways
    lda.b #$01
    trb.b menu_hands_shown
    lda.b #$08
    sta.b menu_step
    rts
.L1:
    lda.b menu_buttons_new
    bit.b #$80
    beq .L3
    jsr.w MenuSoundChosen
    lda.b menu_chosen_number
    cmp.b menu_hand_number
    bne .L2
    lda.b #$01
    trb.b menu_hands_shown
    jmp.w MenuItemChosen
.L2:
    lda.b #$10
    tsb.b menu_mode_flags
    lda.b #$01
    trb.b menu_hands_shown
    lda.b #$08
    sta.b menu_step
    tdc
    lda.b menu_chosen_number
    tay
    lda.w bag_items,y
    sta.b menu_scratch_byte_1
    lda.w bag_counts,y
    sta.b menu_scratch_byte_2
    tdc
    lda.b menu_hand_number
    tax
    lda.w bag_items,x
    sta.w bag_items,y
    lda.b menu_scratch_byte_1
    sta.w bag_items,x
    lda.w bag_counts,x
    sta.w bag_counts,y
    lda.b menu_scratch_byte_2
    sta.w bag_counts,x
    jmp.w MenuItemRows
.L3:
    rts

; The jump table of MenuBagOptionChoose.
    %at($C32626, $C32699)
MenuBagOptionTable:
    dw lo16(MenuBagUse)
    dw lo16(MenuBagArrange)
    dw lo16(MenuBagRare)
