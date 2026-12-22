; The text of the battle's windows: letters, new lines, numbers, blanks.

; @routine C1:66AE BattleGfxDrawWindowText
; WHAT IT DOES: Draws a text into the tile map of a battle window.
; HOW: Takes the text's address, the window's place, its row length in tiles and the
; tiles' attributes from $88D7 to $88DC. The row length is doubled where it is, to bytes,
; and gives the second row. Then letters and codes in turn until a 0.
; WAITS: no.
; Entry: a, of which only the high byte counts: it goes on to the codes, 0 in use.
; Exit: a, 0 with that high byte as the codes leave it.
    %at($C166AE, $C166AD)
BattleGfxDrawWindowText:
    lda.w window_text_attributes_start
    sta.b window_text_attributes
    asl.w window_text_width
    ldx.w window_text_address
    stx.b battle_text_pointer
    ldx.w window_text_map_place
    stx.b window_text_upper_row
    lda.b window_text_upper_row
    clc
    adc.w window_text_width
    sta.b window_text_lower_row
    lda.b message_dimmed
    adc.b #$00
    sta.b window_text_lower_row+1
    ldy.b zero_word
.L1:
    lda.b (battle_text_pointer)
    beq .L3
    cmp.b #$20
    bcc .L2
if !JP == 0
    jsr.w BattleGfxPutLetter
else
    jsr.w BattleGfxPutKana
endif
    jsr.w BattleGfxNextTextByte
    bra .L1
.L2:
    jsr.w BattleGfxDoTextCode
    jsr.w BattleGfxNextTextByte
    bra .L1
.L3:
    rts

; @routine C1:66E9 BattleGfxNextTextByte
; WHAT IT DOES: Moves the text pointer at $48 on by one.
; HOW: Low byte, then the high one when the low one has gone round.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C166E9, $C166E8)
BattleGfxNextTextByte:
    inc.b battle_text_pointer
    bne .L1
    inc.b battle_text_pointer+1
.L1:
    rts

if !JP
; @routine_jp C1:66EF BattleGfxPutKana
; WHAT IT DOES: Writes a letter that may carry a voicing mark.
; HOW: Letters below $53 do and go to the routine for them.
; WAITS: no.
; Entry: a, the letter; y, place in the rows. Exit: y, the next place.
    %at($C166EF, $C166EF)
BattleGfxPutKana:
    cmp.b #$53
    bcc BattleGfxPutVoicedKana
endif

; @routine C1:66F0 BattleGfxPutLetter
; WHAT IT DOES: Writes a letter with nothing over it.
; HOW: The letter goes to the lower row, a blank to the upper one.
; WAITS: no.
; Entry: a, the letter; y, place in the rows. Exit: y, the next place.
    %at($C166F0, $C166F3)
BattleGfxPutLetter:
    sta.b (window_text_lower_row),y
    lda.b #$FF

; @routine C1:66F4 BattleGfxPutLetterTop
; WHAT IT DOES: Finishes a letter: the tile over it and the attributes of both.
; HOW: The lower row's attributes are written before the upper row's.
; WAITS: no.
; Entry: a, the tile for the upper row; y, place in the rows. Exit: y, the next place.
    %at($C166F4, $C166F7)
BattleGfxPutLetterTop:
    sta.b (window_text_upper_row),y
    iny
    lda.b window_text_attributes
    sta.b (window_text_lower_row),y
    sta.b (window_text_upper_row),y
    iny
    rts

if !JP
; @routine_jp C1:6702 BattleGfxPutVoicedKana
; WHAT IT DOES: Writes a letter below $53 as its plain form with a mark over it.
; HOW: From $49 on the plain letter is $17 further and the mark tile $52; below it is $40
; further and the mark tile $51.
; WAITS: no.
; Entry: a, the letter; y, place in the rows. Exit: y, the next place.
    %at($C16702, $C16702)
BattleGfxPutVoicedKana:
    cmp.b #$49
    bcc .J1
    clc
    adc.b #$17
    sta.b (window_text_lower_row),y
    lda.b #$52
    jmp.w BattleGfxPutLetterTop
.J1:
    clc
    adc.b #$40
    sta.b (window_text_lower_row),y
    lda.b #$51
    jmp.w BattleGfxPutLetterTop
endif

; @routine C1:66FF BattleGfxDoTextCode
; WHAT IT DOES: Does one of the text's codes.
; HOW: Jumps through a table with twice the code as index.
; WAITS: no.
; Entry: a, low byte the code; y, place in the rows. Exit: both as the code leaves them.
    %at($C166FF, $C1671A)
BattleGfxDoTextCode:
    asl a
    tax
    jmp.w (BattleGfxTextCodeTable,x)

; @routine C1:6744 BattleGfxTextCodeNothing
; WHAT IT DOES: Nothing: the codes that are not in use.
; HOW: Returns. Three code tables share it.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C16744, $C1675F)
BattleGfxTextCodeNothing:
    rts

; @routine C1:6745 BattleGfxTextNewLine
; WHAT IT DOES: Goes on to the next line of the window.
; HOW: Both rows move two rows of tiles down and the place goes back to 0. The high byte
; of A is taken into the sum; it is 0 in use.
; WAITS: no.
; Entry: a, high byte. Exit: a and y 0.
    %at($C16745, $C16760)
BattleGfxTextNewLine:
    lda.w window_text_width
    rep #$20
    pha
    asl a
    clc
    adc.b window_text_upper_row
    sta.b window_text_upper_row
    pla
    clc
    adc.b window_text_upper_row
    sta.b window_text_lower_row
    tdc
    tay
    sep #$20
    rts

; @routine C1:675C BattleGfxTextTwoDigits
; WHAT IT DOES: Writes the operand as a number of two digits; 0 shows as two blanks.
; HOW: Tens by taking away ten at a time, counted in $10, ones left in $11. A leading
; zero is a blank. Above 99 the first digit runs on into other tiles.
; WAITS: no.
; Entry: y, place in the rows. Exit: y moved on by two letters.
    %at($C1675C, $C16777)
BattleGfxTextTwoDigits:
    jsr.w BattleGfxNextTextByte
    stz.b display_scratch_1
    lda.b (battle_text_pointer)
.L1:
    sec
    sbc.b #$0A
    bcc .L2
    inc.b display_scratch_1
    jmp.w .L1
.L2:
    clc
    adc.b #$0A
    sta.b display_scratch_1+1
    lda.b display_scratch_1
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
    jsr.w BattleGfxPutLetter
    lda.b display_scratch_1+1
    ora.b display_scratch_1
    bne .L4
    lda.b #$FF
    jmp.w BattleGfxPutLetter
.L4:
    lda.b display_scratch_1+1
    clc
if !JP == 0
    adc.b #$B4
else
    adc.b #$53
endif
    jmp.w BattleGfxPutLetter

; @routine C1:6791 BattleGfxTextTile
; WHAT IT DOES: Writes the operand as a tile as it is, also when it is a code's number.
; HOW: Steps on, reads and writes it.
; WAITS: no.
; Entry: y, place in the rows. Exit: y, the next place.
    %at($C16791, $C167AC)
BattleGfxTextTile:
    jsr.w BattleGfxNextTextByte
    lda.b (battle_text_pointer)
    jmp.w BattleGfxPutLetter

; @routine C1:6799 BattleGfxTextSetAttributes
; WHAT IT DOES: Sets the attributes (the colours above all) of the letters that follow.
; HOW: The operand goes to $4E.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C16799, $C167B4)
BattleGfxTextSetAttributes:
    jsr.w BattleGfxNextTextByte
    lda.b (battle_text_pointer)
    sta.b window_text_attributes
    rts

; @routine C1:67A1 BattleGfxTextBlanks
; WHAT IT DOES: Writes as many blanks as the operand says.
; HOW: Counted down in $10; 0 would be 256.
; WAITS: no.
; Entry: y, place in the rows. Exit: y moved on.
    %at($C167A1, $C167BC)
BattleGfxTextBlanks:
    jsr.w BattleGfxNextTextByte
    lda.b (battle_text_pointer)
    sta.b display_scratch_1
.L1:
    lda.b #$FF
    jsr.w BattleGfxPutLetter
    dec.b display_scratch_1
    bne .L1
    rts

; The jump table of BattleGfxDoTextCode.
    %at($C16704, $C1671F)
BattleGfxTextCodeTable:
if !JP
    dw lo16(BattleGfxTextCodeNothing)
    dw lo16(BattleGfxTextNewLine)
    dw lo16(BattleGfxTextTwoDigits)
    dw lo16(BattleGfxTextTile)
    dw lo16(BattleGfxTextSetAttributes)
    dw lo16(BattleGfxTextBlanks)
    dw lo16(BattleGfxTextCodeNothing)
    dw lo16(BattleGfxTextPartyLine1)
    dw lo16(BattleGfxTextPartyLine2)
    dw lo16(BattleGfxTextPartyLine3)
    dw lo16(BattleGfxTextPartyLine4)
    dw lo16(BattleGfxTextMonsterName)
    dw lo16(BattleGfxTextMonsterCountJp)
    dw lo16(BattleGfxTextCommandNameJp)
    dw lo16(BattleGfxTextStateName)
    dw lo16(BattleGfxTextItemKind)
    dw lo16(BattleGfxTextCommandName)
    dw lo16(BattleGfxTextCodeNothing)
    dw lo16(BattleGfxTextCodeNothing)
    dw lo16(BattleGfxTextCodeNothing)
    dw lo16(BattleGfxTextCodeNothing)
    dw lo16(BattleGfxTextCodeNothing)
    dw lo16(BattleGfxTextCodeNothing)
    dw lo16(BattleGfxTextCodeNothing)
    dw lo16(BattleGfxTextCodeNothing)
    dw lo16(BattleGfxTextCodeNothing)
    dw lo16(BattleGfxTextCodeNothing)
    dw lo16(BattleGfxTextCodeNothing)
    dw lo16(BattleGfxTextCodeNothing)
    dw lo16(BattleGfxTextCodeNothing)
    dw lo16(BattleGfxTextCodeNothing)
    dw lo16(BattleGfxTextCodeNothing)
else
    dw lo16(BattleGfxTextCodeNothing)
    dw lo16(BattleGfxTextNewLine)
    dw lo16(BattleGfxTextTwoDigits)
    dw lo16(BattleGfxTextTile)
    dw lo16(BattleGfxTextSetAttributes)
    dw lo16(BattleGfxTextBlanks)
    dw lo16(BattleGfxTextCodeNothing)
    dw lo16(BattleGfxTextPartyLine1)
    dw lo16(BattleGfxTextPartyLine2)
    dw lo16(BattleGfxTextPartyLine3)
    dw lo16(BattleGfxTextPartyLine4)
    dw lo16(BattleGfxTextMonsterName)
    dw lo16(BattleGfxTextCommandNameJp)
    dw lo16(BattleGfxTextCommandName)
    dw lo16(BattleGfxTextItemName)
    dw lo16(BattleGfxTextAttackName)
    dw lo16(BattleGfxTextStateName)
    dw lo16(BattleGfxTextAttackNameWide)
    dw lo16(BattleGfxTextItemKind)
    dw lo16(BattleGfxTextCodeNothing)
    dw lo16(BattleGfxTextCodeNothing)
    dw lo16(BattleGfxTextCodeNothing)
    dw lo16(BattleGfxTextCodeNothing)
    dw lo16(BattleGfxTextCodeNothing)
    dw lo16(BattleGfxTextCodeNothing)
    dw lo16(BattleGfxTextCodeNothing)
    dw lo16(BattleGfxTextCodeNothing)
    dw lo16(BattleGfxTextCodeNothing)
    dw lo16(BattleGfxTextCodeNothing)
    dw lo16(BattleGfxTextCodeNothing)
    dw lo16(BattleGfxTextCodeNothing)
    dw lo16(BattleGfxTextCodeNothing)
endif
