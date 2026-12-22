; Battle animations: scroll tables with a value for every line of the screen.

; @routine C1:CB40 BattleGfxAnimLevelLayerB
; WHAT IT DOES: Script command: sets the first 32 lines of the second layer's table to
; the scroll that puts its picture in place, down.
; HOW: Far call to the routine in the next bank.
; WAITS: no.
; Entry: nothing. Exit: A as that routine leaves it.
    %at($C1CB40, $C1CAF1)
BattleGfxAnimLevelLayerB:
    jsl BattleGfxLevelLayerBLines
    rts

; @routine C1:CB4E BattleGfxAnimSlantLines
; WHAT IT DOES: Script command: adds a growing amount to each line of the table at
; $63B0.
; HOW: Far call to the routine in the next bank.
; WAITS: no.
; Entry: nothing. Exit: A as that routine leaves it.
    %at($C1CB4E, $C1CAFF)
BattleGfxAnimSlantLines:
    jsl BattleGfxSlantLines
    rts

; @routine C1:CD00 BattleGfxAnimFallClear
; WHAT IT DOES: Script command: clears the tables that let single lines fall.
; HOW: Far call; $44F5, $4475 and $63B0 are zeroed, 128 bytes of each.
; WAITS: no.
; Entry: nothing. Exit: A as that routine leaves it.
    %at($C1CD00, $C1CCB1)
BattleGfxAnimFallClear:
    jsl BattleGfxFallClear
    rts

; @routine C1:CD05 BattleGfxAnimFallStart
; WHAT IT DOES: Script command: gives each line its own delay before it falls.
; HOW: Far call; the delays are random, 0 to 31 frames.
; WAITS: no.
; Entry: nothing. Exit: A as that routine leaves it.
    %at($C1CD05, $C1CCB6)
BattleGfxAnimFallStart:
    jsl BattleGfxFallDelays
    rts

; @routine C1:CD0A BattleGfxAnimFallStep
; WHAT IT DOES: Script command: one frame of the falling lines.
; HOW: Far call; a line whose delay is over gains speed and moves by it.
; WAITS: no.
; Entry: nothing. Exit: A as that routine leaves it.
    %at($C1CD0A, $C1CCBB)
BattleGfxAnimFallStep:
    jsl BattleGfxFallStep
    rts

; @routine C1:CD25 BattleGfxAnimStreamLayerA
; WHAT IT DOES: Script command: breaks the first layer into lines that stream past
; sideways, as wind or speed does.
; HOW: Each line starts at a random place and moves with the frame counter at $0E, by
; two pixels a frame, or by eight where the random word's top bit is set. An animation
; whose facing at $6F87 is 0 streams the other way.
; WAITS: no.
; Entry: nothing. Exit: 0.
    %at($C1CD25, $C1CCD6)
BattleGfxAnimStreamLayerA:
    tdc
    tax
    tay
    rep #$20
    lda.b battle_clock
    asl a
    sta.b display_scratch_2
    asl a
    asl a
    sta.b display_scratch_1
    ldx.w animation_slot
    lda.w slot_facing,x
    and.w #$00FF
    bne .L1
    lda.b display_scratch_1
    eor.w #$FFFF
    inc a
    sta.b display_scratch_1
    lda.b display_scratch_2
    eor.w #$FFFF
    inc a
    sta.b display_scratch_2
.L1:
    tdc
    tax
.L2:
    lda.l random_table,x
    bmi .L3
    sec
    sbc.b display_scratch_2
    bra .L4
.L3:
    sec
    sbc.b display_scratch_1
.L4:
    sta.w scroll_table_a,y
    inx
    iny
    iny
    iny
    iny
    cpx.w #$0097
    bne .L2
    tdc
    sep #$20
    rts

; @routine C1:CD6F BattleGfxAnimSmearDown
; WHAT IT DOES: Script command: draws the first layer's picture out downward, a line
; further each frame.
; HOW: The parameter 0 begins it, with the edge at line 1; anything else does a frame.
; Lines above the edge at $E9D0 scroll normally; from the edge on the scroll falls by
; one with each line, so that they all show the same line of the picture. An edge of 0
; would write all through the bank; it starts at 1 and grows.
; WAITS: no.
; Entry: acc: high byte 0; arg: 1, the parameter's place. Exit: 0.
    %at($C1CD6F, $C1CD20)
BattleGfxAnimSmearDown:
    lda.b [anim_script_at],y
    beq .L4
    tdc
    tax
    rep #$20
    lda.w smear_edge_line
    asl a
    asl a
    sta.b display_scratch_1
    lda.w animation_a_scroll_y
.L1:
    sta.w scroll_table_a+2,x
    inx
    inx
    inx
    inx
    cpx.b display_scratch_1
    bne .L1
.L2:
    sta.w scroll_table_a+2,x
    dec a
    inx
    inx
    inx
    inx
    cpx.w #$025C
    bne .L2
    inc.w smear_edge_line
    tdc
    tax
    lda.w animation_a_scroll_x
.L3:
    sta.w scroll_table_a,x
    sta.w line_effect_table+44,x
    inx
    inx
    inx
    inx
    cpx.w #$012C
    bne .L3
    sta.w scroll_table_a+600
    tdc
    sep #$20
    bra .L5
.L4:
    ldy.w #$0001
    sty.w smear_edge_line
.L5:
    jmp.w BattleGfxAnimSkipOne

; @routine C1:CE97 BattleGfxAnimStreamLayerB
; WHAT IT DOES: Script command: breaks the second layer into lines that stream past
; sideways.
; HOW: As for the first layer. The parameter was meant to turn the direction round, but
; the command's own number is read in its place; that is never 0, so the mask is always
; 0 and an animation with facing 0 streams the same way as the others, one pixel off.
; WAITS: no.
; Entry: nothing. Exit: 0.
    %at($C1CE97, $C1CE48)
BattleGfxAnimStreamLayerB:
    tdc
    tax
    ldy.w #$0001
    lda.b [anim_script_at]
    bne .L1
    dex
.L1:
    stx.b display_scratch_3
    tdc
    tax
    tay
    rep #$20
    lda.b battle_clock
    asl a
    sta.b display_scratch_2
    asl a
    asl a
    sta.b display_scratch_1
    ldx.w animation_slot
    lda.w slot_facing,x
    and.w #$00FF
    bne .L2
    lda.b display_scratch_1
    eor.b display_scratch_3
    inc a
    sta.b display_scratch_1
    lda.b display_scratch_2
    eor.b display_scratch_3
    inc a
    sta.b display_scratch_2
.L2:
    tdc
    tax
.L3:
    lda.l random_table,x
    bmi .L4
    sec
    sbc.b display_scratch_2
    bra .L5
.L4:
    sec
    sbc.b display_scratch_1
.L5:
    sta.w scroll_table_c,y
    inx
    iny
    iny
    iny
    iny
    cpx.w #$0097
    bne .L3
    tdc
    sep #$20
    jmp.w BattleGfxAnimSkipOne

; @routine C1:D008 BattleGfxAnimSmearUp
; WHAT IT DOES: Script command: rolls the first layer's picture out from the top, the
; smeared part a line shorter each frame.
; HOW: The parameter 0 begins it, with the edge at line 128; anything else does a frame.
; Above the edge at $E9D0 the scroll falls by one with each line, so that those lines all
; show the one at the edge; from there on it is normal.
; WAITS: no.
; Entry: acc: high byte 0; arg: 1, the parameter's place. Exit: 0.
    %at($C1D008, $C1CFB9)
BattleGfxAnimSmearUp:
    lda.b [anim_script_at],y
    beq .L4
    tdc
    tax
    rep #$20
    lda.w smear_edge_line
    asl a
    asl a
    sta.b display_scratch_1
    lda.w animation_a_scroll_y
    clc
    adc.w smear_edge_line
.L1:
    sta.w scroll_table_a+2,x
    dec a
    inx
    inx
    inx
    inx
    cpx.b display_scratch_1
    bne .L1
    lda.w animation_a_scroll_y
.L2:
    sta.w scroll_table_a+2,x
    inx
    inx
    inx
    inx
    cpx.w #$025C
    bne .L2
    dec.w smear_edge_line
    tdc
    tax
    lda.w animation_a_scroll_x
.L3:
    sta.w scroll_table_a,x
    sta.w line_effect_table+44,x
    inx
    inx
    inx
    inx
    cpx.w #$012C
    bne .L3
    sta.w scroll_table_a+600
    tdc
    sep #$20
    bra .L5
.L4:
    ldy.w #$0080
    sty.w smear_edge_line
.L5:
    jmp.w BattleGfxAnimSkipOne

; @routine C1:D498 BattleGfxAnimClearScrollB
; WHAT IT DOES: Script command: zeroes the second layer's scroll table.
; HOW: 151 lines of four bytes.
; WAITS: no.
; Entry: nothing. Exit: 0.
    %at($C1D498, $C1D449)
BattleGfxAnimClearScrollB:
    tdc
    tax
    rep #$20
.L1:
    stz.w scroll_table_c,x
    inx
    inx
    cpx.w #$025C
    bne .L1
    tdc
    sep #$20
    rts

; @routine C1:D4AA BattleGfxAnimClearScrollA
; WHAT IT DOES: Script command: zeroes the first layer's scroll table.
; HOW: 151 lines of four bytes.
; WAITS: no.
; Entry: nothing. Exit: 0.
    %at($C1D4AA, $C1D45B)
BattleGfxAnimClearScrollA:
    tdc
    tax
    rep #$20
.L1:
    stz.w scroll_table_a,x
    inx
    inx
    cpx.w #$025C
    bne .L1
    sep #$20
    rts

; @routine C1:D4BB BattleGfxAnimSinkLayerA
; WHAT IT DOES: Script command: moves the first layer's picture down by a pixel on every
; line.
; HOW: Takes one from each line's scroll, in eight runs of 19 lines side by side. That is
; one line more than the table has, so the word after it is kept and put back.
; WAITS: no.
; Entry: nothing. Exit: 0.
    %at($C1D4BB, $C1D46C)
BattleGfxAnimSinkLayerA:
    sep #$10
    rep #$20
    tdc
    tax
    lda.w scroll_table_a+606
    pha
.L1:
    dec.w scroll_table_a+2,x
    dec.w scroll_table_a+78,x
    dec.w fall_speeds+26,x
    dec.w fall_speeds+102,x
    dec.w line_effect_table+50,x
    dec.w line_effect_table+126,x
    dec.w line_effect_table+202,x
    dec.w scroll_table_a+534,x
    inx
    inx
    inx
    inx
    cpx.b #$4C
    bne .L1
    pla
    sta.w scroll_table_a+606
    tdc
    sep #$20
    rep #$10
    rts

; @routine C1:D4EF BattleGfxAnimBendLayerA
; WHAT IT DOES: Script command: bends the first layer's picture down the screen, lines
; being held longer and longer toward the middle.
; HOW: The scroll starts at the layer's own less the slot's place and falls by one with
; each line, which holds a line of the picture; at the end of each stretch it falls by
; one more, the next stretch's step. The lengths come from the table at C2:D39F. Below
; the middle the place in the table should go back again as it does for the second
; layer, but here it stays where it is. $14 counts the stretches without being set
; first; nothing here uses it.
; WAITS: no.
; Entry: nothing. Exit: 0.
    %at($C1D4EF, $C1D4A0)
BattleGfxAnimBendLayerA:
    rep #$20
    lda.w layer1_middle_y
    sec
    sbc.w layer1_map_y
    sta.b display_scratch_1
    tdc
    tay
    tax
.L1:
    lda.l bend_line_counts,x
    and.w #$00FF
    sta.b display_scratch_2
    lda.b display_scratch_1
.L2:
    sta.w scroll_table_a+2,y
    dec a
    iny
    iny
    iny
    iny
    cpy.w #$012C
    beq .L3
    dec.b display_scratch_2
    bne .L2
    dec a
    sta.b display_scratch_1
    inc.b display_scratch_3
    inx
    bra .L1
.L3:
    dec a
    sta.b display_scratch_1
.L4:
    lda.l bend_line_counts,x
    and.w #$00FF
    sta.b display_scratch_2
    lda.b display_scratch_1
.L5:
    sta.w scroll_table_a+2,y
    dec a
    iny
    iny
    iny
    iny
    cpy.w #$025C
    beq .L6
    dec.b display_scratch_2
    bne .L5
    dec a
    sta.b display_scratch_1
    dec.b display_scratch_3
    bra .L4
.L6:
    tdc
    sep #$20
    rts

; @routine C1:D568 BattleGfxAnimSinkLayerB
; WHAT IT DOES: Script command: moves the second layer's picture down by a pixel on
; every line.
; HOW: As for the first layer: eight runs of 19 lines, with the word after the table
; kept and put back.
; WAITS: no.
; Entry: nothing. Exit: 0.
    %at($C1D568, $C1D519)
BattleGfxAnimSinkLayerB:
    sep #$10
    rep #$20
    tdc
    tax
    lda.w scroll_table_c+606
    pha
.L1:
    dec.w scroll_table_c+2,x
    dec.w scroll_table_c+78,x
    dec.w scroll_table_c+154,x
    dec.w scroll_table_c+230,x
    dec.w scroll_table_c+306,x
    dec.w scroll_table_c+382,x
    dec.w scroll_table_c+458,x
    dec.w scroll_table_c+534,x
    inx
    inx
    inx
    inx
    cpx.b #$4C
    bne .L1
    pla
    sta.w scroll_table_c+606
    tdc
    sep #$20
    rep #$10
    rts

; @routine C1:D59C BattleGfxAnimBendLayerB
; WHAT IT DOES: Script command: bends the second layer's picture down the screen, lines
; being held longest in the middle.
; HOW: As for the first layer, but below the middle the table of lengths is gone through
; backward, so that the lower half mirrors the upper.
; WAITS: no.
; Entry: nothing. Exit: 0.
    %at($C1D59C, $C1D54D)
BattleGfxAnimBendLayerB:
    rep #$20
    lda.w layer3_middle_y
    sec
    sbc.w layer3_map_y
    sta.b display_scratch_1
    tdc
    tay
    tax
.L1:
    lda.l bend_line_counts,x
    and.w #$00FF
    sta.b display_scratch_2
    lda.b display_scratch_1
.L2:
    sta.w scroll_table_c+2,y
    dec a
    iny
    iny
    iny
    iny
    cpy.w #$012C
    beq .L3
    dec.b display_scratch_2
    bne .L2
    dec a
    sta.b display_scratch_1
    inc.b display_scratch_3
    inx
    bra .L1
.L3:
    dec a
    sta.b display_scratch_1
.L4:
    lda.l bend_line_counts,x
    and.w #$00FF
    sta.b display_scratch_2
    lda.b display_scratch_1
.L5:
    sta.w scroll_table_c+2,y
    dec a
    iny
    iny
    iny
    iny
    cpy.w #$025C
    beq .L6
    dec.b display_scratch_2
    bne .L5
    dec a
    sta.b display_scratch_1
    dec.b display_scratch_3
    dex
    bra .L4
.L6:
    tdc
    sep #$20
    rts

; @routine C1:D5F9 BattleGfxAnimRoundLayerB
; WHAT IT DOES: Script command: bends the second layer sideways along a circle.
; HOW: Has the round window worked out with size and middle at fixed values and $961B at
; 0, then takes each line's left edge from the window table as that line's scroll
; across. $961B is put back.
; WAITS: no.
; Entry: nothing. Exit: the $961B it found.
    %at($C1D5F9, $C1D5AA)
BattleGfxAnimRoundLayerB:
    lda.b #$4C
    sta.w round_window_size
    lda.w effect_window_shape
    pha
    stz.w effect_window_shape
    lda.b #$4C
    sta.w round_window_down
    lda.b #$80
    sta.w round_window_across
    jsr.w BattleGfxDrawRoundWindow
    tdc
    tax
.L1:
    lda.w effect_window_lines,x
    sta.w scroll_table_c,x
    stz.w scroll_table_c+1,x
    inx
    inx
    inx
    inx
    cpx.w #$025C
    bne .L1
    pla
    sta.w effect_window_shape
    rts
