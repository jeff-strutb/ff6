; Numbers in battle: turning them into digit tiles.

; @routine C1:1A8F BattleGfxBlankLeadingZeros
; WHAT IT DOES: Takes away the leading zeros of a four digit number.
; HOW: Digit tiles at $0069 that are the tile of 0 become $FF, up to the first that is
; not. The last digit always stays.
; WAITS: no.
; Entry: the tiles in place, the tile of 0 at $0068. Exit: nothing.
    %at($C11A8F, $C11A67)
BattleGfxBlankLeadingZeros:
    ldx.b zero_word
.L1:
    lda.b number_digit_tiles,x
    sec
    sbc.b number_zero_tile
    bne .L2
    lda.b #$FF
    sta.b number_digit_tiles,x
    inx
    cpx.w #$0003
    bne .L1
.L2:
    rts

; @routine C1:1ABF BattleGfxLongNumberDigits
; WHAT IT DOES: Turns a number of up to eight digits into digit tiles.
; HOW: Counts how often each power of ten from ten million down to ten goes into it, and
; what is left over is the last digit. Leading zeros stay.
; WAITS: no.
; Entry: the number in the three bytes at $0010, the tile of 0 at $0068. Exit: eight tiles
; at $0069.
    %at($C11ABF, $C11A97)
BattleGfxLongNumberDigits:
    tdc
    tax
.L1:
    sta.b number_digit_tiles,x
    inx
    cpx.w #$0008
    bne .L1
    ldx.w #$0000
.L2:
    phx
    txa
    asl a
    asl a
    tax
    lda.l powers_of_ten,x
    sta.b display_scratch_3
    lda.l powers_of_ten+1,x
    sta.b display_scratch_3+1
    lda.l powers_of_ten+2,x
    sta.b display_scratch_4
    jsr.w BattleGfxCountPowerOfTen
    plx
    lda.b display_scratch_5
    clc
    adc.b number_zero_tile
    sta.b number_digit_tiles,x
    inx
    cpx.w #$0007
    bne .L2
    lda.b display_scratch_1
    clc
    adc.b number_zero_tile
    sta.b number_digit_tiles+7
    rts

; @routine C1:1AFC BattleGfxCountPowerOfTen
; WHAT IT DOES: Finds one digit of a number.
; HOW: Takes the three bytes at $0014 from those at $0010 until it goes below 0, then
; gives the last one back.
; WAITS: no.
; Entry: the number and the power of ten in place. Exit: how often it went at $0018, the
; rest at $0010.
    %at($C11AFC, $C11AD4)
BattleGfxCountPowerOfTen:
    stz.b display_scratch_5
.L1:
    lda.b display_scratch_1
    sec
    sbc.b display_scratch_3
    sta.b display_scratch_1
    lda.b display_scratch_1+1
    sbc.b display_scratch_3+1
    sta.b display_scratch_1+1
    lda.b display_scratch_2
    sbc.b display_scratch_4
    sta.b display_scratch_2
    inc.b display_scratch_5
    bcs .L1
    dec.b display_scratch_5
    lda.b display_scratch_1
    clc
    adc.b display_scratch_3
    sta.b display_scratch_1
    lda.b display_scratch_1+1
    adc.b display_scratch_3+1
    sta.b display_scratch_1+1
    lda.b display_scratch_2
    adc.b display_scratch_4
    sta.b display_scratch_2
    rts

; @routine C1:1B2B BattleGfxNumberDigits
; WHAT IT DOES: Turns a number of up to four digits into digit tiles.
; HOW: Counts thousands, hundreds and tens at $0022, $0024 and $0026; the ones are left at
; $0028. Leading zeros stay. From 10000 up the first tile is not a digit any more.
; WAITS: no.
; Entry: the number in X, the tile of 0 at $0068. Exit: four tiles at $0069; the last one
; is handed back too.
    %at($C11B2B, $C11B03)
BattleGfxNumberDigits:
    rep #$20
    stz.b display_scratch_10
    stz.b display_scratch_11
    stz.b display_scratch_12
    stz.b display_scratch_13
    txa
.L1:
    sec
    sbc.w #$03E8
    bcc .L2
    inc.b display_scratch_10
    jmp.w .L1
.L2:
    clc
    adc.w #$03E8
.L3:
    sec
    sbc.w #$0064
    bcc .L4
    inc.b display_scratch_11
    jmp.w .L3
.L4:
    clc
    adc.w #$0064
.L5:
    sec
    sbc.w #$000A
    bcc .L6
    inc.b display_scratch_12
    jmp.w .L5
.L6:
    clc
    adc.w #$000A
    sta.b display_scratch_13
    tdc
    sep #$20
    lda.b display_scratch_10
    clc
    adc.b number_zero_tile
    sta.b number_digit_tiles
    lda.b display_scratch_11
    clc
    adc.b number_zero_tile
    sta.b number_digit_tiles+1
    lda.b display_scratch_12
    clc
    adc.b number_zero_tile
    sta.b number_digit_tiles+2
    lda.b display_scratch_13
    clc
    adc.b number_zero_tile
    sta.b number_digit_tiles+3
    rts
