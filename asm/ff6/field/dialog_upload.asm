; Sending the dialogue window's text to video memory, where it lies from $3800
; on, and the cursor of a choice.

; @routine C0:857E FieldDialogClearVram
; WHAT IT DOES: Empties the text's whole area in video memory.
; HOW: Channel 0 fills 4 KB from word $3800 on with the zero byte at $00:0000.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C0857E, $C084B3)
FieldDialogClearVram:
    stz.w MDMAEN
    ldx.w #$3800
    stx.w VMADDL
    lda.b #$80
    sta.w VMAIN
    lda.b #$09
    sta.w DMAP0
    lda.b #$18
    sta.w BBAD0
    ldx.w #$0000
    stx.w A1T0L
    lda.b #$00
    sta.w A1B0
    sta.w DASB0
    ldx.w #$1000
    stx.w DAS0L
    lda.b #$01
    sta.w MDMAEN
    rts

; @routine C0:85B0 FieldDialogClearPart
; WHAT IT DOES: In the vertical blank, empties one of the eight parts of the
; dialogue window's text while a page is being cleared.
; HOW: $CC counts down from 9 elsewhere, a frame for each part. At 0 and at 9
; nothing is done; 8 to 1 pick a place in video memory from C0:85F3, the
; window's top first, and $1C0 bytes are filled with the zero at $00:0000.
; WAITS: no.
; Entry: A's high byte, zero in practice, reaches the table index. Exit: nothing.
    %at($C085B0, $C084E5)
FieldDialogClearPart:
    lda.b dialog_clear_step
    beq .L1
    cmp.b #$09
    beq .L1
    dec a
    asl a
    tax
    rep #$20
    lda.l dialog_clear_places,x
    sta.w VMADDL
    tdc
    sep #$20
    stz.w MDMAEN
    lda.b #$80
    sta.w VMAIN
    lda.b #$09
    sta.w DMAP0
    lda.b #$18
    sta.w BBAD0
    ldx.w #$0000
    stx.w A1T0L
    lda.b #$00
    sta.w A1B0
    sta.w DASB0
    ldx.w #$01C0
    stx.w DAS0L
    lda.b #$01
    sta.w MDMAEN
.L1:
    rts

; @routine C0:8603 FieldDialogSendIfReady
; WHAT IT DOES: In the vertical blank, sends the last drawn letter to video
; memory if there is one.
; HOW: $C5 says there is one and is cleared.
; WAITS: no.
; Entry: A's high byte is only handed back. Exit: 0 with A's high byte as it
; was if nothing was to do, else 1.
    %at($C08603, $C08538)
FieldDialogSendIfReady:
    lda.b dialog_send_ready
    beq FieldDialogSendNothing
    stz.b dialog_send_ready

; @routine C0:8609 FieldDialogSendLetter
; WHAT IT DOES: Sends the cell that holds the last drawn letter to video memory.
; HOW: Channel 0 copies the four tiles at $7E:9083 to word $3800 plus $C3.
; WAITS: no.
; Entry: nothing. Exit: 1, a leftover.
    %at($C08609, $C0853E)
FieldDialogSendLetter:
    stz.w MDMAEN
    lda.b #$80
    sta.w VMAIN
    rep #$21
    lda.b dialog_send_cell
    adc.w #$3800
    sta.w VMADDL
    tdc
    sep #$20
    lda.b #$41
    sta.w DMAP0
    lda.b #$18
    sta.w BBAD0
    ldx.w #$9083
    stx.w A1T0L
    lda.b #$7E
    sta.w A1B0
    sta.w DASB0
    ldx.w #$0040
    stx.w DAS0L
    lda.b #$01
    sta.w MDMAEN

; @routine C0:8641 FieldDialogSendNothing
; WHAT IT DOES: Nothing: the shared return of the two routines before it.
; HOW: A bare return.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C08641, $C08576)
FieldDialogSendNothing:
    rts

; @routine C0:8642 FieldDialogMakeTiles
; WHAT IT DOES: Turns the strip's left cell and its shadow into the four tiles
; at $7E:9083 that go to video memory.
; HOW: The left column takes the high bytes of the strip's rows, the right one
; the low bytes. The original writes out all 64 moves.
; WAITS: no.
; Entry: nothing. Exit: 0.
    %at($C08642, $C08577)
FieldDialogMakeTiles:
    lda.b #$7E
    pha
    plb
    stz.w letter_tiles
    stz.w letter_tiles+1
    stz.w letter_tiles+2
    stz.w letter_tiles+3
    stz.w letter_tiles+4
    stz.w letter_tiles+5
    stz.w letter_tiles+6
    stz.w letter_tiles+7
    lda.w letter_strip+1
    sta.w letter_tiles+8
    lda.w letter_strip+65
    sta.w letter_tiles+9
    lda.w letter_strip+3
    sta.w letter_tiles+10
    lda.w letter_strip+67
    sta.w letter_tiles+11
    lda.w letter_strip+5
    sta.w letter_tiles+12
    lda.w letter_strip+69
    sta.w letter_tiles+13
    lda.w letter_strip+7
    sta.w letter_tiles+14
    lda.w letter_strip+71
    sta.w letter_tiles+15
    lda.w letter_strip+9
    sta.w letter_tiles+16
    lda.w letter_strip+73
    sta.w letter_tiles+17
    lda.w letter_strip+11
    sta.w letter_tiles+18
    lda.w letter_strip+75
    sta.w letter_tiles+19
    lda.w letter_strip+13
    sta.w letter_tiles+20
    lda.w letter_strip+77
    sta.w letter_tiles+21
    lda.w letter_strip+15
    sta.w letter_tiles+22
    lda.w letter_strip+79
    sta.w letter_tiles+23
    lda.w letter_strip+17
    sta.w letter_tiles+24
    lda.w letter_strip+81
    sta.w letter_tiles+25
    lda.w letter_strip+19
    sta.w letter_tiles+26
    lda.w letter_strip+83
    sta.w letter_tiles+27
    lda.w letter_strip+21
    sta.w letter_tiles+28
    lda.w letter_strip+85
    sta.w letter_tiles+29
    lda.w letter_strip+23
    sta.w letter_tiles+30
    lda.w letter_strip+87
    sta.w letter_tiles+31
    stz.w letter_tiles+32
    stz.w letter_tiles+33
    stz.w letter_tiles+34
    stz.w letter_tiles+35
    stz.w letter_tiles+36
    stz.w letter_tiles+37
    stz.w letter_tiles+38
    stz.w letter_tiles+39
    lda.w letter_strip
    sta.w letter_tiles+40
    lda.w letter_strip+64
    sta.w letter_tiles+41
    lda.w letter_strip+2
    sta.w letter_tiles+42
    lda.w letter_strip+66
    sta.w letter_tiles+43
    lda.w letter_strip+4
    sta.w letter_tiles+44
    lda.w letter_strip+68
    sta.w letter_tiles+45
    lda.w letter_strip+6
    sta.w letter_tiles+46
    lda.w letter_strip+70
    sta.w letter_tiles+47
    lda.w letter_strip+8
    sta.w letter_tiles+48
    lda.w letter_strip+72
    sta.w letter_tiles+49
    lda.w letter_strip+10
    sta.w letter_tiles+50
    lda.w letter_strip+74
    sta.w letter_tiles+51
    lda.w letter_strip+12
    sta.w letter_tiles+52
    lda.w letter_strip+76
    sta.w letter_tiles+53
    lda.w letter_strip+14
    sta.w letter_tiles+54
    lda.w letter_strip+78
    sta.w letter_tiles+55
    lda.w letter_strip+16
    sta.w letter_tiles+56
    lda.w letter_strip+80
    sta.w letter_tiles+57
    lda.w letter_strip+18
    sta.w letter_tiles+58
    lda.w letter_strip+82
    sta.w letter_tiles+59
    lda.w letter_strip+20
    sta.w letter_tiles+60
    lda.w letter_strip+84
    sta.w letter_tiles+61
    lda.w letter_strip+22
    sta.w letter_tiles+62
    lda.w letter_strip+86
    sta.w letter_tiles+63
    tdc
    pha
    plb
    rts

; @routine C0:879A FieldChoiceMakeCursor
; WHAT IT DOES: Makes the tiles of the cursor that points at a line of a
; choice, and behind them the blank ones that take it away again.
; HOW: Through the work RAM port to $7E:9083: 8 zeros, then the 12 rows at
; C0:8832, each followed by itself one pixel to the right as the shadow, then
; 32 zeros from $90A3 on.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C0879A, $C086CF)
FieldChoiceMakeCursor:
    ldx.w #$9083
    stx.w WMADDL
    lda.b #$7E
    sta.w WMADDH
    stz.w WMDATA
    stz.w WMDATA
    stz.w WMDATA
    stz.w WMDATA
    stz.w WMDATA
    stz.w WMDATA
    stz.w WMDATA
    stz.w WMDATA
    ldx.b zero_word
    txy
.L1:
    lda.l choice_cursor_rows,x
    sta.w WMDATA
    lsr a
    sta.w WMDATA
    inx
    cpx.w #$000C
    bne .L1
    stz.w WMDATA
    stz.w WMDATA
    stz.w WMDATA
    stz.w WMDATA
    stz.w WMDATA
    stz.w WMDATA
    stz.w WMDATA
    stz.w WMDATA
    stz.w WMDATA
    stz.w WMDATA
    stz.w WMDATA
    stz.w WMDATA
    stz.w WMDATA
    stz.w WMDATA
    stz.w WMDATA
    stz.w WMDATA
    stz.w WMDATA
    stz.w WMDATA
    stz.w WMDATA
    stz.w WMDATA
    stz.w WMDATA
    stz.w WMDATA
    stz.w WMDATA
    stz.w WMDATA
    stz.w WMDATA
    stz.w WMDATA
    stz.w WMDATA
    stz.w WMDATA
    stz.w WMDATA
    stz.w WMDATA
    stz.w WMDATA
    stz.w WMDATA
    rts

; @routine C0:883E FieldChoiceMoveCursor
; WHAT IT DOES: In the vertical blank, takes the choice's cursor from its old
; line and puts it at the new one.
; HOW: Only if $0582 asks for it, which is cleared. Channel 0 sends the 32 blank
; bytes at $7E:90A3 to the old place $C3, then the cursor at $9083 to the new
; one $0580, both counted from word $3800.
; WAITS: no.
; Entry: A's high byte is only handed back. Exit: 0 with A's high byte as it
; was if nothing was to do, else 1.
    %at($C0883E, $C08773)
FieldChoiceMoveCursor:
    lda.w choice_cursor_ready
    beq .L1
    stz.w choice_cursor_ready
    lda.b #$80
    sta.w VMAIN
    stz.w MDMAEN
    rep #$21
    lda.b dialog_send_cell
    adc.w #$3800
    sta.w VMADDL
    tdc
    sep #$20
    lda.b #$41
    sta.w DMAP0
    lda.b #$18
    sta.w BBAD0
    ldx.w #$90A3
    stx.w A1T0L
    lda.b #$7E
    sta.w A1B0
    sta.w DASB0
    ldx.w #$0020
    stx.w DAS0L
    lda.b #$01
    sta.w MDMAEN
    stz.w MDMAEN
    rep #$21
    lda.w choice_cursor_cell
    adc.w #$3800
    sta.w VMADDL
    tdc
    sep #$20
    ldx.w #$9083
    stx.w A1T0L
    lda.b #$7E
    sta.w A1B0
    sta.w DASB0
    ldx.w #$0020
    stx.w DAS0L
    lda.b #$01
    sta.w MDMAEN
.L1:
    rts
