; Letters of battle messages, drawn dot by dot into a picture of one line of text, 256 dots
; wide and 16 high, which then goes to video memory as tiles of four colours.

; @routine C1:5DB8 BattleGfxMessageClearPicture
; WHAT IT DOES: Wipes the picture of a line of message text.
; HOW: Clears 1,024 bytes from $E33F on, in four quarters at once.
; WAITS: no.
; Entry: nothing. Exit: 0.
    %at($C15DB8, $C15D9F)
BattleGfxMessageClearPicture:
    rep #$20
    tdc
    tax
.L1:
    sta.w message_picture,x
    sta.w message_picture+256,x
    sta.w message_picture+512,x
    sta.w message_picture+768,x
    inx
    inx
    cpx.w #$0100
    bne .L1
    sep #$20
    rts

if !JP
; @routine_jp C1:60C7 BattleGfxMessageKanjiPageOne
; WHAT IT DOES: Message code $1C of the Japanese version: writes one of 256 more letters,
; by the number in the next byte.
; HOW: These letters start $1340 bytes into the font, after the 224 usual ones.
; WAITS: for the vertical blank, where letters are shown one by one.
; Entry: nothing. Exit: the last value looked at.
    %at($C160C7, $C160C7)
BattleGfxMessageKanjiPageOne:
    phy
    phx
    ldx.w #$1340
    bra BattleGfxMessageKanji
endif

if !JP
; @routine_jp C1:60CE BattleGfxMessageKanjiPageTwo
; WHAT IT DOES: Message code $1D of the Japanese version: writes one of the next 256
; letters, by the number in the next byte.
; HOW: These letters start $2940 bytes into the font.
; WAITS: for the vertical blank, where letters are shown one by one.
; Entry: nothing. Exit: the last value looked at.
    %at($C160CE, $C160CE)
BattleGfxMessageKanjiPageTwo:
    phy
    phx
    ldx.w #$2940
    bra BattleGfxMessageKanji
endif

if !JP
; @routine_jp C1:60D5 BattleGfxMessageKanjiPageThree
; WHAT IT DOES: Message code $1E of the Japanese version: writes one of the next 256
; letters, by the number in the next byte.
; HOW: These letters start $3F40 bytes into the font.
; WAITS: for the vertical blank, where letters are shown one by one.
; Entry: nothing. Exit: the last value looked at.
    %at($C160D5, $C160D5)
BattleGfxMessageKanjiPageThree:
    phy
    phx
    ldx.w #$3F40
    bra BattleGfxMessageKanji
endif

if !JP
; @routine_jp C1:60DC BattleGfxMessageKanjiPageFour
; WHAT IT DOES: Message code $1F of the Japanese version: writes one of the last 256
; letters, by the number in the next byte.
; HOW: These letters start $5540 bytes into the font.
; WAITS: for the vertical blank, where letters are shown one by one.
; Entry: nothing. Exit: the last value looked at.
    %at($C160DC, $C160DC)
BattleGfxMessageKanjiPageFour:
    phy
    phx
    ldx.w #$5540
endif

if !JP
; @routine_jp C1:60E1 BattleGfxMessageKanji
; WHAT IT DOES: Writes the letter that the next byte of the message names, from one page
; of the font.
; HOW: The byte times 22 plus the start of the page is the letter's place in the font.
; WAITS: for the vertical blank, where letters are shown one by one.
; Entry: the page's offset in the font; the caller's X, kept for it.
; Exit: the last value looked at.
    %at($C160E1, $C160E1)
BattleGfxMessageKanji:
    stx.b display_scratch_7
    jsr.w BattleGfxNextTextByte
    lda.b [battle_text_pointer]
    sta.b display_scratch_10
    lda.b #$16
    sta.b display_scratch_11
    jsr.w BattleGfxMultiplyBytes
    rep #$20
    lda.b display_scratch_12
    clc
    adc.b display_scratch_7
    sta.b display_scratch_12
    tdc
    sep #$20
    bra BattleGfxMessageDrawLetter
endif

if !JP == 0
; @routine C1:610E BattleGfxMessagePutLetter
; WHAT IT DOES: Writes one letter of a message.
; HOW: Keeps the letter at $ECF0, by which its width is found later, and goes on into the
; common part. The Japanese version has no such door, all its letters being equally wide.
; WAITS: for the vertical blank, where letters are shown one by one.
; Entry: the letter. Exit: the last value looked at.
    %at($C1610E, $C1610E)
BattleGfxMessagePutLetter:
    sta.w message_letter
endif

; @routine C1:6111 BattleGfxMessageFindLetter
; WHAT IT DOES: Finds a letter in the font and draws it.
; HOW: Letters start at $80 (at $20 in the Japanese version) and are 22 bytes each; the
; multiplier gives the place, which goes to $0026.
; WAITS: for the vertical blank, where letters are shown one by one.
; Entry: the letter. Exit: the last value looked at.
    %at($C16111, $C160FF)
BattleGfxMessageFindLetter:
    sec
if !JP == 0
    sbc.b #$80
else
    sbc.b #$20
endif
    phy
    phx
    sta.b display_scratch_10
    lda.b #$16
    sta.b display_scratch_11
    jsr.w BattleGfxMultiplyBytes

; @routine C1:611F BattleGfxMessageDrawLetter
; WHAT IT DOES: Draws a letter into the message's picture at the pen, with a shadow at its
; lower right, moves the pen on by the letter's width, and shows it unless the message is
; to appear all at once.
; HOW: The pen at $007A gives the column of eight dots and how far the letter's lines are
; moved within it. Eleven lines go in from line 4 of the picture down. With $004B set the
; letter is dimmed: colour 2 in place of 3. The dots left of the pen, from a table at
; C1:624B, are spared then. Widths come from C4:8FC0; every Japanese letter is 13 wide.
; WAITS: for the vertical blank, unless $62AC is set.
; Entry: the high byte of A, always 0, goes into the place; $0026 the letter's place in the
; font; the caller's X, which the original puts back at the end. Exit: the last value looked at.
    %at($C1611F, $C1610D)
BattleGfxMessageDrawLetter:
    lda.b message_dimmed
    beq .L1
    jmp.w .L13
.L1:
    lda.b message_pen
    and.b #$F8
    rep #$20
    asl a
    asl a
    tay
    lda.w #$000B
    sta.b display_scratch_7
    lda.b message_pen
    and.w #$0004
    bne .L2
    jmp.w .L8
.L2:
    lda.b message_pen
    and.w #$0003
    sta.b display_scratch_6
    ldx.b display_scratch_12
.L3:
    stz.b display_scratch_2
    lda.b display_scratch_6
    sta.b display_scratch_5
    bne .L4
    lda.l battle_letters,x
    bra .L6
.L4:
    lda.l battle_letters,x
.L5:
    lsr a
    ror.b display_scratch_2
    dec.b display_scratch_5
    bne .L5
.L6:
    sta.b display_scratch_10
    sep #$20
    ora.w message_picture+40,y
    sta.w message_picture+40,y
    lda.b display_scratch_10
    ora.w message_picture+41,y
    sta.w message_picture+41,y
    xba
    ora.w message_picture+8,y
    sta.w message_picture+8,y
    lda.b display_scratch_10+1
    ora.w message_picture+9,y
    sta.w message_picture+9,y
    lda.b display_scratch_2+1
    ora.w message_picture+72,y
    sta.w message_picture+72,y
    lda.b display_scratch_2+1
    ora.w message_picture+73,y
    sta.w message_picture+73,y
    rep #$20
    lda.b display_scratch_10
    lsr a
    ror.b display_scratch_2
    sta.b display_scratch_10
    sep #$20
    ora.w message_picture+42,y
    sta.w message_picture+42,y
    xba
    ora.w message_picture+10,y
    sta.w message_picture+10,y
    lda.b display_scratch_2+1
    ora.w message_picture+74,y
    sta.w message_picture+74,y
    rep #$20
    iny
    iny
    inx
    inx
    dec.b display_scratch_7
    beq .L7
    jmp.w .L3
.L7:
    jmp.w .L11
.L8:
    lda.b message_pen
    and.w #$0003
    asl a
    tax
    lda.l letter_moves_left,x
    sta.b display_scratch_6
    ldx.b display_scratch_12
.L9:
    lda.b display_scratch_6
    sta.b display_scratch_5
    stz.b display_scratch_2
    lda.l battle_letters,x
.L10:
    asl a
    dec.b display_scratch_5
    bne .L10
    sta.b display_scratch_10
    sep #$20
    ora.w message_picture+40,y
    sta.w message_picture+40,y
    lda.b display_scratch_10
    ora.w message_picture+41,y
    sta.w message_picture+41,y
    lda.b display_scratch_10+1
    ora.w message_picture+8,y
    sta.w message_picture+8,y
    lda.b display_scratch_10+1
    ora.w message_picture+9,y
    sta.w message_picture+9,y
    rep #$20
    lda.b display_scratch_10
    lsr a
    ror.b display_scratch_2
    sta.b display_scratch_10
    sep #$20
    ora.w message_picture+42,y
    sta.w message_picture+42,y
    xba
    ora.w message_picture+10,y
    sta.w message_picture+10,y
    lda.b display_scratch_2
    ora.w message_picture+74,y
    sta.w message_picture+74,y
    rep #$20
    iny
    iny
    inx
    inx
    dec.b display_scratch_7
    bne .L9
.L11:
    tdc
    sep #$20
if !JP == 0
    phx
    lda.w message_letter
    sec
    sbc.b #$60
    tax
    lda.l letter_widths,x
    plx
else
    lda.b message_pen
endif
    clc
if !JP == 0
    adc.b message_pen
else
    adc.b #$0D
endif
    sta.b message_pen
    lda.w text_at_once
    bne .L12
    jsr.w BattleGfxMessageShow
.L12:
    plx
    ply
    rts
    %at($C16253, $C16236)
.L13:
    lda.b message_pen
    and.b #$07
    tax
    lda.l dots_left_of_pen,x
    sta.b display_scratch_13
    lda.b message_pen
    and.b #$F8
    rep #$20
    asl a
    asl a
    tay
    lda.w #$000B
    sta.b display_scratch_7
    lda.b message_pen
    and.w #$0004
    bne .L14
    jmp.w .L20
.L14:
    lda.b message_pen
    and.w #$0003
    sta.b display_scratch_6
    ldx.b display_scratch_12
.L15:
    stz.b display_scratch_2
    lda.b display_scratch_6
    sta.b display_scratch_5
    bne .L16
    lda.l battle_letters,x
    bra .L18
.L16:
    lda.l battle_letters,x
.L17:
    lsr a
    ror.b display_scratch_2
    dec.b display_scratch_5
    bne .L17
.L18:
    sta.b display_scratch_10
    sep #$20
    ora.w message_picture+41,y
    sta.w message_picture+41,y
    and.w message_picture+40,y
    eor.b #$FF
    and.w message_picture+40,y
    sta.w message_picture+40,y
    xba
    ora.w message_picture+9,y
    sta.w message_picture+9,y
    and.w message_picture+8,y
    eor.b #$FF
    ora.b display_scratch_13
    and.w message_picture+8,y
    sta.w message_picture+8,y
    lda.b display_scratch_2+1
    ora.w message_picture+73,y
    sta.w message_picture+73,y
    and.w message_picture+72,y
    eor.b #$FF
    and.w message_picture+72,y
    sta.w message_picture+72,y
    rep #$20
    lda.b display_scratch_10
    lsr a
    ror.b display_scratch_2
    sta.b display_scratch_10
    sep #$20
    ora.w message_picture+42,y
    sta.w message_picture+42,y
    xba
    ora.w message_picture+10,y
    sta.w message_picture+10,y
    lda.b display_scratch_2+1
    ora.w message_picture+74,y
    sta.w message_picture+74,y
    rep #$20
    iny
    iny
    inx
    inx
    dec.b display_scratch_7
    beq .L19
    jmp.w .L15
.L19:
    jmp.w .L23
.L20:
    lda.b message_pen
    and.w #$0003
    asl a
    tax
    lda.l letter_moves_left,x
    sta.b display_scratch_6
    ldx.b display_scratch_12
.L21:
    lda.b display_scratch_6
    sta.b display_scratch_5
    stz.b display_scratch_2
    lda.l battle_letters,x
.L22:
    asl a
    dec.b display_scratch_5
    bne .L22
    sta.b display_scratch_10
    sep #$20
    ora.w message_picture+41,y
    sta.w message_picture+41,y
    and.w message_picture+40,y
    eor.b #$FF
    and.w message_picture+40,y
    sta.w message_picture+40,y
    xba
    ora.w message_picture+9,y
    sta.w message_picture+9,y
    and.w message_picture+8,y
    eor.b #$FF
    ora.b display_scratch_13
    and.w message_picture+8,y
    sta.w message_picture+8,y
    rep #$20
    lda.b display_scratch_10
    lsr a
    ror.b display_scratch_2
    sta.b display_scratch_10
    sep #$20
    ora.w message_picture+42,y
    sta.w message_picture+42,y
    xba
    ora.w message_picture+10,y
    sta.w message_picture+10,y
    lda.b display_scratch_2+1
    ora.w message_picture+74,y
    sta.w message_picture+74,y
    rep #$20
    iny
    iny
    inx
    inx
    dec.b display_scratch_7
    beq .L23
    jmp.w .L21
.L23:
    tdc
    sep #$20
if !JP == 0
    phx
    lda.w message_letter
    sec
    sbc.b #$60
    tax
    lda.l letter_widths,x
    plx
else
    lda.b message_pen
endif
    clc
if !JP == 0
    adc.b message_pen
else
    adc.b #$0D
endif
    sta.b message_pen
    lda.w text_at_once
    bne .L24
    jsr.w BattleGfxMessageShow
.L24:
    plx
    ply
    rts

; @routine C1:6398 BattleGfxMessageSendPicture
; WHAT IT DOES: Sends the picture of a line of message text to video memory.
; HOW: 1,024 bytes from $E33F to the place at $E9BF.
; WAITS: for the vertical blank, until it is sent.
; Entry: the high byte of A, given on. Exit: what the sending hands back.
    %at($C16398, $C16370)
BattleGfxMessageSendPicture:
    ldx.w #$0400
    stx.b display_scratch_1
    ldx.w #ver($E33F,$E30F)
    lda.b #$7E
    ldy.w text_page_vram
    jmp.w BattleGfxSendInPieces
