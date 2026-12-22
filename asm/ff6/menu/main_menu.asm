; The main menu: its choices, choosing a member, and the plain fades between two screens.

; @routine C3:1D71 MenuStepFadeOut
; WHAT IT DOES: Menu step $00: begins to fade the picture out.
; HOW: Starts the fading task, 8 frames of it, and goes on to the step that waits for its end.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C31D71, $C31DD7)
MenuStepFadeOut:
    jsr.w MenuFadeOutStart
    ldy.w #$0008
    sty.b menu_wait_frames
    lda.b #$02
    sta.b menu_step
    rts

; @routine C3:1D7E MenuStepFadeIn
; WHAT IT DOES: Menu step $01: begins to fade the picture in.
; HOW: As the fade out, with the other task.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C31D7E, $C31DE4)
MenuStepFadeIn:
    jsr.w MenuFadeInStart
    ldy.w #$0008
    sty.b menu_wait_frames
    lda.b #$02
    sta.b menu_step
    rts

; @routine C3:1D8B MenuStepFadeWait
; WHAT IT DOES: Menu step $02: waits for a fade to end.
; HOW: When $20 has run down, the step that $27 names comes next.
; WAITS: no; it is called once a frame.
; Entry: nothing. Exit: nothing.
    %at($C31D8B, $C31DF1)
MenuStepFadeWait:
    ldy.b menu_wait_frames
    bne .L1
    lda.b menu_step_next
    sta.b menu_step
.L1:
    rts

; @routine C3:1D94 MenuStepMainAgain
; WHAT IT DOES: Menu step $03: goes back from choosing a member to the main menu's own choices.
; HOW: Starts the tasks of the menu's cursor and the pointing hand again, then step $05.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C31D94, $C31DFA)
MenuStepMainAgain:
    lda.b #$00
    ldy.w #lo16(MenuMainHandTask)
    jsr.w MenuTaskStart
    jsr.w MenuHandTaskStart
    lda.b #$05
    sta.b menu_step
    rts

; @routine C3:1DA4 MenuStepMain
; WHAT IT DOES: Menu step $05: the main menu, while one of its choices is to be made.
; HOW: A opens what the cursor stands at. Left goes to the members, to change their order. B
; leaves the menu: the answer for the field is 0, and the whole party's equipment is worked
; out anew.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C31DA4, $C31E0A)
MenuStepMain:
    jsr.w MenuClockFrame
    lda.b menu_buttons_new
    bit.b #$80
    beq .L1
    jmp.w MenuMainChoose
.L1:
    lda.b menu_buttons_new+1
    bit.b #$02
    beq .L2
    jsr.w MenuSoundHand
    jmp.w MenuMainToOrder
.L2:
    lda.b menu_buttons_new+1
    bit.b #$80
    beq .L3
    stz.w menu_answer
    jsr.w MenuSoundHandAlways
    jsr.w MenuPartyGearEffects
    lda.b #$FF
    sta.b menu_step_next
    stz.b menu_step
.L3:
    rts

; @routine C3:1DD2 MenuPartyGearEffects
; WHAT IT DOES: Has the equipment of all in the party worked out anew, as the menu is left.
; HOW: Clears the effects at $11DF that hold for the whole party; each member then adds his own.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C31DD2, $C31E38)
MenuPartyGearEffects:
    stz.w party_worn_effects
    ldx.b zero_word
.L1:
    lda.b menu_party_members,x
    bmi .L2
    phx
    jsl BattleDoorEquipmentStats
    plx
.L2:
    inx
    cpx.w #$0004
    bne .L1
    rts

; @routine C3:1DE8 MenuStepMemberChoose
; WHAT IT DOES: Menu step $06: choosing the member whose skills, equipment, relics or status are to
; be shown.
; HOW: B goes back to the menu's choices. Left, for equipment and relics only, puts a cursor on every
; member, step $37. A takes the member the cursor is at, unless the screen has nothing for
; him; then only the buzzer and a flicker of the picture answer. The screen's first step
; comes from a table by the choice at $25.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C31DE8, $C31E4E)
MenuStepMemberChoose:
    jsr.w MenuClockFrame
    lda.b menu_buttons_new+1
    bit.b #$80
    beq .L1
    jsr.w MenuSoundHandAlways
    lda.b #$05
    trb.b menu_hands_shown
    lda.b #$03
    sta.b menu_step
    rts
.L1:
    lda.b menu_buttons_new+1
    bit.b #$02
    beq .L3
    lda.b menu_main_choice
    cmp.b #$02
    beq .L2
    cmp.b #$03
    bne .L3
.L2:
    jsr.w MenuSoundHand
    lda.b #$06
    trb.b menu_hands_shown
    lda.b #$37
    sta.b menu_step
    lda.b menu_hand_row
    sta.b menu_member_row_kept
    jmp.w MenuAllHandsStart
.L3:
    lda.b menu_buttons_new
    bit.b #$80
    beq .L4
    lda.b menu_hand_number
    sta.b menu_chosen_number
    jmp.w .L5
.L4:
    rts
.L5:
    jsr.w MenuMemberRefused
    bcs .L6
    tdc
    lda.b menu_main_choice
    tax
    lda.l member_screen_steps,x
    sta.b menu_step_next
    stz.b menu_step
    jsr.w MenuSoundChosen
    rts
.L6:
    jsr.w MenuSoundWrong
    jsr.w MenuFlickerStart
    rts

; @routine C3:1E4E MenuMemberRefused
; WHAT IT DOES: Tells whether the screen chosen in the main menu has nothing for the member at $28.
; HOW: Skills need at least one kind he can use. Characters from $0D on have no equipment
; screen, those from $0E on none for relics. All three are closed to who is fallen, petrified or a
; zombie. The status screen is open to everybody.
; WAITS: no.
; Entry: nothing. Exit: carry set if refused.
    %at($C31E4E, $C31EB4)
MenuMemberRefused:
    tdc
    lda.b menu_main_choice
    cmp.b #$01
    beq .L3
    cmp.b #$02
    beq .L1
    cmp.b #$03
    beq .L2
    bra .L7
.L1:
    tdc
    lda.b menu_chosen_number
    asl a
    tax
    rep #$20
    lda.b menu_member_records,x
    sep #$20
    tax
    lda.w zero_word,x
    cmp.b #$0D
    bcs .L6
    bra .L5
.L2:
    tdc
    lda.b menu_chosen_number
    asl a
    tax
    rep #$20
    lda.b menu_member_records,x
    sep #$20
    tax
    lda.w zero_word,x
    cmp.b #$0E
    bcs .L6
    bra .L5
.L3:
    jsr.w MenuSkillsMark
    lda.b #$24
    ldx.b zero_word
.L4:
    cmp.b skill_kind_attributes,x
    bne .L5
    inx
    cpx.w #$0007
    bne .L4
    bra .L6
.L5:
    tdc
    lda.b menu_chosen_number
    asl a
    tax
    rep #$20
    lda.b menu_member_records,x
    sep #$20
    tax
    lda.w menu_send_first_to,x
    and.b #$C2
    bne .L6
    bra .L7
.L6:
    sec
    rts
.L7:
    clc
    rts

; @routine C3:1EB5 MenuStepMembersAll
; WHAT IT DOES: Menu step $37: all members have a cursor, to look at the whole party's equipment.
; HOW: B or right goes back to choosing one, with the cursor where it was: the four cursors go, the single
; one and the hand come again, and the tasks run once out of turn so that the change shows at
; once. A fades out to step $38.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C31EB5, $C31F1B)
MenuStepMembersAll:
    jsr.w MenuClockFrame
    lda.b menu_buttons_new+1
    bit.b #$80
    bne .L1
    lda.b menu_buttons_new+1
    bit.b #$01
    beq .L2
.L1:
    jsr.w MenuSoundHandAlways
    jsr.w MenuMemberPlaces
    jsr.w MenuHandTaskStart
    lda.b #$00
    ldy.w #lo16(MenuMemberHandTask)
    jsr.w MenuTaskStart
    jsr.w MenuTasksRun
    lda.b menu_member_row_kept
    sta.b menu_hand_row
    lda.b #$06
    sta.b menu_step
    lda.b #$08
    trb.b menu_hands_shown
    rts
.L2:
    lda.b menu_buttons_new
    bit.b #$80
    beq .L3
    jsr.w MenuSoundChosen
    stz.b menu_step
    lda.b #$38
    sta.b menu_step_next
    rts
.L3:
    rts
