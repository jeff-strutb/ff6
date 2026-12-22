; The battle's SwdTech bar: numbers that light up one after the other while it fills.

; @routine C1:7D22 BattleGfxSwordTechBar
; WHAT IT DOES: One frame of the SwdTech bar: fills it, lights the numbers it has reached,
; draws it, and takes the technique when A is pressed.
; HOW: The bar ($7B82) grows by one every fourth frame; 32 steps are one technique. Past the last
; one the member knows ($2020 is how many beyond the first) it starts again from nothing. The
; bar is eight pieces: the first four are the first half of the bar, the others the second.
; When the menu is asked to close the state is set, but the frame is still worked through.
; WAITS: no.
; Entry: the high byte of A goes into an index. Exit: A the last value stored.
    %at($C17D22, $C17CBE)
BattleGfxSwordTechBar:
    stz.w battle_menu_open
    stz.w hand_cursors
    lda.w menu_close_asked
    beq .L1
    lda.b #$36
    sta.w menu_steps
.L1:
    lda.b battle_pad_repeating
    bpl .L2
    inc.b sound_chosen_asked
    jsr.w BattleGfxCommandRecord
    lda.w swordtech_bar
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    sta.w command_records+2,y
    lda.w menu_member
    sta.w command_records,y
    inc.w command_records_filled
    inc.w menu_close_asked
    rts
.L2:
    lda.b battle_pad_new+1
    bpl .L3
    inc.b sound_chosen_asked
    jmp.w BattleGfxStepCloseSwdTech
.L3:
    ldx.w menu_member
    phx
    lda.b #$07
    sec
    sbc.w swordtechs_beyond_first
    tax
    tdc
    tay
.L4:
    lda.l tech_figure_colors,x
    sta.w swordtech_bar_upper+1,y
    inx
    iny
    iny
    cpy.w #$0010
    bne .L4
    plx
    tdc
    tay
    lda.w swordtechs_beyond_first
    inc a
    sta.b battle_nmi_scratch_6
    lda.b battle_clock
    and.b #$03
    bne .L5
    inc.w swordtech_bar
.L5:
    lda.w swordtech_bar
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    cmp.b battle_nmi_scratch_6
    bne .L6
    tdc
    sta.w swordtech_bar
.L6:
    inc a
    sta.b battle_nmi_scratch_6
    tdc
    tax
    lda.b #$29
.L7:
    sta.w swordtech_bar_upper+1,x
    inx
    inx
    dec.b battle_nmi_scratch_6
    bne .L7
    lda.w swordtech_bar
    bpl .L8
if !JP == 0
    lda.b #$F8
else
    lda.b #$18
endif
    jsr.w BattleGfxDrawSwordTechPlain
    lda.w swordtech_bar
    jsr.w BattleGfxDrawSwordTechPart
    bra .L9
.L8:
    lda.w swordtech_bar
    jsr.w BattleGfxDrawSwordTechPart
if !JP == 0
    lda.b #$F0
else
    lda.b #$10
endif
    jsr.w BattleGfxDrawSwordTechPlain
.L9:
    inc.w swordtech_bar_send
    rts

; @routine C1:7DCB BattleGfxDrawSwordTechPart
; WHAT IT DOES: Draws the half of the SwdTech bar that is being filled.
; HOW: Four tiles by the filling, in steps of four, from the table of bars in the ROM.
; WAITS: no.
; Entry: A the filling, bit 7 without effect; the high byte goes into the index. Y the place in
; the tiles at $7A73. Exit: X the place in the table, Y the place behind the tiles, carry clear.
    %at($C17DCB, $C17D67)
BattleGfxDrawSwordTechPart:
    and.b #$7F
    lsr a
    lsr a
    asl a
    asl a
    tax
    lda.b #$04
    sta.b battle_nmi_scratch_6
.L1:
    lda.l gauge_tiles,x
    sta.w swordtech_bar_lower,y
    lda.b #$35
    sta.w swordtech_bar_lower+1,y
    inx
    iny
    iny
    dec.b battle_nmi_scratch_6
    bne .L1
    rts

; @routine C1:7DEA BattleGfxDrawSwordTechPlain
; WHAT IT DOES: Draws the half of the SwdTech bar that is all full or all empty.
; HOW: The same tile four times. X is counted along for nothing.
; WAITS: no.
; Entry: A the tile, Y the place in the tiles at $7A73. Exit: Y the place behind them.
    %at($C17DEA, $C17D86)
BattleGfxDrawSwordTechPlain:
    sta.b battle_nmi_scratch_6
    lda.b #$04
    sta.b battle_nmi_scratch_7
.L1:
    lda.b battle_nmi_scratch_6
    sta.w swordtech_bar_lower,y
    lda.b #$35
    sta.w swordtech_bar_lower+1,y
    inx
    iny
    iny
    dec.b battle_nmi_scratch_7
    bne .L1
    rts
