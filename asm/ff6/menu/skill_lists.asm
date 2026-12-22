; The lists of the skills screen: magic, lores, dances, rages, espers, blitzes and SwdTechs.

; @routine C3:27E2 MenuStepMagicList
; WHAT IT DOES: Step $1A: the player picks a spell. Y changes between showing the magic points a
; spell takes and how far it is learnt; B goes back to the skills; A casts a spell that can be
; cast here.
; HOW: The list and the text beside it are sent by turns. A spell may be cast when its colour in
; the list at $9E09 is $20. X-Zone and Warp leave the menu at once with answer 4 or 3, if bit 0
; or bit 1 of $0201 says that the place can be left so; the magic points are taken off first.
; Any other spell goes on to the choice of a member, with the hand's place noted at $8E and $90
; and the spell's place in the list at $99.
; WAITS: no.
; Entry: carry, which is not used. Exit: nothing.
    %at($C327E2, $C32855)
MenuStepMagicList:
    lda.b #$10
    trb.b menu_mode_flags
    lda.b #$01
    sta.b menu_list_kind
    jsr.w MenuAskLayer1
    lda.w play_time_frames
    ror a
    bcc .L1
    jsr.w MenuAskAlsoLayer3Second
    bra .L2
.L1:
    jsr.w MenuLetterStripAsk
.L2:
    jsr.w MenuListTurnPage
    bcs .L5
    jsr.w MenuMagicHandMove
    jsr.w MenuExplainSpell
    jsr.w MenuMagicCostNow
    lda.b menu_buttons_new+1
    bit.b #$40
    beq .L3
    jsr.w MenuSoundChosen
    lda.b menu_screen_value_2
    eor.b #$FF
    sta.b menu_screen_value_2
    lda.b #$10
    tsb.b menu_mode_flags
    jsr.w MenuMagicList
    jmp.w MenuMagicLines
.L3:
    lda.b menu_buttons_new
    bit.b #$80
    beq .L4
    tdc
    lda.b menu_hand_number
    tax
    lda.l menu_second_list,x
    cmp.b #$20
    bne .L6
    jsr.w MenuSoundChosen
    ldy.b menu_hand_list_column
    sty.b menu_list_place_kept
    lda.b menu_list_first_row
    sta.b menu_list_first_row_kept
    lda.b menu_hand_number
    sta.b menu_screen_value_1
    jsr.w MenuSpellChosen
    cmp.b #$12
    beq .L7
    cmp.b #$2A
    beq .L8
    lda.b #$3A
    sta.b menu_step_next
    stz.b menu_step
    rts
.L4:
    lda.b menu_buttons_new+1
    bit.b #$80
    beq .L5
    jsr.w MenuAskLayer1
    jsr.w MenuListToSkills
.L5:
    rts
.L6:
    jsr.w MenuSoundWrong
    jsr.w MenuFlickerStart
    rts
.L7:
    lda.w menu_operand
    bit.b #$01
    beq .L6
    lda.b #$04
    bra .L9
.L8:
    lda.w menu_operand
    bit.b #$02
    beq .L6
    lda.b #$03
.L9:
    sta.w menu_answer
    jsr.w MenuCasterPay
    lda.b #$FF
    sta.b menu_step_next
    stz.b menu_step
    rts

; @routine C3:288A MenuStepLoreList
; WHAT IT DOES: Step $1B: the player looks through the lores; B goes back to the skills.
; HOW: Turns pages or moves the hand and draws the description.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3288A, $C328FD)
MenuStepLoreList:
    lda.b #$10
    trb.b menu_mode_flags
    lda.b #$02
    sta.b menu_list_kind
    jsr.w MenuAskLayer1
    jsr.w MenuListTurnPage
    bcs .L1
    jsr.w MenuLoreHandMove
    jsr.w MenuExplainLore
    lda.b menu_buttons_new+1
    bit.b #$80
    beq .L1
    jsr.w MenuListToSkills
.L1:
    rts

; @routine C3:28AA MenuStepDanceList
; WHAT IT DOES: Step $1C: the player looks through the dances; B goes back to the skills.
; HOW: Moves the hand; dances have no description.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C328AA, $C3291D)
MenuStepDanceList:
    jsr.w MenuAskLayer1
    jsr.w MenuEightHandMove
    lda.b menu_buttons_new+1
    bit.b #$80
    beq .L1
    jsr.w MenuListToSkills
.L1:
    rts

; @routine C3:28BA MenuStepRageList
; WHAT IT DOES: Step $1D: the player looks through the rages; B goes back to the skills.
; HOW: Turns pages or moves the hand. The two versions have the list in other columns, so each
; calls its own routine for the hand.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C328BA, $C3292D)
MenuStepRageList:
    lda.b #$03
    sta.b menu_list_kind
    jsr.w MenuAskLayer1
    jsr.w MenuListTurnPage
    bcs .L1
if !JP == 0
    jsr.w MenuRageHandMove
else
    jsr.w MenuEsperHandMove
endif
    lda.b menu_buttons_new+1
    bit.b #$80
    beq .L1
    jsr.w MenuListToSkills
.L1:
    rts

; @routine C3:28D3 MenuStepEsperList
; WHAT IT DOES: Step $1E: the player picks an esper to look at; an empty place takes off the one
; the member has. B goes back to the skills.
; HOW: The espers in the list are at $9D89, $FF for an empty place. Step $4D shows one, with its
; number at $99. Taking off writes $FF to the member's record and draws the list again.
; WAITS: one vertical blank when an esper is taken off, to send the new screen; more when one is
; shown.
; Entry: nothing. Exit: nothing.
    %at($C328D3, $C32946)
MenuStepEsperList:
    lda.b #$10
    trb.b menu_mode_flags
    lda.b #$04
    sta.b menu_list_kind
    jsr.w MenuAskLayer1
    jsr.w MenuListTurnPage
    bcs .L3
if !JP == 0
    jsr.w MenuEsperHandMove
else
    jsr.w MenuLoreHandMove
endif
    jsr.w MenuExplainEsper
    lda.b menu_buttons_new
    bit.b #$80
    beq .L2
    jsr.w MenuSoundChosen
    tdc
    lda.b menu_hand_number
    tax
    lda.l menu_list_entries,x
    cmp.b #$FF
    beq .L1
    sta.b menu_screen_value_1
    jsr.w MenuEsperPageOpen
    lda.b #$4D
    sta.b menu_step
    rts
.L1:
    lda.b #$FF
    sta.b menu_scratch_byte_1
    jsr.w MenuEsperPutOn
    jsr.w MenuEsperLines
    jsr.w MenuAskLayer1Second
    jsr.w MenuWaitVblank
    jmp.w MenuAskLayer1
.L2:
    lda.b menu_buttons_new+1
    bit.b #$80
    beq .L3
    lda.b #$08
    trb.b menu_hands_shown
    jsr.w MenuListToSkills
.L3:
    rts

; @routine C3:2929 MenuEsperPutOn
; WHAT IT DOES: Gives the member of the skills screen an esper, or none.
; HOW: Writes the number at $E0 to byte $1E of the record and draws the esper's name anew.
; WAITS: no.
; Entry: the esper at $E0, $FF for none. Exit: carry as the drawing leaves it.
    %at($C32929, $C3299C)
MenuEsperPutOn:
    tdc
    lda.b menu_chosen_number
    asl a
    tax
    ldy.b menu_member_records,x
    lda.b menu_scratch_byte_1
    sta.w menu_send_second_from+1,y
    lda.b menu_scratch_byte_1
    jmp.w MenuSkillsMemberEsper

; @routine C3:293A MenuStepEsperRefused
; WHAT IT DOES: Step $34: leaves the message about an esper that somebody else has on the screen
; for a while, then goes back to the list.
; HOW: When the count at $20 has run out, a line of blanks is written over the message and the
; list is drawn again.
; WAITS: no; the drawing of the list waits for vertical blanks.
; Entry: carry as the caller has it. Exit: nothing.
    %at($C3293A, $C329AD)
MenuStepEsperRefused:
    ldy.b menu_wait_frames
    bne .L1
    ldy.w #ver($2948,$29BB)
if !JP == 0
    jsr.w MenuTextHere
else
    jsr.w MenuFrameTilesOrText
endif
    jmp.w MenuEsperPageClose
.L1:
    rts

; @routine C3:2977 MenuStepBlitzList
; WHAT IT DOES: Step $33: the player looks through the blitzes; B goes back to the skills.
; HOW: Moves the hand and draws the description.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C32977, $C329E1)
MenuStepBlitzList:
    lda.b #$10
    trb.b menu_mode_flags
    jsr.w MenuAskLayer1
    jsr.w MenuEightHandMove
    jsr.w MenuExplainBlitz
    lda.b menu_buttons_new+1
    bit.b #$80
    beq .L1
    jsr.w MenuListToSkills
.L1:
    rts

; @routine C3:298E MenuStepSwdTechList
; WHAT IT DOES: Step $3E: the player looks through the SwdTechs; B goes back to the skills. In
; the Japanese version A on a known one leaves the menu to give it a new name.
; HOW: Moves the hand and draws the description. For the naming the number goes to $0206 and the
; answer $FF to $0205, which makes the menu open again in mode 6. An unknown one, whose number
; in the list has its top bit set, gives the wrong choice sound; B is still looked at then.
; WAITS: no in the US version; the Japanese one waits a vertical blank to clear the texts.
; Entry: nothing. Exit: nothing.
    %at($C3298E, $C329F8)
MenuStepSwdTechList:
    lda.b #$10
    trb.b menu_mode_flags
    jsr.w MenuAskLayer1
    jsr.w MenuEightHandMove
    jsr.w MenuExplainSwordTech
if !JP
    lda.b menu_buttons_new
    bit.b #$80
    beq .L1
    tdc
    lda.b menu_hand_number
    tax
    lda.l menu_list_entries,x
    bmi .J1
    sta.w menu_next_operand
    lda.b #$FF
    sta.w menu_answer
    lda.b #$FF
    sta.b menu_step_next
    stz.b menu_step
    rts
.J1:
    jsr.w MenuSoundWrong
    jsr.w MenuFlickerStart
endif
.L1:
    lda.b menu_buttons_new+1
    bit.b #$80
    beq .L2
if !JP
    jsr.w MenuClearLayer3Second
    jsr.w MenuSkillDescriptionTiles
    jsr.w MenuAskLayer3Second
    jsr.w MenuWaitVblank
endif
    jsr.w MenuListToSkills
.L2:
    rts

; @routine C3:29A5 MenuListToSkills
; WHAT IT DOES: Goes from one of the skill lists back to the choice of skills.
; HOW: Puts the scroll of layers 2 and 3 back to 0, draws the member's panel, and places the hand
; in the row it left ($5E). Step $0A is next.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C329A5, $C32A40)
MenuListToSkills:
    jsr.w MenuSoundHandAlways
    ldy.b zero_word
    sty.b menu_layer2_across
    sty.b menu_layer3_across
    lda.b #$0A
    sta.b menu_step
    jsr.w MenuSkillsDrawMember
    jsr.w MenuSkillsHandLayout
    lda.b menu_member_row_kept
    sta.b menu_hand_row
    jsr.w MenuSkillsHandPlace
    jmp.w MenuPortraitAskAway
