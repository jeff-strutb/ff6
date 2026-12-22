; The screens for equipment and for relics: windows, words, and what the member wears now.

; @routine C3:9032 MenuEquipScreenDraw
; WHAT IT DOES: Draws the equipment screen.
; HOW: What it shares with the relic screen, the things worn, the labels for head and body, and the
; four options.
; WAITS: for the part of a line outside the picture; the screen is off.
; Entry: the member's place in the party at $28. Exit: carry as the options' words leave it.
    %at($C39032, $C397DB)
MenuEquipScreenDraw:
    jsr.w MenuGearScreenDraw
    jsr.w MenuEquipWornDraw
    lda.b #$2C
    sta.b menu_text_attribute
    ldx.w #ver($A2AE,$AABC)
    ldy.w #$0004
if !JP == 0
    jsr.w MenuTextList
else
    jsr.w MenuTextListTall
endif
    jsr.w MenuEquipOptionsWrite
    jsr.w MenuSendLayer3
    jmp.w MenuEquipSend

; @routine C3:904E MenuEquipOptionsWrite
; WHAT IT DOES: Writes the equipment screen's four options: equip, optimum, remove and empty.
; HOW: A list of four texts.
; WAITS: no.
; Entry: nothing. Exit: carry as the text writer leaves it.
    %at($C3904E, $C397F7)
MenuEquipOptionsWrite:
    lda.b #$20
    sta.b menu_text_attribute
    ldx.w #ver($A2A6,$AAB4)
    ldy.w #$0008
if !JP == 0
    jsr.w MenuTextList
else
    jsr.w MenuTextListTall
endif
    rts

; @routine C3:905C MenuRelicOptionsWrite
; WHAT IT DOES: Writes the relic screen's two options: equip and remove.
; HOW: A list of two texts.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3905C, $C39805)
MenuRelicOptionsWrite:
    lda.b #$20
    sta.b menu_text_attribute
    ldx.w #ver($A2B2,$AAC0)
    ldy.w #$0004
if !JP == 0
    jsr.w MenuTextList
else
    jsr.w MenuTextListTall
endif
    rts

; @routine C3:906A MenuRelicScreenDraw
; WHAT IT DOES: Draws the relic screen.
; HOW: The two relics worn are noted at $B0 and $B1, to see later whether they were changed.
; WAITS: for the part of a line outside the picture; the screen is off.
; Entry: the member's place in the party at $28. Exit: carry as the last tiles leave it.
    %at($C3906A, $C39813)
MenuRelicScreenDraw:
    jsr.w MenuGearScreenDraw
    jsr.w MenuTakeUpChosenMember
    lda.w menu_blank_count,y
    sta.b menu_relic_first_before
    lda.w menu_frame_ready,y
    sta.b menu_relic_second_before
    jsr.w MenuRelicWornDraw
    lda.b #$2C
    sta.b menu_text_attribute
    ldx.w #ver($A2B6,$AAC4)
    ldy.w #$0004
if !JP == 0
    jsr.w MenuTextList
else
    jsr.w MenuTextListTall
endif
    jsr.w MenuRelicOptionsWrite
    jsr.w MenuRelicDescriptionTiles
    jmp.w MenuSendLayer3

; @routine C3:9093 MenuGearScreenDraw
; WHAT IT DOES: Draws what the equipment screen and the relic screen have in common: windows, the
; member's name and portrait, and the labels of the figures.
; HOW: Six window descriptions of four bytes stand in a row in ROM.
; WAITS: no; the screen is off.
; Entry: the member's place in the party at $28. Exit: nothing.
    %at($C39093, $C3983C)
MenuGearScreenDraw:
    jsr.w MenuGearSumsUp
    rep #$20
    lda.w #$0100
    sta.l menu_line_scroll_table+7
    sep #$20
    lda.b #$01
    sta.w BG1SC
    lda.b #$42
    sta.w BG3SC
    jsr.w MenuGearScreenTop
    jsr.w MenuClearLayer2
    jsr.w MenuClearLayer2Second
    ldy.w #ver($947F,$9C6E)
    jsr.w MenuWindowHere
    ldy.w #ver($9483,$9C72)
    jsr.w MenuWindowHere
    ldy.w #ver($9487,$9C76)
    jsr.w MenuWindowHere
    ldy.w #ver($948B,$9C7A)
    jsr.w MenuWindowHere
    ldy.w #ver($948F,$9C7E)
    jsr.w MenuWindowHere
    ldy.w #ver($9493,$9C82)
    jsr.w MenuWindowHere
    jsr.w MenuSendLayer2
    jsr.w MenuClearLayer1
    jsr.w MenuClearLayer1Second
    jsr.w MenuSendLayer1
    jsr.w MenuSendLayer1Second
    jsr.w MenuClearLayer3
    jsr.w MenuClearLayer3Second
    jsr.w MenuGearMemberName
    jsr.w MenuEquipPortraitStart
    lda.b #$2C
    sta.b menu_text_attribute
    ldx.w #ver($A34D,$AB44)
    ldy.w #$001C
    jsr.w MenuTextList
    lda.b #$2C
    sta.b menu_text_attribute
    ldx.w #ver($A369,$AB60)
    ldy.w #$0008
if !JP == 0
    jsr.w MenuTextList
else
    jsr.w MenuTextListTall
endif
    jmp.w MenuSendLayer3

; @routine C3:911B MenuEquipWornDraw
; WHAT IT DOES: Writes the member's figures and what he wears in both hands, on head and body.
; HOW: The Japanese version also writes a list of abilities that relics give.
; WAITS: for the part of a line outside the picture.
; Entry: the member's place in the party at $28. Exit: nothing.
    %at($C3911B, $C398C4)
MenuEquipWornDraw:
    jsr.w MenuEquipHandNames
    lda.b #$20
    sta.b menu_text_attribute
    jsr.w MenuGearFiguresDraw
if !JP == 0
    jsr.w MenuGearAbilitiesNone
else
    jsr.w MenuGearAbilitiesWrite
endif
    jsr.w MenuEquipHandsWrite
    jsr.w MenuEquipHeadWrite
    jmp.w MenuEquipBodyWrite

; @routine C3:9131 MenuRelicWornDraw
; WHAT IT DOES: Writes the member's figures and his two relics.
; HOW: The figures' colour is the plain one.
; WAITS: for the part of a line outside the picture.
; Entry: the member's place in the party at $28. Exit: nothing.
    %at($C39131, $C398DA)
MenuRelicWornDraw:
    lda.b #$20
    sta.b menu_text_attribute
    jsr.w MenuGearFiguresDraw
    jsr.w MenuRelicFirstWrite
    jmp.w MenuRelicSecondWrite

if !JP
; @routine_jp C3:99D6 MenuGearAbilitiesWrite
; WHAT IT DOES: Writes five words about how weapons may be held, the last three of them in the bright
; colour when the member's relics give him the ability.
; HOW: Bits 5, 4 and 3 of $11D8, what the worn things do. Once a word is bright, the ones after it are
; bright too, as the colour is set back only at the end.
; WAITS: no.
; Entry: the colour at $29. Exit: nothing.
    %at($C399D6, $C399D6)
MenuGearAbilitiesWrite:
    ldy.w #$ABD6
    jsr.w MenuFrameTilesOrText
    ldy.w #$ABDF
    jsr.w MenuFrameTilesOrText
    lda.w relic_effects_equipment
    and.b #$20
    beq .J1
    jsr.w MenuGearAbilityColour
    ldy.w #$ABE8
    jsr.w MenuFrameTilesOrText
.J1:
    lda.w relic_effects_equipment
    and.b #$10
    beq .J2
    jsr.w MenuGearAbilityColour
    ldy.w #$ABF1
    jsr.w MenuFrameTilesOrText
.J2:
    lda.w relic_effects_equipment
    and.b #$08
    beq .J3
    jsr.w MenuGearAbilityColour
    ldy.w #$ABFA
    jsr.w MenuFrameTilesOrText
.J3:
    lda.b #$20
    sta.b menu_text_attribute
endif

; @routine C3:922D MenuGearAbilitiesNone
; WHAT IT DOES: Nothing: in the US version all that is left of the list of abilities.
; HOW: It returns.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3922D, $C39A16)
MenuGearAbilitiesNone:
    rts

; @routine C3:922E MenuGearAbilityColour
; WHAT IT DOES: Sets the label colour for an ability the member has; unused in the US version.
; HOW: The letters' attribute at $29.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3922E, $C39A17)
MenuGearAbilityColour:
    lda.b #$2C
    sta.b menu_text_attribute
    rts

; @routine C3:93E5 MenuGearMemberName
; WHAT IT DOES: Writes the member's name; the Japanese version also what he is by calling.
; HOW: Takes up his record and hands the place in the tile map on.
; WAITS: no.
; Entry: his place in the party at $28. Exit: nothing.
    %at($C393E5, $C39BCE)
MenuGearMemberName:
    jsr.w MenuTakeUpChosenMember
    lda.b #$20
    sta.b menu_text_attribute
    ldy.w #ver($7BB7,$7AEF)
if !JP
    jsr.w MenuNameDraw
    ldy.w #$7B6F
else
    jmp.w MenuNameDraw
endif
if !JP
    jmp.w MenuCallingDraw
endif

; @routine C3:93F2 MenuTakeUpChosenMember
; WHAT IT DOES: Takes up the record of the member whose screen is shown.
; HOW: His entry among the four addresses at $6D goes to $67.
; WAITS: no.
; Entry: his place in the party at $28. Exit: Y is the record, also at $67; A twice the place, carry its
; top bit.
    %at($C393F2, $C39BE1)
MenuTakeUpChosenMember:
    tdc
    lda.b menu_chosen_number
    asl a
    tax
    ldy.b menu_member_records,x
    sty.b menu_member_record
    rts

; @routine C3:93FC MenuEquipHandsWrite
; WHAT IT DOES: Writes what the member holds in his two hands.
; HOW: Before each it is found out anew whether both are empty.
; WAITS: for the part of a line outside the picture.
; Entry: his place in the party at $28. Exit: nothing.
    %at($C393FC, $C39BEB)
MenuEquipHandsWrite:
    jsr.w MenuGearHandsEmpty
    ldx.w #ver($7A1B,$79DB)
    jsr.w MenuGearNameAt
    lda.w menu_send_second_from+2,y
    jsr.w MenuBuildGearName
    jsr.w MenuBuiltText
    jsr.w MenuGearHandsEmpty
    ldx.w #ver($7A9B,$7A5B)
    jsr.w MenuGearNameAt
    lda.w menu_wait_frames,y
    jmp.w MenuGearNameWrite

; @routine C3:941D MenuGearHandsEmpty
; WHAT IT DOES: Finds out whether a member has nothing in either hand.
; HOW: Both places must hold $FF.
; WAITS: no.
; Entry: his place in the party at $28. Exit: $E0 is $FF if so, else 0.
    %at($C3941D, $C39C0C)
MenuGearHandsEmpty:
    jsr.w MenuTakeUpChosenMember
    lda.w menu_send_second_from+2,y
    cmp.b #$FF
    bne .L1
    lda.w menu_wait_frames,y
    cmp.b #$FF
    bne .L1
    sta.b menu_scratch_byte_1
    bra .L2
.L1:
    stz.b menu_scratch_byte_1
.L2:
    rts

; @routine C3:9435 MenuEquipHeadWrite
; WHAT IT DOES: Writes what the member wears on his head.
; HOW: Its name, or blanks.
; WAITS: for the part of a line outside the picture.
; Entry: his place in the party at $28. Exit: nothing.
    %at($C39435, $C39C24)
MenuEquipHeadWrite:
    ldx.w #ver($7B1B,$7ADB)
    jsr.w MenuGearNameAt
    stz.b menu_scratch_byte_1
    lda.w menu_wait_frames+1,y
    jmp.w MenuGearNameWrite

; @routine C3:9443 MenuEquipBodyWrite
; WHAT IT DOES: Writes what the member wears on his body.
; HOW: Its name, or blanks.
; WAITS: for the part of a line outside the picture.
; Entry: his place in the party at $28. Exit: nothing.
    %at($C39443, $C39C32)
MenuEquipBodyWrite:
    ldx.w #ver($7B9B,$7B5B)
    jsr.w MenuGearNameAt
    stz.b menu_scratch_byte_1
    lda.w menu_swap_wait,y
    jmp.w MenuGearNameWrite

; @routine C3:9451 MenuRelicFirstWrite
; WHAT IT DOES: Writes the member's first relic.
; HOW: Its name, or blanks.
; WAITS: for the part of a line outside the picture.
; Entry: his place in the party at $28. Exit: nothing.
    %at($C39451, $C39C40)
MenuRelicFirstWrite:
    ldx.w #ver($7B1B,$7ADB)
    jsr.w MenuGearNameAt
    stz.b menu_scratch_byte_1
    lda.w menu_blank_count,y
    jmp.w MenuGearNameWrite

; @routine C3:945F MenuRelicSecondWrite
; WHAT IT DOES: Writes the member's second relic.
; HOW: Its name, or blanks.
; WAITS: for the part of a line outside the picture.
; Entry: his place in the party at $28. Exit: nothing.
    %at($C3945F, $C39C4E)
MenuRelicSecondWrite:
    ldx.w #ver($7B9B,$7B5B)
    jsr.w MenuGearNameAt
    stz.b menu_scratch_byte_1
    lda.w menu_frame_ready,y
    jmp.w MenuGearNameWrite

; @routine C3:946D MenuGearNameAt
; WHAT IT DOES: Sets where the name of a thing worn is to stand, and takes up the member.
; HOW: The place heads the text at $7E:9E89.
; WAITS: no.
; Entry: X is the place in the tile map. Exit: Y is the member's record, carry clear.
    %at($C3946D, $C39C5C)
MenuGearNameAt:
    rep #$20
    txa
    sta.l menu_built_text
    sep #$20
    jmp.w MenuTakeUpChosenMember

; @routine C3:9479 MenuGearNameWrite
; WHAT IT DOES: Writes the name of a thing worn, or blanks.
; HOW: Puts the text together and writes it.
; WAITS: for the part of a line outside the picture.
; Entry: A is the item; $E0 whether both hands are empty; the place at $7E:9E89. Exit: nothing.
    %at($C39479, $C39C68)
MenuGearNameWrite:
    jsr.w MenuBuildGearName
    jmp.w MenuBuiltText

; @routine C3:960C MenuGearScreenTop
; WHAT IT DOES: Shows the upper part of the screen's map, with the options.
; HOW: Writes a text over the options' line and sets the second layer's place across to 0.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3960C, $C39DFB)
MenuGearScreenTop:
    jsr.w MenuTextHeadingBlank
    ldy.b zero_word
    sty.b menu_layer2_across
    rts

; @routine C3:9614 MenuGearScreenOther
; WHAT IT DOES: Shows the other half of the second layer, whose top window has no options.
; HOW: Writes a text over the options' line, sets the layer's place across to 256 and the label colour.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C39614, $C39E03)
MenuGearScreenOther:
    jsr.w MenuTextHeadingBlank
    ldy.w #$0100
    sty.b menu_layer2_across
    lda.b #$2C
    sta.b menu_text_attribute
    rts

; @routine C3:9621 MenuStepEquipOptions
; WHAT IT DOES: Step $36: the hand is on the equipment screen's options. A takes one, B goes back to the
; main menu.
; HOW: Otherwise the common routine looks for a change to another member; step $35 would draw the
; screen for him.
; WAITS: for the part of a line outside the picture.
; Entry: nothing. Exit: the next step at $26 and $27 if there is another.
    %at($C39621, $C39E10)
MenuStepEquipOptions:
    jsr.w MenuGearScreenTop
    jsr.w MenuEquipOptionsWrite
    jsr.w MenuEquipOptionsHandMove
    lda.b menu_buttons_new
    bit.b #$80
    beq .L1
    jsr.w MenuSoundChosen
    bra MenuEquipChoice
.L1:
    lda.b menu_buttons_new+1
    bit.b #$80
    beq .L2
    jsr.w MenuSoundHandAlways
    jsr.w MenuGearSumsUp
    lda.b #$04
    sta.b menu_step_next
    stz.b menu_step
    rts
.L2:
    lda.b #$35
    sta.b menu_scratch_byte_1
if !JP == 0
    jmp.w MenuMemberSwitchSteady
else
    jmp.w MenuMemberSwitch
endif
