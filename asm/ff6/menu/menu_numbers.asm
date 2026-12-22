; Numbers turned into digits, and digits written into the menu's tile maps.

; @routine C3:0486 MenuDigitsLastThreeOfFive
; WHAT IT DOES: Writes the last three of five digits.
; HOW: Digits 2 to 4 of the text at $F7.
; WAITS: no.
; Entry: X is the place in the tile map. Exit: nothing.
    %at($C30486, $C30509)
MenuDigitsLastThreeOfFive:
    ldy.w #$0005
    sty.b menu_scratch_byte_1
    ldy.w #$0002
    bra MenuDigits

; @routine C3:0490 MenuDigitsLastFourOfFive
; WHAT IT DOES: Writes the last four of five digits.
; HOW: Digits 1 to 4 of the text at $F7.
; WAITS: no.
; Entry: X is the place in the tile map. Exit: carry set.
    %at($C30490, $C30513)
MenuDigitsLastFourOfFive:
    ldy.w #$0005
    sty.b menu_scratch_byte_1
    ldy.w #$0001
    bra MenuDigits

; @routine C3:049A MenuDigitsFive
; WHAT IT DOES: Writes all of five digits.
; HOW: Digits 0 to 4 of the text at $F7.
; WAITS: no.
; Entry: X is the place in the tile map. Exit: nothing.
    %at($C3049A, $C3051D)
MenuDigitsFive:
    ldy.w #$0005
    sty.b menu_scratch_byte_1
    ldy.b zero_word
    bra MenuDigits

; @routine C3:04A3 MenuDigitsEight
; WHAT IT DOES: Writes all of eight digits.
; HOW: Digits 0 to 7 of the text at $F7.
; WAITS: no.
; Entry: X is the place in the tile map. Exit: nothing.
    %at($C304A3, $C30526)
MenuDigitsEight:
    ldy.w #$0008
    sty.b menu_scratch_byte_1
    ldy.b zero_word
    bra MenuDigits

; @routine C3:04AC MenuDigitsLastSevenOfEight
; WHAT IT DOES: Writes the last seven of eight digits, as for money.
; HOW: Digits 1 to 7 of the text at $F7.
; WAITS: no.
; Entry: X is the place in the tile map. Exit: nothing.
    %at($C304AC, $C3052F)
MenuDigitsLastSevenOfEight:
    ldy.w #$0008
    sty.b menu_scratch_byte_1
    ldy.w #$0001
    bra MenuDigits

; @routine C3:04B6 MenuDigitsLastTwoOfThree
; WHAT IT DOES: Writes the last two of three digits, as for levels and counts of items.
; HOW: Digits 1 and 2 of the text at $F7.
; WAITS: no.
; Entry: X is the place in the tile map. Exit: carry set.
    %at($C304B6, $C30539)
MenuDigitsLastTwoOfThree:
    ldy.w #$0003
    sty.b menu_scratch_byte_1
    ldy.w #$0001
    bra MenuDigits

; @routine C3:04C0 MenuDigitsThree
; WHAT IT DOES: Writes all of three digits.
; HOW: Digits 0 to 2 of the text at $F7.
; WAITS: no.
; Entry: X is the place in the tile map. Exit: carry set.
    %at($C304C0, $C30543)
MenuDigitsThree:
    ldy.w #$0003
    sty.b menu_scratch_byte_1
    ldy.b zero_word

; @routine C3:04C7 MenuDigits
; WHAT IT DOES: Writes digits into a tile map in bank $7E.
; HOW: Each digit's tile number is followed by the attribute byte at $29.
; WAITS: no.
; Entry: X is the place in the map, Y the first digit of the text at $F7, $E0 the one to stop
; at. Exit: carry set.
    %at($C304C7, $C3054A)
MenuDigits:
    stx.b menu_scratch_address_2
    lda.b #$7E
    sta.b menu_scratch_bank_2
    tyx
    ldy.b zero_word
.L1:
    lda.b menu_digits,x
    sta.b [menu_scratch_address_2],y
    iny
    lda.b menu_text_attribute
    sta.b [menu_scratch_address_2],y
    iny
    inx
    cpx.b menu_scratch_byte_1
    bne .L1
    rts

; @routine C3:04E0 MenuNumberByte
; WHAT IT DOES: Turns a byte into three digits with blanks for leading zeros.
; HOW: The digits, then up to two zeros at the front are blanked.
; WAITS: no.
; Entry: A is the number. Exit: digits at $F7; carry from the last compare of a digit with the
; zero, which is always set.
    %at($C304E0, $C30563)
MenuNumberByte:
    jsr.w MenuNumberByteZeros
    ldy.b zero_word
    ldx.w #$0002
.L1:
    lda.w menu_digits,y
if !JP == 0
    cmp.b #$B4
else
    cmp.b #$53
endif
    bne .L2
    lda.b #$FF
    sta.w menu_digits,y
    iny
    dex
    bne .L1
.L2:
    rts

; @routine C3:04F9 MenuNumberByteZeros
; WHAT IT DOES: Turns a byte into three digits, leading zeros and all.
; HOW: Takes away 100, 10 and 1 as often as each goes. After each digit the original also writes
; a useless sum to $F3: what was left minus the unit, plus the byte at $ED, where $E3, the unit,
; was surely meant.
; WAITS: no.
; Entry: A is the number. Exit: digits at $F7.
    %at($C304F9, $C3057C)
MenuNumberByteZeros:
    sta.b menu_scratch_byte_1
    lda.b #$03
    sta.b menu_scratch_byte_5
    ldy.b zero_word
    tyx
.L1:
    stz.b menu_scratch_byte_2
    lda.l menu_units_byte,x
    inx
    sta.b menu_scratch_byte_4
.L2:
    lda.b menu_scratch_byte_1
    sec
    sbc.b menu_scratch_byte_4
    bcc .L3
    sta.b menu_scratch_byte_1
    inc.b menu_scratch_byte_2
    bra .L2
.L3:
    clc
    adc.b menu_scratch_bank_2
    sta.b menu_scratch_word_2
    lda.b menu_scratch_byte_2
    clc
if !JP == 0
    adc.b #$B4
else
    adc.b #$53
endif
    sta.w menu_digits,y
    iny
    dec.b menu_scratch_byte_5
    bne .L1
    rts

; @routine C3:052E MenuNumberWord
; WHAT IT DOES: Turns a word into five digits with blanks for leading zeros.
; HOW: Takes away 10000, 1000, 100, 10 and 1 as often as each goes, counting at $EB; up to four
; zeros at the front are blanked.
; WAITS: no.
; Entry: the number at $F3, which is used up. Exit: digits at $F7.
    %at($C3052E, $C305B1)
MenuNumberWord:
    lda.b #$05
    sta.b menu_scratch_byte_1
    ldy.b zero_word
    tyx
.L1:
    rep #$20
    lda.l menu_units_word,x
    inx
    inx
    sta.b menu_scratch_bank_2
    stz.b menu_scratch_address_2
.L2:
    sec
    lda.b menu_scratch_word_2
    sbc.b menu_scratch_bank_2
    bcc .L3
    sta.b menu_scratch_word_2
    inc.b menu_scratch_address_2
    bra .L2
.L3:
    clc
    adc.b menu_scratch_bank_2
    sta.b menu_scratch_word_2
    sep #$20
    lda.b menu_scratch_address_2
    clc
if !JP == 0
    adc.b #$B4
else
    adc.b #$53
endif
    sta.w menu_digits,y
    iny
    dec.b menu_scratch_byte_1
    bne .L1
    ldy.b zero_word
    ldx.w #$0004
.L4:
    lda.w menu_digits,y
if !JP == 0
    cmp.b #$B4
else
    cmp.b #$53
endif
    bne .L5
    lda.b #$FF
    sta.w menu_digits,y
    iny
    dex
    bne .L4
.L5:
    rts

; @routine C3:0582 MenuNumberLong
; WHAT IT DOES: Turns a 24-bit number into eight digits with blanks for leading zeros: money
; and experience.
; HOW: Takes away the powers of ten from 10000000 down, whose low words are at C3:05DE and high
; words at C3:05EE, as often as each goes; up to seven zeros at the front are blanked.
; WAITS: no.
; Entry: the number at $F1 to $F3, which is used up. Exit: digits at $F7.
    %at($C30582, $C30605)
MenuNumberLong:
    stz.b menu_scratch_word_2+1
    lda.b #$08
    sta.b menu_scratch_byte_1
    ldy.b zero_word
    tyx
.L1:
    rep #$20
    stz.b menu_scratch_address_2
.L2:
    sec
    lda.b menu_scratch_word_1
    sbc.l menu_units_long_low,x
    sta.b menu_scratch_word_1
    lda.b menu_scratch_word_2
    sbc.l menu_units_long_high,x
    sta.b menu_scratch_word_2
    bcc .L3
    inc.b menu_scratch_address_2
    bra .L2
.L3:
    lda.b menu_scratch_word_1
    clc
    adc.l menu_units_long_low,x
    sta.b menu_scratch_word_1
    lda.b menu_scratch_word_2
    adc.l menu_units_long_high,x
    sta.b menu_scratch_word_2
    sep #$20
    lda.b menu_scratch_address_2
    clc
if !JP == 0
    adc.b #$B4
else
    adc.b #$53
endif
    sta.w menu_digits,y
    iny
    inx
    inx
    dec.b menu_scratch_byte_1
    bne .L1
    ldy.b zero_word
    ldx.w #$0007
.L4:
    lda.w menu_digits,y
if !JP == 0
    cmp.b #$B4
else
    cmp.b #$53
endif
    bne .L5
    lda.b #$FF
    sta.w menu_digits,y
    iny
    dex
    bne .L4
.L5:
    rts
