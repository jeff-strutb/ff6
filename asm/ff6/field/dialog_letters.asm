; Drawing the dialogue's letters: each is shifted to the pen's place, given a
; shadow, and joined into a strip of cells that goes to video memory.

; @routine C0:84D0 FieldDialogDrawLetter
; WHAT IT DOES: Draws the letter $CD at the pen and moves the pen on by the
; letter's width; if the letter does not fit, starts a new line instead.
; HOW: The widths are at C4:8FC0, the pen is $BF, the right edge $C8. The
; letter is shifted into place, joined into the strip and made ready for video
; memory at $C3, with $C5 to say so. When the pen passes a multiple of 16 the
; strip moves one cell along and the place in video memory $C1 by $20. A letter
; that does not fit is dropped and not carried to the next line.
; WAITS: no.
; Entry: nothing. Exit: the new pen place, or what the new line hands back.
    %at($C084D0, $C08405)
FieldDialogDrawLetter:
    ldx.b dialog_letter
    lda.l letter_widths,x
    clc
    adc.b dialog_pen
    cmp.b dialog_right_edge
    bcc .L1
    jsr.w FieldDialogNewLine
    rts
.L1:
    jsr.w FieldDialogShiftLetter
    jsr.w FieldDialogJoinLetter
    jsr.w FieldDialogMakeTiles
    ldx.b dialog_cell
    stx.b dialog_send_cell
    inc.b dialog_send_ready
    ldx.b dialog_letter
    lda.b dialog_pen
    and.b #$0F
    clc
    adc.l letter_widths,x
    and.b #$F0
    beq .L2
    jsr.w FieldDialogShiftStrip
    rep #$21
    lda.b dialog_cell
    adc.w #$0020
    sta.b dialog_cell
    tdc
    sep #$20
.L2:
    ldx.b dialog_letter
    lda.b dialog_pen
    clc
    adc.l letter_widths,x
    sta.b dialog_pen
    rts

; @routine C0:851A FieldDialogNewLine
; WHAT IT DOES: Ends the line of text and puts the pen at the start of the
; next; after the fourth line it asks for a button before the text goes on.
; HOW: Draws a last blank, then sets the pen to 4 and the place in video memory
; $C1 to the next multiple of $200 within $800. Back at 0 the window is full:
; $CC and $D3 set up the button wait and the clearing.
; WAITS: no.
; Entry: nothing. Exit: 2 if the window is full, else $7E; both are leftovers.
    %at($C0851A, $C0844F)
FieldDialogNewLine:
    lda.b #$FF
    sta.b dialog_letter
    stz.b dialog_letter+1
    jsr.w FieldDialogShiftLetter
    jsr.w FieldDialogJoinLetter
    jsr.w FieldDialogMakeTiles
    lda.b #$04
    sta.w dialog_pen
    rep #$21
    lda.b dialog_cell
    sta.b dialog_send_cell
    and.w #$0600
    adc.w #$0200
    and.w #$07FF
    sta.b dialog_cell
    tdc
    sep #$20
    inc.b dialog_send_ready
    jsr.w FieldDialogClearStrip
    ldx.b dialog_cell
    bne .L1
    lda.b #$09
    sta.b dialog_clear_step
    lda.b #$02
    sta.b dialog_key_wait
.L1:
    rts

; @routine C0:8554 FieldDialogNewPage
; WHAT IT DOES: Ends the page of text: the next letter goes to the window's
; top left, after a button.
; HOW: Draws a last blank, puts the pen to 4 and the place in video memory to
; 0, empties the strip and sets up the button wait and the clearing.
; WAITS: no.
; Entry: nothing. Exit: 2, a leftover.
    %at($C08554, $C08489)
FieldDialogNewPage:
    lda.b #$FF
    sta.b dialog_letter
    stz.b dialog_letter+1
    jsr.w FieldDialogShiftLetter
    jsr.w FieldDialogJoinLetter
    jsr.w FieldDialogMakeTiles
    lda.b #$04
    sta.w dialog_pen
    ldx.b dialog_cell
    stx.b dialog_send_cell
    inc.b dialog_send_ready
    ldx.b zero_word
    stx.b dialog_cell
    jsr.w FieldDialogClearStrip
    lda.b #$09
    sta.b dialog_clear_step
    lda.b #$02
    sta.b dialog_key_wait
    rts

; @routine C0:88A9 FieldDialogClearStrip
; WHAT IT DOES: Empties the two cells of the strip and their shadow.
; HOW: 128 zeros through the work RAM port from $7E:9103.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C088A9, $C087DE)
FieldDialogClearStrip:
    lda.b #$7E
    sta.w WMADDH
    ldx.w #$9103
    stx.w WMADDL
    ldx.w #$0010
.L1:
    stz.w WMDATA
    stz.w WMDATA
    stz.w WMDATA
    stz.w WMDATA
    stz.w WMDATA
    stz.w WMDATA
    stz.w WMDATA
    stz.w WMDATA
    dex
    bne .L1
    rts

; @routine C0:88D3 FieldDialogJoinLetter
; WHAT IT DOES: Joins the shifted letter and its shadow into the strip.
; HOW: With the pen in the left half of a cell (bit 3 of $BF clear) bytes go
; straight over; in the right half everything lies 8 pixels further right, so
; a row's left byte joins the strip's right one, and its right byte the left
; one of the next cell. The letter's third part (right half of its overflow)
; is always empty and left out.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C088D3, $C08808)
FieldDialogJoinLetter:
    lda.b #$7E
    pha
    plb
    lda.w dialog_pen
    and.b #$08
    beq .L1
    jmp.w .L3
.L1:
    ldx.b zero_word
.L2:
    lda.w letter_strip+1,x
    ora.w letter_shifted+1,x
    sta.w letter_strip+1,x
    lda.w letter_strip,x
    ora.w letter_shifted,x
    sta.w letter_strip,x
    lda.w letter_strip+33,x
    ora.w letter_shifted+33,x
    sta.w letter_strip+33,x
    lda.w letter_strip+65,x
    ora.w letter_shifted+65,x
    sta.w letter_strip+65,x
    lda.w letter_strip+64,x
    ora.w letter_shifted+64,x
    sta.w letter_strip+64,x
    lda.w letter_strip+97,x
    ora.w letter_shifted+97,x
    sta.w letter_strip+97,x
    inx
    inx
    cpx.w #$0020
    bne .L2
    tdc
    pha
    plb
    rts
.L3:
    ldx.b zero_word
.L4:
    lda.w letter_strip,x
    ora.w letter_shifted+1,x
    sta.w letter_strip,x
    lda.w letter_strip+33,x
    ora.w letter_shifted,x
    sta.w letter_strip+33,x
    lda.w letter_strip+32,x
    ora.w letter_shifted+33,x
    sta.w letter_strip+32,x
    lda.w letter_strip+64,x
    ora.w letter_shifted+65,x
    sta.w letter_strip+64,x
    lda.w letter_strip+97,x
    ora.w letter_shifted+64,x
    sta.w letter_strip+97,x
    lda.w letter_strip+96,x
    ora.w letter_shifted+97,x
    sta.w letter_strip+96,x
    inx
    inx
    cpx.w #$0020
    bne .L4
    tdc
    pha
    plb
    rts

; @routine C0:8967 FieldDialogShiftStrip
; WHAT IT DOES: Moves the strip one cell on: the right cell becomes the left
; one and the right one is emptied, bits and shadow alike.
; HOW: Byte by byte over the 32 bytes of a cell.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C08967, $C0889C)
FieldDialogShiftStrip:
    lda.b #$7E
    pha
    plb
    ldx.b zero_word
.L1:
    lda.w letter_strip+32,x
    sta.w letter_strip,x
    lda.w letter_strip+96,x
    sta.w letter_strip+64,x
    tdc
    sta.w letter_strip+32,x
    sta.w letter_strip+96,x
    inx
    cpx.w #$0020
    bne .L1
    tdc
    pha
    plb
    rts

; @routine C0:898A FieldDialogShiftLetter
; WHAT IT DOES: Takes the letter $CD from the font and shifts it to the pen's
; place inside its half cell, with a shadow one pixel right and one row down.
; HOW: The font (C4:8E00, Japanese C4:9200) has 11 words to a letter, drawn
; four pixels in from the left. So with the pen's low three bits below 4 the
; rows go left by 4 less that, at 4 they stay, and above it they go right by
; the rest, the bits that fall out being caught in the overflow part, which is
; cleared first. $1E and $20 are scratch.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C0898A, $C088BF)
FieldDialogShiftLetter:
    lda.b #$7E
    sta.w WMADDH
    ldx.w #$9023
    stx.w WMADDL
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
    ldx.w #$9063
    stx.w WMADDL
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
    rep #$20
    lda.b dialog_letter
    asl a
    sta.b field_scratch_3
    asl a
    sta.b field_scratch_4
    asl a
    asl a
    clc
    adc.b field_scratch_3
    clc
    adc.b field_scratch_4
    tax
    tdc
    sep #$20
    lda.b #$7E
    pha
    plb
    lda.w dialog_pen
    and.b #$07
    cmp.b #$04
    bne .L1
    jmp.w .L14
.L1:
    bcc .L2
    jmp.w .L16
.L2:
    eor.b all_ones_word
    clc
    adc.b #$05
    sta.b field_scratch_3
    stz.b field_scratch_3+1
    rep #$20
    ldy.b field_scratch_3
    lda.l dialog_font,x
.L3:
    asl a
    dey
    bne .L3
    sta.w letter_shifted
    lsr a
    sta.w letter_shifted+66
    ldy.b field_scratch_3
    lda.l dialog_font+2,x
.L4:
    asl a
    dey
    bne .L4
    sta.w letter_shifted+2
    lsr a
    sta.w letter_shifted+68
    ldy.b field_scratch_3
    lda.l dialog_font+4,x
.L5:
    asl a
    dey
    bne .L5
    sta.w letter_shifted+4
    lsr a
    sta.w letter_shifted+70
    ldy.b field_scratch_3
    lda.l dialog_font+6,x
.L6:
    asl a
    dey
    bne .L6
    sta.w letter_shifted+6
    lsr a
    sta.w letter_shifted+72
    ldy.b field_scratch_3
    lda.l dialog_font+8,x
.L7:
    asl a
    dey
    bne .L7
    sta.w letter_shifted+8
    lsr a
    sta.w letter_shifted+74
    ldy.b field_scratch_3
    lda.l dialog_font+10,x
.L8:
    asl a
    dey
    bne .L8
    sta.w letter_shifted+10
    lsr a
    sta.w letter_shifted+76
    ldy.b field_scratch_3
    lda.l dialog_font+12,x
.L9:
    asl a
    dey
    bne .L9
    sta.w letter_shifted+12
    lsr a
    sta.w letter_shifted+78
    ldy.b field_scratch_3
    lda.l dialog_font+14,x
.L10:
    asl a
    dey
    bne .L10
    sta.w letter_shifted+14
    lsr a
    sta.w letter_shifted+80
    ldy.b field_scratch_3
    lda.l dialog_font+16,x
.L11:
    asl a
    dey
    bne .L11
    sta.w letter_shifted+16
    lsr a
    sta.w letter_shifted+82
    ldy.b field_scratch_3
    lda.l dialog_font+18,x
.L12:
    asl a
    dey
    bne .L12
    sta.w letter_shifted+18
    lsr a
    sta.w letter_shifted+84
    ldy.b field_scratch_3
    lda.l dialog_font+20,x
.L13:
    asl a
    dey
    bne .L13
    sta.w letter_shifted+20
    lsr a
    sta.w letter_shifted+86
    tdc
    sep #$20
    tdc
    pha
    plb
    rts
.L14:
    rep #$20
    ldy.b zero_word
.L15:
    lda.l dialog_font,x
    sta.w letter_shifted,y
    lsr a
    sta.w letter_shifted+66,y
    inx
    inx
    iny
    iny
    cpy.w #$0016
    bne .L15
    tdc
    sep #$20
    tdc
    pha
    plb
    rts
.L16:
    sec
    sbc.b #$04
    sta.b field_scratch_3
    stz.b field_scratch_3+1
    rep #$20
    ldy.b field_scratch_3
    lda.l dialog_font,x
.L17:
    lsr a
    ror.w letter_shifted+32
    dey
    bne .L17
    sta.w letter_shifted
    lsr a
    sta.w letter_shifted+66
    lda.w letter_shifted+32
    ror a
    sta.w letter_shifted+98
    ldy.b field_scratch_3
    lda.l dialog_font+2,x
.L18:
    lsr a
    ror.w letter_shifted+34
    dey
    bne .L18
    sta.w letter_shifted+2
    lsr a
    sta.w letter_shifted+68
    lda.w letter_shifted+34
    ror a
    sta.w letter_shifted+100
    ldy.b field_scratch_3
    lda.l dialog_font+4,x
.L19:
    lsr a
    ror.w letter_shifted+36
    dey
    bne .L19
    sta.w letter_shifted+4
    lsr a
    sta.w letter_shifted+70
    lda.w letter_shifted+36
    ror a
    sta.w letter_shifted+102
    ldy.b field_scratch_3
    lda.l dialog_font+6,x
.L20:
    lsr a
    ror.w letter_shifted+38
    dey
    bne .L20
    sta.w letter_shifted+6
    lsr a
    sta.w letter_shifted+72
    lda.w letter_shifted+38
    ror a
    sta.w letter_shifted+104
    ldy.b field_scratch_3
    lda.l dialog_font+8,x
.L21:
    lsr a
    ror.w letter_shifted+40
    dey
    bne .L21
    sta.w letter_shifted+8
    lsr a
    sta.w letter_shifted+74
    lda.w letter_shifted+40
    ror a
    sta.w letter_shifted+106
    ldy.b field_scratch_3
    lda.l dialog_font+10,x
.L22:
    lsr a
    ror.w letter_shifted+42
    dey
    bne .L22
    sta.w letter_shifted+10
    lsr a
    sta.w letter_shifted+76
    lda.w letter_shifted+42
    ror a
    sta.w letter_shifted+108
    ldy.b field_scratch_3
    lda.l dialog_font+12,x
.L23:
    lsr a
    ror.w letter_shifted+44
    dey
    bne .L23
    sta.w letter_shifted+12
    lsr a
    sta.w letter_shifted+78
    lda.w letter_shifted+44
    ror a
    sta.w letter_shifted+110
    ldy.b field_scratch_3
    lda.l dialog_font+14,x
.L24:
    lsr a
    ror.w letter_shifted+46
    dey
    bne .L24
    sta.w letter_shifted+14
    lsr a
    sta.w letter_shifted+80
    lda.w letter_shifted+46
    ror a
    sta.w letter_shifted+112
    ldy.b field_scratch_3
    lda.l dialog_font+16,x
.L25:
    lsr a
    ror.w letter_shifted+48
    dey
    bne .L25
    sta.w letter_shifted+16
    lsr a
    sta.w letter_shifted+82
    lda.w letter_shifted+48
    ror a
    sta.w letter_shifted+114
    ldy.b field_scratch_3
    lda.l dialog_font+18,x
.L26:
    lsr a
    ror.w letter_shifted+50
    dey
    bne .L26
    sta.w letter_shifted+18
    lsr a
    sta.w letter_shifted+84
    lda.w letter_shifted+50
    ror a
    sta.w letter_shifted+116
    ldy.b field_scratch_3
    lda.l dialog_font+20,x
.L27:
    lsr a
    ror.w letter_shifted+52
    dey
    bne .L27
    sta.w letter_shifted+20
    lsr a
    sta.w letter_shifted+86
    lda.w letter_shifted+52
    ror a
    sta.w letter_shifted+118
    tdc
    sep #$20
    tdc
    pha
    plb
    rts
