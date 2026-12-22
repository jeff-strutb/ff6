; The amount of money found in a chest, as digits for the message window.

; @routine C0:02E5 FieldMoneyToDigits
; WHAT IT DOES: Turns the amount of money just found into eight decimal digits for the message
; that tells of it.
; HOW: For each power of ten from ten million down to one, takes it away from the 24-bit number
; at $22 until that borrows, counting, and puts the last one back. The powers stand as eight
; low words, then eight high words. The number is used up.
; WAITS: no.
; Entry: the amount at $22 to $24. Exit: the digits at $0754, highest first; the last digit.
    %at($C002E5, $C002E5)
FieldMoneyToDigits:
    phx
    phy
    ldx.b zero_word
.L1:
    ldy.w #$0000
    stz.b field_scratch_6+1
.L2:
    rep #$20
    lda.b field_scratch_5
    sec
    sbc.l powers_of_ten_low,x
    sta.b field_scratch_5
    lda.b field_scratch_6
    sbc.l powers_of_ten_high,x
    sta.b field_scratch_6
    bcc .L3
    iny
    jmp.w .L2
.L3:
    lda.b field_scratch_5
    clc
    adc.l powers_of_ten_low,x
    sta.b field_scratch_5
    lda.b field_scratch_6
    adc.l powers_of_ten_high,x
    sta.b field_scratch_6
    tdc
    sep #$20
    phx
    txa
    lsr a
    tax
    tya
    sta.w money_digits,x
    plx
    inx
    inx
    cpx.w #$0010
    bne .L1
    ply
    plx
    rts
