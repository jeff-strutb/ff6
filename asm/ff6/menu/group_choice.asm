; The screen where the characters are divided into groups: the menu steps that run it.

; @routine C3:70E7 MenuStepGroupsOpen
; WHAT IT DOES: Menu step $2C: opens the screen where characters are divided into groups.
; HOW: Hand in the upper part, group 0 shown first, the lists built from the characters' flags.
; WAITS: for a vertical blank, at the end.
; Entry: number of groups at $0201. Exit: nothing.
    %at($C370E7, $C3787B)
MenuStepGroupsOpen:
    jsr.w MenuGroupsReady
    stz.b menu_list_first_row
    stz.b menu_list_page_rows
    stz.b menu_screen_value_1
    jsr.w MenuGroupsBuild
    jsr.w MenuGroupsLayoutUpper
    jsr.w MenuGroupsPlaceUpper
    jmp.w MenuGroupsShow

; @routine C3:70FC MenuGroupsReady
; WHAT IT DOES: Begins the group screen: screen off, scrolling at 0, tasks cleared.
; HOW: Layer 1's map is made four screens large, two table channels are let go, and $46 and $47
; say that the hand and the figures are shown.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C370FC, $C37890)
MenuGroupsReady:
    jsr.w MenuScreenOff
    jsr.w MenuClearScroll
    lda.b #$03
    sta.w BG1SC
    lda.b #$C0
    trb.b menu_table_channels
    lda.b #$02
    sta.b menu_hands_shown
    lda.b #$06
    tsb.b ending_names_end
    rts

; @routine C3:7114 MenuGroupsShow
; WHAT IT DOES: Draws the group screen and lets it fade in.
; HOW: Starts the hand, the scroll table, windows and texts, the portrait and the vitals of the
; character under the hand; the first choice follows the fade.
; WAITS: for a vertical blank, at the end.
; Entry: nothing. Exit: nothing.
    %at($C37114, $C378A8)
MenuGroupsShow:
    jsr.w MenuHandTaskStart
    jsr.w MenuGroupsScrollTable
    jsr.w MenuGroupsDraw
    jsr.w MenuGroupsPortrait
    jsr.w MenuGroupsVitals
    jsr.w MenuAskLayer1
    lda.b #$2D
    sta.b menu_step_next
    lda.b #$66
    sta.b menu_step
    jmp.w MenuScreenOn

; @routine C3:7131 MenuStepGroupsReopen
; WHAT IT DOES: Menu step $7D: opens the group screen again after a look at a character's
; status, with the hand where it was.
; HOW: The part was kept at $90, the group shown first at $5D and $8D, column and row at $8E,
; the layout's flags and size at $79 and $7A. The lists are built from the flags without the
; first list being emptied, as they are still there.
; WAITS: for a vertical blank, at the end.
; Entry: the places kept. Exit: nothing.
    %at($C37131, $C378C5)
MenuStepGroupsReopen:
    jsr.w MenuGroupsReady
    lda.b menu_place_kept
    sta.b menu_screen_value_1
    jsr.w MenuGroupsBuildRest
    lda.b menu_list_first_row_kept
    bne .L1
    jsr.w MenuGroupsLayoutUpper
    ldy.b menu_list_place_kept
    sty.b menu_hand_column
    jsr.w MenuGroupsPlaceUpper
    bra .L2
.L1:
    lda.b menu_list_first_row_kept
    sta.b menu_list_first_row
    lda.b menu_letter_pen
    sta.b menu_list_page_rows
    jsr.w MenuGroupsHandDown
    ldy.b menu_list_place_kept
    sty.b menu_hand_column
    lda.b skill_kind_attributes
    sta.b menu_hand_stops
    ldy.b skill_kind_attributes+1
    sty.b menu_hand_columns
    jsr.w MenuGroupsHandMove
.L2:
    jmp.w MenuGroupsShow

; @routine C3:7168 MenuStepGroupsFirst
; WHAT IT DOES: Menu step $2D: the first of the two places is chosen. Start or B ends the
; screen if every group has someone in it.
; HOW: A character who may not be moved is refused. The place is kept at $28, $49 and $5B and a
; blinking hand stays there; among the groups its task begins in state 2.
; WAITS: no.
; Entry: buttons at $08 to $0B. Exit: nothing.
    %at($C37168, $C378FC)
MenuStepGroupsFirst:
    jsr.w MenuGroupsMove
    bcc .L5
    lda.b menu_buttons_new
    bit.b #$80
    beq .L3
    lda.b menu_hand_number
    clc
    adc.b menu_list_first_row
    adc.b menu_list_page_rows
    tax
    lda.l menu_work_area,x
    bmi .L2
    jsr.w MenuSoundChosen
    lda.b menu_hand_number
    sta.b menu_chosen_number
    lda.b menu_list_first_row
    sta.b menu_list_map_row
    lda.b menu_list_page_rows
    sta.b menu_list_columns
    lda.b #$2E
    sta.b menu_step
    jsr.w MenuChosenHandStartAbove
    lda.b menu_list_first_row
    beq .L1
    lda.b #$02
    sta.l menu_task_state,x
.L1:
    rts
.L2:
    jsr.w MenuSoundWrong
    jsr.w MenuFlickerStart
    rts
.L3:
    lda.b menu_buttons_new+1
    bit.b #$10
    bne .L4
    lda.b menu_buttons_new+1
    bit.b #$80
    beq .L5
.L4:
    jsr.w MenuGroupsTryLeave
.L5:
    rts

; @routine C3:71B9 MenuGroupsMove
; WHAT IT DOES: Shows who is under the hand and moves the hand, also between the characters in
; no group and the groups.
; HOW: Down from the second row goes to the groups, up from the first row of a group goes back;
; the column is translated by a table. Any other direction is the ordinary move.
; WAITS: for the part of a line outside the picture, in the hand's routines.
; Entry: buttons at $0B. Exit: carry clear if the hand has changed parts, and then the step
; ends there; A's high byte as the hand's routines leave it.
    %at($C371B9, $C3794D)
MenuGroupsMove:
    jsr.w MenuGroupsShowMember
    lda.b menu_buttons_repeating+1
    bit.b #$04
    beq .L1
    lda.b menu_hand_row
    cmp.b #$01
    bne .L1
    lda.b menu_list_first_row
    bne .L1
    lda.b #$10
    sta.b menu_list_first_row
    lda.b menu_screen_value_1
    asl a
    asl a
    sta.b menu_list_page_rows
    jsr.w MenuGroupsHandDown
    jsr.w MenuSoundHand
    clc
    rts
.L1:
    lda.b menu_buttons_repeating+1
    bit.b #$08
    beq .L2
    lda.b menu_hand_row
    bne .L2
    lda.b menu_list_first_row
    beq .L2
    lda.b menu_hand_column
    sta.b menu_member_row_kept
    stz.b menu_list_first_row
    stz.b menu_list_page_rows
    jsr.w MenuGroupsLayoutUpper
    lda.b #$01
    sta.b menu_hand_row
    jsr.w MenuGroupsColumnUp
    jsr.w MenuGroupsPlaceUpper
    jsr.w MenuSoundHand
    clc
    rts
.L2:
    jsr.w MenuGroupsHandMove
    sec
    rts

; @routine C3:720B MenuGroupsNothing
; WHAT IT DOES: Nothing.
; HOW: The return that the next routine branches back to.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3720B, $C3799F)
MenuGroupsNothing:
    rts

; @routine C3:720C MenuStepGroupsSecond
; WHAT IT DOES: Menu step $2E: the second place is chosen and the two are exchanged. The same
; place twice shows that character's status; B gives the first choice up.
; HOW: To exchange, the figures' tasks are told to end by the bits of $47, the tasks run once so
; that they do, and lists and figures are made anew. Before the status screen all that the hand
; needs is kept for MenuStepGroupsReopen. After the same empty place was refused, B is
; still looked at.
; WAITS: for the part of a line outside the picture.
; Entry: buttons at $08 and $09, the first place at $28, $49 and $5B. Exit: nothing.
    %at($C3720C, $C379A0)
MenuStepGroupsSecond:
    jsr.w MenuGroupsMove
    bcc MenuGroupsNothing
    lda.b menu_buttons_new
    bit.b #$80
    beq .L3
    tdc
    lda.b menu_hand_number
    clc
    adc.b menu_list_first_row
    adc.b menu_list_page_rows
    sta.b menu_scratch_byte_1
    tax
    lda.l menu_work_area,x
    bmi .L6
    tdc
    lda.b menu_chosen_number
    clc
    adc.b menu_list_map_row
    adc.b menu_list_columns
    cmp.b menu_scratch_byte_1
    bne .L1
    lda.b menu_scratch_byte_1
    tax
    lda.l menu_list_entries,x
    bmi .L2
    jsr.w MenuSoundChosen
    lda.b menu_hand_stops
    sta.b skill_kind_attributes
    ldy.b menu_hand_columns
    sty.b skill_kind_attributes+1
    ldy.b menu_hand_column
    sty.b menu_list_place_kept
    lda.b menu_list_first_row
    sta.b menu_list_first_row_kept
    lda.b menu_list_page_rows
    sta.b menu_letter_pen
    lda.b menu_screen_value_1
    sta.b menu_place_kept
    lda.b #$42
    sta.b menu_step_next
    lda.b #$67
    sta.b menu_step
    lda.b #$7D
    sta.b menu_step_after_status
    rts
.L1:
    jsr.w MenuSoundChosen
    lda.b #$07
    trb.b ending_names_end
    jsr.w MenuGroupsExchange
    jsr.w MenuTasksRun
    jsr.w MenuGroupsRebuild
    bra .L4
.L2:
    jsr.w MenuSoundWrong
    jsr.w MenuFlickerStart
.L3:
    lda.b menu_buttons_new+1
    bit.b #$80
    beq .L5
    jsr.w MenuSoundHandAlways
.L4:
    lda.b #$2D
    sta.b menu_step
    lda.b #$05
    trb.b menu_hands_shown
.L5:
    rts
.L6:
    jsr.w MenuSoundWrong
    jsr.w MenuFlickerStart
    rts

; @routine C3:7296 MenuGroupsTryLeave
; WHAT IT DOES: Leaves the group screen if every group has at least one member; if not, says
; how many groups are needed, or that there is no one there.
; HOW: Counts at $E0 the places taken in each group, up to the number of places at $F3. The
; message stays while $20 counts down in step $69. With one group to form the text has no
; number in it.
; WAITS: no.
; Entry: number of groups at $0201. Exit: nothing; $0205 is 0 when the screen is left.
    %at($C37296, $C37A2A)
MenuGroupsTryLeave:
    tdc
    tax
    lda.w menu_operand
    and.b #$7F
    asl a
    asl a
    sta.b menu_scratch_word_2
    stz.b menu_scratch_word_2+1
.L1:
    stz.b menu_scratch_byte_1
    ldy.w #$0004
.L2:
    lda.l group_members,x
    bmi .L3
    inc.b menu_scratch_byte_1
.L3:
    inx
    dey
    bne .L2
    lda.b menu_scratch_byte_1
    beq .L4
    cpx.b menu_scratch_word_2
    bne .L1
    jsr.w MenuSoundHandAlways
    stz.w menu_answer
    lda.b #$FF
    sta.b menu_step_next
    lda.b #$67
    sta.b menu_step
    rts
.L4:
    jsr.w MenuSoundWrong
    lda.b #$20
    sta.b menu_text_attribute
    lda.w menu_operand
    and.b #$07
    cmp.b #$01
    beq .L5
    ldy.w #ver($7AB7,$8244)
if !JP == 0
    jsr.w MenuTextHere
else
    jsr.w MenuFrameTilesOrText
endif
    ldx.w #$392F
    jsr.w MenuGroupsNumber
    bra .L6
.L5:
    ldy.w #ver($7ACE,$8258)
if !JP == 0
    jsr.w MenuTextHere
else
    jsr.w MenuFrameTilesOrText
endif
.L6:
    lda.b #$20
    sta.b menu_wait_frames
    lda.b #$69
    sta.b menu_step
    rts

; @routine C3:72F8 MenuGroupsExchange
; WHAT IT DOES: Exchanges the characters of the two chosen places, or moves one to an empty place.
; HOW: Bits 0 to 2 of a character's flags at $1850 are his group, bits 3 and 4 his place in it,
; bit 6 says that he can be had: these go with the place, and for an empty one they are
; made from $7E:9E51 and C3:73AF. Bit 5, the row, stays with the character. $E0, $E1 and $E5 are for
; the first place, $E2, $E3 and $E6 for the second. Last the list itself is exchanged.
; WAITS: no.
; Entry: the two places. Exit: nothing.
    %at($C372F8, $C37A8C)
MenuGroupsExchange:
    tdc
    lda.b menu_chosen_number
    clc
    adc.b menu_list_map_row
    adc.b menu_list_columns
    tax
    lda.l menu_list_entries,x
    sta.b menu_scratch_entry
    bpl .L1
    lda.l group_of_place,x
    ora.l group_place_flags,x
    sta.b menu_scratch_byte_1
    stz.b menu_scratch_byte_2
    bra .L2
.L1:
    tay
    lda.w character_flags,y
    and.b #$DF
    sta.b menu_scratch_byte_1
    lda.w character_flags,y
    and.b #$20
    sta.b menu_scratch_byte_2
.L2:
    lda.b menu_hand_number
    clc
    adc.b menu_list_first_row
    adc.b menu_list_page_rows
    tax
    lda.l menu_list_entries,x
    sta.b menu_scratch_row
    bpl .L3
    lda.l group_of_place,x
    ora.l group_place_flags,x
    sta.b menu_scratch_byte_3
    stz.b menu_scratch_byte_4
    bra .L4
.L3:
    tay
    lda.w character_flags,y
    and.b #$DF
    sta.b menu_scratch_byte_3
    lda.w character_flags,y
    and.b #$20
    sta.b menu_scratch_byte_4
.L4:
    lda.b menu_scratch_byte_1
    and.b #$40
    bne .L6
.L5:
    lda.b menu_scratch_byte_3
    and.b #$40
    bne .L7
    bra .L8
.L6:
    tdc
    lda.b menu_chosen_number
    clc
    adc.b menu_list_map_row
    adc.b menu_list_columns
    tax
    lda.l menu_list_entries,x
    bmi .L5
    tax
    lda.b menu_scratch_byte_3
    ora.b menu_scratch_byte_2
    sta.w character_flags,x
    bra .L5
.L7:
    tdc
    lda.b menu_hand_number
    clc
    adc.b menu_list_first_row
    adc.b menu_list_page_rows
    tax
    lda.l menu_list_entries,x
    bmi .L8
    tax
    lda.b menu_scratch_byte_1
    ora.b menu_scratch_byte_4
    sta.w character_flags,x
.L8:
    tdc
    lda.b menu_hand_number
    clc
    adc.b menu_list_first_row
    adc.b menu_list_page_rows
    tax
    lda.b menu_scratch_entry
    sta.l menu_list_entries,x
    lda.b menu_chosen_number
    clc
    adc.b menu_list_map_row
    adc.b menu_list_columns
    tax
    lda.b menu_scratch_row
    sta.l menu_list_entries,x
    rts

; @routine C3:79F0 MenuStepGroupsFadeOut
; WHAT IT DOES: Menu step $67: starts the group screen's fade out.
; HOW: Starts the task that darkens the screen, sets eight frames to wait and goes on to the
; waiting step.
; WAITS: no.
; Entry: the step to follow at $27. Exit: nothing.
    %at($C379F0, $C38184)
MenuStepGroupsFadeOut:
    jsr.w MenuFadeOutStart
    ldy.w #$0008
    sty.b menu_wait_frames
    lda.b #$68
    sta.b menu_step
    jmp.w MenuGroupsShowMember

; @routine C3:79FF MenuStepGroupsFadeIn
; WHAT IT DOES: Menu step $66: starts the group screen's fade in.
; HOW: As the fade out, with the task that brightens the screen.
; WAITS: no.
; Entry: the step to follow at $27. Exit: nothing.
    %at($C379FF, $C38193)
MenuStepGroupsFadeIn:
    jsr.w MenuFadeInStart
    ldy.w #$0008
    sty.b menu_wait_frames
    lda.b #$68
    sta.b menu_step
    jmp.w MenuGroupsShowMember

; @routine C3:7A0E MenuStepGroupsFadeWait
; WHAT IT DOES: Menu step $68: waits for the group screen's fade to end, then goes to the next step.
; HOW: The frames left are at $20.
; WAITS: no.
; Entry: the step to follow at $27. Exit: nothing.
    %at($C37A0E, $C381A2)
MenuStepGroupsFadeWait:
    ldy.b menu_wait_frames
    bne .L1
    lda.b menu_step_next
    sta.b menu_step
.L1:
    jmp.w MenuGroupsShowMember

; @routine C3:7A87 MenuStepGroupsMessage
; WHAT IT DOES: Menu step $69: leaves a message standing for a while, then puts the title back
; and goes on with the first choice.
; HOW: The frames left are at $20.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C37A87, $C3821B)
MenuStepGroupsMessage:
    lda.b menu_wait_frames
    bne .L1
    lda.b #$2D
    sta.b menu_step
    jsr.w MenuGroupsTitle
.L1:
    jmp.w MenuGroupsShowMember
