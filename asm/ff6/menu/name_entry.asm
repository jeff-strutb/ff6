; Giving a character a name: opening the screen, the buttons, and the letters.

; @routine C3:652D MenuStepNameOpen
; WHAT IT DOES: Menu step $5D: opens the screen where a character is given a name.
; HOW: The character's record is the menu's operand at $0201. Scrolling cleared, hand, words and
; letters, the caret behind the name as it is, line effects, portrait colours, tiles and task, and
; the task that draws the caret; the Japanese version starts one more for the blinking mark that shows
; which page of its longer table of letters is there. The fade in leads to step $5F.
; WAITS: for the part of a line outside the picture, and for a vertical blank at the end.
; Entry: nothing. Exit: nothing.
    %at($C3652D, $C36B5E)
MenuStepNameOpen:
    jsr.w MenuScreenOff
    ldy.w menu_operand
    sty.b menu_member_record
    jsr.w MenuClearScroll
    lda.b #$02
    sta.b menu_hands_shown
    stz.b menu_list_first_row
    jsr.w MenuNameHand
    jsr.w MenuNameHandPlace
    jsr.w MenuHandTaskStart
    jsr.w MenuNameScreenDraw
    jsr.w MenuNameCaretBegin
if !JP
    lda.b #$01
    ldy.w #lo16(MenuNameMarkTask)
    jsr.w MenuTaskStart
endif
    jsr.w MenuNameLineEffects
    jsr.w MenuNamePortraitColours
    jsr.w MenuNamePortraitTiles
    jsr.w MenuNamePortraitStart
    lda.b #$02
if !JP == 0
    ldy.w #lo16(MenuNameMarkTask)
else
    ldy.w #lo16(MenuNameCaretTask)
endif
    jsr.w MenuTaskStart
    lda.b #$5F
    sta.b menu_step_next
    lda.b #$01
    sta.b menu_step
    jmp.w MenuScreenOn

if !JP
; @routine_jp C3:6BA5 MenuStepNameTurning
; WHAT IT DOES: Menu step $5F: the player spells a name. This part turns the page of letters when
; the hand is moved over its edge.
; HOW: Down on the last row goes to step $60 for 21 frames, up on the first one to step $61; the
; rest of the step is done all the same.
; WAITS: for the part of a line outside the picture, before each multiplication for the hand.
; Entry: nothing. Exit: nothing.
    %at($C36BA5, $C36BA5)
MenuStepNameTurning:
    lda.b menu_buttons_repeating+1
    bit.b #$04
    beq .J1
    lda.b menu_hand_row
    cmp.b #$09
    bne .J1
    lda.b #$60
    sta.b menu_step
    lda.b #$15
    sta.b menu_wait_frames
.J1:
    lda.b menu_buttons_repeating+1
    bit.b #$08
    beq .J2
    lda.b menu_hand_row
    bne .J2
    lda.b #$61
    sta.b menu_step
    lda.b #$15
    sta.b menu_wait_frames
.J2:
    jsr.w MenuAskLayer1Both
endif

; @routine C3:656C MenuStepName
; WHAT IT DOES: Menu step $5F: the player spells a name. A writes the letter under the hand, B
; erases one, Start ends it if there is any letter at all.
; HOW: The caret at $28 goes from 0 to 5. On the last place B first erases the letter there and
; leaves the caret; otherwise it erases the letter before and goes back. On leaving, the answer at
; $0205 is 0. The name is written out anew each time; the carry handed on for it is of no account, as
; a name always has six tiles.
; WAITS: for the part of a line outside the picture, before each multiplication for the hand.
; Entry: the character's record at $67. Exit: nothing.
    %at($C3656C, $C36BCE)
MenuStepName:
if !JP == 0
    jsr.w MenuAskLayer1Both
else
    jsr.w MenuNamePageSwitch
endif
    jsr.w MenuNameHandMove
    jsr.w MenuNameWrite
    lda.b menu_buttons_new+1
    bit.b #$10
    beq .L1
    jmp.w .L7
.L1:
    lda.b menu_buttons_new
    bit.b #$80
    beq .L3
    jsr.w MenuSoundChosen
    tdc
    jsr.w MenuNameEdit
    lda.b menu_chosen_number
    cmp.b #$05
    beq .L2
    inc a
.L2:
    sta.b menu_chosen_number
    rts
.L3:
    lda.b menu_buttons_new+1
    bit.b #$80
    beq .L6
    jsr.w MenuSound24
    lda.b menu_chosen_number
    beq .L6
    cmp.b #$05
    bne .L4
    jsr.w MenuNameCaretPlace
    lda.w record_name_letters,y
    cmp.b #$FF
    beq .L4
    lda.b #$FF
    jmp.w MenuNameEdit
.L4:
    lda.b #$01
    jsr.w MenuNameEdit
    lda.b menu_chosen_number
    beq .L5
    dec a
.L5:
    sta.b menu_chosen_number
.L6:
    rts
.L7:
    ldy.b menu_member_record
    ldx.b zero_word
.L8:
    lda.w record_name_letters,y
    cmp.b #$FF
    bne .L9
    iny
    inx
    cpx.w #$0006
    bne .L8
    jsr.w MenuSoundWrong
    jsr.w MenuFlickerStart
    rts
.L9:
    jsr.w MenuSoundChosen
    stz.w menu_answer
    lda.b #$FF
    sta.b menu_step_next
    stz.b menu_step
    rts

if !JP
; @routine_jp C3:6C4A MenuStepNamePageDown
; WHAT IT DOES: Menu step $60: the table of letters slides to its second page.
; HOW: 8 dots a frame while the count at $20 runs; then the first letter is number 100 and the hand
; goes to the first row. If the second page is there already nothing slides.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C36C4A, $C36C4A)
MenuStepNamePageDown:
    lda.b menu_wait_frames
    beq .J1
    lda.b menu_list_first_row
    bne .J2
    rep #$21
    lda.l menu_line_scroll_table+4
    adc.w #$0008
    sta.l menu_line_scroll_table+4
    sta.l menu_line_scroll_table+7
    sep #$20
    rts
.J1:
    lda.b #$64
    sta.b menu_list_first_row
    stz.b menu_hand_row
.J2:
    lda.b #$5F
    sta.b menu_step
    rts
endif

if !JP
; @routine_jp C3:6C71 MenuStepNamePageUp
; WHAT IT DOES: Menu step $61: the table of letters slides back to its first page.
; HOW: 8 dots a frame while the count at $20 runs; then the first letter is number 0 and the hand
; goes to the last row. If the first page is there already nothing slides.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C36C71, $C36C71)
MenuStepNamePageUp:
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
    lda.b #$09
    sta.b menu_hand_row
.J2:
    lda.b #$5F
    sta.b menu_step
    rts
endif

if !JP
; @routine_jp C3:6C99 MenuNamePageSwitch
; WHAT IT DOES: Changes the page of letters at once when L or R is pressed.
; HOW: Page and scroll together: 100 and $0070, or 0 and $FFD0.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C36C99, $C36C99)
MenuNamePageSwitch:
    lda.b menu_buttons_new
    bit.b #$10
    bne .J1
    bit.b #$20
    beq .J2
.J1:
    jsr.w MenuSoundHand
    lda.b menu_list_first_row
    bne .J3
    lda.b #$64
    sta.b menu_list_first_row
    rep #$20
    lda.w #$0070
    sta.l menu_line_scroll_table+4
    sta.l menu_line_scroll_table+7
    sep #$20
.J2:
    rts
.J3:
    stz.b menu_list_first_row
    rep #$20
    lda.w #$FFD0
    sta.l menu_line_scroll_table+4
    sta.l menu_line_scroll_table+7
    sep #$20
    rts
endif

; @routine C3:65E8 MenuNameEdit
; WHAT IT DOES: Changes the letter at the caret: writes the one under the hand, or erases it, alone
; or together with the one before.
; HOW: What to do: 0 writes, from $80 on erases one, anything else erases
; two. The letters are in the table at D8:E8C8; the page's first letter at $4A is added to the
; hand's number in 8 bits. The US version's table of menu steps names this routine for $60 and $61,
; the steps of the Japanese version's pages, which it never sets.
; WAITS: no.
; Entry: the character's record at $67, the caret at $28; A is what to do. Exit: nothing.
    %at($C365E8, $C36CD0)
MenuNameEdit:
    pha
    jsr.w MenuNameCaretPlace
    pla
    bmi .L1
    beq .L2
    lda.b #$FF
    sta.w record_name_letters,y
    sta.w zero_word+1,y
    rts
.L1:
    lda.b #$FF
    sta.w record_name_letters,y
    rts
.L2:
    tdc
    lda.b menu_hand_number
    clc
    adc.b menu_list_first_row
    tax
    lda.l name_letters,x
    sta.w record_name_letters,y
    rts

; @routine C3:660F MenuNameCaretPlace
; WHAT IT DOES: Finds the letter of the name the caret is on.
; HOW: The record's address plus the caret; the name begins two bytes on.
; WAITS: no.
; Entry: the character's record at $67, the caret at $28. Exit: Y is the sum.
    %at($C3660F, $C36CF7)
MenuNameCaretPlace:
    ldy.b menu_member_record
    lda.b menu_chosen_number
    sta.b menu_scratch_address_1
    stz.b menu_scratch_address_1+1
    rep #$20
    tya
    clc
    adc.b menu_scratch_address_1
    tay
    sep #$20
    rts

; @routine C3:6621 MenuNameCaretBegin
; WHAT IT DOES: Puts the caret behind the name's last letter, or on the sixth if the name is full.
; HOW: Looks for the first $FF.
; WAITS: no.
; Entry: the character's record at $67. Exit: the caret at $28.
    %at($C36621, $C36D09)
MenuNameCaretBegin:
    ldy.b menu_member_record
    ldx.b zero_word
.L1:
    lda.w record_name_letters,y
    cmp.b #$FF
    beq .L2
    iny
    inx
    cpx.w #$0006
    bne .L1
    dex
.L2:
    txa
    sta.b menu_chosen_number
    rts

; @routine C3:6638 MenuNameHand
; WHAT IT DOES: Sets up the hand for the table of letters.
; HOW: A layout in ROM.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C36638, $C36D20)
MenuNameHand:
    ldy.w #ver($6647,$6D2F)
    jmp.w MenuHandLayoutHere

; @routine C3:663E MenuNameHandMove
; WHAT IT DOES: Moves the hand in the table of letters by the buttons.
; HOW: The common mover, then the placing.
; WAITS: for the part of a line outside the picture, before each multiplication.
; Entry: nothing. Exit: nothing.
    %at($C3663E, $C36D26)
MenuNameHandMove:
    jsr.w MenuHandMove

; @routine C3:6641 MenuNameHandPlace
; WHAT IT DOES: Finds the hand's place on the screen in the table of letters.
; HOW: A list of places in ROM.
; WAITS: for the part of a line outside the picture, before each multiplication.
; Entry: nothing. Exit: nothing.
    %at($C36641, $C36D29)
MenuNameHandPlace:
    ldy.w #ver($664C,$6D34)
    jmp.w MenuHandPlaceAcrossFirst

; @routine C3:68A3 MenuNameMarkTask
; WHAT IT DOES: The task of a blinking mark on the naming screen: the caret in the US version, the mark
; of the page of letters in the Japanese one.
; HOW: Two states: begin, then draw. The Japanese caret has a task of its own.
; WAITS: no.
; Entry: A is twice the state. Exit: true: the task goes on.
    %at($C368A3, $C36FCA)
MenuNameMarkTask:
    tax
    jmp.w (MenuNameMarkStateTable,x)

; @routine C3:68AB MenuNameMarkBegin
; WHAT IT DOES: Sets the mark's pictures and place, and draws it for the first time.
; HOW: Moves on to the second state. The US caret stands 64 down, and its place across is found when it is
; drawn; the Japanese mark of the page stands at 144 across and 40 down.
; WAITS: no.
; Entry: $2D is the task's slot. Exit: true: the task goes on.
    %at($C368AB, $C36FD2)
MenuNameMarkBegin:
    ldx.b menu_task_slot
    rep #$20
    lda.w #ver($B452,$7015)
    sta.w menu_task_animation,x
    lda.w #ver($0040,$0090)
if !JP == 0
    sta.w menu_task_down,x
else
    sta.w menu_task_across,x
endif
if !JP == 0
    sep #$20
    stz.w menu_task_across+1,x
    lda.b #$C3
    sta.w menu_task_animation_bank,x
    jsr.w MenuPicturesBegin
    inc.w menu_task_state,x
else
    lda.w #$0028
    sta.w menu_task_down,x
    sep #$20
    lda.b #$C3
    sta.w menu_task_animation_bank,x
    inc.w menu_task_state,x
    jsr.w MenuPicturesBegin
endif

if !JP
; @routine_jp C3:6FF5 MenuNamePageMarkDraw
; WHAT IT DOES: Draws the blinking mark that shows which page of letters is there.
; HOW: One of two lists of pictures, by whether the page's first letter at $4A is 0. For the second page
; only the low byte of the index is set, so that A's high byte is part of it; it is 0 as long as the
; callers leave it so.
; WAITS: no.
; Entry: $2D is the task's slot; A's high byte. Exit: true: the task goes on.
    %at($C36FF5, $C36FF5)
MenuNamePageMarkDraw:
    ldy.b menu_task_slot
    lda.b menu_list_first_row
    beq .J1
    lda.b #$02
    bra .J2
.J1:
    tdc
.J2:
    tax
    rep #$20
    lda.l name_page_mark_lists,x
    sta.w menu_task_animation,y
    sep #$20
    jsr.w MenuTaskDraw
    sec
    rts
endif

if !JP
; @routine_jp C3:702C MenuNameCaretTask
; WHAT IT DOES: The task that shows the blinking caret of the name.
; HOW: Two states: begin, then draw.
; WAITS: no.
; Entry: A is twice the state. Exit: true: the task goes on.
    %at($C3702C, $C3702C)
MenuNameCaretTask:
    tax
    jmp.w (MenuNameCaretStateTable,x)
endif

if !JP
; @routine_jp C3:7034 MenuNameCaretShow
; WHAT IT DOES: Sets the caret's pictures and its place down, and draws it for the first time.
; HOW: 32 down; the place across is found when it is drawn. Moves on to the second state.
; WAITS: no.
; Entry: $2D is the task's slot. Exit: true: the task goes on.
    %at($C37034, $C37034)
MenuNameCaretShow:
    ldx.b menu_task_slot
    rep #$20
    lda.w #$C34E
    sta.w menu_task_animation,x
    lda.w #$0020
    sta.w menu_task_down,x
    sep #$20
    stz.w menu_task_across+1,x
    lda.b #$C3
    sta.w menu_task_animation_bank,x
    jsr.w MenuPicturesBegin
    inc.w menu_task_state,x
endif

; @routine C3:68CB MenuNameCaretDraw
; WHAT IT DOES: Draws the caret at the letter of the name that is next.
; HOW: The place across comes from a list in ROM by the caret at $28: eight dots to a letter, from 120 on.
; WAITS: no.
; Entry: $2D is the task's slot. Exit: true: the task goes on.
    %at($C368CB, $C37054)
MenuNameCaretDraw:
    ldy.b menu_task_slot
    tdc
    lda.b menu_chosen_number
    tax
    lda.l name_caret_places,x
    sta.w menu_task_across,y
    jsr.w MenuTaskDraw
    sec
    rts

; The jump table of MenuNameCaretTask.
if !JP
    %at($C37030, $C37030)
MenuNameCaretStateTable:
    dw lo16(MenuNameCaretShow)
    dw lo16(MenuNameCaretDraw)
endif

; The jump table of MenuNameMarkTask.
    %at($C368A7, $C36FCE)
MenuNameMarkStateTable:
if !JP
    dw lo16(MenuNameMarkBegin)
    dw lo16(MenuNamePageMarkDraw)
else
    dw lo16(MenuNameMarkBegin)
    dw lo16(MenuNameCaretDraw)
endif
