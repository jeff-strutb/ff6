; The text of a row in a battle menu's list, turned into tiles. The text at $004F is
; letters and codes and ends with 0; bytes below $20 are codes. Every letter takes one
; tile in the lower line, and the tile over it in the upper line is blank, or in the
; Japanese version the mark that some letters carry.

; @routine C1:63A8 BattleGfxRowTextWrite
; WHAT IT DOES: Turns the text of one row of a list into tiles.
; HOW: The places come from $88DD on: the text, the tiles, how many tiles there are to a
; line and the tiles' second byte, which goes into three words at $0055, $0057 and $0059
; together with the blank and the two marks. The lower line is one line of tiles after the
; upper. Then letters and codes in turn until a 0.
; WAITS: no.
; Entry: nothing.
; Exit: 0.
    %at($C163A8, $C16380)
BattleGfxRowTextWrite:
    lda.w list_row_attributes
    sta.b row_blank_tile+1
    sta.b row_mark_tile_first+1
    sta.b row_mark_tile_second+1
    xba
    asl.w list_row_width
    stz.b battle_nmi_scratch_1+1
    ldx.w list_row_text_address
    stx.b row_text_pointer
    ldx.w list_row_map_place
    stx.b row_upper_tiles
    lda.b row_upper_tiles
    clc
    adc.w list_row_width
    sta.b row_lower_tiles
    lda.b row_upper_tiles+1
    adc.b #$00
    sta.b row_lower_tiles+1
    ldy.b zero_word
.L1:
    lda.b (row_text_pointer)
    beq .L3
    cmp.b #$20
    bcc .L2
if !JP == 0
    jsr.w BattleGfxRowTextPutTile
else
    jsr.w BattleGfxRowTextPutKana
endif
    inc.b row_text_pointer
    bne .L1
    inc.b row_text_pointer+1
    jmp.w .L1
.L2:
    jsr.w BattleGfxRowTextCode
    inc.b row_text_pointer
    bne .L1
    inc.b row_text_pointer+1
    jmp.w .L1
.L3:
    tdc
    xba
    rts

; @routine C1:63F4 BattleGfxRowTextStep
; WHAT IT DOES: Moves on to the next byte of a row's text.
; HOW: Adds 1 to the pointer at $004F, a byte at a time.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C163F4, $C163CC)
BattleGfxRowTextStep:
    inc.b row_text_pointer
    bne .L1
    inc.b row_text_pointer+1
.L1:
    rts

if !JP
; @routine_jp C1:63D3 BattleGfxRowTextPutKana
; WHAT IT DOES: Puts one letter of the Japanese text into the row, with its mark over it if
; it has one.
; HOW: Letters below $53 are those with a mark; all others go on into the plain routine.
; WAITS: no.
; Entry: the letter in the low byte, the tile's second byte in the high one, and the
; offset in the row. Exit: the tile put above, and the next offset.
    %at($C163D3, $C163D3)
BattleGfxRowTextPutKana:
    cmp.b #$53
    bcc BattleGfxRowTextPutMarked
endif

; @routine C1:63FB BattleGfxRowTextPutTile
; WHAT IT DOES: Puts one tile into the lower line of the row and a blank over it.
; HOW: The word goes in as it is; the blank is the word at $0055.
; WAITS: no.
; Entry: the tile and its second byte, and the offset in the row.
; Exit: the blank's word, whose high byte serves the next letter, and the next offset.
    %at($C163FB, $C163D7)
BattleGfxRowTextPutTile:
    rep #$20
    sta.b (row_lower_tiles),y
    lda.b row_blank_tile
if !JP == 0
    sta.b (row_upper_tiles),y
    sep #$20
    iny
    iny
    rts
else
    sta.b (row_upper_tiles),y
    sep #$20
    iny
    iny
    rts
endif

if !JP
; @routine_jp C1:63E4 BattleGfxRowTextPutMarked
; WHAT IT DOES: Puts a letter that carries a mark into the row, the plain letter below and
; the mark above.
; HOW: Letters from $49 on are 23 before their plain ones and take the mark at $0059, the
; others are 64 before theirs and take the one at $0057.
; WAITS: no.
; Entry: the letter in the low byte, the tile's second byte in the high one, and the
; offset in the row. Exit: the mark's word, and the next offset.
    %at($C163E4, $C163E4)
BattleGfxRowTextPutMarked:
    cmp.b #$49
    bcc .J1
    clc
    adc.b #$17
    rep #$20
    sta.b (row_lower_tiles),y
    lda.b row_mark_tile_second
    sta.b (row_upper_tiles),y
    sep #$20
    iny
    iny
    rts
.J1:
    clc
    adc.b #$40
    rep #$20
    sta.b (row_lower_tiles),y
    lda.b row_mark_tile_first
    sta.b (row_upper_tiles),y
    sep #$20
    iny
    iny
    rts
endif

; @routine C1:6408 BattleGfxRowTextCode
; WHAT IT DOES: Does what one of the codes in a row's text asks for.
; HOW: The code, doubled at $002C, picks a routine; $002D is the index's high byte, 0.
; WAITS: no.
; Entry: the code in the low byte, the tiles' second byte in the high one, and the offset
; in the row. Exit: what the code's routine hands back.
    %at($C16408, $C16408)
BattleGfxRowTextCode:
    sta.b battle_nmi_scratch_1
    asl.b battle_nmi_scratch_1
    ldx.b battle_nmi_scratch_1
    jmp.w (BattleGfxRowTextCodeTable,x)

; @routine C1:6447 BattleGfxRowTextNumberThree
; WHAT IT DOES: Code $16: writes the next byte as a number of three places.
; HOW: Hundreds and tens are counted at $0040 and $0041. A nought in front becomes a
; blank; the ones are always written.
; WAITS: no.
; Entry: the tiles' second byte in the high byte of A, and the offset in the row.
; Exit: the last blank's word, and the next offset.
    %at($C16447, $C16447)
BattleGfxRowTextNumberThree:
    jsr.w BattleGfxRowTextStep
    stz.b battle_nmi_scratch_11
    stz.b battle_nmi_scratch_11+1
    lda.b (row_text_pointer)
.L1:
    sec
    sbc.b #$64
    bcc .L2
    inc.b battle_nmi_scratch_11
    bra .L1
.L2:
    clc
    adc.b #$64
.L3:
    sec
    sbc.b #$0A
    bcc .L4
    inc.b battle_nmi_scratch_11+1
    bra .L3
.L4:
    clc
    adc.b #$0A
    pha
    lda.b battle_nmi_scratch_11
    bne .L5
if !JP == 0
    lda.b #$4B
else
    lda.b #$AC
endif
.L5:
    clc
if !JP == 0
    adc.b #$B4
else
    adc.b #$53
endif
    jsr.w BattleGfxRowTextPutTile
    lda.b battle_nmi_scratch_11+1
    ora.b battle_nmi_scratch_11
    bne .L6
    lda.b #$FF
    jsr.w BattleGfxRowTextPutTile
    bra .L7
.L6:
    lda.b battle_nmi_scratch_11+1
    clc
if !JP == 0
    adc.b #$B4
else
    adc.b #$53
endif
    jsr.w BattleGfxRowTextPutTile
.L7:
    pla

; @routine C1:648B BattleGfxRowTextDigit
; WHAT IT DOES: Writes one digit.
; HOW: The digits' tiles follow each other from $B4 on, in the Japanese version from $53.
; WAITS: no.
; Entry: the digit, the tiles' second byte in the high byte, and the offset in the row.
; Exit: the blank's word, and the next offset.
    %at($C1648B, $C1648B)
BattleGfxRowTextDigit:
    clc
if !JP == 0
    adc.b #$B4
else
    adc.b #$53
endif
    jmp.w BattleGfxRowTextPutTile

; @routine C1:6491 BattleGfxRowTextNumberTwo
; WHAT IT DOES: Code 2: writes the next byte as a number of two places. For 0 it writes two
; blanks.
; HOW: Tens are counted at $0040, the ones kept at $0041.
; WAITS: no.
; Entry: the tiles' second byte in the high byte of A, and the offset in the row.
; Exit: the last blank's word, and the next offset.
    %at($C16491, $C16491)
BattleGfxRowTextNumberTwo:
    jsr.w BattleGfxRowTextStep
    stz.b battle_nmi_scratch_11
    lda.b (row_text_pointer)
.L1:
    sec
    sbc.b #$0A
    bcc .L2
    inc.b battle_nmi_scratch_11
    jmp.w .L1
.L2:
    clc
    adc.b #$0A
    sta.b battle_nmi_scratch_11+1
    lda.b battle_nmi_scratch_11
    bne .L3
if !JP == 0
    lda.b #$4B
else
    lda.b #$AC
endif
.L3:
    clc
if !JP == 0
    adc.b #$B4
else
    adc.b #$53
endif
    jsr.w BattleGfxRowTextPutTile
    lda.b battle_nmi_scratch_11+1
    ora.b battle_nmi_scratch_11
    bne .L4
    lda.b #$FF
    jmp.w BattleGfxRowTextPutTile
.L4:
    lda.b battle_nmi_scratch_11+1
    clc
if !JP == 0
    adc.b #$B4
else
    adc.b #$53
endif
    jmp.w BattleGfxRowTextPutTile

; @routine C1:64C6 BattleGfxRowTextRawTile
; WHAT IT DOES: Code 3: puts the next byte into the row as it is, for tiles whose numbers
; would be taken for codes.
; HOW: Steps the text on to it and puts it in.
; WAITS: no.
; Entry: the tiles' second byte in the high byte of A, and the offset in the row.
; Exit: the blank's word, and the next offset.
    %at($C164C6, $C164C6)
BattleGfxRowTextRawTile:
    jsr.w BattleGfxRowTextStep
    lda.b (row_text_pointer)
    jmp.w BattleGfxRowTextPutTile

; @routine C1:64CE BattleGfxRowTextSetLook
; WHAT IT DOES: Code 4: takes the next byte as the second byte of all tiles from here on,
; which is how names that cannot be chosen turn grey.
; HOW: Writes it into the blank's word and the two marks' and hands it back for the next
; letter.
; WAITS: no.
; Entry: nothing.
; Exit: the new second byte in the high byte.
    %at($C164CE, $C164CE)
BattleGfxRowTextSetLook:
    jsr.w BattleGfxRowTextStep
    lda.b (row_text_pointer)
    sta.b row_blank_tile+1
    sta.b row_mark_tile_first+1
    sta.b row_mark_tile_second+1
    xba
    rts

; @routine C1:64DB BattleGfxRowTextBlanks
; WHAT IT DOES: Code 5: writes as many blanks as the next byte says.
; HOW: Counts them down at $0040; 0 would mean 256.
; WAITS: no.
; Entry: the tiles' second byte in the high byte of A, and the offset in the row.
; Exit: the last blank's word, and the next offset.
    %at($C164DB, $C164DB)
BattleGfxRowTextBlanks:
    jsr.w BattleGfxRowTextStep
    lda.b (row_text_pointer)
    sta.b battle_nmi_scratch_11
.L1:
    lda.b #$FF
    jsr.w BattleGfxRowTextPutTile
    dec.b battle_nmi_scratch_11
    bne .L1
    rts

; @routine C1:64EC BattleGfxRowTextMagitekName
; WHAT IT DOES: Code 6: writes the name of the Magitek attack whose number is the next
; byte.
; HOW: Names of ten letters (eight in the Japanese version) at E6:F9AD. For $FF it writes
; as many blanks.
; WAITS: no.
; Entry: the tiles' second byte in the high byte of A, and the offset in the row.
; Exit: the last blank's word, and the next offset.
    %at($C164EC, $C164EC)
BattleGfxRowTextMagitekName:
    jsr.w BattleGfxRowTextStep
    lda.b (row_text_pointer)
    cmp.b #$FF
    bne .L1
if !JP == 0
    lda.b #$0A
else
    lda.b #$08
endif
    jmp.w BattleGfxListBlanks
.L1:
    sta.b battle_nmi_scratch_1
if !JP == 0
    lda.b #$0A
else
    lda.b #$08
endif
    sta.b battle_nmi_scratch_2
    sta.b battle_nmi_scratch_11
    jsr.w BattleGfxMultiplyBytesByShifts
    ldx.b battle_nmi_scratch_3
.L2:
    lda.l magitek_names,x
if !JP == 0
    jsr.w BattleGfxRowTextPutTile
else
    jsr.w BattleGfxRowTextPutKana
endif
    inx
    dec.b battle_nmi_scratch_11
    bne .L2
    rts

; @routine C1:6514 BattleGfxRowTextItemKind
; WHAT IT DOES: In the US version code $12: writes the kind of the item whose number is the
; next byte, "SWORD" and so on. In the Japanese version this is code $0E and writes the
; item's name.
; HOW: The first letter of an item's name is the little picture of its kind, $D8 and up,
; and picks one of the seven letter words at D2:6F00. For no item, or one without a
; picture, it writes seven blanks. The Japanese names are nine letters at D2:B300, and so
; are the blanks. The colour is taken anew from $0056.
; WAITS: no.
; Entry: the tiles' second byte in the high byte of A, and the offset in the row.
; Exit: the last blank's word, and the next offset.
    %at($C16514, $C16514)
BattleGfxRowTextItemKind:
    jsr.w BattleGfxRowTextStep
    lda.b (row_text_pointer)
    cmp.b #$FF
    bne .L2
if !JP == 0
.L1:
    lda.b #$07
else
    lda.b #$09
endif
    jmp.w BattleGfxListBlanks
.L2:
    sta.b battle_nmi_scratch_1
if !JP == 0
    lda.b #$0D
    sta.b battle_nmi_scratch_2
    jsr.w BattleGfxMultiplyBytesByShifts
    ldx.b battle_nmi_scratch_3
    lda.l item_names,x
    cmp.b #$FF
    beq .L1
    sec
    sbc.b #$D8
    sta.b battle_nmi_scratch_1
    lda.b #$07
    sta.b battle_nmi_scratch_2
    sta.b battle_nmi_scratch_11
    jsr.w BattleGfxMultiplyBytesByShifts
    ldx.b battle_nmi_scratch_3
else
    rep #$20
    lda.b battle_nmi_scratch_1
    asl a
    asl a
    asl a
    clc
    adc.b battle_nmi_scratch_1
    tax
    sep #$20
endif
    lda.b row_blank_tile+1
    xba
if !JP == 0
.L3:
    lda.l item_kind_names,x
    jsr.w BattleGfxRowTextPutTile
    inx
    dec.b battle_nmi_scratch_11
    bne .L3
    rts
else
    lda.b #$09
    sta.b battle_nmi_scratch_11
.J1:
    lda.l item_names,x
    jsr.w BattleGfxRowTextPutKana
    inx
    dec.b battle_nmi_scratch_11
    bne .J1
    rts
endif

if !JP == 0
; @routine C1:6555 BattleGfxRowTextItemName
; WHAT IT DOES: Code $0E of the US version: writes the name of the item whose number is the
; next byte.
; HOW: Names of 13 letters at D2:B300, the first being the little picture of the item's
; kind. For $FF it writes as many blanks. The colour is taken anew from $0056.
; WAITS: no.
; Entry: the tiles' second byte in the high byte of A, and the offset in the row.
; Exit: the last blank's word, and the next offset.
    %at($C16555, $C16555)
BattleGfxRowTextItemName:
    jsr.w BattleGfxRowTextStep
    lda.b (row_text_pointer)
    cmp.b #$FF
    bne .L1
    lda.b #$0D
    jmp.w BattleGfxListBlanks
.L1:
    sta.b battle_nmi_scratch_1
    lda.b #$0D
    sta.b battle_nmi_scratch_2
    jsr.w BattleGfxMultiplyBytesByShifts
    ldx.b battle_nmi_scratch_3
    lda.b row_blank_tile+1
    xba
    lda.b #$0D
    sta.b battle_nmi_scratch_11
.L2:
    lda.l item_names,x
    jsr.w BattleGfxRowTextPutTile
    inx
    dec.b battle_nmi_scratch_11
    bne .L2
    rts
endif

; @routine C1:6582 BattleGfxRowTextAttackNameWide
; WHAT IT DOES: Code $11 of the US version: writes the name of the attack whose number is
; the next byte, a spell's or a gap filled up to ten letters. In the Japanese version no
; code leads here; the routine fills up to nine.
; HOW: The US version calls the routine for attack names and adds three blanks after the
; short names. The Japanese one does it all itself: espers of eight letters from E6:F6E1
; and one blank, or other names of five letters and four blanks, in the colour at $0056.
; WAITS: no.
; Entry: the tiles' second byte in the high byte of A, and the offset in the row.
; Exit: the last word, and the next offset.
    %at($C16582, $C16545)
BattleGfxRowTextAttackNameWide:
if !JP == 0
    jsr.w BattleGfxRowTextAttackName
else
    jsr.w BattleGfxRowTextStep
endif
    lda.b (row_text_pointer)
    cmp.b #$FF
if !JP == 0
    beq .L2
else
    bne .L1
    lda.b #$09
    jmp.w BattleGfxListBlanks
endif
.L1:
    cmp.b #$36
if !JP == 0
    bcc .L2
else
    bcc .J2
    sec
    sbc.b #$36
    sta.b battle_nmi_scratch_1
    rep #$20
    lda.b battle_nmi_scratch_1
    and.w #$00FF
    asl a
    asl a
    asl a
    tax
    sep #$20
    lda.b row_blank_tile+1
    xba
    lda.b #$08
    sta.b battle_nmi_scratch_11
.J1:
    lda.l esper_names,x
    jsr.w BattleGfxRowTextPutKana
    inx
    dec.b battle_nmi_scratch_11
    bne .J1
    lda.b #$FF
    jsr.w BattleGfxRowTextPutKana
endif
    rts
if !JP == 0
.L2:
    lda.b #$03
else
.J2:
    rep #$20
    and.w #$00FF
    sta.b battle_nmi_scratch_2
    asl a
    asl a
    clc
    adc.b battle_nmi_scratch_2
    tax
    tdc
    sep #$20
    lda.b row_blank_tile+1
    xba
    lda.b #$05
    sta.b battle_nmi_scratch_11
.J3:
    lda.l lore_names,x
    jsr.w BattleGfxRowTextPutKana
    inx
    dec.b battle_nmi_scratch_11
    bne .J3
    lda.b #$FF
    jsr.w BattleGfxRowTextPutKana
    lda.b #$FF
    jsr.w BattleGfxRowTextPutKana
    lda.b #$FF
    jsr.w BattleGfxRowTextPutKana
    lda.b #$FF
endif
if !JP == 0
    jmp.w BattleGfxListBlanks
else
    jmp.w BattleGfxRowTextPutKana
endif

; @routine C1:6595 BattleGfxRowTextAttackName
; WHAT IT DOES: Code $0F: writes the name of the attack whose number is the next byte.
; HOW: Three tables: spells of seven letters (five in the Japanese version), from $36 on
; espers of eight, and in the US version from $51 on names of ten. For $FF it writes the
; blanks of a spell. ORIGINAL BUG: from $36 on the number that the table starts with is
; taken off, but the result is put into the wrong half of A. The name comes from far
; behind the right one, and its first letter gets the number as its colour. The lists only
; ask for spells here, so it does not show.
; WAITS: no.
; Entry: the tiles' second byte in the high byte of A, and the offset in the row.
; Exit: the last blank's word, and the next offset.
    %at($C16595, $C165B9)
BattleGfxRowTextAttackName:
    jsr.w BattleGfxRowTextStep
    lda.b (row_text_pointer)
    sta.b battle_nmi_scratch_1
    cmp.b #$FF
    bne .L1
if !JP == 0
    lda.b #$07
else
    lda.b #$05
endif
    jmp.w BattleGfxListBlanks
.L1:
    cmp.b #$36
if !JP == 0
    bcc .L5
else
    bcc .J1
endif
if !JP == 0
    cmp.b #$51
    bcc .L3
    sec
    sbc.b #$51
    xba
    lda.b #$0A
    sta.b battle_nmi_scratch_2
    sta.b battle_nmi_scratch_11
    jsr.w BattleGfxMultiplyBytesByShifts
    ldx.b battle_nmi_scratch_3
.L2:
    lda.l attack_names,x
    jsr.w BattleGfxRowTextPutTile
    inx
    dec.b battle_nmi_scratch_11
    bne .L2
    rts
endif
.L3:
    sec
    sbc.b #$36
    xba
    lda.b #$08
    sta.b battle_nmi_scratch_2
    sta.b battle_nmi_scratch_11
    jsr.w BattleGfxMultiplyBytesByShifts
    ldx.b battle_nmi_scratch_3
.L4:
    lda.l esper_names,x
if !JP == 0
    jsr.w BattleGfxRowTextPutTile
else
    jsr.w BattleGfxRowTextPutKana
endif
    inx
    dec.b battle_nmi_scratch_11
if !JP == 0
    bne .L4
    rts
.L5:
    lda.b #$07
    sta.b battle_nmi_scratch_2
    sta.b battle_nmi_scratch_11
    jsr.w BattleGfxMultiplyBytesByShifts
    ldx.b battle_nmi_scratch_3
.L6:
    lda.l spell_names,x
    jsr.w BattleGfxRowTextPutTile
    inx
    dec.b battle_nmi_scratch_11
    bne .L6
    rts
else
    bne .L4
    rts
.J1:
    lda.b #$05
    sta.b battle_nmi_scratch_2
    sta.b battle_nmi_scratch_11
    jsr.w BattleGfxMultiplyBytesByShifts
    ldx.b battle_nmi_scratch_3
.J2:
    lda.l lore_names,x
    jsr.w BattleGfxRowTextPutKana
    inx
    dec.b battle_nmi_scratch_11
    bne .J2
    rts
endif

; The jump table of BattleGfxRowTextCode.
    %at($C16411, $C16411)
BattleGfxRowTextCodeTable:
if !JP
    dw lo16(BattleGfxTextCodeNothing)
    dw lo16(BattleGfxTextNewLine)
    dw lo16(BattleGfxRowTextNumberTwo)
    dw lo16(BattleGfxRowTextRawTile)
    dw lo16(BattleGfxRowTextSetLook)
    dw lo16(BattleGfxRowTextBlanks)
    dw lo16(BattleGfxRowTextMagitekName)
    dw lo16(BattleGfxTextCodeNothing)
    dw lo16(BattleGfxTextCodeNothing)
    dw lo16(BattleGfxTextCodeNothing)
    dw lo16(BattleGfxTextCodeNothing)
    dw lo16(BattleGfxTextCodeNothing)
    dw lo16(BattleGfxTextCodeNothing)
    dw lo16(BattleGfxTextCodeNothing)
    dw lo16(BattleGfxRowTextItemKind)
    dw lo16(BattleGfxRowTextAttackName)
    dw lo16(BattleGfxTextCodeNothing)
    dw lo16(BattleGfxTextCodeNothing)
    dw lo16(BattleGfxTextCodeNothing)
    dw lo16(BattleGfxTextCodeNothing)
    dw lo16(BattleGfxTextCodeNothing)
    dw lo16(BattleGfxTextCodeNothing)
    dw lo16(BattleGfxRowTextNumberThree)
    dw lo16(BattleGfxListEsperName)
    dw lo16(BattleGfxListMonsterNameJp)
    dw lo16(BattleGfxListLoreNameJp)
    dw lo16(BattleGfxListEsperNameJp)
else
    dw lo16(BattleGfxTextCodeNothing)
    dw lo16(BattleGfxTextNewLine)
    dw lo16(BattleGfxRowTextNumberTwo)
    dw lo16(BattleGfxRowTextRawTile)
    dw lo16(BattleGfxRowTextSetLook)
    dw lo16(BattleGfxRowTextBlanks)
    dw lo16(BattleGfxRowTextMagitekName)
    dw lo16(BattleGfxTextCodeNothing)
    dw lo16(BattleGfxTextCodeNothing)
    dw lo16(BattleGfxTextCodeNothing)
    dw lo16(BattleGfxTextCodeNothing)
    dw lo16(BattleGfxTextCodeNothing)
    dw lo16(BattleGfxTextCodeNothing)
    dw lo16(BattleGfxTextCodeNothing)
    dw lo16(BattleGfxRowTextItemName)
    dw lo16(BattleGfxRowTextAttackName)
    dw lo16(BattleGfxTextCodeNothing)
    dw lo16(BattleGfxRowTextAttackNameWide)
    dw lo16(BattleGfxRowTextItemKind)
    dw lo16(BattleGfxTextCodeNothing)
    dw lo16(BattleGfxTextCodeNothing)
    dw lo16(BattleGfxTextCodeNothing)
    dw lo16(BattleGfxRowTextNumberThree)
    dw lo16(BattleGfxListDanceName)
    dw lo16(BattleGfxListMonsterName)
    dw lo16(BattleGfxListLoreName)
    dw lo16(BattleGfxListEsperName)
endif
