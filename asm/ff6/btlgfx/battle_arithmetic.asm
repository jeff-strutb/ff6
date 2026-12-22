; Sums for the battle display: products, chance and single bits.

; @routine C1:185B BattleGfxRandom
; WHAT IT DOES: A random byte for the display, apart from the battle program's chance, so
; that effects do not change how a battle goes.
; HOW: The next entry of the 256 at C0:FD00, counted by $0072.
; WAITS: no.
; Entry: the high byte of A, always 0, goes into the index. Exit: the byte. X is kept.
    %at($C1185B, $C11833)
BattleGfxRandom:
    phx
    lda.b battle_effect_random_index
    tax
    inc.b battle_effect_random_index
    lda.l random_table,x
    plx
    rts

; @routine C1:1867 BattleGfxMultiplyWordByByte
; WHAT IT DOES: Multiplies a word by a byte.
; HOW: Eight rounds of shift and add: $002C times $002E into the four bytes at $0030.
; Both factors are used up; $0034 is the high word of the doubled one.
; WAITS: no.
; Entry: the factors in place. Exit: the product at $0030.
    %at($C11867, $C1183F)
BattleGfxMultiplyWordByByte:
    stz.b battle_nmi_scratch_3
    stz.b battle_nmi_scratch_4
    stz.b battle_nmi_scratch_5
    ldx.w #$0008
.L1:
    lsr.b battle_nmi_scratch_1
    bcc .L2
    lda.b battle_nmi_scratch_3
    clc
    adc.b battle_nmi_scratch_2
    sta.b battle_nmi_scratch_3
    lda.b battle_nmi_scratch_4
    adc.b battle_nmi_scratch_5
    sta.b battle_nmi_scratch_4
.L2:
    asl.b battle_nmi_scratch_2
    rol.b battle_nmi_scratch_5
    dex
    bne .L1
    rts

; @routine C1:1889 BattleGfxMultiplyWords
; WHAT IT DOES: Multiplies two words. Nothing is known to call it.
; HOW: As C1:1867 with 16 rounds.
; WAITS: no.
; Entry: the factors at $002C and $002E. Exit: the product in the four bytes at $0030.
    %at($C11889, $C11861)
BattleGfxMultiplyWords:
    rep #$20
    stz.b battle_nmi_scratch_3
    stz.b battle_nmi_scratch_4
    stz.b battle_nmi_scratch_5
    ldx.w #$0010
.L1:
    lsr.b battle_nmi_scratch_1
    bcc .L2
    lda.b battle_nmi_scratch_3
    clc
    adc.b battle_nmi_scratch_2
    sta.b battle_nmi_scratch_3
    lda.b battle_nmi_scratch_4
    adc.b battle_nmi_scratch_5
    sta.b battle_nmi_scratch_4
.L2:
    asl.b battle_nmi_scratch_2
    rol.b battle_nmi_scratch_5
    dex
    bne .L1
    tdc
    sep #$20
    rts

; @routine C1:18B0 BattleGfxMultiplyBytesByShifts
; WHAT IT DOES: Multiplies two bytes without the multiplying hardware.
; HOW: $002C times $002E into the word at $0030, from the top down: for each bit of $002E
; the other factor is added to the product's high byte and the product moves one right.
; $002E is used up; the caller's carry is left in its lowest bit.
; WAITS: no.
; Entry: the factors in place, and the carry. Exit: the product at $0030; the carry is the
; last bit moved out of it, always 0 because eight bits are all it takes.
    %at($C118B0, $C11888)
BattleGfxMultiplyBytesByShifts:
    ldx.b zero_word
    stx.b battle_nmi_scratch_3
    ldx.w #$0008
.L1:
    ror.b battle_nmi_scratch_2
    bcc .L2
    lda.b battle_nmi_scratch_1
    clc
    adc.b battle_nmi_scratch_3+1
    sta.b battle_nmi_scratch_3+1
.L2:
    ror.b battle_nmi_scratch_3+1
    ror.b battle_nmi_scratch_3
    dex
    bne .L1
    rts

; @routine C1:18CA BattleGfxStartMultiply
; WHAT IT DOES: Sets the hardware to multiply two bytes; the caller fetches the product.
; HOW: The low byte of A first, then the high one, which starts it.
; WAITS: no.
; Entry: the two factors as one word. Exit: 0.
    %at($C118CA, $C118A2)
BattleGfxStartMultiply:
    sta.l WRMPYA
    xba
    sta.l WRMPYB
    tdc
    rts

; @routine C1:18D5 BattleGfxMultiplyBytesFar
; WHAT IT DOES: Multiplies two bytes, for callers in other banks.
; HOW: Calls C1:18D9.
; WAITS: no.
; Entry: the factors at $0022 and $0024. Exit: 0; the product at $0026.
    %at($C118D5, $C118AD)
BattleGfxMultiplyBytesFar:
    jsr.w BattleGfxMultiplyBytes
    rtl

; @routine C1:18D9 BattleGfxMultiplyBytes
; WHAT IT DOES: Multiplies two bytes with the hardware.
; HOW: $0022 times $0024 into the word at $0026. Three idle instructions give the
; multiplier its eight cycles.
; WAITS: no.
; Entry: the factors in place. Exit: 0; the product at $0026.
    %at($C118D9, $C118B1)
BattleGfxMultiplyBytes:
    lda.b display_scratch_10
    sta.l WRMPYA
    lda.b display_scratch_11
    sta.l WRMPYB
    rep #$20
    rep #$20
    nop
    lda.l RDMPYL
    sta.b display_scratch_12
    tdc
    sep #$20
    rts

; @routine C1:18F4 BattleGfxMultiplyWordByByteLow
; WHAT IT DOES: Multiplies a word by a byte, as C1:1867 does, in another set of places.
; HOW: $0022 times $0024 into the four bytes at $0026, with $002A for the high word of the
; doubled factor.
; WAITS: no.
; Entry: the factors in place. Exit: the product at $0026.
    %at($C118F4, $C118CC)
BattleGfxMultiplyWordByByteLow:
    stz.b display_scratch_12
    stz.b display_scratch_13
    stz.b display_scratch_14
    ldx.w #$0008
.L1:
    lsr.b display_scratch_10
    bcc .L2
    lda.b display_scratch_12
    clc
    adc.b display_scratch_11
    sta.b display_scratch_12
    lda.b display_scratch_13
    adc.b display_scratch_14
    sta.b display_scratch_13
.L2:
    asl.b display_scratch_11
    rol.b display_scratch_14
    dex
    bne .L1
    rts

; @routine C1:1A09 BattleGfxBitOfNumber
; WHAT IT DOES: Turns a number from 0 to 7 into its bit.
; HOW: A table of eight.
; WAITS: no.
; Entry: the number. Exit: the bit; X is the number.
    %at($C11A09, $C119E1)
BattleGfxBitOfNumber:
    tax
    lda.l number_bits,x
    rts

; @routine C1:1A0F BattleGfxNumberOfBit
; WHAT IT DOES: Finds the lowest bit that is set in a mask.
; HOW: Shifts right until a bit falls out. A mask of 0 gives 0, the same as bit 0.
; WAITS: no.
; Entry: the mask in the low byte. Exit: the bit's number; the high byte of A is kept, but
; is 0 for a mask of 0.
    %at($C11A0F, $C119E7)
BattleGfxNumberOfBit:
    ldx.b zero_word
.L1:
    lsr a
    bcs .L2
    inx
    cpx.w #$0008
    bne .L1
    tdc
    rts
.L2:
    txa
    and.b #$07
    rts
