; Battle animations: tables with an entry for each line, worked out for script commands.

; @routine C2:BC38 BattleGfxBlueFromEdges
; WHAT IT DOES: Lays blue light over the picture, strongest in the middle and fading to the
; top and the bottom.
; HOW: The parameter is added to the darkness at $62AE. From both ends at once each line
; gets a quarter of its distance from the edge less the darkness, not below 0, with bit 7
; for the blue part of the fixed colour. The first line is $E0, no light in any colour.
; $62AD is moved on by one.
; WAITS: no.
; Entry: the high byte of A, always 0. Exit: 76, the pairs of lines done.
    %at($C2BC38, $C2BBDA)
BattleGfxBlueFromEdges:
    ldy.w #$0001
    lda.w colour_wave_darkness
    clc
    adc.b [anim_script_at],y
    sta.w colour_wave_darkness
    sta.b display_scratch_2
    lda.b #$E0
    sta.w fixed_colour_lines
    ldx.w #$025C
    ldy.w #$0004
    stz.b display_scratch_1
.L1:
    lda.b display_scratch_1
    lsr a
    lsr a
    sec
    sbc.b display_scratch_2
    bpl .L2
    tdc
.L2:
    ora.b #$80
    sta.w fixed_colour_lines,y
    sta.w fixed_colour_lines,x
    dex
    dex
    dex
    dex
    iny
    iny
    iny
    iny
    inc.b display_scratch_1
    lda.b display_scratch_1
    cmp.b #$4C
    bne .L1
    ldy.b anim_script_at
    iny
    sty.b anim_script_at
    inc.w colour_wave_at
    ldx.w animation_slot
    rtl

; @routine C2:BC81 BattleGfxFallClear
; WHAT IT DOES: Puts the lines that can fall at rest.
; HOW: Zeroes their delays at $44F5, speeds at $4475 and shifts at $63B0.
; WAITS: no.
; Entry: nothing. Exit: 0.
    %at($C2BC81, $C2BC23)
BattleGfxFallClear:
    rep #$20
    tdc
    tax
.L1:
    sta.w line_effect_table,x
    sta.w fall_speeds,x
    sta.w layer1_line_shifts,x
    inx
    inx
    cpx.w #$0080
    bne .L1
    tdc
    sep #$20
    rtl

; @routine C2:BC99 BattleGfxFallDelays
; WHAT IT DOES: Gives each line its own delay before it falls.
; HOW: The low five bits of the random table's bytes, 0 to 31 frames; the same ones every
; time, as it starts at the head of the table. The speeds are zeroed.
; WAITS: no.
; Entry: nothing. Exit: the last delay.
    %at($C2BC99, $C2BC3B)
BattleGfxFallDelays:
    tdc
    tax
.L1:
    lda.l random_table,x
    and.b #$1F
    sta.w line_effect_table,x
    stz.w line_effect_table+1,x
    stz.w fall_speeds,x
    stz.w fall_speeds+1,x
    inx
    inx
    inx
    inx
    cpx.w #$0080
    bne .L1
    rtl

; @routine C2:BCB7 BattleGfxFallStep
; WHAT IT DOES: One frame of the falling lines.
; HOW: A line whose delay is not over counts it down. For any other the speed goes down by
; 8 and is added to the shift, so the scroll runs backwards faster and faster.
; WAITS: no.
; Entry: nothing. Exit: 0.
    %at($C2BCB7, $C2BC59)
BattleGfxFallStep:
    rep #$20
    tdc
    tax
.L1:
    lda.w line_effect_table,x
    beq .L2
    dec.w line_effect_table,x
    bra .L3
.L2:
    lda.w fall_speeds,x
    sec
    sbc.w #$0008
    sta.w fall_speeds,x
    clc
    adc.w layer1_line_shifts,x
    sta.w layer1_line_shifts,x
.L3:
    inx
    inx
    inx
    inx
    cpx.w #$0080
    bne .L1
    tdc
    sep #$20
    rtl

; @routine C2:BCE3 BattleGfxShutter
; WHAT IT DOES: Leaves a band of the picture open and shuts the lines above and below it.
; HOW: The parameter is how many lines are shut at the top and as many at the bottom. The
; second window's edges in the clean table are $08 and $F7 for an open line, $FF and 0 for
; a shut one. With 0 all but the last line are set open. Else the table is written from both
; ends towards the middle. $6197 asks for it to be taken over. A parameter above 76 would
; write on over the rest of the bank.
; WAITS: no.
; Entry: the high byte of A, always 0. Exit: 0.
    %at($C2BCE3, $C2BC85)
BattleGfxShutter:
    ldy.w #$0001
    lda.b [anim_script_at],y
    bne .L2
    tdc
    tax
    rep #$20
    lda.w #$F708
.L1:
    sta.w effect_window_lines,x
    inx
    inx
    inx
    inx
    cpx.w #$025C
    bne .L1
    bra .L5
.L2:
    rep #$20
    asl a
    asl a
    sta.b display_scratch_1
    tdc
    tax
    ldy.w #$025C
    lda.w #$00FF
.L3:
    sta.w effect_window_lines,x
    sta.w effect_window_lines,y
    inx
    inx
    inx
    inx
    dey
    dey
    dey
    dey
    cpx.b display_scratch_1
    bne .L3
    cpx.w #$0130
    beq .L5
    lda.w #$F708
.L4:
    sta.w effect_window_lines,x
    sta.w effect_window_lines,y
    inx
    inx
    inx
    inx
    dey
    dey
    dey
    dey
    cpx.w #$0130
    bne .L4
.L5:
    inc.b anim_script_at
    tdc
    sep #$20
    inc.w window_restore_asked
    rtl
