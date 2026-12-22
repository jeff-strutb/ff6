; The window with the map's name, shown on entering a map.

; @routine C0:7FE5 MapShowTitle
; WHAT IT DOES: On entering a map, draws its name in the middle of a window that stays 100 frames.
; HOW: Nothing if bit 6 of $1EB9 forbids it or no name is wanted ($0745). The map's title
; number at $0520 picks an offset from E6:8400, and the text place goes to $C9. The space
; left beside the text, halved, is where it starts ($BF); the number of whole letter
; cells in that, times $20, is its place in video memory ($C1). Then the text routine is
; run letter after letter, each sent to video memory at once, until it reports the end
; in the top bit of $0568.
; The US version adds up each letter's width; the Japanese one counts letters of 12 dots.
; WAITS: no.
; Entry: A, whose high byte is part of the title table's index (0 in the game). Exit: A.
    %at($C07FE5, $C07FE5)
MapShowTitle:
    stz.w map_name_clock
    lda.w event_flags+57
    and.b #$40
    bne .L1
    lda.w map_name_wanted
    bne .L2
.L1:
    stz.w map_name_wanted
    rts
.L2:
    lda.b #$64
    sta.w map_name_clock
if !JP == 0
    lda.b #$CE
else
    lda.b #$E6
endif
    sta.b dialog_script+2
    lda.w map_properties
    asl a
    tax
    rep #$21
    lda.l object_colour_sets+1024,x
    adc.w #ver($F100,$84C0)
    sta.b dialog_script
    tdc
    sep #$20
if !JP == 0
    stz.b dialog_word_width
endif
    ldy.b zero_word
if !JP
    tyx
endif
.L3:
    lda.b [dialog_script],y
if !JP == 0
    beq .L4
else
    beq .J2
endif
if !JP == 0
    tax
    lda.l letter_widths,x
    clc
    adc.b dialog_word_width
    sta.b dialog_word_width
else
    cmp.b #$20
    bcs .J1
    iny
.J1:
    inx
endif
    iny
    bra .L3
if !JP
.J2:
    txa
    sta.w WRMPYA
    lda.b #$0C
    sta.w WRMPYB
endif
.L4:
    lda.b #$E0
    sec
if !JP == 0
    sbc.b dialog_word_width
else
    sbc.w RDMPYL
endif
    lsr a
    sta.b dialog_pen
    tay
    sty.w WRDIVL
    lda.b #$10
    sta.w WRDIVB
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    lda.w RDDIVL
    sta.w WRMPYA
    lda.b #$20
    sta.w WRMPYB
    nop
    nop
    nop
    ldy.w RDMPYL
    sty.b dialog_cell
if !JP == 0
.L5:
    jsr.w FieldDialogWrapAndStep
else
.L5:
    jsr.w FieldDialogStep
endif
    jsr.w FieldDialogSendLetter
    lda.w dialog_state
    bpl .L5
    stz.b dialog_key_wait
    stz.b dialog_clear_step
    jsr.w MapNameOpenWindow
    rts
