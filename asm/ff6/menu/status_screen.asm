; The status screen: from one member to the next, and Gogo's choice of commands.

; @routine C3:21F5 MenuStepStatus
; WHAT IT DOES: Menu step $0C: the status screen.
; HOW: R and L go to the next member and the one before, and the screen is drawn anew at once. B fades
; out to the main menu. For Gogo there is a cursor on his four commands; A on one of them, except
; Mimic, which he always keeps, opens the list of commands he can have instead: a second hand
; stays, the window slides in through step $65 for 6 frames, and step $6A follows.
; WAITS: for two vertical blanks, when the screen is drawn anew.
; Entry: nothing. Exit: nothing.
    %at($C321F5, $C32255)
MenuStepStatus:
    jsr.w MenuAskLayer3
    lda.b menu_buttons_new
    bit.b #$10
    beq .L3
    lda.b menu_chosen_number
    sta.b skill_kind_attributes
.L1:
    tdc
    lda.b menu_chosen_number
    inc a
    and.b #$03
    sta.b menu_chosen_number
    tax
    lda.b menu_party_members,x
    bmi .L1
    lda.b menu_chosen_number
    cmp.b skill_kind_attributes
    beq .L2
    jsr.w MenuSoundHand
.L2:
    jsr.w MenuStatusCommandCursor
    jmp.w MenuStatusRedraw
.L3:
    lda.b menu_buttons_new
    bit.b #$20
    beq .L6
    lda.b menu_chosen_number
    sta.b skill_kind_attributes
.L4:
    tdc
    lda.b menu_chosen_number
    dec a
    and.b #$03
    sta.b menu_chosen_number
    tax
    lda.b menu_party_members,x
    bmi .L4
    lda.b menu_chosen_number
    cmp.b skill_kind_attributes
    beq .L5
    jsr.w MenuSoundHand
.L5:
    jsr.w MenuStatusCommandCursor
    jmp.w MenuStatusRedraw
.L6:
    lda.b menu_buttons_new+1
    bit.b #$80
    beq .L7
    jsr.w MenuSoundHandAlways
    lda.b #$04
    sta.b menu_step_next
    stz.b menu_step
    rts
.L7:
    tdc
    lda.b menu_chosen_number
    asl a
    tax
    ldy.b menu_member_records,x
    lda.w zero_word,y
    cmp.b #$0C
    bne .L8
    jsr.w MenuGogoHandMove
    lda.b menu_buttons_new
    bit.b #$80
    beq .L8
    jsr.w MenuSoundChosen
    lda.b menu_hand_number
    sta.b menu_scratch_address_1
    stz.b menu_scratch_address_1+1
    tdc
    lda.b menu_chosen_number
    asl a
    tax
    ldy.b menu_member_records,x
    rep #$20
    tya
    clc
    adc.b menu_scratch_address_1
    tay
    sep #$20
    lda.w menu_send_first_from,y
    cmp.b #$12
    beq .L8
    jsr.w MenuChosenHandStart
    lda.b menu_hand_row
    sta.b menu_member_row_kept
    lda.b menu_hand_number
    sta.b menu_number_kept
    lda.b #$06
    sta.b menu_wait_frames
    ldy.w #$000C
    sty.b menu_slide_speed
    lda.b #$6A
    sta.b menu_step_next
    lda.b #$65
    sta.b menu_step
    jsr.w MenuCommandChoiceHand
    lda.l menu_list_entries
    sta.b menu_hand_rows
    jmp.w MenuCommandChoicePlace
.L8:
    rts

; @routine C3:22B4 MenuStepBackOnly
; WHAT IT DOES: Menu step $6B: waits for B, which fades out to the main menu.
; HOW: Looks at the one button and at nothing else.
; WAITS: no; it is called once a frame.
; Entry: nothing. Exit: nothing.
    %at($C322B4, $C32314)
MenuStepBackOnly:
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
