; The dialogue script: reading it byte by byte, its control codes, and the
; names and numbers it has put into the text.

if !JP == 0
; @routine C0:824D FieldDialogWrapAndStep
; WHAT IT DOES: Starts a new line when the word ahead would not fit into the
; window, or else takes the script's next step.
; HOW: The width of the word ahead is measured into $C0; if that and the pen
; position $BF together pass 255 or reach the right edge $C8, the line ends
; here. Only the US version wraps words by itself.
; WAITS: no.
; Entry: A's high byte goes on to the script step. Exit: A as the new line or
; the script step left it.
    %at($C0824D, $C0824D)
FieldDialogWrapAndStep:
    jsr.w DialogMeasureWord
    lda.b dialog_pen
    clc
    adc.b dialog_word_width
    bcs .L1
    cmp.b dialog_right_edge
    bcc FieldDialogStep
.L1:
    jsr.w FieldDialogNewLine
    rts
endif

; @routine C0:825F FieldDialogStep
; WHAT IT DOES: Takes one step through the dialogue script: draws one letter,
; or carries out one control code.
; HOW: While $CF is below $80 it is a place in the expansion buffer $7E:9183,
; where names, numbers and phrases are spelt out up to a zero; the next letter
; comes from there, and with the last one the script moves on. Otherwise the
; byte at [$C9] and the one after it are fetched into $BD and $BE. Codes:
; 0 ends the text (bit 7 of $0568), 1 starts a new line, 2 to 15 give the name
; of a character (37 bytes apart at $1602), $10 pauses 60 frames, $11 pauses
; 15 frames times the next byte, $12 sets the wait's countdown $056B to one
; frame, after which the lines of a choice are forgotten, $13 starts a new
; page, $14 gives a run of blanks, $15 marks a line of a choice at $0570,
; $16 waits for a button but at most 15 frames times the next byte, $19 gives
; the number at $0755, $1A the name of item $0583, $1B a name from the spell
; list. Any other code below $20 picks the font page of the letter that
; follows. In the US version a byte with bit 7 set stands for two letters from
; C0:DFA0; in the Japanese one $D8 to $EF stand for phrases and $F0 to $FE for
; character names in the first page's letters.
; Original oddities: $1B steps four bytes to a name, which is not the spell
; list's spacing; $14 with a count of 0 would fill 64 KB.
; WAITS: no.
; Entry: A's high byte, zero in practice, reaches some indexes.
; Exit: A as the last sum or call left it.
    %at($C0825F, $C0816D)
FieldDialogStep:
    lda.b dialog_expand_at
    bmi .L4
.L1:
    lda.b dialog_expand_at
    tax
if !JP
    lda.l dialog_expansion,x
    cmp.b #$20
    bcs .L2
    sec
    sbc.b #$1B
    sta.b dialog_letter+1
    lda.l dialog_expansion+1,x
    sta.b dialog_letter
    lda.l dialog_expansion+2,x
    beq .L3
    jsr.w FieldDialogDrawLetter
    inc.b dialog_expand_at
    inc.b dialog_expand_at
    rts
endif
.L2:
    lda.l dialog_expansion,x
    sta.b dialog_letter
    stz.b dialog_letter+1
    lda.l dialog_expansion+1,x
    beq .L3
    jsr.w FieldDialogDrawLetter
    inc.b dialog_expand_at
    rts
.L3:
    lda.b #$80
    sta.b dialog_expand_at
    jsr.w FieldDialogDrawLetter
    jmp.w .L6
.L4:
    ldy.b zero_word
    lda.b [dialog_script],y
    sta.b dialog_code
    iny
    lda.b [dialog_script],y
    sta.b dialog_operand
    lda.b dialog_code
if !JP == 0
    bmi .L5
else
    cmp.b #$FF
    beq .L5
endif
    cmp.b #$20
    bcc .L9
if !JP
    cmp.b #$D8
    bcc .L5
    cmp.b #$F0
    bcs .J3
else
    jmp.w .L33
endif
if !JP
    jmp.w .J4
else
.L5:
    jmp.w .L34
endif
if !JP
.L5:
    jmp.w .L33
endif
.L6:
    lda.b #$01
    bra .L8
.L7:
    lda.b #$02
.L8:
    clc
    adc.b dialog_script
    sta.b dialog_script
    lda.b dialog_script+1
    adc.b #$00
    sta.b dialog_script+1
    lda.b dialog_script+2
    adc.b #$00
    sta.b dialog_script+2
    rts
.L9:
    cmp.b #$00
    bne .L10
    jsr.w FieldDialogNewPage
    lda.b #$80
    sta.w dialog_state
    rts
.L10:
    cmp.b #$01
    bne .L11
    jsr.w FieldDialogNewLine
    jmp.w .L6
.L11:
    cmp.b #$10
    bcs .L14
    dec a
    dec a
    sta.w WRMPYA
    lda.b #$25
    sta.w WRMPYB
    nop
    nop
    nop
    nop
    ldy.w RDMPYL
    ldx.b zero_word
if !JP
.J1:
    lda.b #$1F
    sta.l dialog_expansion,x
    lda.w character_name,y
    sta.l dialog_expansion+1,x
    cmp.b #$FF
    beq .J2
    iny
    inx
    inx
    cpx.w #$000C
    bne .J1
.J2:
    tdc
    sta.l dialog_expansion,x
    stz.b dialog_expand_at
    jmp.w .L1
.J3:
    sec
    sbc.b #$F0
    sta.w WRMPYA
    lda.b #$25
    sta.w WRMPYB
    nop
    nop
    nop
    nop
    ldy.w RDMPYL
    ldx.b zero_word
endif
.L12:
    lda.w character_name,y
if !JP == 0
    sec
    sbc.b #$60
endif
    sta.l dialog_expansion,x
if !JP == 0
    cmp.b #$9F
else
    cmp.b #$FF
endif
    beq .L13
    iny
    inx
    cpx.w #$0006
    bne .L12
.L13:
    tdc
    sta.l dialog_expansion,x
    stz.b dialog_expand_at
    jmp.w .L1
.L14:
    cmp.b #$10
    bne .L15
    ldx.w #$003C
    stx.w dialog_pause
    jmp.w .L6
.L15:
    cmp.b #$11
    bne .L16
    lda.b dialog_operand
    sta.w WRMPYA
    lda.b #$0F
    sta.w WRMPYB
    nop
    nop
    nop
    nop
    ldx.w RDMPYL
    stx.w dialog_pause
    jmp.w .L7
.L16:
    cmp.b #$12
    bne .L17
    ldx.w #$8001
    stx.w dialog_wait_limit
    jmp.w .L6
.L17:
    cmp.b #$13
    bne .L18
    jsr.w FieldDialogNewPage
    jmp.w .L6
.L18:
    cmp.b #$14
    bne .L20
    lda.b dialog_operand
    sta.b field_scratch_3
    stz.b field_scratch_3+1
    ldx.b zero_word
if !JP == 0
    lda.b #$7F
else
    lda.b #$FF
endif
.L19:
    sta.l dialog_expansion,x
    inx
    cpx.b field_scratch_3
    bne .L19
    tdc
    sta.l dialog_expansion,x
    stz.b dialog_expand_at
    jmp.w .L6
.L20:
    cmp.b #$15
    bne .L21
    lda.w choice_count
    asl a
    tay
    rep #$20
    lda.b dialog_cell
    sta.w choice_cells,y
    tdc
    sep #$20
    lda.b #$FF
    sta.b dialog_code
    inc.w choice_count
    jmp.w .L33
.L21:
    cmp.b #$16
    bne .L22
    lda.b dialog_operand
    sta.w WRMPYA
    lda.b #$0F
    sta.w WRMPYB
    nop
    nop
    rep #$20
    lda.w RDMPYL
    ora.w #$8000
    sta.w dialog_wait_limit
    tdc
    sep #$20
    lda.b #$01
    sta.b dialog_key_wait
    jmp.w .L7
.L22:
    cmp.b #$19
    bne .L26
    stz.b field_scratch_1
    ldx.b zero_word
    txy
.L23:
    lda.b field_scratch_1
    bne .L24
    lda.w dialog_digits,y
    beq .L25
    inc.b field_scratch_1
.L24:
    lda.w dialog_digits,y
    clc
if !JP == 0
    adc.b #$54
else
    adc.b #$53
endif
    sta.l dialog_expansion,x
    inx
.L25:
    iny
    cpy.w #$0007
    bne .L23
    tdc
    sta.l dialog_expansion,x
    stz.b dialog_expand_at
    jmp.w .L1
.L26:
    cmp.b #$1A
    bne .L29
    lda.w dialog_item
    sta.w WRMPYA
if !JP == 0
    lda.b #$0D
else
    lda.b #$09
endif
    sta.w WRMPYB
    nop
    nop
    nop
    ldx.w RDMPYL
    ldy.b zero_word
    lda.b #$7E
    pha
    plb
.L27:
    lda.l item_names+1,x
if !JP == 0
    sec
    sbc.b #$60
endif
    sta.w dialog_expansion,y
if !JP == 0
    cmp.b #$9F
else
    cmp.b #$FF
endif
    beq .L28
    inx
    iny
    cpy.w #ver($000C,$0008)
    bne .L27
.L28:
    tdc
    sta.w dialog_expansion,y
    tdc
    pha
    plb
    stz.b dialog_expand_at
    jmp.w .L1
.L29:
    cmp.b #$1B
    bne .L32
    lda.w dialog_spell
    sta.w WRMPYA
    lda.b #$04
    sta.w WRMPYB
    nop
    nop
    nop
    ldx.w RDMPYL
    ldy.b zero_word
    lda.b #$7E
    pha
    plb
.L30:
    lda.l spell_names+1,x
if !JP == 0
    sec
    sbc.b #$60
endif
    sta.w dialog_expansion,y
if !JP == 0
    cmp.b #$9F
else
    cmp.b #$FF
endif
    beq .L31
    inx
    iny
    cpy.w #$0004
    bne .L30
.L31:
    tdc
    sta.w dialog_expansion,y
    tdc
    pha
    plb
    stz.b dialog_expand_at
    jmp.w .L1
.L32:
    sec
    sbc.b #$1B
    sta.b dialog_letter+1
    lda.b dialog_operand
    sta.b dialog_letter
    jsr.w FieldDialogDrawLetter
    jmp.w .L7
.L33:
    lda.b dialog_code
    sta.b dialog_letter
    stz.b dialog_letter+1
    jsr.w FieldDialogDrawLetter
    jmp.w .L6
if !JP == 0
.L34:
    and.b #$7F
else
.J4:
    sec
    sbc.b #$D8
endif
    asl a
if !JP == 0
    tay
    ldx.w #$DFA0
    stx.b field_scratch_pointer
    lda.b #$C0
    sta.b field_scratch_pointer+2
    lda.b [field_scratch_pointer],y
    sta.l dialog_expansion
    iny
    lda.b [field_scratch_pointer],y
    sta.l dialog_expansion+1
else
    tax
    rep #$20
    lda.l dialog_phrases,x
    sta.b field_scratch_pointer
endif
    tdc
if !JP == 0
    sta.l dialog_expansion+2
    stz.b dialog_expand_at
    jmp.w .L1
else
    sep #$20
    lda.b #$C0
    sta.b field_scratch_pointer+2
    ldx.b zero_word
    txy
.J5:
    lda.b [field_scratch_pointer],y
    beq .J7
    cmp.b #$20
    bcs .J6
    sta.l dialog_expansion,x
    iny
    inx
    lda.b [field_scratch_pointer],y
.J6:
    sta.l dialog_expansion,x
    iny
    inx
    bra .J5
.J7:
    sta.l dialog_expansion,x
    stz.b dialog_expand_at
    jmp.w .L1
endif

if !JP == 0
; @routine C0:848A FieldDialogBuildWidths
; WHAT IT DOES: Lays out at $7E:9E00 how wide each of the 256 script bytes
; comes out.
; HOW: The first 128 are the font's own widths from C4:8FC0. The other 128 are
; the bytes that stand for two letters: the pair is looked up at C0:DFA0 and
; its two widths are added. All goes through the work RAM port.
; WAITS: no.
; Entry: A's high byte, zero in practice, reaches the index into the widths.
; Exit: nothing.
    %at($C0848A, $C0848A)
FieldDialogBuildWidths:
    lda.b #$7E
    sta.w WMADDH
    ldx.w #$9E00
    stx.w WMADDL
    ldx.b zero_word
.L1:
    lda.l letter_widths,x
    sta.w WMDATA
    inx
    cpx.w #$0080
    bne .L1
    ldx.w #$DFA0
    stx.b field_scratch_pointer
    lda.b #$C0
    sta.b field_scratch_pointer+2
    ldx.b zero_word
    txy
.L2:
    stz.b field_scratch_1
    lda.b [field_scratch_pointer],y
    tax
    lda.l letter_widths,x
    sta.b field_scratch_1
    iny
    lda.b [field_scratch_pointer],y
    tax
    lda.l letter_widths,x
    clc
    adc.b field_scratch_1
    sta.w WMDATA
    iny
    cpy.w #$0100
    bne .L2
    rts
endif
