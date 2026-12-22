; The proportional letters of the large window texts: joined bit by bit into a strip of tiles.

if !JP
; @routine_jp C3:B20C MenuLetterSecondSet
; WHAT IT DOES: Turns to the second set of extra letters for the letter that follows its mark, $1D.
; HOW: The set's distance into the font goes to $EB, then the shared end reads the letter.
; WAITS: no.
; Entry: X is the mark's place in the text. Exit: A is the letter, X its place.
    %at($C3B20C, $C3B20C)
MenuLetterSecondSet:
    ldy.w #$2940
    sty.b menu_scratch_address_2
    bra MenuLetterAfterMark
endif

if !JP
; @routine_jp C3:B213 MenuLetterThirdSet
; WHAT IT DOES: Turns to the third set of extra letters for the letter that follows its mark, $1E.
; HOW: The set's distance into the font goes to $EB, then the shared end reads the letter.
; WAITS: no.
; Entry: X is the mark's place in the text. Exit: A is the letter, X its place.
    %at($C3B213, $C3B213)
MenuLetterThirdSet:
    ldy.w #$3F40
    sty.b menu_scratch_address_2
    bra MenuLetterAfterMark
endif

if !JP
; @routine_jp C3:B21A MenuLetterFourthSet
; WHAT IT DOES: Turns to the fourth set of extra letters for the letter that follows its mark, $1F.
; HOW: The set's distance into the font goes to $EB, then the shared end reads the letter.
; WAITS: no.
; Entry: X is the mark's place in the text. Exit: A is the letter, X its place.
    %at($C3B21A, $C3B21A)
MenuLetterFourthSet:
    ldy.w #$5540
    sty.b menu_scratch_address_2
    bra MenuLetterAfterMark
endif

if !JP
; @routine_jp C3:B221 MenuLetterAfterMark
; WHAT IT DOES: Reads the letter that stands after a set's mark.
; HOW: One place on in the text at $7E:9EC9.
; WAITS: no.
; Entry: X is the mark's place in the text. Exit: A is the letter, X its place.
    %at($C3B221, $C3B221)
MenuLetterAfterMark:
    inx
    lda.l menu_letter_text,x
endif

; @routine C3:A8B0 MenuLetterSetEnd
; WHAT IT DOES: Nothing: the shared return of the routines that choose a letter's set.
; HOW: A lone return.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3A8B0, $C3B226)
MenuLetterSetEnd:
    rts

; @routine C3:A8B1 MenuLetterJoin
; WHAT IT DOES: Joins one letter, with its shadow, onto the strip and moves the pen on by its width.
; HOW: Each of the 11 rows is put in the middle of the four bytes at $E7, moved sideways to the pen's
; dot within its tile, and its three bytes that count are joined into three neighbouring columns of
; tiles, right to left. The shadow is taken from the joined row, so it also falls from the dots of the
; letter before. The US version takes the width from a table that begins $20 letters later than the
; letter's number here; in the Japanese version all letters have the width at $B6.
; WAITS: no.
; Entry: A is the letter. Exit: true if the pen passed 255.
    %at($C3A8B1, $C3B227)
MenuLetterJoin:
    pha
    sta.l WRMPYA
    lda.b #$16
    sta.l WRMPYB
    lda.b #$0B
    sta.b menu_scratch_entry
    rep #$20
    lda.l RDMPYL
    clc
    adc.b menu_scratch_address_2
    tay
    sep #$20
    tdc
    lda.b menu_letter_pen
    and.b #$F8
    rep #$20
    asl a
    asl a
    clc
    adc.b menu_scratch_bank_2
    tax
.L1:
    phx
    rep #$20
    tyx
    lda.l battle_letters,x
    stz.b menu_scratch_address_1
    stz.b menu_scratch_bank_1
    sta.b menu_scratch_address_1+1
    jsr.w MenuLetterShift
    plx
    lda.b menu_scratch_address_1
    sep #$20
    ora.l menu_letter_strip+72,x
    sta.l menu_letter_strip+72,x
    rep #$20
    lsr a
    sep #$20
    ora.l menu_letter_strip+75,x
    sta.l menu_letter_strip+75,x
    rep #$20
    lda.b menu_scratch_address_1+1
    sep #$20
    ora.l menu_letter_strip+40,x
    sta.l menu_letter_strip+40,x
    rep #$20
    lsr a
    sep #$20
    ora.l menu_letter_strip+43,x
    sta.l menu_letter_strip+43,x
    rep #$20
    lda.b menu_scratch_address_1+1
    sep #$20
    xba
    ora.l menu_letter_strip+8,x
    sta.l menu_letter_strip+8,x
    lsr a
    ora.l menu_letter_strip+11,x
    sta.l menu_letter_strip+11,x
    inx
    inx
    iny
    iny
    dec.b menu_scratch_entry
    bne .L1
    tdc
    pla
if !JP == 0
    clc
    adc.b #$20
    tax
endif
    lda.b menu_letter_pen
    clc
if !JP == 0
    adc.l letter_widths,x
else
    adc.b menu_letter_width
endif
    sta.b menu_letter_pen
    rts

; @routine C3:A94F MenuLetterShift
; WHAT IT DOES: Moves a letter's row sideways to the pen's dot within its tile.
; HOW: The pen's low three bits choose one of eight entries: four dots to the left for 0, down to
; three to the right for 7. The row begins in the middle of the four bytes, half a tile in.
; WAITS: no.
; Entry: the row at $E8, with $E7 and $EA clear. Exit: the row moved, at $E7 to $EA.
    %at($C3A94F, $C3B2BF)
MenuLetterShift:
    sep #$20
    tdc
    lda.b menu_letter_pen
    and.b #$07
    asl a
    tax
    rep #$20
    jmp.w (MenuLetterShiftTable,x)

; @routine C3:A96F MenuLetterLeftFour
; WHAT IT DOES: Moves the letter's row four dots to the left.
; HOW: One dot, then on into the next three.
; WAITS: no.
; Entry: the row at $E7 to $EA. Exit: the row moved.
    %at($C3A96F, $C3B2DF)
MenuLetterLeftFour:
    asl.b menu_scratch_address_1
    rol.b menu_scratch_bank_1

; @routine C3:A973 MenuLetterLeftThree
; WHAT IT DOES: Moves the letter's row three dots to the left.
; HOW: One dot, then on into the next two.
; WAITS: no.
; Entry: the row at $E7 to $EA. Exit: the row moved.
    %at($C3A973, $C3B2E3)
MenuLetterLeftThree:
    asl.b menu_scratch_address_1
    rol.b menu_scratch_bank_1

; @routine C3:A977 MenuLetterLeftTwo
; WHAT IT DOES: Moves the letter's row two dots to the left.
; HOW: One dot, then on into the next.
; WAITS: no.
; Entry: the row at $E7 to $EA. Exit: the row moved.
    %at($C3A977, $C3B2E7)
MenuLetterLeftTwo:
    asl.b menu_scratch_address_1
    rol.b menu_scratch_bank_1

; @routine C3:A97B MenuLetterLeftOne
; WHAT IT DOES: Moves the letter's row one dot to the left.
; HOW: A 32-bit shift in two halves.
; WAITS: no.
; Entry: the row at $E7 to $EA. Exit: the row moved.
    %at($C3A97B, $C3B2EB)
MenuLetterLeftOne:
    asl.b menu_scratch_address_1
    rol.b menu_scratch_bank_1

; @routine C3:A97F MenuLetterStay
; WHAT IT DOES: Leaves the letter's row where it is.
; HOW: A lone return.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3A97F, $C3B2EF)
MenuLetterStay:
    rts

; @routine C3:A980 MenuLetterRightFour
; WHAT IT DOES: Moves the letter's row four dots to the right.
; HOW: One dot, then on into the next three. It is a ninth entry of the table, which three bits
; cannot choose.
; WAITS: no.
; Entry: the row at $E7 to $EA. Exit: the row moved.
    %at($C3A980, $C3B2F0)
MenuLetterRightFour:
    lsr.b menu_scratch_bank_1
    ror.b menu_scratch_address_1

; @routine C3:A984 MenuLetterRightThree
; WHAT IT DOES: Moves the letter's row three dots to the right.
; HOW: One dot, then on into the next two.
; WAITS: no.
; Entry: the row at $E7 to $EA. Exit: the row moved.
    %at($C3A984, $C3B2F4)
MenuLetterRightThree:
    lsr.b menu_scratch_bank_1
    ror.b menu_scratch_address_1

; @routine C3:A988 MenuLetterRightTwo
; WHAT IT DOES: Moves the letter's row two dots to the right.
; HOW: One dot, then on into the next.
; WAITS: no.
; Entry: the row at $E7 to $EA. Exit: the row moved.
    %at($C3A988, $C3B2F8)
MenuLetterRightTwo:
    lsr.b menu_scratch_bank_1
    ror.b menu_scratch_address_1

; @routine C3:A98C MenuLetterRightOne
; WHAT IT DOES: Moves the letter's row one dot to the right.
; HOW: A 32-bit shift in two halves.
; WAITS: no.
; Entry: the row at $E7 to $EA. Exit: the row moved.
    %at($C3A98C, $C3B2FC)
MenuLetterRightOne:
    lsr.b menu_scratch_bank_1
    ror.b menu_scratch_address_1
    rts

; @routine C3:A991 MenuLetterStripAsk
; WHAT IT DOES: Asks the vertical blank to send the strip of letters to video memory.
; HOW: To $6800, from $7E:A271, $700 bytes, as the orders at $1B, $1D, $1F and $19; bit 0 of $45 is
; cleared.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3A991, $C3B301)
MenuLetterStripAsk:
    ldy.w #$6800
    sty.b menu_send_second_to
    ldy.w #$A271
    sty.b menu_send_second_from
    ldy.w #$0700
    sty.b menu_send_second_size
    lda.b #$7E
    sta.b menu_send_second_from+2
    lda.b #$01
    trb.b menu_mode_flags
    rts

; @routine C3:A9A9 MenuOwnedLettersSend
; WHAT IT DOES: Draws the short word that the item list shows beside the count (US: "Owned:"), letter
; by letter, into video memory from $6C00 on.
; HOW: The word is copied from ROM to $7E:9EC9. Each letter gets a strip of its own, two tiles wide,
; and is sent at once, $20 words further on each time. In the Japanese version a letter may have a
; mark before it that chooses its set.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3A9A9, $C3B319)
MenuOwnedLettersSend:
    ldx.b zero_word
.L1:
    lda.l owned_word,x
    sta.l menu_letter_text,x
    inx
    cpx.w #ver($0009,$0011)
    bne .L1
    ldy.w #$6C00
    sty.b menu_scratch_word_1
    tdc
    tax
.L2:
    lda.l menu_letter_text,x
    beq .L3
if !JP == 0
    jsr.w MenuLetterNumber
else
    jsr.w MenuLetterFind
endif
    phx
    jsr.w MenuLetterAlone
    plx
    inx
    ldy.b menu_scratch_word_1
    jsr.w MenuSmallTextSendNow
    rep #$20
    lda.b menu_scratch_word_1
    clc
    adc.w #$0020
    sta.b menu_scratch_word_1
    sep #$20
    bra .L2
.L3:
    jmp.w MenuAskAlsoReset

; @routine C3:A9E5 MenuLetterAlone
; WHAT IT DOES: Draws one letter into a clean strip.
; HOW: Clears two columns of tiles, puts the pen to the left end and joins the letter.
; WAITS: no.
; Entry: A is the letter. Exit: nothing.
    %at($C3A9E5, $C3B355)
MenuLetterAlone:
    pha
    ldy.w #$0040
    sty.b menu_scratch_word_2
    jsr.w MenuLetterStripClear
    stz.b menu_letter_pen
    stz.b menu_scratch_bank_2
    stz.b menu_scratch_bank_2+1
    pla
    jmp.w MenuLetterJoin

; @routine C3:B437 MenuLetterStripClear
; WHAT IT DOES: Clears the strip of letters.
; HOW: Words of 0 from $7E:A271 on. In the US version five steps of the menu that only the Japanese
; one uses point here too.
; WAITS: no.
; Entry: $F3 is how many bytes, even and not 0. Exit: nothing.
    %at($C3B437, $C3C2CD)
MenuLetterStripClear:
    tdc
    tax
    rep #$20
.L1:
    sta.l menu_letter_strip,x
    inx
    inx
    cpx.b menu_scratch_word_2
    bne .L1
    sep #$20
    rts

; The jump table of MenuLetterShift.
    %at($C3A95D, $C3B2CD)
MenuLetterShiftTable:
    dw lo16(MenuLetterLeftFour)
    dw lo16(MenuLetterLeftThree)
    dw lo16(MenuLetterLeftTwo)
    dw lo16(MenuLetterLeftOne)
    dw lo16(MenuLetterStay)
    dw lo16(MenuLetterRightOne)
    dw lo16(MenuLetterRightTwo)
    dw lo16(MenuLetterRightThree)
    dw lo16(MenuLetterRightFour)
