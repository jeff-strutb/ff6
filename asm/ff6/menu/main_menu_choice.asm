; The main menu: what each choice in its list does, and the way over to the party's order.

; @routine C3:2966 MenuStepGearOfAllLeave
; WHAT IT DOES: Step $39: the screen that shows what the whole party wears; B goes back to the
; main menu.
; HOW: The fade out is the next step, the opening of the main menu the one after.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C32966, $C329D0)
MenuStepGearOfAllLeave:
    lda.b menu_buttons_new+1
    bit.b #$80
    beq .L1
    jsr.w MenuSoundHandAlways
    lda.b #$04
    sta.b menu_step_next
    stz.b menu_step
    rts
.L1:
    rts

; @routine C3:2E62 MenuMainChoose
; WHAT IT DOES: A was pressed in the main menu: does what the choice under the hand asks for.
; HOW: The choice is kept at $25; jump table of seven.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C32E62, $C32EFD)
MenuMainChoose:
    tdc
    lda.b menu_hand_number
    sta.b menu_main_choice
    asl a
    tax
    jmp.w (MenuMainChoiceTable,x)

; @routine C3:2E7A MenuMainSettings
; WHAT IT DOES: Main menu choice 5, Config: goes to the settings screen.
; HOW: Fade out, then step $0D, with the screen's page at $5F back to 0.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C32E7A, $C32F15)
MenuMainSettings:
    jsr.w MenuSoundChosen
    stz.b menu_row_kept
    stz.b menu_step
    lda.b #$0D
    sta.b menu_step_next
    rts

; @routine C3:2E86 MenuMainItems
; WHAT IT DOES: Main menu choice 0, Item: goes to the bag.
; HOW: Fade out, then step $07.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C32E86, $C32F21)
MenuMainItems:
    jsr.w MenuSoundChosen
    stz.b menu_step
    lda.b #$07
    sta.b menu_step_next
    rts

; @routine C3:2E90 MenuMainForMember
; WHAT IT DOES: Main menu choices 1 to 4, Skills, Equip, Relic and Status: a party member is to
; be chosen first.
; HOW: Ends the hand in the list, starts the one beside the members, leaves a blinking hand on
; the choice, and goes on with step $06.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C32E90, $C32F2B)
MenuMainForMember:
    jsr.w MenuSoundChosen
    lda.b #$02
    trb.b menu_hands_shown
    jsr.w MenuMemberPlaces
    lda.b #$00
    ldy.w #lo16(MenuMemberHandTask)
    jsr.w MenuTaskStart
    jsr.w MenuChosenHandStart
    lda.b #$06
    sta.b menu_step
    rts

; @routine C3:2EAA MenuMainSave
; WHAT IT DOES: Main menu choice 6, Save: goes to the saved games, where saving is allowed.
; HOW: Bit 7 of $0201 allows it; without it the wrong choice sound and flicker. The steps to
; come back by are noted at $9E (after a save: the save screen again) and $9F (the main menu).
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C32EAA, $C32F45)
MenuMainSave:
    lda.w menu_operand
    bpl .L1
    jsr.w MenuSoundChosen
    stz.b menu_step
    lda.b #$13
    sta.b menu_step_next
    sta.b menu_screen_value_2
    lda.b #$04
    sta.b menu_step_save_left
    rts
.L1:
    jsr.w MenuSoundWrong
    jsr.w MenuFlickerStart
    rts

; @routine C3:2EC6 MenuMainToOrder
; WHAT IT DOES: Left was pressed in the main menu: goes over to the party's order.
; HOW: Ends the hand in the list and starts the one beside the members. The screen then
; scrolls for six frames by 12 dots each (step $65, which adds $9C to the scroll), and step
; $0F follows.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C32EC6, $C32F61)
MenuMainToOrder:
    lda.b #$02
    trb.b menu_hands_shown
    jsr.w MenuMemberPlaces
    lda.b #$00
    ldy.w #lo16(MenuMemberHandTask)
    jsr.w MenuTaskStart
    lda.b #$06
    sta.b menu_wait_frames
    ldy.w #$FFF4
    sty.b menu_slide_speed
    lda.b #$05
    trb.b menu_hands_shown
    lda.b #$0F
    sta.b menu_step_next
    lda.b #$65
    sta.b menu_step
    rts

; The jump table of MenuMainChoose.
    %at($C32E6C, $C32F07)
MenuMainChoiceTable:
    dw lo16(MenuMainItems)
    dw lo16(MenuMainForMember)
    dw lo16(MenuMainForMember)
    dw lo16(MenuMainForMember)
    dw lo16(MenuMainForMember)
    dw lo16(MenuMainSettings)
    dw lo16(MenuMainSave)
