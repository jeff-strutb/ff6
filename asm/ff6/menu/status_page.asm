; The status screen: its windows and words, a character's figures, and the look at someone who is
; being put into a party.

; @routine C3:5D05 MenuStatusDraw
; WHAT IT DOES: Draws the whole status screen of the chosen member and starts his portrait.
; HOW: Windows, the choice of commands, words, figures, then all maps to video memory.
; WAITS: no; the screen is off.
; Entry: the member's place in the party at $28. Exit: nothing.
    %at($C35D05, $C36362)
MenuStatusDraw:
    jsr.w MenuStatusWindows
    jsr.w MenuCommandChoiceDraw
    jsr.w MenuStatusWords
    jsr.w MenuStatusMember
    jsr.w MenuStatusSend
    jmp.w MenuStatusPortraitStart

; @routine C3:5D17 MenuStatusWindows
; WHAT IT DOES: Empties the maps the status screen uses and draws its three windows.
; HOW: One screen of layer 1, the fourth of layer 1, four of layer 3; the windows are on layer 2.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C35D17, $C36374)
MenuStatusWindows:
    jsr.w MenuClearLayer1
    jsr.w MenuClearLayer1Fourth
    jsr.w MenuClearLayer3
    jsr.w MenuClearLayer3Second
    jsr.w MenuClearLayer3Third
    jsr.w MenuClearLayer3Fourth
    ldy.w #ver($5F81,$65D7)
    jsr.w MenuWindowHere
    ldy.w #ver($5F79,$65CF)
    jsr.w MenuWindowHere
    ldy.w #ver($5F7D,$65D3)
    jsr.w MenuWindowHere
    rts

; @routine C3:5D3C MenuStatusWords
; WHAT IT DOES: Writes all the fixed words of the status screen.
; HOW: The plain and grey ones, then the titles.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C35D3C, $C36399)
MenuStatusWords:
    jsr.w MenuStatusWordsPlain
    bra MenuStatusWordsTitles

; @routine C3:5D41 MenuStatusWordsPlain
; WHAT IT DOES: Writes the small words of the status screen: four in the plain colour, three in
; the second one.
; HOW: Two lists of texts.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C35D41, $C3639E)
MenuStatusWordsPlain:
    lda.b #$20
    sta.b menu_text_attribute
    ldx.w #ver($645B,$6A9E)
    ldy.w #$0008
    jsr.w MenuTextList
    lda.b #$24
    sta.b menu_text_attribute
    ldx.w #ver($6455,$6A98)
    ldy.w #$0006
    jsr.w MenuTextList
    rts

; @routine C3:5D5C MenuStatusWordsTitles
; WHAT IT DOES: Writes the names of the figures on the status screen.
; HOW: Two lists of texts; the Japanese version's second one has voicing marks above the letters.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C35D5C, $C363B9)
MenuStatusWordsTitles:
    lda.b #$2C
    sta.b menu_text_attribute
    ldx.w #ver($6437,$6A80)
    ldy.w #ver($001E,$0018)
    jsr.w MenuTextList
    lda.b #$2C
    sta.b menu_text_attribute
    ldx.w #ver($6463,$6AA6)
    ldy.w #$000C
if !JP == 0
    jsr.w MenuTextList
else
    jsr.w MenuTextListTall
endif
    rts

; @routine C3:5D77 MenuStatusSend
; WHAT IT DOES: Sends the status screen's maps to video memory at once.
; HOW: Two screens of layer 2, two of layer 1, four of layer 3.
; WAITS: no; the screen is off.
; Entry: nothing. Exit: nothing.
    %at($C35D77, $C363D4)
MenuStatusSend:
    jsr.w MenuSendLayer2
    jsr.w MenuSendLayer1
    jsr.w MenuSendLayer3
    jmp.w MenuSendLayer3Third

; @routine C3:5D83 MenuStatusRedraw
; WHAT IT DOES: Shows another member on the open status screen.
; HOW: Words and figures again, the old portrait sent away and the new one started, then the maps
; of layers 1 and 3 are sent at one vertical blank and the second screen of layer 3 at the next.
; WAITS: for two vertical blanks.
; Entry: the member's place in the party at $28. Exit: nothing.
    %at($C35D83, $C363E0)
MenuStatusRedraw:
    jsr.w MenuStatusWordsPlain
    jsr.w MenuStatusMember
    jsr.w MenuStatusPortraitChange
    ldy.w #$0000
    sty.b menu_send_first_to
    ldy.w #$3849
    sty.b menu_send_first_from
    ldy.w #$0800
    sty.b menu_send_first_size
    ldy.w #$4000
    sty.b menu_send_second_to
    ldy.w #$7849
    sty.b menu_send_second_from
    ldy.w #$0800
    sty.b menu_send_second_size
    jsr.w MenuTasksRun
    jsr.w MenuWaitVblank
    ldy.b zero_word
    sty.b menu_send_second_to
    ldy.w #$4800
    sty.b menu_send_first_to
    ldy.w #$8849
    sty.b menu_send_first_from
    jmp.w MenuWaitVblank

; @routine C3:5F8D MenuStatusMember
; WHAT IT DOES: Fills in the figures of the chosen party member.
; HOW: Jump table by his place in the party.
; WAITS: no.
; Entry: the place at $28. Exit: nothing.
    %at($C35F8D, $C365E3)
MenuStatusMember:
    tdc
    lda.b menu_chosen_number
    asl a
    tax
    jmp.w (MenuStatusMemberTable,x)

; @routine C3:5F9D MenuStatusMemberFirst
; WHAT IT DOES: Fills in the figures of the first party member.
; HOW: His record's address goes to $67.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C35F9D, $C365F3)
MenuStatusMemberFirst:
    ldx.b menu_member_records
    stx.b menu_member_record
    tdc
    lda.b menu_party_members
    jmp.w MenuStatusFigures

; @routine C3:5FA7 MenuStatusMemberSecond
; WHAT IT DOES: Fills in the figures of the second party member.
; HOW: As for the first.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C35FA7, $C365FD)
MenuStatusMemberSecond:
    ldx.b menu_member_records+2
    stx.b menu_member_record
    tdc
    lda.b menu_party_members+1
    jmp.w MenuStatusFigures

; @routine C3:5FB1 MenuStatusMemberThird
; WHAT IT DOES: Fills in the figures of the third party member.
; HOW: As for the first.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C35FB1, $C36607)
MenuStatusMemberThird:
    ldx.b menu_member_records+4
    stx.b menu_member_record
    tdc
    lda.b menu_party_members+2
    jmp.w MenuStatusFigures

; @routine C3:5FBB MenuStatusMemberFourth
; WHAT IT DOES: Fills in the figures of the fourth party member.
; HOW: As for the first.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C35FBB, $C36611)
MenuStatusMemberFourth:
    ldx.b menu_member_records+6
    stx.b menu_member_record
    tdc
    lda.b menu_party_members+3

; @routine C3:5FC2 MenuStatusFigures
; WHAT IT DOES: Fills in a character's figures: vigor, speed, stamina, magic power, battle power,
; defence, evasion, magic defence, magic evasion, name, esper, commands, level and points,
; experience and what is missing to the next level, and what ails him.
; HOW: The battle code works out the figures with everything worn, at $11A0 to $11BB. Battle power
; is the sum of both hands. The US version also loads the place of a word it no longer writes and
; calls an empty routine; the Japanese one writes it. At the end all tasks run once, for a first
; list of sprites.
; WAITS: no.
; Entry: A is the character's number, his record at $67. Exit: nothing.
    %at($C35FC2, $C36618)
MenuStatusFigures:
    jsl BattleDoorEquipmentStats
    ldy.b menu_member_record
    jsr.w MenuEquipNoteHands
    lda.b #$20
    sta.b menu_text_attribute
    lda.w worn_vigor
    jsr.w MenuNumberByte
    ldx.w #$7EE1
    jsr.w MenuDigitsThree
    lda.w worn_speed
    jsr.w MenuNumberByte
    ldx.w #$7F61
    jsr.w MenuDigitsThree
    lda.w worn_stamina
    jsr.w MenuNumberByte
    ldx.w #$7FE1
    jsr.w MenuDigitsThree
    lda.w worn_magic_power
    jsr.w MenuNumberByte
    ldx.w #$8861
    jsr.w MenuDigitsThree
    jsr.w MenuGearPowerNew
    lda.w power_first_hand
    clc
    adc.w power_second_hand
    sta.b menu_scratch_word_2
    tdc
    adc.b #$00
    sta.b menu_scratch_word_2+1
    jsr.w MenuNumberWord
    ldx.w #$7E7D
    jsr.w MenuDigitsLastThreeOfFive
    lda.w worn_defence
    jsr.w MenuNumberByte
    ldx.w #$7EFD
    jsr.w MenuDigitsThree
    lda.w worn_evasion
    jsr.w MenuNumberByte
    ldx.w #$7F7D
    jsr.w MenuDigitsThree
    lda.w worn_magic_defence
    jsr.w MenuNumberByte
    ldx.w #$7FFD
    jsr.w MenuDigitsThree
    lda.w worn_magic_evasion
    jsr.w MenuNumberByte
    ldx.w #$887D
    jsr.w MenuDigitsThree
    ldy.w #ver($398F,$394F)
    jsr.w MenuNameDraw
    ldy.w #ver($399D,$395D)
if !JP == 0
    jsr.w MenuCallingDrawNothing
else
    jsr.w MenuCallingDraw
endif
if !JP == 0
    ldy.w #$39B1
else
    ldy.w #$3971
endif
    jsr.w MenuEsperNameDraw
    jsr.w MenuStatusCommands
    lda.b #$20
    sta.b menu_text_attribute
    ldx.w #ver($6096,$66EC)
    jsr.w MenuVitals
    ldx.b menu_member_record
    lda.w menu_sprite_bits_place+1,x
    sta.b menu_scratch_word_1
    lda.w menu_send_first_size,x
    sta.b menu_scratch_word_1+1
    lda.w menu_send_first_size+1,x
    sta.b menu_scratch_word_2
    jsr.w MenuNumberLong
    ldx.w #$7CD7
    jsr.w MenuDigitsEight
    jsr.w MenuExperienceMissing
    jsr.w MenuNumberLong
    ldx.w #$7DD7
    jsr.w MenuDigitsEight
    stz.b ending_names_end
    jsr.w MenuTasksRun
    jmp.w MenuStatusAilments

; @routine C3:60A0 MenuExperienceMissing
; WHAT IT DOES: Works out how much experience a character still needs for his next level.
; HOW: The sum for the next level minus his own at record + $11, 24 bits. At level 99 it is 0.
; WAITS: no.
; Entry: the character's record at $67. Exit: the number at $F1 to $F3.
    %at($C360A0, $C366F6)
MenuExperienceMissing:
    ldx.b menu_member_record
    tdc
    lda.w menu_buttons_new,x
    cmp.b #$63
    beq .L1
    jsr.w MenuExperienceForLevel
    ldx.b menu_member_record
    sec
    lda.b menu_scratch_word_1
    sbc.w menu_sprite_bits_place+1,x
    sta.b menu_scratch_word_1
    rep #$20
    lda.b menu_scratch_word_1+1
    sbc.w menu_send_first_size,x
    sta.b menu_scratch_word_1+1
    sep #$20
    rts
.L1:
    tdc
    tax
    stx.b menu_scratch_word_1
    stz.b menu_scratch_word_2
    rts

; @routine C3:60CA MenuExperienceForLevel
; WHAT IT DOES: Works out the experience that a level's successor takes, from the beginning.
; HOW: Adds the words of the table at ED:8220, one for each level so far, and multiplies by 8.
; WAITS: no.
; Entry: A is the present level, not 0. Exit: the number at $F1 to $F4.
    %at($C360CA, $C36720)
MenuExperienceForLevel:
    asl a
    sta.b menu_scratch_address_2
    tdc
    tax
    stx.b menu_scratch_word_1
    stx.b menu_scratch_word_2
    stz.b menu_scratch_address_2+1
.L1:
    clc
    lda.l level_experience,x
    adc.b menu_scratch_word_1
    sta.b menu_scratch_word_1
    inx
    lda.l level_experience,x
    adc.b menu_scratch_word_1+1
    sta.b menu_scratch_word_1+1
    tdc
    adc.b menu_scratch_word_2
    sta.b menu_scratch_word_2
    inx
    cpx.b menu_scratch_address_2
    bne .L1
    rep #$20
    asl.b menu_scratch_word_1
    rol.b menu_scratch_word_2
    asl.b menu_scratch_word_1
    rol.b menu_scratch_word_2
    asl.b menu_scratch_word_1
    rol.b menu_scratch_word_2
    sep #$20
    rts

; @routine C3:631D MenuStepLookOpen
; WHAT IT DOES: Menu step $42: opens the status screen of a character who is not in the party, to
; look at while parties are put together.
; HOW: The menu's mode at $0200 is put aside at $22 and is 0 meanwhile. The line effect of channel 6
; is stopped, that of the status screen set up. The fade in leads to step $43.
; WAITS: for a vertical blank, at the end.
; Entry: the character at $C9. Exit: nothing.
    %at($C3631D, $C36966)
MenuStepLookOpen:
    jsr.w MenuScreenOff
    lda.w menu_request
    sta.b menu_swap_wait
    stz.w menu_request
    stz.b menu_main_choice
    lda.b #$40
    trb.b menu_table_channels
    jsr.w MenuStatusLineEffect
    jsr.w MenuLookDraw
    lda.b #$01
    sta.b menu_step
    lda.b #$43
    sta.b menu_step_next
    jmp.w MenuScreenOn

; @routine C3:633F MenuStepLook
; WHAT IT DOES: Menu step $43: the status screen stays until the player cancels.
; HOW: Button B fades out to the step at $4C and gives $0200 its mode back.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3633F, $C36988)
MenuStepLook:
    lda.b menu_buttons_new+1
    bit.b #$80
    beq .L1
    jsr.w MenuSoundHandAlways
    lda.b menu_step_after_status
    sta.b menu_step_next
    stz.b menu_step
    lda.b menu_swap_wait
    sta.w menu_request
.L1:
    rts

; @routine C3:6354 MenuLookDraw
; WHAT IT DOES: Draws the status screen of a character who is not in the party, with his portrait.
; HOW: As the usual one, but the portrait's place across comes from his own flags, and its picture
; is the one loaded for the first place in the party.
; WAITS: no; the screen is off.
; Entry: the character at $C9. Exit: as MenuStatusPortraitPicture.
    %at($C36354, $C3699D)
MenuLookDraw:
    jsr.w MenuStatusWindows
    jsr.w MenuStatusWords
    jsr.w MenuLookTakeCharacter
    jsr.w MenuStatusFigures
    jsr.w MenuStatusSend
    jsr.w MenuStatusPortraitTask
    phb
    lda.b #$7E
    pha
    plb
    tdc
    lda.b menu_chosen_number
    tay
    jsr.w MenuLookPortraitPlace
    tdc
    tay
    jsr.w MenuStatusPortraitPicture
    plb
    rts

; @routine C3:6379 MenuLookTakeCharacter
; WHAT IT DOES: Takes up the character to be looked at.
; HOW: His number goes to $28 and his record's address, from a table in ROM, to $67.
; WAITS: no.
; Entry: the character at $C9. Exit: A is his number.
    %at($C36379, $C369C2)
MenuLookTakeCharacter:
    tdc
    lda.b ending_ground_sine
    sta.b menu_chosen_number
    asl a
    tax
    rep #$20
    lda.l character_record_addresses,x
    sta.b menu_member_record
    sep #$20
    tdc
    lda.b ending_ground_sine
    rts

; The jump table of MenuStatusMember.
    %at($C35F95, $C365EB)
MenuStatusMemberTable:
    dw lo16(MenuStatusMemberFirst)
    dw lo16(MenuStatusMemberSecond)
    dw lo16(MenuStatusMemberThird)
    dw lo16(MenuStatusMemberFourth)
