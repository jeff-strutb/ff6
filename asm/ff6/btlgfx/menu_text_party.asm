; What the party window's text shows of each member: name, points, gauges.

; @routine C1:67B2 BattleGfxTextPartyLine1
; WHAT IT DOES: Text code 7: something of the member on the first line.
; HOW: Line 0 for the routine they share.
; WAITS: no.
; Entry: y, place in the rows. Exit: a as left; y moved on.
    %at($C167B2, $C167CD)
BattleGfxTextPartyLine1:
    tdc
    bra BattleGfxTextPartyLine

; @routine C1:67B5 BattleGfxTextPartyLine2
; WHAT IT DOES: Text code 8: something of the member on the second line.
; HOW: Line 1 for the routine they share.
; WAITS: no.
; Entry: a, high byte passes through; y, place in the rows. Exit: a as left; y moved on.
    %at($C167B5, $C167D0)
BattleGfxTextPartyLine2:
    lda.b #$01
    bra BattleGfxTextPartyLine

; @routine C1:67B9 BattleGfxTextPartyLine3
; WHAT IT DOES: Text code 9: something of the member on the third line.
; HOW: Line 2 for the routine they share.
; WAITS: no.
; Entry: a, high byte passes through; y, place in the rows. Exit: a as left; y moved on.
    %at($C167B9, $C167D4)
BattleGfxTextPartyLine3:
    lda.b #$02
    bra BattleGfxTextPartyLine

; @routine C1:67BD BattleGfxTextPartyLine4
; WHAT IT DOES: Text code 10: something of the member on the fourth line.
; HOW: Line 3 for the routine they share.
; WAITS: no.
; Entry: a, high byte passes through; y, place in the rows. Exit: a as left; y moved on.
    %at($C167BD, $C167D8)
BattleGfxTextPartyLine4:
    lda.b #$03

; @routine C1:67BF BattleGfxTextPartyLine
; WHAT IT DOES: Shows something of the member on a line, or blanks when nobody is there.
; HOW: $64D6 says which member the line has. A member goes through a table of four; for
; $FF the operand is stepped over and a table gives how many blanks take its place.
; WAITS: no.
; Entry: a, low byte the line, 0 to 3; y, place in the rows. Exit: a as left; y moved on.
    %at($C167BF, $C167DA)
BattleGfxTextPartyLine:
    tax
    lda.w party_window_order,x
    cmp.b #$FF
    beq .L1
    asl a
    tax
    jmp.w (BattleGfxTextPartyLineTable,x)
.L1:
    jsr.w BattleGfxNextTextByte
    lda.b (battle_text_pointer)
    tax
    lda.l missing_member_blanks,x
    jmp.w BattleGfxTextPartyBlanks

; @routine C1:67E8 BattleGfxTextMember1
; WHAT IT DOES: Shows something of the first member.
; HOW: Hands on the member's number and his display record at $2EAE.
; WAITS: no.
; Entry: a, high byte passes through; y, place in the rows. Exit: a as left; y moved on.
    %at($C167E8, $C16803)
BattleGfxTextMember1:
    ldx.w #$2EAE
    lda.b #$00
    bra BattleGfxTextMember

; @routine C1:67EF BattleGfxTextMember2
; WHAT IT DOES: Shows something of the second member.
; HOW: Hands on the member's number and his display record at $2ECE.
; WAITS: no.
; Entry: a, high byte passes through; y, place in the rows. Exit: a as left; y moved on.
    %at($C167EF, $C1680A)
BattleGfxTextMember2:
    ldx.w #$2ECE
    lda.b #$01
    bra BattleGfxTextMember

; @routine C1:67F6 BattleGfxTextMember3
; WHAT IT DOES: Shows something of the third member.
; HOW: Hands on the member's number and his display record at $2EEE.
; WAITS: no.
; Entry: a, high byte passes through; y, place in the rows. Exit: a as left; y moved on.
    %at($C167F6, $C16811)
BattleGfxTextMember3:
    ldx.w #$2EEE
    lda.b #$02
    bra BattleGfxTextMember

; @routine C1:67FD BattleGfxTextMember4
; WHAT IT DOES: Shows something of the fourth member.
; HOW: Hands on the member's number and his display record at $2F0E.
; WAITS: no.
; Entry: a, high byte passes through; y, place in the rows. Exit: a as left; y moved on.
    %at($C167FD, $C16818)
BattleGfxTextMember4:
    ldx.w #$2F0E
    lda.b #$03

; @routine C1:6802 BattleGfxTextMember
; WHAT IT DOES: Shows what the operand asks for of one member.
; HOW: Keeps the member in $18 and his record's address in $10 to $12, then jumps through
; a table: 0 name, 1 hit points, 2 time gauge or most hit points, 3 magic points, 4 most
; magic points, 5 the Morph gauge, 6 the gauge that $61A6 fills.
; WAITS: no.
; Entry: a, low byte the member; x, his record; y, place in the rows. Exit: a as left;
; y moved on.
    %at($C16802, $C1681D)
BattleGfxTextMember:
    sta.b display_scratch_5
    stx.b display_scratch_1
    lda.b #$7E
    sta.b display_scratch_2
    jsr.w BattleGfxNextTextByte
    lda.b (battle_text_pointer)
    asl a
    tax
    jmp.w (BattleGfxTextMemberTable,x)

; @routine C1:6822 BattleGfxTextPartyBlanks
; WHAT IT DOES: Writes blanks in place of something of a member who is not there.
; HOW: Counts down in X.
; WAITS: no.
; Entry: a, how many (0 would be 65536); y, place in the rows. Exit: y moved on.
    %at($C16822, $C1683D)
BattleGfxTextPartyBlanks:
    tax
.L1:
    lda.b #$FF
if !JP == 0
    jsr.w BattleGfxPutLetter
else
    jsr.w BattleGfxPutKana
endif
    dex
    bne .L1
    rts

; @routine C1:682C BattleGfxTextMemberName
; WHAT IT DOES: Writes a member's name.
; HOW: Six letters from the second byte of his record, counted in $14.
; WAITS: no.
; Entry: y, place in the rows. Exit: y moved on.
    %at($C1682C, $C16847)
BattleGfxTextMemberName:
    ldx.b display_scratch_1
    lda.b #$06
    sta.b display_scratch_3
.L1:
    lda.w zero_word+1,x
if !JP == 0
    jsr.w BattleGfxPutLetter
else
    jsr.w BattleGfxPutKana
endif
    inx
    dec.b display_scratch_3
    bne .L1
    rts

; @routine C1:683E BattleGfxTextMemberHp
; WHAT IT DOES: Writes a member's hit points.
; HOW: Four digits of the word at 7 in his record.
; WAITS: no.
; Entry: a, high byte passes through; y, place in the rows. Exit: a as left; y moved on.
    %at($C1683E, $C16859)
BattleGfxTextMemberHp:
    lda.b #$07
    jmp.w BattleGfxTextFourDigits

; @routine C1:6843 BattleGfxTextMemberGaugeB
; WHAT IT DOES: Draws the member's gauge that $61A6 fills.
; HOW: Reads his value and runs into the drawing of a gauge.
; WAITS: no.
; Entry: a, high byte passes through; y, place in the rows. Exit: y moved on.
    %at($C16843, $C1685E)
BattleGfxTextMemberGaugeB:
    lda.b display_scratch_5
    tax
    lda.w third_gauges,x
    bra BattleGfxTextGauge

; @routine C1:684B BattleGfxTextMemberGaugeA
; WHAT IT DOES: Draws the member's Morph gauge, which $61A2 fills.
; HOW: Reads his value and runs into the drawing of a gauge.
; WAITS: no.
; Entry: a, high byte passes through; y, place in the rows. Exit: y moved on.
    %at($C1684B, $C16866)
BattleGfxTextMemberGaugeA:
    lda.b display_scratch_5
    tax
    lda.w shown_morph_gauge,x

; @routine C1:6851 BattleGfxTextGauge
; WHAT IT DOES: Draws a gauge of six tiles: two ends and four between them.
; HOW: An eighth of the value picks one of 32 rows of four tiles in a table, from empty
; to full.
; WAITS: no.
; Entry: a, low byte how full, 0 to 255; y, place in the rows. Exit: y moved on.
    %at($C16851, $C1686C)
BattleGfxTextGauge:
    lsr a
    and.b #$FC
    tax
if !JP == 0
    lda.b #$F9
else
    lda.b #$19
endif
    jsr.w BattleGfxPutLetter
    lda.b #$04
    sta.b display_scratch_6
.L1:
    lda.l gauge_tiles,x
    jsr.w BattleGfxPutLetter
    inx
    dec.b display_scratch_6
    bne .L1
if !JP == 0
    lda.b #$FA
else
    lda.b #$1A
endif
    jmp.w BattleGfxPutLetter

; @routine C1:686F BattleGfxTextMemberGaugeOrMostHp
; WHAT IT DOES: Shows a member's time gauge, or, with gauges switched off, a stroke and
; the most hit points he can have.
; HOW: Bit 0 of $2021 is the setting. The gauge has colours of its own, one ($29) when it
; is full and one ($35) before; the text's attributes are put back after it. The other
; form is tile $CE, four digits and a blank, also six tiles.
; WAITS: no.
; Entry: a, high byte passes through; y, place in the rows. Exit: a as left; y moved on.
    %at($C1686F, $C1688A)
BattleGfxTextMemberGaugeOrMostHp:
    lda.w gauges_on
    and.b #$01
    beq .L3
    lda.b window_text_attributes
    pha
    lda.b display_scratch_5
    tax
    lda.w shown_wait_gauge,x
    cmp.b #$FF
    bne .L1
    lda.b #$29
    bra .L2
.L1:
    lda.b #$35
.L2:
    sta.b window_text_attributes
    lda.w shown_wait_gauge,x
    jsr.w BattleGfxTextGauge
    pla
    sta.b window_text_attributes
    rts
.L3:
    lda.b #$CE
if !JP == 0
    jsr.w BattleGfxPutLetter
else
    jsr.w BattleGfxPutKana
endif
    lda.b #$09
    jsr.w BattleGfxTextFourDigits
    lda.b #$FF
    jmp.w BattleGfxPutLetter

; @routine C1:68A4 BattleGfxTextMemberMp
; WHAT IT DOES: Writes a member's magic points.
; HOW: Three digits of the word at 11 in his record.
; WAITS: no.
; Entry: a, high byte passes through; y, place in the rows. Exit: a as left; y moved on.
    %at($C168A4, $C168BF)
BattleGfxTextMemberMp:
    lda.b #$0B
    jmp.w BattleGfxTextThreeDigits

; @routine C1:6929 BattleGfxTextMemberMostMp
; WHAT IT DOES: Writes the most magic points a member can have.
; HOW: Three digits of the word at 13 in his record.
; WAITS: no.
; Entry: a, high byte passes through; y, place in the rows. Exit: a as left; y moved on.
    %at($C16929, $C16944)
BattleGfxTextMemberMostMp:
    lda.b #$0D
    jmp.w BattleGfxTextThreeDigits

; @routine C1:692E BattleGfxDigitsBlank
; WHAT IT DOES: Makes the four digit tiles of a word of a member's record, leading zeros
; as blanks.
; HOW: The digits go to $69 to $6C, tile of 0 in $68; blanks are $FF.
; WAITS: no.
; Entry: a, offset in the record at $10. Exit: a, of no use; x, 0.
    %at($C1692E, $C16949)
BattleGfxDigitsBlank:
    phy
    tay
    rep #$20
    lda.b [display_scratch_1],y
    tax
    tdc
    sep #$20
if !JP == 0
    lda.b #$B4
else
    lda.b #$53
endif
    sta.b number_zero_tile
    jsr.w BattleGfxNumberDigits
    jsr.w BattleGfxBlankLeadingZeros
    ldx.b zero_word
    ply
    rts

; @routine C1:6946 BattleGfxDigitsBlankSpecial
; WHAT IT DOES: The same with another tile for leading zeros, for the magic points.
; HOW: The tile is $C8 (US) or $67 (JP).
; WAITS: no.
; Entry: a, offset in the record at $10. Exit: a, of no use; x, 0.
    %at($C16946, $C16961)
BattleGfxDigitsBlankSpecial:
    phy
    tay
    rep #$20
    lda.b [display_scratch_1],y
    tax
    tdc
    sep #$20
if !JP == 0
    lda.b #$B4
else
    lda.b #$53
endif
    sta.b number_zero_tile
    jsr.w BattleGfxNumberDigits
    jsr.w BattleGfxReplaceLeadingZeros
    ldx.b zero_word
    ply
    rts

; @routine C1:695E BattleGfxReplaceLeadingZeros
; WHAT IT DOES: Puts tile $C8 (US) or $67 (JP) in place of the leading zeros of a number.
; HOW: Looks at the first three of the four digit tiles at $69 and stops at the first that
; is not the tile of 0 in $68.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C1695E, $C16979)
BattleGfxReplaceLeadingZeros:
    ldx.b zero_word
.L1:
    lda.b number_digit_tiles,x
    sec
    sbc.b number_zero_tile
    bne .L2
if !JP == 0
    lda.b #$C8
else
    lda.b #$67
endif
    sta.b number_digit_tiles,x
    inx
    cpx.w #$0003
    bne .L1
.L2:
    rts

; @routine C1:6972 BattleGfxTextFourDigits
; WHAT IT DOES: Writes a word of a member's record with four digits.
; HOW: Makes the digit tiles and writes them one by one.
; WAITS: no.
; Entry: a, offset in the record at $10; y, place in the rows. Exit: a as left; x, 4; y
; moved on.
    %at($C16972, $C1698D)
BattleGfxTextFourDigits:
    jsr.w BattleGfxDigitsBlank
.L1:
    lda.b number_digit_tiles,x
if !JP == 0
    jsr.w BattleGfxPutLetter
else
    jsr.w BattleGfxPutKana
endif
    inx
    cpx.w #$0004
    bne .L1
    rts

; @routine C1:6981 BattleGfxTextThreeDigits
; WHAT IT DOES: Writes a word of a member's record with three digits.
; HOW: Makes four digit tiles and writes the last three.
; WAITS: no.
; Entry: a, offset in the record at $10; y, place in the rows. Exit: a as left; y moved on.
    %at($C16981, $C1699C)
BattleGfxTextThreeDigits:
    jsr.w BattleGfxDigitsBlankSpecial
.L1:
    lda.b number_digit_tiles+1,x
if !JP == 0
    jsr.w BattleGfxPutLetter
else
    jsr.w BattleGfxPutKana
endif
    inx
    cpx.w #$0003
    bne .L1
    rts

; The jump table of BattleGfxTextPartyLine.
    %at($C167E0, $C167FB)
BattleGfxTextPartyLineTable:
    dw lo16(BattleGfxTextMember1)
    dw lo16(BattleGfxTextMember2)
    dw lo16(BattleGfxTextMember3)
    dw lo16(BattleGfxTextMember4)

; The jump table of BattleGfxTextMember.
    %at($C16814, $C1682F)
BattleGfxTextMemberTable:
    dw lo16(BattleGfxTextMemberName)
    dw lo16(BattleGfxTextMemberHp)
    dw lo16(BattleGfxTextMemberGaugeOrMostHp)
    dw lo16(BattleGfxTextMemberMp)
    dw lo16(BattleGfxTextMemberMostMp)
    dw lo16(BattleGfxTextMemberGaugeA)
    dw lo16(BattleGfxTextMemberGaugeB)
