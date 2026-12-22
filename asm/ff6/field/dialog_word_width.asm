; How wide the next word of a message will be, so that no word is broken over two lines.

if !JP == 0
; @routine C0:8067 DialogMeasureWord
; WHAT IT DOES: Adds up, at $C0, how many dots the text needs up to the next space.
; HOW: Goes on through the text from its place at $C9 with the table of letter widths at
; C4:8FC0. Codes from $80 on are pairs of letters from C0:DFA0; if the first of a pair is
; drawn already ($CF is not $80) only the second counts. A character's or item's name
; counts with its letters and ends the word, as does any other code. The place in the text
; and $CF are put back. Only the US version has this.
; WAITS: no.
; Entry: A, whose high byte is part of every table's index (0 in the game). Exit: nothing.
    %at($C08067, $C08067)
DialogMeasureWord:
    lda.b dialog_expand_at
    pha
    lda.b dialog_script+2
    pha
    ldx.b dialog_script
    phx
    stz.b dialog_word_width
.L1:
    ldy.b zero_word
    lda.b [dialog_script],y
    bpl .L4
    and.b #$7F
    asl a
    tax
    lda.b dialog_expand_at
    cmp.b #$80
    beq .L2
    lda.b #$80
    sta.b dialog_expand_at
    bra .L3
.L2:
    lda.l letter_pairs,x
    cmp.b #$7F
    beq .L6
    phx
    tax
    lda.l letter_widths,x
    clc
    adc.b dialog_word_width
    sta.b dialog_word_width
    plx
.L3:
    lda.l letter_pairs+1,x
    cmp.b #$7F
    beq .L6
    tax
    lda.l letter_widths,x
    clc
    adc.b dialog_word_width
    sta.b dialog_word_width
    bra .L5
.L4:
    ldy.b zero_word
    lda.b [dialog_script],y
    cmp.b #$20
    bcc .L7
    cmp.b #$7F
    beq .L6
    tax
    lda.l letter_widths,x
    clc
    adc.b dialog_word_width
    sta.b dialog_word_width
.L5:
    inc.b dialog_script
    bne .L1
    inc.b dialog_script+1
    bne .L1
    inc.b dialog_script+2
    bra .L1
.L6:
    plx
    stx.b dialog_script
    pla
    sta.b dialog_script+2
    pla
    sta.b dialog_expand_at
    rts
.L7:
    cmp.b #$1A
    beq .L9
    cmp.b #$02
    bcc .L6
    cmp.b #$10
    bcs .L6
    dec a
    dec a
    sta.w WRMPYA
    lda.b #$25
    sta.w WRMPYB
    lda.b dialog_expand_at
    bpl .L6
    lda.b #$06
    sta.b field_scratch_1
    ldy.w RDMPYL
.L8:
    lda.w character_name,y
    cmp.b #$FF
    beq .L6
    sec
    sbc.b #$60
    tax
    lda.l letter_widths,x
    clc
    adc.b dialog_word_width
    sta.b dialog_word_width
    iny
    dec.b field_scratch_1
    bne .L8
    bra .L6
.L9:
    lda.w dialog_item
    sta.w WRMPYA
    lda.b #$0D
    sta.w WRMPYB
    lda.b dialog_expand_at
    bpl .L6
    lda.b #$0C
    sta.b field_scratch_1
    ldx.w RDMPYL
.L10:
    txy
    lda.l item_names+1,x
    cmp.b #$FF
    beq .L6
    sec
    sbc.b #$60
    tax
    lda.l letter_widths,x
    clc
    adc.b dialog_word_width
    sta.b dialog_word_width
    tyx
    inx
    dec.b field_scratch_1
    bne .L10
    bra .L6
endif
