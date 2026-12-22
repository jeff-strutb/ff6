; Angles that things swing by, and sine times a size. A full turn is 256 steps.

; @routine C1:6B44 BattleGfxClearSwings
; WHAT IT DOES: Puts all sixteen swings at rest.
; HOW: Sideways angle 0, the other $40, both sizes 0.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C16B44, $C16AE8)
BattleGfxClearSwings:
    ldy.b zero_word
.L1:
    tdc
    sta.w swing_angle_across,y
    sta.w swing_size_across,y
    sta.w swing_size_down,y
    lda.b #$40
    sta.w swing_angle_down,y
    iny
    cpy.w #$0010
    bne .L1
    rts

; @routine C1:6B5C BattleGfxTurnSwing
; WHAT IT DOES: Turns both angles of a swing on by a step.
; HOW: Adds it to each, going round at 256. Nothing calls it.
; WAITS: no.
; Entry: a, the step; y, which swing. Exit: nothing.
    %at($C16B5C, $C16B00)
BattleGfxTurnSwing:
    pha
    clc
    adc.w swing_angle_across,y
    sta.w swing_angle_across,y
    pla
    clc
    adc.w swing_angle_down,y
    sta.w swing_angle_down,y
    rts

; @routine C1:6B6D BattleGfxWidenSwing
; WHAT IT DOES: Makes a swing wider in both directions.
; HOW: Adds to both sizes, going round at 256. Nothing calls it.
; WAITS: no.
; Entry: a, how much; y, which swing. Exit: nothing.
    %at($C16B6D, $C16B11)
BattleGfxWidenSwing:
    pha
    clc
    adc.w swing_size_across,y
    sta.w swing_size_across,y
    pla
    clc
    adc.w swing_size_down,y
    sta.w swing_size_down,y
    rts

; @routine C1:6B7E BattleGfxSwingAcross
; WHAT IT DOES: How far a swing is out sideways just now.
; HOW: Sine of its angle times twice its size. Nothing calls it.
; WAITS: no.
; Entry: a, high byte (0 in use) goes into the index; y, which swing. Exit: nothing here; the
; original leaves the way, signed, in A, but nobody is there to use it.
    %at($C16B7E, $C16B22)
BattleGfxSwingAcross:
    lda.w swing_size_across,y
    asl a
    sta.b display_scratch_11
    lda.w swing_angle_across,y
    jmp.w BattleGfxSineTimesByte

; @routine C1:6B8A BattleGfxSwingDown
; WHAT IT DOES: How far a swing is out up or down just now.
; HOW: Sine of its second angle times twice its second size. Nothing calls it.
; WAITS: no.
; Entry: a, high byte (0 in use) goes into the index; y, which swing. Exit: nothing here; the
; original leaves the way, signed, in A, but nobody is there to use it.
    %at($C16B8A, $C16B2E)
BattleGfxSwingDown:
    lda.w swing_size_down,y
    asl a
    sta.b display_scratch_11
    lda.w swing_angle_down,y
    jmp.w BattleGfxSineTimesByte

; @routine C1:6B96 BattleGfxSineTimesByte
; WHAT IT DOES: Sine of an angle times a size, as a signed byte of up to half the size.
; HOW: A table of signed bytes, the multiplier, and the high byte of the product. A
; negative sine is multiplied as its complement and the result turned round. Two writes to
; $67 pass the time that the multiplier takes.
; WAITS: no.
; Entry: a, the angle (all 16 bits are the index); $24, the size. Exit: a, the way; n, its
; top bit.
    %at($C16B96, $C16B3A)
BattleGfxSineTimesByte:
    tax
    lda.l sine_table,x
    bpl .L1
    eor.b #$FF
    sta.l WRMPYA
    lda.b display_scratch_11
    sta.l WRMPYB
    lda.b #$FF
    sta.b multiplier_delay
    sta.b multiplier_delay
    lda.l RDMPYH
    eor.b #$FF
    inc a
    rts
.L1:
    sta.l WRMPYA
    lda.b display_scratch_11
    sta.l WRMPYB
    lda.b #$00
    sta.b multiplier_delay
    sta.b multiplier_delay
    lda.l RDMPYH
    rts

; @routine C1:6BCC BattleGfxMultiplyFraction
; WHAT IT DOES: Twice the product of a word and a byte; with the word a fraction of $8000,
; the whole part comes out in $28.
; HOW: Two multiplications, the second begun while the first result is held, added up in
; $26 to $29. The data bank is 0 meanwhile, for the registers.
; WAITS: no.
; Entry: $22, the word; $24, the byte. Exit: $26 to $29, the double product.
    %at($C16BCC, $C16B70)
BattleGfxMultiplyFraction:
    sep #$30
    phb
    lda.b #$00
    pha
    plb
    ldx.b display_scratch_11
    stx.w WRMPYA
    lda.b display_scratch_10
    sta.w WRMPYB
    rep #$20
    ldy.b display_scratch_10+1
    nop
    lda.w RDMPYL
    stx.w WRMPYA
    sty.w WRMPYB
    sta.b display_scratch_12
    stz.b display_scratch_13
    rep #$10
    lda.w RDMPYL
    clc
    adc.b display_scratch_12+1
    sta.b display_scratch_12+1
    asl.b display_scratch_12
    rol.b display_scratch_13
    plb
    rts

; @routine C1:6BFF BattleGfxSineTimesByteForWaves
; WHAT IT DOES: Sine of an angle times a size, as a signed word: the values of the wave
; tables for scrolling.
; HOW: As the routine below, but with the angle already doubled, the multiplier written
; once for both products, and 8-bit indexes throughout.
; WAITS: no.
; Entry: $16, twice the angle; $24, the size. Exit: a, the way, signed; also $22 and $26 to
; $29.
    %at($C16BFF, $C16BA3)
BattleGfxSineTimesByteForWaves:
    rep #$10
    lda.b display_scratch_4
    and.w #$01FF
    tax
    lda.l sine_words,x
    bpl .L1
    sep #$10
    eor.w #$FFFF
    ldx.b display_scratch_11
    stx.w WRMPYA
    tax
    stx.w WRMPYB
    sta.b display_scratch_10
    xba
    tax
    lda.w RDMPYL
    stx.w WRMPYB
    sta.b display_scratch_12
    stz.b display_scratch_13
    clc
    lda.w RDMPYL
    adc.b display_scratch_12+1
    sta.b display_scratch_12+1
    asl.b display_scratch_12
    rol.b display_scratch_13
    lda.b display_scratch_13
    eor.w #$FFFF
    inc a
    rts
.L1:
    sep #$10
    ldx.b display_scratch_11
    stx.w WRMPYA
    tax
    stx.w WRMPYB
    sta.b display_scratch_10
    xba
    tax
    lda.w RDMPYL
    stx.w WRMPYB
    sta.b display_scratch_12
    stz.b display_scratch_13
    clc
    lda.w RDMPYL
    adc.b display_scratch_12+1
    sta.b display_scratch_12+1
    asl.b display_scratch_12
    rol.b display_scratch_13
    lda.b display_scratch_13
    rts

; @routine C1:6C64 BattleGfxSineTimes
; WHAT IT DOES: Sine of an angle times a size, as a signed word in $28.
; HOW: A table of 256 signed words, fractions of $8000. A negative one is multiplied as its
; complement and the result turned round. The cosine is had by adding $40 to the angle.
; WAITS: no.
; Entry: the angle; $24, the size. Exit: 0; $28, the way.
    %at($C16C64, $C16C08)
BattleGfxSineTimes:
    rep #$20
    and.w #$00FF
    asl a
    tax
    lda.l sine_words,x
    bpl .L1
    eor.w #$FFFF
    sta.b display_scratch_10
    jsr.w BattleGfxMultiplyFraction
    lda.b display_scratch_13
    eor.w #$FFFF
    inc a
    sta.b display_scratch_13
    tdc
    sep #$20
    rts
.L1:
    sta.b display_scratch_10
    jsr.w BattleGfxMultiplyFraction
    tdc
    sep #$20
    rts
