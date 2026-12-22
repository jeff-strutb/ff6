; The round window with edges that run in waves.

; @routine C2:D80C BattleGfxRoundWavesMiddling
; WHAT IT DOES: The round window with waves of a middling size.
; HOW: The circle around 0, then the waves of C2:D9DE.
; WAITS: no.
; Entry: y, the first half width. Exit: A as that routine leaves it.
    %at($C2D80C, $C2D7AE)
BattleGfxRoundWavesMiddling:
    jsr.w BattleGfxRoundAroundZero
    jmp.w BattleGfxWavesMiddling

; @routine C2:D812 BattleGfxRoundWavesLarge
; WHAT IT DOES: The round window with large waves.
; HOW: The circle around 0, then the waves of C2:DA04.
; WAITS: no.
; Entry: y, the first half width. Exit: A as that routine leaves it.
    %at($C2D812, $C2D7B4)
BattleGfxRoundWavesLarge:
    jsr.w BattleGfxRoundAroundZero
    jmp.w BattleGfxWavesLarge

; @routine C2:D818 BattleGfxRoundWavesSmall
; WHAT IT DOES: The round window with small waves, close together.
; HOW: The circle around 0, then the waves of C2:D9F1.
; WAITS: no.
; Entry: y, the first half width. Exit: A as that routine leaves it.
    %at($C2D818, $C2D7BA)
BattleGfxRoundWavesSmall:
    jsr.w BattleGfxRoundAroundZero
    jmp.w BattleGfxWavesSmall

; @routine C2:D81E BattleGfxRoundAroundZero
; WHAT IT DOES: Writes a plain circle whose middle is column 0, for the waves to move.
; HOW: As the plain round window, by two eighths and with the lower half through the work
; RAM port, but the edges are the half width and its opposite and are not kept on the
; screen.
; WAITS: no.
; Entry: y, the first half width. Exit: nothing.
    %at($C2D81E, $C2D7C0)
BattleGfxRoundAroundZero:
    ldx.b #$FE
.L1:
    lda.b #$00
    sec
    sbc.w circle_half_widths,y
    sta.l WMDATA
    sta.w window_shape_edges,x
    lda.w circle_half_widths,y
    sta.l WMDATA
    sta.w window_shape_edges+1,x
    dex
    dex
    iny
    cpy.b display_scratch_2
    bne .L1
    tdc
    sta.w circle_half_widths,y
    dey
    lda.w circle_half_widths,y
    dec a
    sta.b display_scratch_2
.L2:
    lda.w circle_half_widths,y
    cmp.w window_table_clean+1023,y
    beq .L3
    lda.b #$00
    sec
    sbc.b display_scratch_2
    sta.l WMDATA
    sta.w window_shape_edges,x
    lda.b display_scratch_2
    sta.l WMDATA
    sta.w window_shape_edges+1,x
    dex
    dex
.L3:
    dec.b display_scratch_2
    dey
    bne .L2
    rts

; @routine C2:D9DE BattleGfxWavesMiddling
; WHAT IT DOES: Bends the lines of the round window in waves of a middling size.
; HOW: 8 steps of angle a frame, size $10, 4 steps a line.
; WAITS: no.
; Entry: nothing. Exit: A as C2:DA15 leaves it.
    %at($C2D9DE, $C2D980)
BattleGfxWavesMiddling:
    rep #$10
    lda.b #$08
    sta.w window_wave_frame_turn
    lda.b #$10
    sta.w window_wave_size
    lda.b #$04
    sta.w window_wave_line_turn
    bra BattleGfxBendWindowLines

; @routine C2:D9F1 BattleGfxWavesSmall
; WHAT IT DOES: Bends the lines of the round window in small waves, close together.
; HOW: 4 steps of angle a frame, size $0A, 8 steps a line.
; WAITS: no.
; Entry: nothing. Exit: A as C2:DA15 leaves it.
    %at($C2D9F1, $C2D993)
BattleGfxWavesSmall:
    rep #$10
    lda.b #$04
    sta.w window_wave_frame_turn
    lda.b #$0A
    sta.w window_wave_size
    lda.b #$08
    sta.w window_wave_line_turn
    bra BattleGfxBendWindowLines

; @routine C2:DA04 BattleGfxWavesLarge
; WHAT IT DOES: Bends the lines of the round window in large waves.
; HOW: 8 steps of angle a frame, size $20, 4 steps a line.
; WAITS: no.
; Entry: nothing. Exit: A as C2:DA15 leaves it.
    %at($C2DA04, $C2D9A6)
BattleGfxWavesLarge:
    rep #$10
    lda.b #$08
    sta.w window_wave_frame_turn
    lda.b #$20
    sta.w window_wave_size
    lda.b #$04
    sta.w window_wave_line_turn

; @routine C2:DA15 BattleGfxBendWindowLines
; WHAT IT DOES: Moves the window's lines to the middle of the shape and sideways in waves.
; HOW: The angle at $961A goes on by $961C a frame and by $961D for each of 256 lines; its
; sine times $961E and the middle at $16 are added to both edges, which are kept between
; $08 and $F7. The left edge is below 0, so a sum without carry is off the screen's left
; side. Lines whose right edge is 0 are shut and are passed over.
; WAITS: no.
; Entry: nothing. Exit: the last line's right edge.
    %at($C2DA15, $C2D9B7)
BattleGfxBendWindowLines:
    lda.w round_window_angle
    clc
    adc.w window_wave_frame_turn
    sta.w round_window_angle
    sta.b display_scratch_12
    lda.w window_wave_size
    sta.b display_scratch_11
    lda.w window_wave_line_turn
    sta.b display_scratch_13
    tdc
    tay
.L1:
    lda.b display_scratch_12
    clc
    adc.b display_scratch_13
    sta.b display_scratch_12
    lda.w window_shape_edges+1,y
    beq .L6
    lda.b display_scratch_12
    jsr.w BattleGfxScaledSine
    clc
    adc.b display_scratch_4
    sta.b display_scratch_10
    lda.w window_shape_edges,y
    clc
    adc.b display_scratch_10
    bcc .L2
    cmp.b #$08
    bcs .L3
.L2:
    lda.b #$08
.L3:
    sta.w window_shape_edges,y
    lda.w window_shape_edges+1,y
    clc
    adc.b display_scratch_10
    bcs .L4
    cmp.b #$F7
    bcc .L5
.L4:
    lda.b #$F7
.L5:
    sta.w window_shape_edges+1,y
.L6:
    iny
    iny
    cpy.w #$0200
    bne .L1
    rts
