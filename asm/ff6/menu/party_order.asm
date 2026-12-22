; Order in the main menu: two party members change places, or one changes his row.

; @routine C3:240C MenuStepOrderFirst
; WHAT IT DOES: Step $0F: the player picks the party member whose place or row is to change. B
; or right goes back to the main menu's list.
; HOW: Draws the clock and writes the order back to the character table every frame. Going back
; scrolls the screen for six frames of 12 dots (step $65) and then runs step 3. A keeps the
; member at $28 and the hand's row at $5E, and leaves a blinking hand there.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3240C, $C3247F)
MenuStepOrderFirst:
    jsr.w MenuClockFrame
    jsr.w MenuKeepPartyOrder
    lda.b menu_buttons_new+1
    bit.b #$80
    bne .L1
    lda.b menu_buttons_new+1
    bit.b #$01
    beq .L2
.L1:
    jsr.w MenuSoundHandAlways
    lda.b #$06
    sta.b menu_wait_frames
    ldy.w #$000C
    sty.b menu_slide_speed
    lda.b #$05
    trb.b menu_hands_shown
    lda.b #$03
    sta.b menu_step_next
    lda.b #$65
    sta.b menu_step
    rts
.L2:
    lda.b menu_buttons_new
    bit.b #$80
    beq .L3
    jsr.w MenuSoundChosen
    lda.b menu_hand_number
    sta.b menu_chosen_number
    lda.b #$10
    sta.b menu_step
    jsr.w MenuChosenHandStartAbove
    jsr.w MenuMemberPlacesCopy
    lda.b menu_hand_row
    sta.b menu_member_row_kept
.L3:
    rts

; @routine C3:2453 MenuStepOrderSecond
; WHAT IT DOES: Step $10: the player picks the second member. The same one again changes that
; member's row; another one changes places with him; B takes the first choice back.
; HOW: The row change starts the portrait's slide and waits 12 frames in step $12. The change of
; places holds the hand, starts two tasks at the members' places and takes 24 frames in step $11.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C32453, $C324C6)
MenuStepOrderSecond:
    jsr.w MenuClockFrame
    lda.b menu_buttons_new+1
    bit.b #$80
    beq .L1
    jsr.w MenuSoundHandAlways
    lda.b #$01
    trb.b menu_hands_shown
    lda.b #$0F
    sta.b menu_step
    jsr.w MenuMemberPlaces
    lda.b menu_member_row_kept
    sta.b menu_hand_row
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
    lda.b #$12
    sta.b menu_step
    jsr.w MenuOrderChangeRow
    ldy.w #$000C
    sty.b menu_wait_frames
    jmp.w MenuMemberPlaces
.L2:
    lda.b #$10
    trb.b menu_hands_shown
    lda.b #$0C
    trb.b menu_mode_flags
    jsr.w MenuPartySwapStart
    lda.b #$18
    sta.b menu_swap_wait
    lda.b #$01
    trb.b menu_hands_shown
    lda.b #$11
    sta.b menu_step
.L3:
    rts

; @routine C3:24A9 MenuStepOrderSwap
; WHAT IT DOES: Step $11: changes the two members round and draws the party anew; at the end the
; hand may move again.
; HOW: $22 counts down from 24. At 12 the members, their controllers and what the menu
; remembers of them are changed round and all four panels are drawn. At 0 step $0F is next.
; WAITS: one vertical blank at the middle, when the new screen is sent.
; Entry: nothing. Exit: nothing.
    %at($C324A9, $C3251C)
MenuStepOrderSwap:
    jsr.w MenuClockFrame
    lda.b menu_swap_wait
    beq .L1
    cmp.b #$0C
    bne .L2
    jsr.w MenuOrderSwapControllers
    jsr.w MenuOrderSwapMembers
    jsr.w MenuPortraitsEnd
    jsr.w MenuClearLayer1
    jsr.w MenuPanelFirst
    jsr.w MenuPanelSecond
    jsr.w MenuPanelThird
    jsr.w MenuPanelFourth
    jsr.w MenuHandSwapMembers
    jsr.w MenuAskLayer1
    jsr.w MenuMemberPlaces
    jsr.w MenuTasksRun
    jsr.w MenuWaitVblank
    lda.b #$08
    tsb.b menu_mode_flags
    rts
.L1:
    lda.b #$0F
    sta.b menu_step
    lda.b #$10
    tsb.b menu_hands_shown
    lda.b #$04
    tsb.b menu_mode_flags
    rts
.L2:
    rts

; @routine C3:24EE MenuPortraitsEnd
; WHAT IT DOES: Takes the four portraits off the screen, so that new ones can be started.
; HOW: Asks their tasks to go, clears bit 0 of $47 and runs all tasks once.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C324EE, $C32561)
MenuPortraitsEnd:
    jsr.w MenuPortraitsAskEnd
    lda.b #$01
    trb.b ending_names_end
    jmp.w MenuTasksRun

; @routine C3:24F8 MenuOrderSwapControllers
; WHAT IT DOES: When two members change places, the setting of who plays them goes with them.
; HOW: The four low bits at $1D4F, one for each place in the party, are spread over four bytes
; at $E0, the two that belong to the members at $28 and $4B are changed round, and the bits are
; put together again.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C324F8, $C3256B)
MenuOrderSwapControllers:
    tdc
    tax
    stx.b menu_scratch_byte_1
    stx.b menu_scratch_byte_3
    lda.w second_pad_members
    clc
.L1:
    ror a
    bcc .L2
    inc.b menu_scratch_byte_1,x
.L2:
    inx
    cpx.w #$0004
    bne .L1
    tdc
    lda.b menu_hand_number
    tax
    lda.b menu_scratch_byte_1,x
    sta.b menu_scratch_entry
    lda.b menu_chosen_number
    tax
    lda.b menu_scratch_byte_1,x
    sta.b menu_scratch_row
    lda.b menu_scratch_entry
    sta.b menu_scratch_byte_1,x
    lda.b menu_hand_number
    tax
    lda.b menu_scratch_row
    sta.b menu_scratch_byte_1,x
    clc
    lda.b menu_scratch_byte_4
    asl a
    adc.b menu_scratch_byte_3
    asl a
    adc.b menu_scratch_byte_2
    asl a
    adc.b menu_scratch_byte_1
    sta.w second_pad_members
    rts

; @routine C3:2537 MenuStepOrderRow
; WHAT IT DOES: Step $12: waits until the portrait has moved to its new row, then the first
; member can be picked again.
; HOW: The frames left are at $20, which the interrupt counts down.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C32537, $C325AA)
MenuStepOrderRow:
    ldy.b menu_wait_frames
    bne .L1
    lda.b #$0F
    sta.b menu_step
.L1:
    rts

; @routine C3:2DD1 MenuOrderSwapMembers
; WHAT IT DOES: Two party members change places in the menu's lists.
; HOW: The members at $28 and $4B change round in the byte lists at $75 (row and flags) and $69
; (character number) and the word list at $6D (address of the record).
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C32DD1, $C32E6C)
MenuOrderSwapMembers:
    tdc
    lda.b menu_chosen_number
    tax
    lda.b menu_hand_number
    tay
    lda.b menu_party_flags,x
    sta.b menu_scratch_byte_1
    lda.w menu_party_flags,y
    sta.b menu_party_flags,x
    lda.b menu_scratch_byte_1
    sta.w menu_party_flags,y
    lda.b menu_party_members,x
    sta.b menu_scratch_byte_1
    lda.w menu_party_members,y
    sta.b menu_party_members,x
    lda.b menu_scratch_byte_1
    sta.w menu_party_members,y
    tdc
    lda.b menu_chosen_number
    asl a
    tax
    lda.b menu_hand_number
    asl a
    tay
    rep #$20
    lda.b menu_member_records,x
    sta.b menu_scratch_address_1
    lda.w menu_member_records,y
    sta.b menu_member_records,x
    lda.b menu_scratch_address_1
    sta.w menu_member_records,y
    sep #$20
    rts

; @routine C3:2E10 MenuOrderChangeRow
; WHAT IT DOES: A party member goes from the front row to the back row, or the other way.
; HOW: Bit 5 of the member's byte at $75 is the back row. The portrait's task, whose slot is at
; $60, gets state 3 (slide to the front) or 2 (slide to the back).
; WAITS: no.
; Entry: the member at $28. Exit: nothing.
    %at($C32E10, $C32EAB)
MenuOrderChangeRow:
    tdc
    lda.b menu_chosen_number
    tax
    lda.b menu_party_flags,x
    sta.b menu_scratch_byte_1
    lda.b menu_portrait_slots,x
    tax
    lda.b menu_scratch_byte_1
    bit.b #$20
    beq .L1
    lda.b #$20
    trb.b menu_scratch_byte_1
    lda.b #$03
    bra .L2
.L1:
    lda.b #$20
    tsb.b menu_scratch_byte_1
    lda.b #$02
.L2:
    sta.l menu_task_state,x
    tdc
    lda.b menu_chosen_number
    tax
    lda.b menu_scratch_byte_1
    sta.b menu_party_flags,x
    rts

; @routine C3:2E3C MenuPortraitsAskEnd
; WHAT IT DOES: Asks the four portraits to go.
; HOW: Writes $FF at $35C9 for each of their tasks, whose slots are at $60 to $63.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C32E3C, $C32ED7)
MenuPortraitsAskEnd:
    tdc
    lda.b menu_portrait_slots
    tax
    lda.b #$FF
    sta.l menu_task_own,x
    lda.b menu_portrait_slots+1
    tax
    lda.b #$FF
    sta.l menu_task_own,x
    lda.b menu_portrait_slots+2
    tax
    lda.b #$FF
    sta.l menu_task_own,x
    lda.b menu_portrait_slots+3
    tax
    lda.b #$FF
    sta.l menu_task_own,x
    rts
