; The hand in the main menu's list, the one beside the party members, and the blinking hand that
; stays on a first choice.

; @routine C3:2EEB MenuEsperHandMark
; WHAT IT DOES: Starts a hand that stays on the first choice of the skills, Espers, while the
; list of espers is open.
; HOW: The task of the hands that stand beside members, in group 2, at $38 across and $36 down.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C32EEB, $C32F86)
MenuEsperHandMark:
    lda.b #$02
    ldy.w #lo16(MenuAllHandsTask)
    jsr.w MenuTaskStart
    rep #$20
    lda.w #$0038
    sta.l menu_task_across,x
    lda.w #$0036
    sta.l menu_task_down,x
    sep #$20
    rts

; @routine C3:2F06 MenuChosenHandStart
; WHAT IT DOES: Leaves a blinking hand where the hand is now, two dots to the right.
; HOW: The task at C3:07FF, in group 2.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C32F06, $C32FA1)
MenuChosenHandStart:
    lda.b #$02
    ldy.w #lo16(MenuChosenHandTask)
    jsr.w MenuTaskStart
    rep #$20
    lda.b menu_hand_place_x
    inc a
    inc a
    sta.l menu_task_across,x
    lda.b menu_hand_place_y
    sta.l menu_task_down,x
    sep #$20
    rts

; @routine C3:2F21 MenuChosenHandStartAbove
; WHAT IT DOES: Leaves a blinking hand where the hand is now, four dots to the right and four up,
; so that both can be seen.
; HOW: The task at C3:07FF, in group 1.
; WAITS: no.
; Entry: nothing. Exit: X is the task.
    %at($C32F21, $C32FBC)
MenuChosenHandStartAbove:
    lda.b #$01
    ldy.w #lo16(MenuChosenHandTask)
    jsr.w MenuTaskStart
    rep #$20
    lda.b menu_hand_place_x
    clc
    adc.w #$0004
    sta.l menu_task_across,x
    lda.b menu_hand_place_y
    sec
    sbc.w #$0004
    sta.l menu_task_down,x
    sep #$20
    rts

; @routine C3:2F42 MenuMainHandTask
; WHAT IT DOES: Task: moves the hand in the main menu's list.
; HOW: Jump table of two states.
; WAITS: no.
; Entry: A is twice the state. Exit: carry set while the task goes on.
    %at($C32F42, $C32FDD)
MenuMainHandTask:
    tax
    jmp.w (MenuMainHandStateTable,x)

; @routine C3:2F4A MenuMainHandBegin
; WHAT IT DOES: First state of the main menu's hand: puts it on its first place, or on the one
; it had last time when the cursor setting is on memory.
; HOW: Sets bit 1 of $46, which keeps the task going, moves on to the next state and runs it.
; WAITS: no.
; Entry: the task at $2D. Exit: as MenuMainHandMove.
    %at($C32F4A, $C32FE5)
MenuMainHandBegin:
    ldx.b menu_task_slot
    lda.b #$02
    tsb.b menu_hands_shown
    inc.w menu_task_state,x
    ldy.w #ver($2F85,$3020)
    jsr.w MenuHandLayoutHere
    lda.w config_display
    and.b #$40
    beq .L1
    ldy.w menu_main_hand_place
    sty.b menu_hand_column
.L1:
    ldy.w #ver($2F8A,$3025)
    jsr.w MenuHandPlaceAcrossFirst

; @routine C3:2F6B MenuMainHandMove
; WHAT IT DOES: Second state of the main menu's hand: moves it by the buttons and remembers
; where it stands.
; HOW: Goes on while bit 1 of $46 is set. The place is kept at $022B.
; WAITS: no.
; Entry: nothing. Exit: carry clear ends the task, set keeps it.
    %at($C32F6B, $C33006)
MenuMainHandMove:
    lda.b menu_hands_shown
    bit.b #$02
    beq .L1
    ldx.b menu_task_slot
    jsr.w MenuHandMove
    ldy.w #ver($2F8A,$3025)
    jsr.w MenuHandPlaceAcrossFirst
    ldy.b menu_hand_column
    sty.w menu_main_hand_place
    sec
    rts
.L1:
    clc
    rts

; @routine C3:2F98 MenuMemberPlaces
; WHAT IT DOES: Prepares the places a hand can take beside the party members.
; HOW: Copies them all from ROM, then puts 0 for the X of each place in the party that is empty.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C32F98, $C33033)
MenuMemberPlaces:
    jsr.w MenuMemberPlacesCopy
    tdc
    tax
    tay
.L1:
    lda.w menu_party_members,x
    bpl .L2
    phx
    txa
    asl a
    tax
    stz.b menu_all_hands_places,x
    plx
.L2:
    inx
    cpx.w #$0004
    bne .L1
    rts

; @routine C3:2FB1 MenuMemberPlacesCopy
; WHAT IT DOES: Copies the layout and the places of the hand beside the members to work RAM.
; HOW: 13 bytes from C3:3042 to $80: five for the layout, then X and Y of four places.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C32FB1, $C3304C)
MenuMemberPlacesCopy:
    ldx.b zero_word
.L1:
    lda.l member_hand_places,x
    sta.b menu_member_hand_layout,x
    inx
    cpx.w #$000D
    bne .L1
    rts

; @routine C3:2FC0 MenuMemberHandTask
; WHAT IT DOES: Task: moves the hand beside the party members.
; HOW: Jump table of two states.
; WAITS: no.
; Entry: A is twice the state. Exit: carry set while the task goes on.
    %at($C32FC0, $C3305B)
MenuMemberHandTask:
    tax
    jmp.w (MenuMemberHandStateTable,x)

; @routine C3:2FC8 MenuMemberHandBegin
; WHAT IT DOES: First state of the hand beside the members: puts it beside the first member, or
; the one it was at last time when the cursor setting is on memory.
; HOW: Sets bits 2 and 4 of $46 and moves on to the next state. A remembered place where nobody
; stands any more, whose X is 0, is given up for the first member's. On the screens where
; something is used on a member nothing is remembered.
; WAITS: no.
; Entry: the task at $2D. Exit: carry set, which keeps the task.
    %at($C32FC8, $C33063)
MenuMemberHandBegin:
    ldx.b menu_task_slot
    lda.b #$14
    tsb.b menu_hands_shown
    inc.w menu_task_state,x
    jsr.w MenuMemberHandLayout
    lda.b menu_mode_flags
    bit.b #$40
    bne .L1
    lda.w config_display
    and.b #$40
    beq .L1
    ldy.w menu_party_hand_place
    sty.b menu_hand_column
.L1:
    jsr.w MenuMemberHandPlace
    lda.b menu_hand_place_x
    bne .L2
    jsr.w MenuMemberHandLayout
    jsr.w MenuMemberHandPlace
.L2:
    sec
    rts

; @routine C3:2FF5 MenuMemberHandLayout
; WHAT IT DOES: Takes up the layout of the hand beside the members and puts the hand at the
; first member there is.
; HOW: The layout is read twice: first with the program's bank, which is wrong for a list in
; work RAM, then with bank 0, which puts everything right.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C32FF5, $C33090)
MenuMemberHandLayout:
    ldy.w #$0080
    jsr.w MenuHandLayoutHere
    ldy.w #$0080
    lda.b #$00
    sta.b menu_scratch_bank_2
    jsr.w MenuHandLayout
    jmp.w MenuHandFirstMember

; @routine C3:3008 MenuMemberHandPlace
; WHAT IT DOES: Works out where the hand beside the members is drawn.
; HOW: Points $E7 at the places in work RAM.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C33008, $C330A3)
MenuMemberHandPlace:
    ldy.w #$0085
    sty.b menu_scratch_address_1
    lda.b #$00
    sta.b menu_scratch_bank_1
    jmp.w MenuHandPlaceAcrossAgain

; @routine C3:3014 MenuMemberHandMove
; WHAT IT DOES: Second state of the hand beside the members: moves it by the buttons, past the
; places where nobody stands.
; HOW: Goes on while bit 2 of $46 is set and moves while bit 4 is. It moves again as long as the
; place's X is 0, with the same buttons. The place it had before is kept at $022D.
; WAITS: no.
; Entry: nothing. Exit: carry clear ends the task, set keeps it.
    %at($C33014, $C330AF)
MenuMemberHandMove:
    lda.b menu_mode_flags
    bit.b #$40
    bne .L1
    ldy.b menu_hand_column
    sty.w menu_party_hand_place
.L1:
    lda.b menu_hands_shown
    bit.b #$04
    beq .L4
    bit.b #$10
    beq .L3
    ldx.b menu_task_slot
.L2:
    jsr.w MenuHandMove
    ldy.w #$0085
    sty.b menu_scratch_address_1
    lda.b #$00
    sta.b menu_scratch_bank_1
    jsr.w MenuHandPlaceAcrossAgain
    lda.b menu_hand_place_x
    beq .L2
.L3:
    sec
    rts
.L4:
    clc
    rts

; The jump table of MenuMainHandTask.
    %at($C32F46, $C32FE1)
MenuMainHandStateTable:
    dw lo16(MenuMainHandBegin)
    dw lo16(MenuMainHandMove)

; The jump table of MenuMemberHandTask.
    %at($C32FC4, $C3305F)
MenuMemberHandStateTable:
    dw lo16(MenuMemberHandBegin)
    dw lo16(MenuMemberHandMove)
