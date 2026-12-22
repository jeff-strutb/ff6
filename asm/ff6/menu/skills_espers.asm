; The list of espers on the skills screen, and the page that shows what one of them teaches.

; @routine C3:5452 MenuEsperDraw
; WHAT IT DOES: Draws the list of espers with its heading.
; HOW: Clears layer 1's first map, writes the lines, then the heading, and has the vertical blank
; send the second map of layer 3.
; WAITS: for the part of a line outside the picture.
; Entry: carry, without effect. Exit: nothing.
    %at($C35452, $C35AAC)
MenuEsperDraw:
    jsr.w MenuClearLayer1
    lda.b #$20
    sta.b menu_text_attribute
    jsr.w MenuEsperLines
    lda.b #$2C
    sta.b menu_text_attribute
    ldy.w #ver($5CA7,$6309)
if !JP == 0
    jsr.w MenuTextHere
else
    jsr.w MenuFrameTilesOrText
endif
    jsr.w MenuStatusPortraitStart
    jmp.w MenuAskLayer3Second

; @routine C3:546C MenuEsperLines
; WHAT IT DOES: Writes the lines of the esper list that are on the screen.
; HOW: Eight lines, Japanese nine; each is two rows of the map, which goes round after 32.
; WAITS: for the part of a line outside the picture.
; Entry: carry, without effect; the first row at $4A. Exit: carry as the last
; text leaves it.
    %at($C3546C, $C35AC6)
MenuEsperLines:
    jsr.w MenuEsperList
    jsr.w MenuListFirstRow
    ldy.w #ver($0008,$0009)
.L1:
    phy
    jsr.w MenuEsperLine
    lda.b menu_scratch_row
    inc a
    inc a
    and.b #$1F
    sta.b menu_scratch_row
    ply
    dey
    bne .L1
    rts

; @routine C3:5486 MenuEsperList
; WHAT IT DOES: Lists the espers the party owns, in the order the menu shows them.
; HOW: The 32 bits from $1A69 become the esper's number or $FF at $7E:9DED. Each of the 27 is then
; put at its place in the list at $7E:9D89, which the table D1:F9B5 has, counted from 1.
; WAITS: no.
; Entry: carry, which is only turned through the bytes and lost. Exit: nothing.
    %at($C35486, $C35AE0)
MenuEsperList:
    ldx.w #$9DED
    stx.w WMADDL
    ldx.b zero_word
    stz.b menu_scratch_byte_1
.L1:
    ldy.w #$0008
    lda.w espers_owned,x
.L2:
    ror a
    pha
    bcc .L3
    lda.b menu_scratch_byte_1
    sta.w WMDATA
    bra .L4
.L3:
    lda.b #$FF
    sta.w WMDATA
.L4:
    inc.b menu_scratch_byte_1
    pla
    dey
    bne .L2
    inx
    cpx.w #$0004
    bne .L1
    ldx.w #$9D89
    stx.w WMADDL
    lda.b #$FF
    ldx.w #$001D
.L5:
    sta.w WMDATA
    dex
    bne .L5
    ldx.w #$9DED
    stx.w WMADDL
    ldy.w #$001B
    tdc
.L6:
    lda.w WMDATA
    bmi .L7
    pha
    tax
    lda.l esper_list_order,x
    dec a
    tax
    pla
    sta.l menu_list_entries,x
.L7:
    dey
    bne .L6
    rts

; @routine C3:54E3 MenuEsperLine
; WHAT IT DOES: Writes one line of the esper list: two espers.
; HOW: The names' table is set before each.
; WAITS: for the part of a line outside the picture.
; Entry: the entry at $E5, the map row at $E6. Exit: carry from the second text.
    %at($C354E3, $C35B3D)
MenuEsperLine:
    jsr.w MenuEsperNames
    ldx.w #$0003
    jsr.w MenuEsperEntry
    inc.b menu_scratch_entry
    jsr.w MenuEsperNames
    ldx.w #$0011
    jsr.w MenuEsperEntry
    inc.b menu_scratch_entry
    rts

; @routine C3:54FA MenuEsperNames
; WHAT IT DOES: Chooses the table of esper names for the name writer.
; HOW: Letters to a name at $EB, the table's pointer at $EF.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C354FA, $C35B54)
MenuEsperNames:
    ldy.w #$0008
    sty.b menu_scratch_address_2
    ldy.w #ver($F6E1,$750E)
    sty.b menu_scratch_address_3
if !JP == 0
    lda.b #$E6
else
    lda.b #$ED
endif
    sta.b menu_scratch_word_1
    rts

; @routine C3:5509 MenuEsperEntry
; WHAT IT DOES: Writes one esper with what calling it costs, or blanks if the party lacks it.
; HOW: Pale if somebody wears it. The espers are the attacks from $36 on.
; WAITS: for the part of a line outside the picture.
; Entry: X is the column; the entry at $E5, the map row at $E6. Exit: carry from the text.
    %at($C35509, $C35B63)
MenuEsperEntry:
    lda.b menu_scratch_row
if !JP == 0
    inc a
endif
    jsr.w MenuMapPlace
    rep #$20
    txa
    sta.l menu_built_text
    sep #$20
    tdc
    lda.b menu_scratch_entry
    tax
    lda.l menu_list_entries,x
    cmp.b #$FF
    beq .L1
    jsr.w MenuEsperWearer
    jsr.w MenuBuildName
    tdc
    lda.b menu_scratch_entry
    tax
    lda.l menu_list_entries,x
    clc
    adc.b #$36
    jsr.w MenuAttackCost
    pha
    ldx.w #$9E93
    stx.w WMADDL
    lda.b #$C7
    sta.w WMDATA
    pla
    jsr.w MenuNumberByte
    lda.b menu_digits
    sta.w WMDATA
    lda.b menu_digits+1
    sta.w WMDATA
    lda.b menu_digits+2
    sta.w WMDATA
    stz.w WMDATA
    jmp.w MenuBuiltText
.L1:
    ldy.w #$000C
    ldx.w #$9E8B
    stx.w WMADDL
    lda.b #$FF
.L2:
    sta.w WMDATA
    dey
    bne .L2
    stz.w WMDATA
    jmp.w MenuBuiltText

; @routine C3:5574 MenuEsperWearer
; WHAT IT DOES: Looks for the character who wears an esper and sets the text's attribute by it.
; HOW: Goes through the sixteen records; pale if one has it, white if none.
; WAITS: no.
; Entry: A is the esper. Exit: A the same; X is the offset of the wearer's record, or of the end;
; the attribute at $29.
    %at($C35574, $C35BCD)
MenuEsperWearer:
    sta.b menu_scratch_byte_1
    ldx.b zero_word
    ldy.w #$0010
.L1:
    lda.w character_esper,x
    cmp.b menu_scratch_byte_1
    beq .L2
    rep #$20
    txa
    clc
    adc.w #$0025
    tax
    sep #$20
    dey
    bne .L1
    lda.b #$20
    bra .L3
.L2:
    lda.b #$28
.L3:
    sta.b menu_text_attribute
    lda.b menu_scratch_byte_1
    rts

; @routine C3:559A MenuEsperWornMessage
; WHAT IT DOES: Writes who wears the esper already: the name and " has it!".
; HOW: The name's letters up to the first $FF, then the text C3:5CD9.
; WAITS: no.
; Entry: X is the offset of the wearer's record. Exit: carry from the text.
    %at($C3559A, $C35BF3)
MenuEsperWornMessage:
    lda.b #$20
    sta.b menu_text_attribute
    rep #$20
    lda.w #ver($40CD,$40DD)
    sta.l menu_built_text
    lda.w #$9E8B
    sta.w WMADDL
    sep #$20
    ldy.w #$0006
.L1:
    lda.w character_name,x
    cmp.b #$FF
    beq .L2
    sta.w WMDATA
    inx
    dey
    bne .L1
.L2:
    ldx.b zero_word
.L3:
    lda.l esper_worn_text,x
    beq .L4
    sta.w WMDATA
    inx
    bra .L3
.L4:
    stz.w WMDATA
    jmp.w MenuBuiltText

; @routine C3:5897 MenuEsperPageOpen
; WHAT IT DOES: Turns from the list of espers to the page of the one chosen.
; HOW: Keeps the hand's place in the list at $8E and $90 and the first row at $5F, draws the page
; into layer 1's second map, sends both maps and moves the list part of layer 1 sideways to it by
; the word at $7E:9A10. The line table is built for row 7, where the page stands still.
; WAITS: for a vertical blank, and for the part of a line outside the picture.
; Entry: the esper at $99, its place in the list at $4B. Exit: nothing.
    %at($C35897, $C35EEC)
MenuEsperPageOpen:
    ldy.b menu_hand_list_column
    sty.b menu_list_place_kept
    lda.b menu_list_first_row
    sta.b menu_list_first_row_kept
    jsr.w MenuEsperLinesTake
    jsr.w MenuEsperPageDraw
    jsr.w MenuAskLayer1Second
    jsr.w MenuWaitVblank
    jsr.w MenuAskLayer1
    rep #$20
    lda.w #$0100
    sta.l menu_sideways_list_part
    sep #$20
    lda.b menu_list_map_row
    sta.b menu_row_kept
    lda.b #$07
    sta.b menu_list_map_row
    jsr.w MenuListScrollTable
    lda.b #$C0
    trb.b menu_hands_shown
    jsr.w MenuEsperPageHandLayout
    jmp.w MenuEsperPageHandPlace

; @routine C3:58CE MenuStepEsperPage
; WHAT IT DOES: The menu's step while an esper's page is open: A on the name puts the esper on, B
; goes back to the list.
; HOW: If somebody wears it already, a message says who for 32 frames, in step $34. Otherwise
; the member gets it, the sound plays and the list comes back.
; WAITS: for the part of a line outside the picture; for a vertical blank when it goes back.
; Entry: new buttons at $08 and $09. Exit: nothing.
    %at($C358CE, $C35F23)
MenuStepEsperPage:
    jsr.w MenuEsperPageHandMove
    jsr.w MenuEsperHelpText
    lda.b menu_buttons_new
    bit.b #$80
    beq .L2
    tdc
    lda.b menu_hand_number
    bne .L2
    lda.b menu_screen_value_1
    jsr.w MenuEsperWearer
    sta.b menu_scratch_byte_1
    lda.b menu_text_attribute
    cmp.b #$28
    bne .L1
    jsr.w MenuSoundWrong
    lda.b #$10
    tsb.b menu_mode_flags
    jsr.w MenuEsperWornMessage
    ldy.w #$0020
    sty.b menu_wait_frames
    lda.b #$34
    sta.b menu_step
    jmp.w MenuAskLayer1Second
.L1:
    jsr.w MenuSoundChosen
    jsr.w MenuEsperPutOn
    bra MenuEsperPageClose
.L2:
    lda.b menu_buttons_new+1
    bit.b #$80
    beq MenuEsperPageNothing
    jsr.w MenuSoundHandAlways

; @routine C3:5913 MenuEsperPageClose
; WHAT IT DOES: Goes back from an esper's page to the list.
; HOW: Writes the lines again from the row kept at $5F, starts the scroll arrow with its step and
; height, puts the hand where it was, moves layer 1 back and goes on with step $1E.
; WAITS: for a vertical blank, and for the part of a line outside the picture.
; Entry: carry, without effect. Exit: nothing.
    %at($C35913, $C35F68)
MenuEsperPageClose:
    lda.b #$10
    tsb.b menu_mode_flags
    lda.b menu_row_kept
    sta.b menu_list_map_row
    jsr.w MenuEsperLines
    jsr.w MenuListArrowStart
    rep #$20
    lda.w #ver($1000,$1333)
    sta.l menu_task_bar_step,x
    lda.w #$0060
    sta.l menu_task_bar_begin,x
    sep #$20
if !JP == 0
    jsr.w MenuEsperHandLayout
else
    jsr.w MenuLoreHandLayout
endif
    lda.b menu_list_place_kept
    sta.b menu_hand_column
    ldy.b menu_list_place_kept
    sty.b menu_hand_list_column
    lda.b menu_list_first_row_kept
    sta.b menu_list_first_row
    lda.b menu_list_first_row
    sta.b menu_scratch_byte_1
    lda.b menu_hand_list_row
    sec
    sbc.b menu_scratch_byte_1
    sta.b menu_hand_row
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
    jsr.w MenuAskLayer1
    jsr.w MenuWaitVblank
    rep #$20
    tdc
    sta.l menu_sideways_list_part
    sep #$20
    ldy.w #$0100
    sty.b menu_layer2_across
    sty.b menu_layer3_across
    jsr.w MenuListScrollTable
    jsr.w MenuAskLayer1Second
    lda.b #$1E
    sta.b menu_step

; @routine C3:597C MenuEsperPageNothing
; WHAT IT DOES: Nothing; the common end of the esper page's step.
; HOW: A bare return.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3597C, $C35FD1)
MenuEsperPageNothing:
    rts

; @routine C3:597D MenuEsperPageHandLayout
; WHAT IT DOES: Sets the hand up for the esper's page.
; HOW: Hands its layout to the common part.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3597D, $C35FD2)
MenuEsperPageHandLayout:
    ldy.w #ver($598C,$5FE1)
    jmp.w MenuHandLayoutHere

; @routine C3:5983 MenuEsperPageHandMove
; WHAT IT DOES: Moves the hand on the esper's page by the pad.
; HOW: The common moving, then the place.
; WAITS: for the part of a line outside the picture.
; Entry: buttons at $0B. Exit: nothing.
    %at($C35983, $C35FD8)
MenuEsperPageHandMove:
    jsr.w MenuHandMove

; @routine C3:5986 MenuEsperPageHandPlace
; WHAT IT DOES: Finds the hand's place on the esper's page.
; HOW: Hands the list of places to the common part.
; WAITS: for the part of a line outside the picture.
; Entry: nothing. Exit: nothing.
    %at($C35986, $C35FDB)
MenuEsperPageHandPlace:
    ldy.w #ver($5991,$5FE6)
    jmp.w MenuHandPlaceAcrossFirst

; @routine C3:599F MenuEsperPageDraw
; WHAT IT DOES: Draws an esper's page: its name, the spells it teaches with how fast, how far the
; member has learned them, and what it gives at a new level.
; HOW: Eleven bytes to an esper: five pairs of rate and spell, $FF for none, then the bonus. The
; lines are two rows apart, counted at $F5. The names of the bonuses are nine letters each from
; CF:FEAE, eight in the Japanese version.
; WAITS: for the part of a line outside the picture.
; Entry: the esper at $99, its place in the list at $4B, the member at $28 and $67. Exit: nothing.
    %at($C3599F, $C35FF4)
MenuEsperPageDraw:
    lda.b #$20
    sta.b menu_text_attribute
    ldy.w #ver($5CEA,$634C)
if !JP == 0
    jsr.w MenuTextHere
else
    jsr.w MenuFrameTilesOrText
endif
if !JP == 0
    ldy.w #$5CE2
else
    ldy.w #$6343
endif
if !JP == 0
    jsr.w MenuTextHere
else
    jsr.w MenuFrameTilesOrText
endif
    lda.b menu_screen_value_1
    jsr.w MenuEsperWearer
    ldy.w #ver($4411,$4451)
    jsr.w MenuTextBegin
    tdc
    lda.b menu_screen_value_1
    asl a
    asl a
    asl a
    tax
    ldy.w #$0008
.L1:
    lda.l esper_names,x
    sta.w WMDATA
    inx
    dey
    bne .L1
    stz.w WMDATA
    jsr.w MenuBuiltText
    tdc
    lda.b menu_hand_number
    tax
    lda.l menu_list_entries,x
    sta.w WRMPYA
    lda.b #$0B
    sta.w WRMPYB
    lda.b #$20
    sta.b menu_text_attribute
    ldy.w #ver($0011,$0012)
    sty.b menu_scratch_word_3
    rep #$20
    lda.w RDMPYL
    tax
.L2:
    sep #$20
    lda.l esper_data,x
    sta.b menu_scratch_byte_1
    inx
    lda.l esper_data,x
    sta.b menu_scratch_byte_2
    inx
    phx
    ldx.w #$0005
    ldy.b menu_scratch_word_3
    lda.b menu_scratch_byte_2
    pha
    jsr.w MenuEsperSpellLine
    ldx.w #$0018
    ldy.b menu_scratch_word_3
    pla
    sta.b menu_scratch_byte_2
    jsr.w MenuEsperPageProgress
    plx
    rep #$20
    inc.b menu_scratch_word_3
    inc.b menu_scratch_word_3
    lda.b menu_scratch_word_3
    cmp.w #ver($001B,$001C)
    bne .L2
    sep #$20
    lda.l esper_data,x
    cmp.b #$FF
    beq .L5
    sta.w WRMPYA
if !JP == 0
    lda.b #$09
else
    lda.b #$08
endif
    sta.w WRMPYB
    ldy.w #ver($4713,$4753)
    jsr.w MenuTextBegin
    ldx.b zero_word
.L3:
    lda.l esper_bonus_label,x
    sta.w WMDATA
    inx
    cpx.w #ver($000E,$000B)
    bne .L3
    ldx.w RDMPYL
    ldy.w #ver($0009,$0008)
.L4:
    lda.l esper_bonus_names,x
    sta.w WMDATA
    inx
    dey
    bne .L4
    stz.w WMDATA
    jmp.w MenuBuiltText
.L5:
    ldy.w #ver($4713,$4753)
    jsr.w MenuTextBegin
    ldy.w #ver($0017,$0013)
    ldx.w #$9E8B
    stx.w WMADDL
    lda.b #$FF
.L6:
    sta.w WMDATA
    dey
    bne .L6
    stz.w WMDATA
    jmp.w MenuBuiltText

; @routine C3:5A84 MenuEsperPageProgress
; WHAT IT DOES: Writes how far the member has learned a spell that the esper teaches.
; HOW: Two digits and a per cent sign; "100" once it is
; known; blanks if there is no spell.
; WAITS: no.
; Entry: X and Y are column and row, the spell at $E1, the member at $28. Exit: nothing.
    %at($C35A84, $C360D9)
MenuEsperPageProgress:
    jsr.w MenuEsperMapPlace
    rep #$20
    txa
    sta.l menu_built_text
    sep #$20
    ldx.w #$9E8B
    stx.w WMADDL
    lda.b menu_scratch_byte_2
    cmp.b #$FF
    beq .L4
    jsr.w MenuSpellProgress
    cmp.b #$FF
if !JP == 0
    beq .L3
else
    beq .J1
endif
    pha
    lda.b #$FF
    sta.w WMDATA
    pla
    jsr.w MenuNumberByte
    lda.b menu_digits+1
    sta.w WMDATA
    lda.b menu_digits+2
    sta.w WMDATA
.L1:
    lda.b #$CD
    sta.w WMDATA
.L2:
    stz.w WMDATA
    jmp.w MenuBuiltText
if !JP == 0
.L3:
    lda.b #$B5
else
.J1:
    lda.b #$54
endif
    sta.w WMDATA
if !JP == 0
    lda.b #$B4
else
    lda.b #$53
endif
    sta.w WMDATA
    sta.w WMDATA
    bra .L1
.L4:
    lda.b #$FF
    sta.w WMDATA
    sta.w WMDATA
    sta.w WMDATA
    sta.w WMDATA
    bra .L2
