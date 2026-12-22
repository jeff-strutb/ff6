; The Japanese version's screen for naming a sword technique: its steps and buttons.

if !JP
; @routine_jp C3:BD99 MenuSwordNameScrollTables
; WHAT IT DOES: Sets up the third layer's scrolling, different from line to line.
; HOW: Channel 5 moves the vertical scroll from a table copied to $7E:9BC9, so that the letters can
; be scrolled; channel 6 the horizontal one from a table in ROM. Both are noted at $43.
; WAITS: no.
; Entry: nothing. Exit: carry set.
    %at($C3BD99, $C3BD99)
MenuSwordNameScrollTables:
    ldx.b zero_word
.J1:
    lda.l technique_scroll_table_rom,x
    sta.l menu_line_scroll_table,x
    inx
    cpx.w #$000D
    bne .J1
    lda.b #$02
    sta.w DMAP5
    lda.b #$12
    sta.w BBAD5
    ldy.w #$9BC9
    sty.w A1T5L
    lda.b #$7E
    sta.w A1B5
    lda.b #$7E
    sta.w DASB5
    lda.b #$20
    tsb.b menu_table_channels
    lda.b #$02
    sta.w DMAP6
    lda.b #$11
    sta.w BBAD6
    ldy.w #$BDE6
    sty.w A1T6L
    lda.b #$C3
    sta.w A1B6
    lda.b #$C3
    sta.w DASB6
    lda.b #$40
    tsb.b menu_table_channels
    rts
endif

if !JP
; @routine_jp C3:BE00 MenuStepSwordNameOpen
; WHAT IT DOES: The menu step that opens the screen for naming a sword technique.
; HOW: Starts at the first letter and the first half, puts the hand on the name, draws the screen,
; starts the task of the mark that shows which half is there and the scroll tables, and sets the fade
; in with the choice of a place after it.
; WAITS: for the vertical blank, once.
; Entry: $0201 is the technique. Exit: nothing.
    %at($C3BE00, $C3BE00)
MenuStepSwordNameOpen:
    jsr.w MenuScreenOff
    jsr.w MenuClearScroll
    lda.b #$41
    sta.w BG3SC
    lda.b #$02
    sta.b menu_hands_shown
    stz.b menu_list_first_row
    stz.b menu_place_kept
    stz.b menu_row_kept
    jsr.w MenuSwordNameHandData
    jsr.w MenuSwordNameHandPlace
    jsr.w MenuHandTaskStart
    jsr.w MenuSwordNameScreenDraw
    lda.b #$01
    ldy.w #lo16(MenuSwordHalfMarkTask)
    jsr.w MenuTaskStart
    jsr.w MenuSwordNameScrollTables
    lda.b #$40
    sta.b menu_step_next
    lda.b #$01
    sta.b menu_step
    jmp.w MenuScreenOn
endif

if !JP
; @routine_jp C3:BE37 MenuStepSwordNamePlace
; WHAT IT DOES: The menu step in which the place in the name is chosen.
; HOW: Draws the name, moves the hand along it and lets L and R change the half. A leaves a second
; hand on the place and takes the hand to the letters, where it last was. START closes the menu.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3BE37, $C3BE37)
MenuStepSwordNamePlace:
    jsr.w MenuSwordNameDraw
    jsr.w MenuSwordNameHandMove
    jsr.w MenuSwordNameOtherHalf
    lda.b menu_buttons_new
    bit.b #$80
    beq .J1
    jsr.w MenuSoundChosen
    jsr.w MenuSwordPlaceMark
    lda.b menu_hand_column
    sta.b menu_member_row_kept
    lda.b menu_hand_number
    sta.b menu_chosen_number
    jsr.w MenuSwordLetterHandData
    lda.b menu_place_kept
    sta.b menu_hand_column
    lda.b menu_row_kept
    sta.b menu_hand_row
    jsr.w MenuSwordLetterHandPlace
    lda.b #$41
    sta.b menu_step
    rts
.J1:
    lda.b menu_buttons_new+1
    bit.b #$10
    beq MenuSwordNameStepEnd
endif

if !JP
; @routine_jp C3:BE6D MenuSwordNameDone
; WHAT IT DOES: Closes the naming screen.
; HOW: The chosen sound, 0 at $0205 for the caller, and the fade out with the menu's end after it.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3BE6D, $C3BE6D)
MenuSwordNameDone:
    jsr.w MenuSoundChosen
    stz.w menu_answer
    lda.b #$FF
    sta.b menu_step_next
    stz.b menu_step
endif

if !JP
; @routine_jp C3:BE79 MenuSwordNameStepEnd
; WHAT IT DOES: Nothing: the shared return of the naming screen's steps.
; HOW: A lone return.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3BE79, $C3BE79)
MenuSwordNameStepEnd:
    rts
endif

if !JP
; @routine_jp C3:BE7A MenuStepSwordNameLetter
; WHAT IT DOES: The menu step in which a letter for the name is chosen.
; HOW: Down on the last row and up on the first set the step that scrolls to the other half, for 17
; frames; the rest is still done in that frame. A puts the letter into the name and goes on to the next
; place, from the sixth to the first. B goes back to the name without a change. START closes the menu.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3BE7A, $C3BE7A)
MenuStepSwordNameLetter:
    jsr.w MenuSwordNameDraw
    lda.b menu_buttons_repeating+1
    bit.b #$04
    beq .J1
    lda.b menu_hand_row
    cmp.b #$07
    bne .J1
    lda.b #$4E
    sta.b menu_step
    lda.b #$11
    sta.b menu_wait_frames
.J1:
    lda.b menu_buttons_repeating+1
    bit.b #$08
    beq .J2
    lda.b menu_hand_row
    bne .J2
    lda.b #$4F
    sta.b menu_step
    lda.b #$11
    sta.b menu_wait_frames
.J2:
    jsr.w MenuSwordNameOtherHalf
    jsr.w MenuSwordLetterHandMove
    lda.b menu_buttons_new+1
    bit.b #$10
    beq .J3
    bra MenuSwordNameDone
.J3:
    lda.b menu_buttons_new
    bit.b #$80
    beq .J6
    jsr.w MenuSoundChosen
    jsr.w MenuSwordNameSetLetter
    lda.b menu_member_row_kept
    cmp.b #$05
    beq .J4
    inc a
    bra .J5
.J4:
    tdc
.J5:
    sta.b menu_member_row_kept
    bra .J7
.J6:
    lda.b menu_buttons_new+1
    bit.b #$80
    beq .J8
    jsr.w MenuSoundHandAlways
.J7:
    lda.b menu_hand_column
    sta.b menu_place_kept
    lda.b menu_hand_row
    sta.b menu_row_kept
    jsr.w MenuSwordNameHandData
    lda.b menu_member_row_kept
    sta.b menu_hand_column
    jsr.w MenuSwordNameHandPlace
    lda.b #$01
    trb.b menu_hands_shown
    lda.b #$40
    sta.b menu_step
.J8:
    rts
endif

if !JP
; @routine_jp C3:BEEF MenuStepSwordNameScrollDown
; WHAT IT DOES: The menu step that scrolls from the first half of the letters to the second.
; HOW: Eight dots a frame until the count at $20 is 0; then $4A names the second half and the hand
; goes to the first row. If the second half is shown already it goes straight back to the choice.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3BEEF, $C3BEEF)
MenuStepSwordNameScrollDown:
    lda.b menu_wait_frames
    beq .J1
    lda.b menu_list_first_row
    bne .J2
    rep #$20
    lda.l menu_line_scroll_table+4
    clc
    adc.w #$0008
    sta.l menu_line_scroll_table+4
    sta.l menu_line_scroll_table+7
    sep #$20
    rts
.J1:
    lda.b #$38
    sta.b menu_list_first_row
    stz.b menu_hand_row
.J2:
    lda.b #$41
    sta.b menu_step
    rts
endif

if !JP
; @routine_jp C3:BF17 MenuStepSwordNameScrollUp
; WHAT IT DOES: The menu step that scrolls from the second half of the letters to the first.
; HOW: Eight dots a frame until the count at $20 is 0; then $4A names the first half and the hand goes
; to the last row. If the first half is shown already it goes straight back to the choice.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3BF17, $C3BF17)
MenuStepSwordNameScrollUp:
    lda.b menu_wait_frames
    beq .J1
    lda.b menu_list_first_row
    beq .J2
    rep #$20
    lda.l menu_line_scroll_table+4
    sec
    sbc.w #$0008
    sta.l menu_line_scroll_table+4
    sta.l menu_line_scroll_table+7
    sep #$20
    rts
.J1:
    stz.b menu_list_first_row
    lda.b #$07
    sta.b menu_hand_row
.J2:
    lda.b #$41
    sta.b menu_step
    rts
endif

if !JP
; @routine_jp C3:BF3F MenuSwordNameSetLetter
; WHAT IT DOES: Puts the letter under the hand into the name.
; HOW: Letters are numbered from $80, the second half $38 further on.
; WAITS: no.
; Entry: $28 is the place in the name, $4B the hand's place, $4A the half. Exit: nothing.
    %at($C3BF3F, $C3BF3F)
MenuSwordNameSetLetter:
    jsr.w MenuSwordNameOffset
    txa
    clc
    adc.b menu_chosen_number
    tax
    lda.b menu_hand_number
    clc
    adc.b #$80
    clc
    adc.b menu_list_first_row
    sta.w sword_technique_names,x
    rts
endif

if !JP
; @routine_jp C3:BF53 MenuSwordNameOtherHalf
; WHAT IT DOES: Lets L and R change between the two halves of the letters.
; HOW: Either one jumps to the half not shown, with the hand's sound.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3BF53, $C3BF53)
MenuSwordNameOtherHalf:
    lda.b menu_buttons_new
    bit.b #$10
    bne .J1
    bit.b #$20
    beq .J2
.J1:
    jsr.w MenuSoundHand
    lda.b menu_list_first_row
    bne .J3
    lda.b #$38
    sta.b menu_list_first_row
    rep #$20
    lda.w #$0030
    sta.l menu_line_scroll_table+4
    sta.l menu_line_scroll_table+7
    sep #$20
.J2:
    rts
.J3:
    stz.b menu_list_first_row
    rep #$20
    lda.w #$FFB0
    sta.l menu_line_scroll_table+4
    sta.l menu_line_scroll_table+7
    sep #$20
    rts
endif
