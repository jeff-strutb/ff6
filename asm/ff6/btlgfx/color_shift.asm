; Making colours lighter or darker by a number of steps, and the fade made with it.

; @routine C1:417B BattleGfxLightenColour
; WHAT IT DOES: Makes a colour lighter by the amounts at $2C.
; HOW: Red, green and blue in turn; a part that would go past 31 stays there. Bit 15 of
; the colour is lost unless all three go past.
; WAITS: no.
; Entry: the colour; the amounts for each part, in place, at $2C, $2E and $30.
; Exit: the new colour, also at $32.
    %at($C1417B, $C14156)
BattleGfxLightenColour:
    sta.b battle_nmi_scratch_4
    and.w #$001F
    clc
    adc.b battle_nmi_scratch_1
    sta.b battle_nmi_scratch_5
    and.w #$7FE0
    bne .L1
    lda.b battle_nmi_scratch_4
    and.w #$7FE0
    ora.b battle_nmi_scratch_5
    sta.b battle_nmi_scratch_4
    bra .L2
.L1:
    lda.b battle_nmi_scratch_4
    ora.w #$001F
    sta.b battle_nmi_scratch_4
.L2:
    lda.b battle_nmi_scratch_4
    and.w #$03E0
    clc
    adc.b battle_nmi_scratch_2
    sta.b battle_nmi_scratch_5
    and.w #$7C1F
    bne .L3
    lda.b battle_nmi_scratch_4
    and.w #$7C1F
    ora.b battle_nmi_scratch_5
    sta.b battle_nmi_scratch_4
    bra .L4
.L3:
    lda.b battle_nmi_scratch_4
    ora.w #$03E0
    sta.b battle_nmi_scratch_4
.L4:
    lda.b battle_nmi_scratch_4
    and.w #$7C00
    clc
    adc.b battle_nmi_scratch_3
    sta.b battle_nmi_scratch_5
    and.w #$83FF
    bne .L5
    lda.b battle_nmi_scratch_4
    and.w #$03FF
    ora.b battle_nmi_scratch_5
    sta.b battle_nmi_scratch_4
    bra .L6
.L5:
    lda.b battle_nmi_scratch_4
    ora.w #$7C00
    sta.b battle_nmi_scratch_4
.L6:
    lda.b battle_nmi_scratch_4
    rts

; @routine C1:41E1 BattleGfxSpreadAmount
; WHAT IT DOES: Makes the three amounts for red, green and blue out of one.
; HOW: The same five bits at each part's place in a colour.
; WAITS: no.
; Entry: $2C the amount, 0 to 31. Exit: $2C, $2E and $30.
    %at($C141E1, $C141BC)
BattleGfxSpreadAmount:
    lda.b battle_nmi_scratch_1
    asl a
    asl a
    asl a
    asl a
    asl a
    and.w #$03E0
    sta.b battle_nmi_scratch_2
    asl a
    asl a
    asl a
    asl a
    asl a
    and.w #$7C00
    sta.b battle_nmi_scratch_3
    lda.b battle_nmi_scratch_1
    and.w #$001F
    sta.b battle_nmi_scratch_1
    rts

; @routine C1:41FF BattleGfxDarkenColour
; WHAT IT DOES: Makes a colour darker by the amounts at $2C.
; HOW: Red, green and blue in turn; a part that would go below 0 becomes 0. Bit 15 of
; the colour is lost.
; WAITS: no.
; Entry: the colour; the amounts for each part, in place, at $2C, $2E and $30.
; Exit: the new colour, also at $32.
    %at($C141FF, $C141DA)
BattleGfxDarkenColour:
    sta.b battle_nmi_scratch_4
    and.w #$001F
    sec
    sbc.b battle_nmi_scratch_1
    sta.b battle_nmi_scratch_5
    and.w #$7FE0
    bne .L1
    lda.b battle_nmi_scratch_4
    and.w #$7FE0
    ora.b battle_nmi_scratch_5
    sta.b battle_nmi_scratch_4
    bra .L2
.L1:
    lda.b battle_nmi_scratch_4
    and.w #$7FE0
    sta.b battle_nmi_scratch_4
.L2:
    lda.b battle_nmi_scratch_4
    and.w #$03E0
    sec
    sbc.b battle_nmi_scratch_2
    sta.b battle_nmi_scratch_5
    and.w #$7C1F
    bne .L3
    lda.b battle_nmi_scratch_4
    and.w #$7C1F
    ora.b battle_nmi_scratch_5
    sta.b battle_nmi_scratch_4
    bra .L4
.L3:
    lda.b battle_nmi_scratch_4
    and.w #$7C1F
    sta.b battle_nmi_scratch_4
.L4:
    lda.b battle_nmi_scratch_4
    and.w #$7C00
    sec
    sbc.b battle_nmi_scratch_3
    sta.b battle_nmi_scratch_5
    and.w #$83FF
    bne .L5
    lda.b battle_nmi_scratch_4
    and.w #$03FF
    ora.b battle_nmi_scratch_5
    sta.b battle_nmi_scratch_4
    bra .L6
.L5:
    lda.b battle_nmi_scratch_4
    and.w #$03FF
    sta.b battle_nmi_scratch_4
.L6:
    lda.b battle_nmi_scratch_4
    rts

; @routine C1:4265 BattleGfxFadeInColours
; WHAT IT DOES: One frame of bringing the colours at $7E28 and $7E50 up from black. When
; they are all there the next command of the display's queue gets its turn.
; HOW: $7B83 is how much is taken off: $1C on the first frame, 4 less each time. Bit 7
; set means that the fade has yet to begin, and the last step leaves it at $FC, so set.
; WAITS: no.
; Entry: nothing. Exit: the last value and the carry of its compare; after the last
; frame what taking the command off the queue hands back.
    %at($C14265, $C14240)
BattleGfxFadeInColours:
    lda.w colour_fade_taken
    bpl .L1
    lda.b #$1C
    sta.w colour_fade_taken
.L1:
    jsr.w BattleGfxShowFadedColours
    lda.w colour_fade_taken
    sec
    sbc.b #$04
    sta.w colour_fade_taken
    cmp.b #$FC
    bne .L2
    jmp.w BattleGfxStepNext
.L2:
    rts

; @routine C1:4283 BattleGfxShowFadedColours
; WHAT IT DOES: Works out the 12 colours at $7E28 and the eight at $7E50 for one step of
; the fade.
; HOW: From the tables at C1:4163 and C1:414B, whose colours are kept turned over, each
; made darker by $7B83.
; WAITS: no.
; Entry: nothing. Exit: 0.
    %at($C14283, $C1425E)
BattleGfxShowFadedColours:
    tdc
    tax
    rep #$20
    lda.w colour_fade_taken
    sta.b battle_nmi_scratch_1
    jsr.w BattleGfxSpreadAmount
.L1:
    lda.l fade_text_colours,x
    eor.w #$FFFF
    jsr.w BattleGfxDarkenColour
    sta.w text_block_colours,x
    inx
    inx
    cpx.w #$0018
    bne .L1
    tdc
    tax
    lda.w colour_fade_taken
    sta.b battle_nmi_scratch_1
    jsr.w BattleGfxSpreadAmount
.L2:
    lda.l fade_greys,x
    eor.w #$FFFF
    jsr.w BattleGfxDarkenColour
    sta.w grey_block_colours,x
    inx
    inx
    cpx.w #$0010
    bne .L2
    tdc
    sep #$20
    rts

; @routine C1:42C5 BattleGfxFadeOutColours
; WHAT IT DOES: One frame of taking the colours at $7E28 and $7E50 down to black. When
; that is done the next command of the display's queue gets its turn.
; HOW: $7B83 is how much is taken off: 0 on the first frame, 4 more each time up to $1C.
; WAITS: no.
; Entry: nothing. Exit: the last value and the carry of its compare; after the last
; frame what taking the command off the queue hands back.
    %at($C142C5, $C142A0)
BattleGfxFadeOutColours:
    lda.w colour_fade_taken
    bpl .L1
    stz.w colour_fade_taken
.L1:
    jsr.w BattleGfxShowFadedColours
    lda.w colour_fade_taken
    clc
    adc.b #$04
    sta.w colour_fade_taken
    cmp.b #$20
    bne .L2
    jmp.w BattleGfxStepNext
.L2:
    rts
