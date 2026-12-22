; Battle animations: a colour laid over the screen that changes from line to line.

; @routine C1:CC90 BattleGfxAnimBlueFromEdges
; WHAT IT DOES: Script command: blue light that is strongest in the middle of the screen
; and fades to both edges.
; HOW: Far call to the routine in the next bank; the parameter is added to the darkness
; at $62AE.
; WAITS: no.
; Entry: acc is passed on, high byte 0. Exit: A as that routine leaves it.
    %at($C1CC90, $C1CC41)
BattleGfxAnimBlueFromEdges:
    jsl BattleGfxBlueFromEdges
    rts

; @routine C1:D1DB BattleGfxAnimSetDarkness
; WHAT IT DOES: Script command: sets how much is taken from the strength of the coloured
; lines.
; HOW: The parameter goes to $62AE.
; WAITS: no.
; Entry: arg: 1, the parameter's place. Exit: nothing.
    %at($C1D1DB, $C1D18C)
BattleGfxAnimSetDarkness:
    lda.b [anim_script_at],y
    sta.w colour_wave_darkness
    jmp.w BattleGfxAnimSkipOne

; @routine C1:D1E3 BattleGfxAnimBlueWaves
; WHAT IT DOES: Script command: waves of blue light that run over the screen.
; HOW: The strength goes up and down along the 32 values at C1:D299, less the darkness at
; $62AE, to which the parameter is added first. $62AD, one more each frame, is where the
; wave starts. 32 lines make a whole wave, so they are written into four places at once
; and the last 22 lines are copied.
; WAITS: no.
; Entry: acc: high byte 0. Exit: the last line's colour.
    %at($C1D1E3, $C1D194)
BattleGfxAnimBlueWaves:
    lda.b #$80
    sta.b display_scratch_4
    ldy.w #$0001
    lda.w colour_wave_darkness
    clc
    adc.b [anim_script_at],y
    sta.w colour_wave_darkness
    sta.b display_scratch_2
    lda.b #$E0
    sta.w fixed_colour_lines
    lda.b display_scratch_4
    sta.b display_scratch_1
    lda.w colour_wave_at
    and.b #$1F
    tax
    ldy.w #$0004
    phy
.L1:
    lda.l colour_wave_strengths,x
    sec
    sbc.b display_scratch_2
    bpl .L2
    tdc
.L2:
    ora.b display_scratch_1
    sta.w fixed_colour_lines,y
    sta.w fixed_colour_lines+128,y
    sta.w fixed_colour_lines+256,y
    sta.w fixed_colour_lines+384,y
    inx
    txa
    and.b #$1F
    tax
    bne .L3
    lda.b display_scratch_4
    sta.b display_scratch_1
.L3:
    iny
    iny
    iny
    iny
    cpy.w #$0084
    bne .L1
    ply
.L4:
    lda.w fixed_colour_lines,y
    sta.w fixed_colour_lines+512,y
    iny
    iny
    iny
    iny
    cpy.w #$005C
    bne .L4
    inc.w colour_wave_at
    jmp.w BattleGfxAnimSkipOne

; @routine C1:D253 BattleGfxAnimClearLineColours
; WHAT IT DOES: Script command: takes the coloured lines off the screen.
; HOW: Strength 0 for every colour on all 151 lines.
; WAITS: no.
; Entry: nothing. Exit: $E0.
    %at($C1D253, $C1D204)
BattleGfxAnimClearLineColours:
    tdc
    tax
    lda.b #$E0
.L1:
    sta.w fixed_colour_lines,x
    inx
    inx
    inx
    inx
    cpx.w #$025C
    bne .L1
    rts

; @routine C1:D2C9 BattleGfxAnimTwoColourWaves
; WHAT IT DOES: Script command: waves of light that run over the screen in two colours by
; turns.
; HOW: The colours at C1:D2B9, second set.
; WAITS: no.
; Entry: acc: high byte 0; arg: 1, the parameter's place. Exit: as C1:D2D1.
    %at($C1D2C9, $C1D27A)
BattleGfxAnimTwoColourWaves:
    lda.b #$08
    sta.b display_scratch_4
    bra BattleGfxAnimColourWaves

; @routine C1:D2CF BattleGfxAnimRainbowWaves
; WHAT IT DOES: Script command: waves of light that run over the screen in changing
; colours.
; HOW: The colours at C1:D2B9, first set.
; WAITS: no.
; Entry: acc: high byte 0; arg: 1, the parameter's place. Exit: as C1:D2D1.
    %at($C1D2CF, $C1D280)
BattleGfxAnimRainbowWaves:
    stz.b display_scratch_4

; @routine C1:D2D1 BattleGfxAnimColourWaves
; WHAT IT DOES: Draws the waves of coloured light for all lines of the screen.
; HOW: Each wave is the 32 strengths at C1:D299 less the parameter, starting at $62AD.
; With each new wave the colour goes to the next of the eight in the set at $16; the top
; three bits of $62AE say which is first. Both counters grow by one each frame.
; WAITS: no.
; Entry: acc: high byte 0; arg: 1, the parameter's place. Exit: what the last line left
; in A: the next place in the wave, or the next colour if a wave has just ended.
    %at($C1D2D1, $C1D282)
BattleGfxAnimColourWaves:
    lda.b [anim_script_at],y
    sta.b display_scratch_2
    lda.b #$E0
    sta.w fixed_colour_lines
    lda.w colour_wave_darkness
    and.b #$E0
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    clc
    adc.b display_scratch_4
    tax
    sta.b display_scratch_3
    lda.l colour_wave_colours,x
    sta.b display_scratch_1
    lda.w colour_wave_at
    and.b #$1F
    tax
    ldy.w #$0004
.L1:
    lda.l colour_wave_strengths,x
    sec
    sbc.b display_scratch_2
    bpl .L2
    tdc
.L2:
    ora.b display_scratch_1
    sta.w fixed_colour_lines,y
    inx
    txa
    and.b #$1F
    tax
    bne .L3
    lda.b display_scratch_3
    inc a
    and.b #$07
    sta.b display_scratch_3
    clc
    adc.b display_scratch_4
    tax
    lda.l colour_wave_colours,x
    sta.b display_scratch_1
    ldx.w #$0000
.L3:
    iny
    iny
    iny
    iny
    cpy.w #$025C
    bne .L1
    ldy.b anim_script_at
    iny
    sty.b anim_script_at
    inc.w colour_wave_at
    inc.w colour_wave_darkness
    ldx.w animation_slot
    rts
