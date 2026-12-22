; What the attacks' screen effects set for the whole screen: which layers are added to
; which, and the edges of the windows line by line.

; @routine C2:EA54 BattleGfxWaitLine160
; WHAT IT DOES: Waits until the picture is drawn as far as line 160, so that a change of
; the screen shows as little as may be.
; HOW: Reads the line counter: STAT78 puts it back to its low byte, SLHV latches it.
; WAITS: for line 160 or a later one.
; Entry: nothing. Exit: nothing.
    %at($C2EA54, $C2EA16)
BattleGfxWaitLine160:
    lda.l STAT78
    lda.l SLHV
    lda.l OPVCT
    cmp.b #$A0
    bcc BattleGfxWaitLine160
    rts

; @routine C2:F178 BattleGfxOpenWindowLines
; WHAT IT DOES: Opens the window over almost the whole width for a number of lines.
; HOW: Edges 8 and 247 for each line in the table at $9A21, and $6197 asks for the table
; to be taken over.
; WAITS: no.
; Entry: the number of lines times 4. Exit: nothing.
    %at($C2F178, $C2F13A)
BattleGfxOpenWindowLines:
    stx.b display_scratch_1
    tdc
    tax
    rep #$20
    tdc
    tax
    lda.w #$F708
.L1:
    sta.w effect_window_lines,x
    inx
    inx
    inx
    inx
    cpx.b display_scratch_1
    bne .L1
    tdc
    sep #$20
    inc.w window_restore_asked
    rts

; @routine C2:F96E BattleGfxBlend3With1
; WHAT IT DOES: Adds layer 1 to layer 3.
; HOW: Hands the two numbers of the colour arithmetic to C1:AFFD, like all of its kind.
; WAITS: for line 160.
; Entry: nothing. Exit: nothing.
    %at($C2F96E, $C2F929)
BattleGfxBlend3With1:
    ldx.w #$0402
    stx.b display_scratch_1
    lda.b #$01
    jsl BattleGfxSetColourMathFar
    rts

; @routine C2:F97A BattleGfxBlendHalf13With2Sprites
; WHAT IT DOES: Mixes layers 1 and 3 half and half with layer 2 and the sprites.
; HOW: As C2:F96E.
; WAITS: for line 160.
; Entry: nothing. Exit: nothing.
    %at($C2F97A, $C2F935)
BattleGfxBlendHalf13With2Sprites:
    ldx.w #$4502
    stx.b display_scratch_1
    lda.b #$12
    jsl BattleGfxSetColourMathFar
    rts

; @routine C2:F986 BattleGfxBlend3With12
; WHAT IT DOES: Adds layers 1 and 2 to layer 3.
; HOW: As C2:F96E. Nothing calls it.
; WAITS: for line 160.
; Entry: nothing. Exit: nothing.
    %at($C2F986, $C2F941)
BattleGfxBlend3With12:
    ldx.w #$0402
    stx.b display_scratch_1
    lda.b #$03
    jsl BattleGfxSetColourMathFar
    rts

; @routine C2:F992 BattleGfxBlend1With2
; WHAT IT DOES: Adds layer 2 to layer 1.
; HOW: As C2:F96E.
; WAITS: for line 160.
; Entry: nothing. Exit: nothing.
    %at($C2F992, $C2F94D)
BattleGfxBlend1With2:
    ldx.w #$0102
    stx.b display_scratch_1
    lda.b #$02
    jsl BattleGfxSetColourMathFar
    rts

; @routine C2:F99E BattleGfxBlend1With3Sprites
; WHAT IT DOES: Adds layer 3 and the sprites to layer 1.
; HOW: As C2:F96E.
; WAITS: for line 160.
; Entry: nothing. Exit: nothing.
    %at($C2F99E, $C2F959)
BattleGfxBlend1With3Sprites:
    ldx.w #$0102
    stx.b display_scratch_1
    lda.b #$14
    jsl BattleGfxSetColourMathFar
    rts

; @routine C2:F9AA BattleGfxBlend3With2Sprites
; WHAT IT DOES: Adds layer 2 and the sprites to layer 3.
; HOW: As C2:F96E.
; WAITS: for line 160.
; Entry: nothing. Exit: nothing.
    %at($C2F9AA, $C2F965)
BattleGfxBlend3With2Sprites:
    ldx.w #$0402
    stx.b display_scratch_1
    lda.b #$12
    jsl BattleGfxSetColourMathFar
    rts

; @routine C2:F9B6 BattleGfxBlendHalf1With3Sprites
; WHAT IT DOES: Mixes layer 1 half and half with layer 3 and the sprites.
; HOW: As C2:F96E.
; WAITS: for line 160.
; Entry: nothing. Exit: nothing.
    %at($C2F9B6, $C2F971)
BattleGfxBlendHalf1With3Sprites:
    ldx.w #$4102
    stx.b display_scratch_1
    lda.b #$14
    jsl BattleGfxSetColourMathFar
    rts

; @routine C2:F9C2 BattleGfxBlend2With3
; WHAT IT DOES: Adds layer 3 to layer 2.
; HOW: As C2:F96E.
; WAITS: for line 160.
; Entry: nothing. Exit: nothing.
    %at($C2F9C2, $C2F97D)
BattleGfxBlend2With3:
    ldx.w #$0202
    stx.b display_scratch_1
    lda.b #$04
    jsl BattleGfxSetColourMathFar
    rts

; @routine C2:F9CE BattleGfxBlend13With2Sprites
; WHAT IT DOES: Adds layer 2 and the sprites to layers 1 and 3.
; HOW: As C2:F96E.
; WAITS: for line 160.
; Entry: nothing. Exit: nothing.
    %at($C2F9CE, $C2F989)
BattleGfxBlend13With2Sprites:
    ldx.w #$0502
    stx.b display_scratch_1
    lda.b #$12
    jsl BattleGfxSetColourMathFar
    rts

; @routine C2:F9DA BattleGfxBlendHalf1With2Sprites
; WHAT IT DOES: Mixes layer 1 half and half with layer 2 and the sprites.
; HOW: As C2:F96E.
; WAITS: for line 160.
; Entry: nothing. Exit: nothing.
    %at($C2F9DA, $C2F995)
BattleGfxBlendHalf1With2Sprites:
    ldx.w #$4102
    stx.b display_scratch_1
    lda.b #$12
    jsl BattleGfxSetColourMathFar
    rts

; @routine C2:F9E6 BattleGfxBlend3WithSprites
; WHAT IT DOES: Adds the sprites to layer 3.
; HOW: As C2:F96E.
; WAITS: for line 160.
; Entry: nothing. Exit: nothing.
    %at($C2F9E6, $C2F9A1)
BattleGfxBlend3WithSprites:
    ldx.w #$0402
    stx.b display_scratch_1
    lda.b #$10
    jsl BattleGfxSetColourMathFar
    rts

; @routine C2:F9F2 BattleGfxBlend2WithSprites
; WHAT IT DOES: Adds the sprites to layer 2.
; HOW: As C2:F96E.
; WAITS: for line 160.
; Entry: nothing. Exit: $10, the layers of the second screen, which one effect goes on to
; use as a number of frames.
    %at($C2F9F2, $C2F9AD)
BattleGfxBlend2WithSprites:
    ldx.w #$0202
    stx.b display_scratch_1
    lda.b #$10
    jsl BattleGfxSetColourMathFar
    rts

; @routine C2:F9FE BattleGfxBlendHalf1WithSprites
; WHAT IT DOES: Mixes layer 1 half and half with the sprites.
; HOW: As C2:F96E.
; WAITS: for line 160.
; Entry: nothing. Exit: nothing.
    %at($C2F9FE, $C2F9B9)
BattleGfxBlendHalf1WithSprites:
    ldx.w #$4102
    stx.b display_scratch_1
    lda.b #$10
    jsl BattleGfxSetColourMathFar
    rts

; @routine C2:FA0A BattleGfxBlend3With1Sprites
; WHAT IT DOES: Adds layer 1 and the sprites to layer 3.
; HOW: As C2:F96E.
; WAITS: for line 160.
; Entry: nothing. Exit: nothing.
    %at($C2FA0A, $C2F9C5)
BattleGfxBlend3With1Sprites:
    ldx.w #$0402
    stx.b display_scratch_1
    lda.b #$11
    jsl BattleGfxSetColourMathFar
    rts

; @routine C2:FA16 BattleGfxBlend1With3
; WHAT IT DOES: Adds layer 3 to layer 1.
; HOW: As C2:F96E.
; WAITS: for line 160.
; Entry: nothing. Exit: as C1:AFFD, 4 in the low byte.
    %at($C2FA16, $C2F9D1)
BattleGfxBlend1With3:
    ldx.w #$0102
    stx.b display_scratch_1
    lda.b #$04
    jsl BattleGfxSetColourMathFar
    rts

; @routine C2:FA22 BattleGfxBlend1With2Sprites
; WHAT IT DOES: Adds layer 2 and the sprites to layer 1.
; HOW: As C2:F96E.
; WAITS: for line 160.
; Entry: nothing. Exit: nothing.
    %at($C2FA22, $C2F9DD)
BattleGfxBlend1With2Sprites:
    ldx.w #$0102
    stx.b display_scratch_1
    lda.b #$12
    jsl BattleGfxSetColourMathFar
    rts

; @routine C2:FA2E BattleGfxBlend1WithSprites
; WHAT IT DOES: Adds the sprites to layer 1.
; HOW: As C2:F96E.
; WAITS: for line 160.
; Entry: nothing. Exit: nothing.
    %at($C2FA2E, $C2F9E9)
BattleGfxBlend1WithSprites:
    ldx.w #$0102
    stx.b display_scratch_1
    lda.b #$10
    jsl BattleGfxSetColourMathFar
    rts

; @routine C2:FA3A BattleGfxBlend3With12Sprites
; WHAT IT DOES: Adds layers 1 and 2 and the sprites to layer 3.
; HOW: As C2:F96E.
; WAITS: for line 160.
; Entry: nothing. Exit: nothing.
    %at($C2FA3A, $C2F9F5)
BattleGfxBlend3With12Sprites:
    ldx.w #$0402
    stx.b display_scratch_1
    lda.b #$13
    jsl BattleGfxSetColourMathFar
    rts

; @routine C2:FA46 BattleGfxBlend12WithSprites
; WHAT IT DOES: Adds the sprites to layers 1 and 2.
; HOW: As C2:F96E.
; WAITS: for line 160.
; Entry: nothing. Exit: nothing.
    %at($C2FA46, $C2FA01)
BattleGfxBlend12WithSprites:
    ldx.w #$0302
    stx.b display_scratch_1
    lda.b #$10
    jsl BattleGfxSetColourMathFar
    rts

; @routine C2:FA52 BattleGfxShutWindowsFar
; WHAT IT DOES: Shuts the effect's windows, for callers in bank C1.
; HOW: Calls C2:FA56.
; WAITS: no.
; Entry: nothing. Exit: 0.
    %at($C2FA52, $C2FA0D)
BattleGfxShutWindowsFar:
    jsr.w BattleGfxShutWindows
    rtl

; @routine C2:FA56 BattleGfxShutWindows
; WHAT IT DOES: Shuts the effect's window on every line.
; HOW: A left edge of 255 and a right one of 0, for 151 lines, both in the table that is
; sent ($9A21, four bytes a line) and in the one the shapes are worked out in ($961F, two
; bytes a line). $6197 asks for the table to be taken over.
; WAITS: no.
; Entry: nothing. Exit: 0.
    %at($C2FA56, $C2FA11)
BattleGfxShutWindows:
    tdc
    tax
    tay
.L1:
    lda.b #$FF
    sta.w effect_window_lines,x
    sta.w window_shape_edges,y
    inc a
    sta.w effect_window_lines+1,x
    sta.w window_shape_edges+1,y
    iny
    iny
    inx
    inx
    inx
    inx
    cpx.w #$025C
    bne .L1
    inc.w window_restore_asked
    rts
