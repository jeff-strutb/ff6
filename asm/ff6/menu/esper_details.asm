; The page about one esper: the spells it teaches, how fast, and the help text for each line.

; @routine C3:5AE1 MenuEsperSpellLine
; WHAT IT DOES: Writes a spell an esper teaches, with its learning speed, at a place on the page.
; HOW: The place goes in front of the text at $7E:9E89; MenuEsperSpellText does the rest.
; WAITS: for the part of a line outside the picture, before the multiplication in the name's search.
; Entry: X is the column, Y the row; the speed at $E0, the spell at $E1. Exit: nothing.
    %at($C35AE1, $C36136)
MenuEsperSpellLine:
    jsr.w MenuEsperMapPlace
    rep #$20
    txa
    sta.l menu_built_text
    sep #$20

; @routine C3:5AED MenuEsperSpellText
; WHAT IT DOES: Puts together and writes "spell x speed", or blanks if there is no spell.
; HOW: The name goes to $7E:9E8B; behind it come a mark, blanks, the times sign and the last two
; digits of the speed. Names are 7 letters in the US version and 5 in the Japanese one, so the
; whole is 15 or 13 tiles.
; WAITS: for the part of a line outside the picture, before the multiplication in the name's search.
; Entry: the text's place at $7E:9E89, the speed at $E0, the spell at $E1, the attribute at $29.
; Exit: nothing.
    %at($C35AED, $C36142)
MenuEsperSpellText:
    jsr.w MenuSpellNames
    lda.b menu_scratch_byte_2
    cmp.b #$FF
    beq .L1
    jsr.w MenuBuildName
    ldx.w #ver($9E92,$9E90)
    stx.w WMADDL
if !JP == 0
    lda.b #$C1
else
    lda.b #$CF
endif
    sta.w WMDATA
    lda.b #$FF
if !JP
    sta.w WMDATA
endif
    sta.w WMDATA
    sta.w WMDATA
    lda.b #$D7
    sta.w WMDATA
    lda.b menu_scratch_byte_1
    jsr.w MenuNumberByte
    lda.b menu_digits+1
    sta.w WMDATA
    lda.b menu_digits+2
    sta.w WMDATA
    stz.w WMDATA
    jmp.w MenuBuiltText
.L1:
    ldy.w #ver($000F,$000D)
    ldx.w #$9E8B
    stx.w WMADDL
    lda.b #$FF
.L2:
    sta.w WMDATA
    dey
    bne .L2
    stz.w WMDATA
    jmp.w MenuBuiltText

; @routine C3:5B3D MenuEsperMapPlace
; WHAT IT DOES: Turns a column and a row into an address in the second screen of layer 1's map.
; HOW: $4049 plus 64 for each row and 2 for each column. The rows' part stays at $E7.
; WAITS: no.
; Entry: X is the column, Y the row. Exit: X is the address.
    %at($C35B3D, $C36195)
MenuEsperMapPlace:
    rep #$20
    tya
    asl a
    asl a
    asl a
    asl a
    asl a
    asl a
    sta.b menu_scratch_address_1
    txa
    asl a
    clc
    adc.b menu_scratch_address_1
    adc.w #$4049
    tax
    sep #$20
    rts

; @routine C3:5B54 MenuEsperLinesTake
; WHAT IT DOES: Lists what each line of the esper's page is about, for the help text.
; HOW: At $7E:AB8D go the esper itself, its five spells and its bonus at a new level. The esper's
; record of 11 bytes holds five pairs of speed and spell, then the bonus.
; WAITS: no.
; Entry: the esper at $99, its line in the list at $4B. Exit: nothing.
    %at($C35B54, $C361AC)
MenuEsperLinesTake:
    tdc
    lda.b menu_screen_value_1
    sta.l arrange_counts
    lda.b menu_hand_number
    tax
    lda.l menu_list_entries,x
    sta.w WRMPYA
    lda.b #$0B
    sta.w WRMPYB
    phb
    lda.b #$7E
    pha
    plb
    ldy.w #$0001
    rep #$20
    lda.l RDMPYL
    tax
    sep #$20
.L1:
    inx
    lda.l esper_data,x
    sta.w arrange_counts,y
    inx
    iny
    cpy.w #$0006
    bne .L1
    lda.l esper_data,x
    sta.w arrange_counts+6
    plb
    rts

; @routine C3:5B93 MenuEsperHelpText
; WHAT IT DOES: Puts the help text for the line under the hand into the buffer at $7E:9EC9, from
; where it is drawn letter by letter.
; HOW: The line's number at $7E:AB8D picks a text through a list of offsets; which list depends on
; the line. The text ends with a 0, except that a 0 behind one of the codes $1C to $1F is that
; code's operand: it is copied and the text goes on. For $FF the text is empty.
; WAITS: no.
; Entry: the hand's line at $4B. Exit: carry as the last compare leaves it: set if there is no text or
; if the last letter lies above $1F.
    %at($C35B93, $C361EB)
MenuEsperHelpText:
    ldx.w #$9EC9
    stx.w WMADDL
    tdc
    lda.b menu_hand_number
    tax
    lda.l arrange_counts,x
    cmp.b #$FF
    beq .L3
    pha
    jsr.w MenuEsperHelpSource
    pla
    rep #$20
    asl a
    tay
    lda.b [menu_scratch_address_1],y
    tay
    sep #$20
.L1:
    lda.b [menu_scratch_address_2],y
    beq .L2
    sta.w WMDATA
    iny
    bra .L1
.L2:
    dey
    lda.b [menu_scratch_address_2],y
    iny
    cmp.b #$1C
    beq .L4
    cmp.b #$1D
    beq .L4
    cmp.b #$1E
    beq .L4
    cmp.b #$1F
    beq .L4
.L3:
    stz.w WMDATA
    rts
.L4:
    stz.w WMDATA
    iny
    bra .L1

; @routine C3:5BDB MenuEsperHelpSource
; WHAT IT DOES: Picks the help texts that go with the line under the hand.
; HOW: Line 0 is the esper, line 6 its bonus, the ones between are spells.
; WAITS: no.
; Entry: the line at $4B. Exit: the list of offsets at $E7, the texts at $EB.
    %at($C35BDB, $C36233)
MenuEsperHelpSource:
    lda.b menu_hand_number
    beq MenuHelpTextsEspers
    cmp.b #$06
    beq MenuHelpTextsEsperBonuses

; @routine C3:5BE3 MenuHelpTextsSpells
; WHAT IT DOES: Points at the help texts of the spells.
; HOW: Offsets to $E7, texts to $EB.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C35BE3, $C3623B)
MenuHelpTextsSpells:
    ldx.w #ver($CF80,$F690)
    stx.b menu_scratch_address_1
    ldx.w #$C9A0
    stx.b menu_scratch_address_2
if !JP == 0
    lda.b #$D8
else
    lda.b #$E6
endif
    sta.b menu_scratch_bank_1
    lda.b #$D8
    sta.b menu_scratch_bank_2
    rts

; @routine C3:5BF6 MenuHelpTextsEsperBonuses
; WHAT IT DOES: Points at the help texts of the bonuses espers give at a new level.
; HOW: Offsets to $E7, texts to $EB.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C35BF6, $C3624E)
MenuHelpTextsEsperBonuses:
    ldx.w #ver($FFD0,$FF6E)
    stx.b menu_scratch_address_1
    ldx.w #ver($FE00,$F600)
    stx.b menu_scratch_address_2
if !JP == 0
    lda.b #$ED
else
    lda.b #$CF
endif
    sta.b menu_scratch_bank_1
if !JP == 0
    lda.b #$ED
else
    lda.b #$D0
endif
    sta.b menu_scratch_bank_2
    rts

; @routine C3:5C09 MenuHelpTextsEspers
; WHAT IT DOES: Points at the help texts of the espers' attacks.
; HOW: Offsets to $E7, texts to $EB.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C35C09, $C36261)
MenuHelpTextsEspers:
    ldx.w #$FE40
    stx.b menu_scratch_address_1
    ldx.w #ver($3940,$CDA0)
    stx.b menu_scratch_address_2
    lda.b #$CF
    sta.b menu_scratch_bank_1
if !JP == 0
    lda.b #$CF
else
    lda.b #$D8
endif
    sta.b menu_scratch_bank_2
    rts
