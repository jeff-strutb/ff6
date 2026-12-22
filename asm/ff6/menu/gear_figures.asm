; A member's figures beside his equipment: as they are, and as they would be with something else on.

; @routine C3:9110 MenuGearSumsUp
; WHAT IT DOES: Has the battle program add up a member's figures with all he wears.
; HOW: His number is at $69; the sums go to $11A0 and on.
; WAITS: no.
; Entry: his place in the party at $28. Exit: nothing.
    %at($C39110, $C398B9)
MenuGearSumsUp:
    tdc
    lda.b menu_chosen_number
    tax
    lda.b menu_party_members,x
    jsl BattleDoorEquipmentStats
    rts

; @routine C3:913E MenuGearFiguresDraw
; WHAT IT DOES: Writes a member's nine figures as they are.
; HOW: The sums are copied to $7E:3000, to be compared with later ones. Battle power is the only one of
; more than a byte: both hands together.
; WAITS: for the part of a line outside the picture.
; Entry: his place in the party at $28, the colour at $29. Exit: nothing.
    %at($C3913E, $C398E7)
MenuGearFiguresDraw:
    jsr.w MenuGearSumsUp
    jsr.w MenuTakeUpChosenMember
    jsr.w MenuEquipNoteHands
    jsr.w MenuGearFiguresKeep
    phb
    lda.b #$7E
    pha
    plb
    jsr.w MenuGearStatesUpdate
    lda.w menu_figures_kept+6
    jsr.w MenuNumberByte
    ldx.w #$7CB7
    jsr.w MenuDigitsThree
    lda.w menu_figures_kept+4
    jsr.w MenuNumberByte
    ldx.w #$7D37
    jsr.w MenuDigitsThree
    lda.w menu_figures_kept+2
    jsr.w MenuNumberByte
    ldx.w #$7DB7
    jsr.w MenuDigitsThree
    lda.w menu_figures_kept
    jsr.w MenuNumberByte
    ldx.w #$7E37
    jsr.w MenuDigitsThree
    jsr.w MenuGearPowerKept
    ldx.b menu_scratch_word_1
    stx.b menu_scratch_word_2
    jsr.w MenuNumberWord
    ldx.w #$7EB7
    jsr.w MenuDigitsLastThreeOfFive
    lda.w menu_figures_kept+26
    jsr.w MenuNumberByte
    ldx.w #$7F37
    jsr.w MenuDigitsThree
    lda.w menu_figures_kept+8
    jsr.w MenuNumberByte
    ldx.w #$7FB7
    jsr.w MenuDigitsThree
    lda.w menu_figures_kept+27
    jsr.w MenuNumberByte
    ldx.w #$8037
    jsr.w MenuDigitsThree
    lda.w menu_figures_kept+10
    jsr.w MenuNumberByte
    ldx.w #$80B7
    jsr.w MenuDigitsThree
    plb
    rts

; @routine C3:91C4 MenuGearStatesUpdate
; WHAT IT DOES: Brings a member's lasting states into line with what he wears.
; HOW: States that his things keep off are taken away. If they give the state of bit 0, or he had it,
; the second byte of states becomes bits 0 and 7 together, or 0.
; WAITS: no.
; Entry: his place in the party at $28, the sums at $7E:3000. Exit: nothing.
    %at($C391C4, $C3996D)
MenuGearStatesUpdate:
    jsr.w MenuTakeUpChosenMember
    lda.l menu_figures_kept+50
    jsr.w MenuGearStatesTakeOff
    lda.w menu_figures_kept+52
    and.b #$01
    bne .L1
    lda.w menu_send_first_to+1,y
    and.b #$01
    beq .L2
.L1:
    lda.w menu_figures_kept+52
    clc
    and.b #$01
    sta.b menu_scratch_byte_1
    ror a
    ror a
    ora.b menu_scratch_byte_1
    sta.w menu_send_first_to+1,y
.L2:
    rts

; @routine C3:91EC MenuGearStatesTakeOff
; WHAT IT DOES: Takes the states off a member that his things keep away.
; HOW: Of the first byte only bits 0, 2 and 5: darkness, poison and the imp.
; WAITS: no.
; Entry: A holds the states kept away, Y the member's record. Exit: nothing.
    %at($C391EC, $C39995)
MenuGearStatesTakeOff:
    and.b #$25
    eor.b #$FF
    sta.b menu_scratch_byte_2
    lda.w menu_send_first_to,y
    and.b menu_scratch_byte_2
    sta.w menu_send_first_to,y
    rts

; @routine C3:91FB MenuGearStatesPutOn
; WHAT IT DOES: Lets a member float if his things make him.
; HOW: Bit 0 of what they give becomes bit 7 of his second byte of states.
; WAITS: no.
; Entry: A holds the states given, Y the member's record. Exit: nothing.
    %at($C391FB, $C399A4)
MenuGearStatesPutOn:
    clc
    and.b #$01
    ror a
    ror a
    ora.w menu_send_first_to+1,y
    sta.w menu_send_first_to+1,y
    rts

; @routine C3:9207 MenuGearFiguresKeep
; WHAT IT DOES: Keeps a member's present sums for comparing.
; HOW: 64 bytes from $11A0 to $7E:3000, and the two marks for how the hands are used.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C39207, $C399B0)
MenuGearFiguresKeep:
    ldx.b zero_word
    rep #$20
.L1:
    lda.w worn_magic_power,x
    sta.l menu_figures_kept,x
    inx
    inx
    lda.w worn_magic_power,x
    sta.l menu_figures_kept,x
    inx
    inx
    cpx.w #$0040
    bne .L1
    sep #$20
    lda.b menu_one_weapon_both_hands
    sta.b menu_one_weapon_kept
    lda.b menu_two_weapons
    sta.b menu_two_weapons_kept
    rts

; @routine C3:9233 MenuGearFiguresCompare
; WHAT IT DOES: Shows what a member's nine figures would be with the thing under the hand on, each in a
; colour for better, worse or the same. Wipes them if there is nothing to choose or he may not wear it.
; HOW: The thing goes into its place in his record, the sums are made, and at the end the old thing,
; kept at $64, comes back. On the relic screen the places begin four bytes further on. The place in
; the record is an 8-bit sum: it would not carry over a page, which no record needs.
; WAITS: for the part of a line outside the picture.
; Entry: the member at $28, the place to fill at $5F, the row of the list at $4B; the list of places in
; the bag at $7E:9D8A, its length before it. Exit: carry as the last one leaves it.
    %at($C39233, $C39A1C)
MenuGearFiguresCompare:
    lda.l menu_list_entries
    beq .L1
    jsr.w MenuEquipMayTakeChosen
    bcs .L2
.L1:
    jmp.w MenuNewFiguresWipe
.L2:
    jsr.w MenuTakeUpChosenMember
    lda.b menu_main_choice
    cmp.b #$02
    beq .L3
    iny
    iny
    iny
    iny
.L3:
    rep #$21
    tya
    sep #$20
    adc.b menu_row_kept
    tay
    tdc
    lda.b menu_hand_number
    tax
    lda.l menu_counted_list,x
    tax
    lda.w menu_send_second_from+2,y
    sta.b menu_number_kept
    lda.w bag_items,x
    sta.w menu_send_second_from+2,y
    phy
    jsr.w MenuGearSumsUp
    jsr.w MenuTakeUpChosenMember
    jsr.w MenuEquipNoteHands
    jsr.w MenuGearFiguresColours
    lda.w worn_vigor
    jsr.w MenuNumberByte
    ldx.w #$7CBF
    lda.l menu_figure_colours
    sta.b menu_text_attribute
    jsr.w MenuDigitsThree
    lda.w worn_speed
    jsr.w MenuNumberByte
    ldx.w #$7D3F
    lda.l menu_figure_colours+1
    sta.b menu_text_attribute
    jsr.w MenuDigitsThree
    lda.w worn_stamina
    jsr.w MenuNumberByte
    ldx.w #$7DBF
    lda.l menu_figure_colours+2
    sta.b menu_text_attribute
    jsr.w MenuDigitsThree
    lda.w worn_magic_power
    jsr.w MenuNumberByte
    ldx.w #$7E3F
    lda.l menu_figure_colours+3
    sta.b menu_text_attribute
    jsr.w MenuDigitsThree
    jsr.w MenuGearPowerNew
    jsr.w MenuNumberWord
    ldx.w #$7EBF
    lda.l menu_figure_colours+8
    sta.b menu_text_attribute
    jsr.w MenuDigitsLastThreeOfFive
    lda.w worn_defence
    jsr.w MenuNumberByte
    ldx.w #$7F3F
    lda.l menu_figure_colours+4
    sta.b menu_text_attribute
    jsr.w MenuDigitsThree
    lda.w worn_evasion
    jsr.w MenuNumberByte
    ldx.w #$7FBF
    lda.l menu_figure_colours+5
    sta.b menu_text_attribute
    jsr.w MenuDigitsThree
    lda.w worn_magic_defence
    jsr.w MenuNumberByte
    ldx.w #$803F
    lda.l menu_figure_colours+6
    sta.b menu_text_attribute
    jsr.w MenuDigitsThree
    lda.w worn_magic_evasion
    jsr.w MenuNumberByte
    ldx.w #$80BF
    lda.l menu_figure_colours+7
    sta.b menu_text_attribute
    jsr.w MenuDigitsThree
    ply
    lda.b menu_number_kept
    sta.w menu_send_second_from+2,y
    rts

; @routine C3:9320 MenuGearFiguresColours
; WHAT IT DOES: Finds the colour for each of the nine figures: better, worse or the same.
; HOW: Eight are bytes among the sums, by a list of their places; the ninth is battle power, both hands
; together. The colours go to $7E:3040.
; WAITS: no.
; Entry: the new sums at $11A0, the old ones at $7E:3000. Exit: the new battle power at $F3.
    %at($C39320, $C39B09)
MenuGearFiguresColours:
    phb
    lda.b #$7E
    pha
    plb
    tdc
    tax
.L1:
    lda.l menu_figure_places,x
    phx
    tax
    lda.l bank0(worn_magic_power),x
    cmp.w menu_figures_kept,x
    beq .L2
    bcc .L3
    lda.b #$28
    bra .L4
.L2:
    lda.b #$20
    bra .L4
.L3:
    lda.b #$24
.L4:
    plx
    sta.w menu_figure_colours,x
    inx
    cpx.w #$0008
    bne .L1
    jsr.w MenuGearPowerNew
    jsr.w MenuGearPowerKept
    ldy.b menu_scratch_word_2
    cpy.b menu_scratch_word_1
    beq .L5
    bcc .L6
    lda.b #$28
    bra .L7
.L5:
    lda.b #$20
    bra .L7
.L6:
    lda.b #$24
.L7:
    sta.w menu_figure_colours+8
    plb
    rts

; @routine C3:9371 MenuGearPowerNew
; WHAT IT DOES: Works out battle power from the sums at $11A0.
; HOW: $A1 says that one weapon is held in both hands, $CD that two may be used. The hands' own bytes
; are changed to what counts.
; WAITS: no.
; Entry: the sums at $11A0. Exit: battle power at $F3.
    %at($C39371, $C39B5A)
MenuGearPowerNew:
    lda.b menu_one_weapon_both_hands
    beq .L2
    lda.l bank0(power_first_hand)
    beq .L1
    sta.l bank0(power_second_hand)
    bra .L3
.L1:
    lda.l bank0(power_second_hand)
    sta.l bank0(power_first_hand)
    bra .L3
.L2:
    lda.b menu_two_weapons
    bne .L3
    lda.l bank0(power_first_hand)
    beq .L3
    tdc
    sta.l bank0(power_second_hand)
.L3:
    lda.l bank0(power_first_hand)
    clc
    adc.l bank0(power_second_hand)
    sta.b menu_scratch_word_2
    tdc
    adc.b #$00
    sta.b menu_scratch_word_2+1
    rts

; @routine C3:93AB MenuGearPowerKept
; WHAT IT DOES: Works out battle power from the sums kept at $7E:3000.
; HOW: As for the new ones, with the marks kept at $A0 and $CE.
; WAITS: no.
; Entry: the sums at $7E:3000. Exit: battle power at $F1.
    %at($C393AB, $C39B94)
MenuGearPowerKept:
    lda.b menu_one_weapon_kept
    beq .L2
    lda.l menu_figures_kept+12
    beq .L1
    sta.l menu_figures_kept+13
    bra .L3
.L1:
    lda.l menu_figures_kept+13
    sta.l menu_figures_kept+12
    bra .L3
.L2:
    lda.b menu_two_weapons_kept
    bne .L3
    lda.l menu_figures_kept+12
    beq .L3
    tdc
    sta.l menu_figures_kept+13
.L3:
    lda.l menu_figures_kept+12
    clc
    adc.l menu_figures_kept+13
    sta.b menu_scratch_word_1
    tdc
    adc.b #$00
    sta.b menu_scratch_word_1+1
    rts
