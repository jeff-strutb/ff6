; The skills screen: the seven kinds of skills, and the opening of each one's list.

; @routine C3:1FF4 MenuStepSkills
; WHAT IT DOES: Menu step $0A: the skills screen, while one of the seven kinds is to be chosen.
; HOW: Moves the cursor. B fades out to the main menu, A opens the kind's list, and L and R go to another
; member, for whom this screen opens anew by step $09.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C31FF4, $C3205A)
MenuStepSkills:
    lda.b #$10
    tsb.b menu_mode_flags
    lda.b #$C0
    trb.b menu_hands_shown
    jsr.w MenuSkillsHandMove
    lda.b menu_buttons_new+1
    bit.b #$80
    beq .L1
    jsr.w MenuSoundHandAlways
    lda.b #$04
    sta.b menu_step_next
    stz.b menu_step
    rts
.L1:
    lda.b menu_buttons_new
    bit.b #$80
    beq .L2
    lda.b menu_hand_row
    sta.b menu_member_row_kept
    jmp.w MenuSkillsOpenKind
.L2:
    lda.b #$09
    sta.b menu_scratch_byte_1
if !JP == 0
    bra MenuMemberSwitchSteady
else
    bra MenuMemberSwitch
endif

if !JP == 0
; @routine C3:2022 MenuMemberSwitchSteady
; WHAT IT DOES: Goes to another member with L and R, but not while the picture still flickers in blocks.
; HOW: The upper half of $B5 is the size of the mosaic's blocks. The Japanese version does not look
; at it.
; WAITS: no.
; Entry: the step to go to at $E0. Exit: nothing.
    %at($C32022, $C32022)
MenuMemberSwitchSteady:
    lda.b menu_mosaic
    and.b #$F0
    bne MenuMemberSwitchEnd
endif

; @routine C3:2028 MenuMemberSwitch
; WHAT IT DOES: Goes to the next member with R and to the one before with L, on the screens of one member.
; HOW: Goes round the party's four places until one is taken whose member the screen has something
; for. On the relic screen C3:9EEB is asked first; if it leaves $99 not 0, it has taken
; the matter over and no switch follows.
; WAITS: no.
; Entry: the step that opens the screen anew at $E0. Exit: nothing.
    %at($C32028, $C32088)
MenuMemberSwitch:
    lda.b menu_buttons_new
    bit.b #$10
    beq .L2
    lda.b menu_main_choice
    cmp.b #$03
    bne .L1
    jsr.w MenuRelicLeave
    lda.b menu_screen_value_1
    beq .L1
    jsr.w MenuSoundHand
    rts
.L1:
    tdc
    lda.b menu_chosen_number
    inc a
    and.b #$03
    sta.b menu_chosen_number
    tax
    lda.b menu_party_members,x
    bmi .L1
    jsr.w MenuMemberRefused
    bcs .L1
    lda.b menu_scratch_byte_1
    sta.b menu_step
    jsr.w MenuSoundHand
    rts
.L2:
    lda.b menu_buttons_new
    bit.b #$20
    beq MenuMemberSwitchEnd
    lda.b menu_main_choice
    cmp.b #$03
    bne .L3
    jsr.w MenuRelicLeave
    lda.b menu_screen_value_1
    beq .L3
    jsr.w MenuSoundHand
    rts
.L3:
    tdc
    lda.b menu_chosen_number
    dec a
    and.b #$03
    sta.b menu_chosen_number
    tax
    lda.b menu_party_members,x
    bmi .L3
    jsr.w MenuMemberRefused
    bcs .L3
    lda.b menu_scratch_byte_1
    sta.b menu_step
    jsr.w MenuSoundHand

; @routine C3:2089 MenuMemberSwitchEnd
; WHAT IT DOES: The way out of the switch between members when nothing is to be done.
; HOW: A bare return.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C32089, $C320E9)
MenuMemberSwitchEnd:
    rts

; @routine C3:208A MenuSkillsOpenKind
; WHAT IT DOES: Opens the list of the kind of skill the cursor stands at.
; HOW: The colour its name is written in says if the member can use it. If so, a table of routines
; opens it; if not, the buzzer sounds and the picture flickers.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3208A, $C320EA)
MenuSkillsOpenKind:
    tdc
    lda.b menu_hand_number
    tax
    lda.b skill_kind_attributes,x
    cmp.b #$20
    bne .L1
    jsr.w MenuSoundChosen
    lda.b menu_hand_number
    asl a
    tax
    jmp.w (MenuSkillsOpenTable,x)
.L1:
    jsr.w MenuSoundWrong
    jsr.w MenuFlickerStart
    rts

; @routine C3:20B3 MenuSkillsOpenEspers
; WHAT IT DOES: Opens the list of espers; step $1E comes next.
; HOW: Scroll bar, cursor and list size, then the list itself on the other half of the layers, and a task
; for the mark on the member's own esper.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C320B3, $C32113)
MenuSkillsOpenEspers:
    stz.b menu_list_first_row
    jsr.w MenuListArrowStart
    rep #$20
    lda.w #ver($1000,$1333)
    sta.l menu_task_bar_step,x
    lda.w #ver($0068,$0060)
    sta.l menu_task_bar_begin,x
    sep #$20
if !JP == 0
    jsr.w MenuEsperHandLayout
else
    jsr.w MenuLoreHandLayout
endif
if !JP == 0
    jsr.w MenuEsperHandPlace
else
    jsr.w MenuLoreHandPlace
endif
if !JP == 0
    lda.b #$06
else
    lda.b #$05
endif
    sta.b menu_list_last_first_row
if !JP == 0
    lda.b #$08
else
    lda.b #$09
endif
    sta.b menu_list_page_rows
    lda.b #$02
    sta.b menu_list_columns
    ldy.w #$0100
    sty.b menu_layer2_across
    sty.b menu_layer3_across
    jsr.w MenuEsperDraw
    lda.b #$1E
    sta.b menu_step
    jsr.w MenuEsperHandMark
    rts

; @routine C3:20EE MenuSkillsOpenSwordTech
; WHAT IT DOES: Opens the list of sword techniques; step $3E comes next.
; HOW: The list fits on the screen, so it has no scroll bar.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C320EE, $C3214E)
MenuSkillsOpenSwordTech:
    stz.b menu_list_first_row
    jsr.w MenuEightHandLayout
    jsr.w MenuEightHandPlace
    ldy.w #$0100
    sty.b menu_layer2_across
    sty.b menu_layer3_across
    jsr.w MenuSwordTechDraw
    lda.b #$3E
    sta.b menu_step
    rts

; @routine C3:2105 MenuSkillsOpenBlitz
; WHAT IT DOES: Opens the list of blitzes; step $33 comes next.
; HOW: The list fits on the screen, so it has no scroll bar.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C32105, $C32165)
MenuSkillsOpenBlitz:
    stz.b menu_list_first_row
    jsr.w MenuEightHandLayout
    jsr.w MenuEightHandPlace
    ldy.w #$0100
    sty.b menu_layer2_across
    sty.b menu_layer3_across
    jsr.w MenuBlitzDraw
    lda.b #$33
    sta.b menu_step
    rts

; @routine C3:211C MenuSkillsOpenMagic
; WHAT IT DOES: Opens the list of spells; step $1A comes next.
; HOW: Scroll bar, cursor, list size and list, then the points the spell under the cursor costs. The
; half of the tile map with the list is sent in the next vertical blank.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3211C, $C3217C)
MenuSkillsOpenMagic:
    jsr.w MenuMagicScrollBar
    jsr.w MenuMagicCursor
if !JP == 0
    jsr.w MenuMagicListTwoColumns
else
    jsr.w MenuMagicListThreeColumns
endif
    jsr.w MenuMagicCostNow
    jsr.w MenuAskLayer3Second
    lda.b #$1A
    sta.b menu_step
    rts

; @routine C3:2130 MenuMagicScrollBar
; WHAT IT DOES: Puts the list of spells at its top and starts its scroll bar.
; HOW: The bar's task gets how far it moves for a row and where it begins.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C32130, $C32190)
MenuMagicScrollBar:
    stz.b menu_list_first_row
    jsr.w MenuListArrowStart
    rep #$20
    lda.w #ver($050D,$08BA)
    sta.l menu_task_bar_step,x
    lda.w #ver($0068,$0060)
    sta.l menu_task_bar_begin,x
    sep #$20
    rts

; @routine C3:2148 MenuMagicCursor
; WHAT IT DOES: Puts the cursor on the list of spells.
; HOW: With the cursor setting on "Memory" the place the member's cursor had last time is taken.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C32148, $C321A8)
MenuMagicCursor:
    jsr.w MenuMagicHandLayout
    lda.w config_display
    and.b #$40
    beq .L1
    jsr.w MenuHandRecallMemberList
.L1:
    jmp.w MenuMagicHandPlace

if !JP
; @routine_jp C3:21B8 MenuMagicListThreeColumns
; WHAT IT DOES: Sets the size of the list of spells and draws it: three columns and pages of nine rows.
; HOW: The layers go to the half that holds the list.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C321B8, $C321B8)
MenuMagicListThreeColumns:
    lda.b #$0B
    sta.b menu_list_last_first_row
    lda.b #$09
    sta.b menu_list_page_rows
    lda.b #$03
    sta.b menu_list_columns
    ldy.w #$0100
    sty.b menu_layer2_across
    sty.b menu_layer3_across
    jmp.w MenuMagicDraw
endif

if !JP == 0
; @routine C3:2158 MenuMagicListTwoColumns
; WHAT IT DOES: Sets the size of the list of spells and draws it: two columns and pages of eight rows.
; HOW: The layers go to the half that holds the list.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C32158, $C32158)
MenuMagicListTwoColumns:
    lda.b #$13
    sta.b menu_list_last_first_row
    lda.b #$08
    sta.b menu_list_page_rows
    lda.b #$02
    sta.b menu_list_columns
    ldy.w #$0100
    sty.b menu_layer2_across
    sty.b menu_layer3_across
    jmp.w MenuMagicDraw
endif

; @routine C3:216E MenuSkillsOpenLores
; WHAT IT DOES: Opens the list of lores; step $1B comes next.
; HOW: Scroll bar, cursor and list size, then the list itself. The US version has one column, the Japanese
; two.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3216E, $C321CE)
MenuSkillsOpenLores:
    stz.b menu_list_first_row
    jsr.w MenuListArrowStart
    rep #$20
    lda.w #ver($0600,$2000)
    sta.l menu_task_bar_step,x
    lda.w #ver($0068,$0060)
    sta.l menu_task_bar_begin,x
    sep #$20
    jsr.w MenuLoreHandLayout
    jsr.w MenuLoreHandPlace
if !JP == 0
    lda.b #$10
else
    lda.b #$03
endif
    sta.b menu_list_last_first_row
if !JP == 0
    lda.b #$08
else
    lda.b #$09
endif
    sta.b menu_list_page_rows
if !JP == 0
    lda.b #$01
else
    lda.b #$02
endif
    sta.b menu_list_columns
    ldy.w #$0100
    sty.b menu_layer2_across
    sty.b menu_layer3_across
    jsr.w MenuLoreDraw
    lda.b #$1B
    sta.b menu_step
    rts

; @routine C3:21A6 MenuSkillsOpenRages
; WHAT IT DOES: Opens the list of rages; step $1D comes next.
; HOW: Scroll bar, cursor and list size, then the list itself.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C321A6, $C32206)
MenuSkillsOpenRages:
    stz.b menu_list_first_row
    jsr.w MenuListArrowStart
    rep #$20
    lda.w #ver($00CC,$00CE)
    sta.l menu_task_bar_step,x
    lda.w #ver($0068,$0060)
    sta.l menu_task_bar_begin,x
    sep #$20
if !JP == 0
    jsr.w MenuRageHandLayout
else
    jsr.w MenuEsperHandLayout
endif
    jsr.w MenuRageHandPlace
if !JP == 0
    lda.b #$78
else
    lda.b #$77
endif
    sta.b menu_list_last_first_row
if !JP == 0
    lda.b #$08
else
    lda.b #$09
endif
    sta.b menu_list_page_rows
    lda.b #$02
    sta.b menu_list_columns
    ldy.w #$0100
    sty.b menu_layer2_across
    sty.b menu_layer3_across
    jsr.w MenuRageDraw
    lda.b #$1D
    sta.b menu_step
    rts

; @routine C3:21DE MenuSkillsOpenDances
; WHAT IT DOES: Opens the list of dances; step $1C comes next.
; HOW: The list fits on the screen, so it has no scroll bar.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C321DE, $C3223E)
MenuSkillsOpenDances:
    stz.b menu_list_first_row
    jsr.w MenuEightHandLayout
    jsr.w MenuEightHandPlace
    ldy.w #$0100
    sty.b menu_layer2_across
    sty.b menu_layer3_across
    jsr.w MenuDanceDraw
    lda.b #$1C
    sta.b menu_step
    rts

; The jump table of MenuSkillsOpenKind.
    %at($C320A5, $C32105)
MenuSkillsOpenTable:
    dw lo16(MenuSkillsOpenEspers)
    dw lo16(MenuSkillsOpenMagic)
    dw lo16(MenuSkillsOpenSwordTech)
    dw lo16(MenuSkillsOpenBlitz)
    dw lo16(MenuSkillsOpenLores)
    dw lo16(MenuSkillsOpenRages)
    dw lo16(MenuSkillsOpenDances)
