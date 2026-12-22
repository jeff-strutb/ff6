; The party window's share of each vertical blank: one gauge, and one line of hit points if
; it has changed. The window stands at three places of the third layer's map, $100 words
; apart, so everything goes out three times.

; @routine C2:AB8A BattleGfxSendPartyWindow
; WHAT IT DOES: Sends the lines of tiles that may have changed: two short ones at $5D15 and
; $5D23, the SwdTech bar if it was drawn, and one member's gauge with his hit points.
; HOW: The bar is two rows of eight tiles, sent word by word when $7B81 asks. The gauge is
; the one drawn last, $7B9A less 1; after a stop of the slow transfers ($629B) the
; frame count picks it instead. A table of routines sends it.
; WAITS: no.
; Entry: nothing. Exit: the last value.
    %at($C2AB8A, $C2AB8A)
BattleGfxSendPartyWindow:
    phb
    tdc
    pha
    plb
    lda.b #$7E
    sta.w A1B7
    ldx.w #$6AB7
    stx.w VMADDL
    ldy.w #$000E
    sty.w DAS7L
    ldx.w #$5D15
    stx.w A1T7L
    lda.b #$80
    sta.w MDMAEN
    ldx.w #ver($6AF7,$6B37)
    stx.w VMADDL
    sty.w DAS7L
    ldx.w #$5D23
    stx.w A1T7L
    sta.w MDMAEN
    lda.l swordtech_bar_send
    bne .L1
    jmp.w .L2
.L1:
    rep #$20
    lda.w #$7A24
    sta.w VMADDL
    lda.l swordtech_bar_upper
    sta.w VMDATAL
    lda.l swordtech_bar_upper+2
    sta.w VMDATAL
    lda.l swordtech_bar_upper+4
    sta.w VMDATAL
    lda.l swordtech_bar_upper+6
    sta.w VMDATAL
    lda.l swordtech_bar_upper+8
    sta.w VMDATAL
    lda.l swordtech_bar_upper+10
    sta.w VMDATAL
    lda.l swordtech_bar_upper+12
    sta.w VMDATAL
    lda.l swordtech_bar_upper+14
    sta.w VMDATAL
    lda.w #$7A64
    sta.w VMADDL
    lda.l swordtech_bar_lower
    sta.w VMDATAL
    lda.l swordtech_bar_lower+2
    sta.w VMDATAL
    lda.l swordtech_bar_lower+4
    sta.w VMDATAL
    lda.l swordtech_bar_lower+6
    sta.w VMDATAL
    lda.l swordtech_bar_lower+8
    sta.w VMDATAL
    lda.l swordtech_bar_lower+10
    sta.w VMDATAL
    lda.l swordtech_bar_lower+12
    sta.w VMDATAL
    lda.l swordtech_bar_lower+14
    sta.w VMDATAL
    tdc
    sep #$20
    sta.l swordtech_bar_send
.L2:
    lda.b #$01
    sta.w DMAP7
    lda.b #$18
    sta.w BBAD7
    lda.b #$7E
    sta.w A1B7
    ldy.w #$000C
    lda.l window_row_sent
    beq .L3
    tdc
    sta.l window_row_sent
    lda.b battle_frame_count
    lsr a
    and.b #$03
    bra .L4
.L3:
    lda.l party_gauge_step
    dec a
    and.b #$03
.L4:
    asl a
    tax
    lda.b #$80
    jmp.w (BattleGfxSendGaugeTable,x)

; @routine C2:AC84 BattleGfxSendGauge1
; WHAT IT DOES: Sends the first member's gauge, then a line of hit points if one waits.
; HOW: Six tiles from $5C51, to all three places of the window.
; WAITS: no.
; Entry: a the DMA channel's bit, y the number of bytes. Exit: as C2:AD65.
    %at($C2AC84, $C2AC84)
BattleGfxSendGauge1:
    ldx.w #$7839
    stx.w VMADDL
    ldx.w #$5C51
    stx.w A1T7L
    sty.w DAS7L
    sta.w MDMAEN
    ldx.w #$7939
    stx.w VMADDL
    ldx.w #$5C51
    stx.w A1T7L
    sty.w DAS7L
    sta.w MDMAEN
    ldx.w #$7A39
    stx.w VMADDL
    ldx.w #$5C51
    stx.w A1T7L
    sty.w DAS7L
    sta.w MDMAEN
    jmp.w BattleGfxSendHitPoints

; @routine C2:ACBD BattleGfxSendGauge2
; WHAT IT DOES: Sends the second member's gauge, then a line of hit points if one waits.
; HOW: Six tiles from $5C69, to all three places of the window.
; WAITS: no.
; Entry: a the DMA channel's bit, y the number of bytes. Exit: as C2:AD65.
    %at($C2ACBD, $C2ACBD)
BattleGfxSendGauge2:
    ldx.w #$7879
    stx.w VMADDL
    ldx.w #$5C69
    stx.w A1T7L
    sty.w DAS7L
    sta.w MDMAEN
    ldx.w #$7979
    stx.w VMADDL
    ldx.w #$5C69
    stx.w A1T7L
    sty.w DAS7L
    sta.w MDMAEN
    ldx.w #$7A79
    stx.w VMADDL
    ldx.w #$5C69
    stx.w A1T7L
    sty.w DAS7L
    sta.w MDMAEN
    jmp.w BattleGfxSendHitPoints

; @routine C2:ACF6 BattleGfxSendGauge3
; WHAT IT DOES: Sends the third member's gauge, then a line of hit points if one waits.
; HOW: Six tiles from $5C81, to all three places of the window.
; WAITS: no.
; Entry: a the DMA channel's bit, y the number of bytes. Exit: as C2:AD65.
    %at($C2ACF6, $C2ACF6)
BattleGfxSendGauge3:
    ldx.w #$78B9
    stx.w VMADDL
    ldx.w #$5C81
    stx.w A1T7L
    sty.w DAS7L
    sta.w MDMAEN
    ldx.w #$79B9
    stx.w VMADDL
    ldx.w #$5C81
    stx.w A1T7L
    sty.w DAS7L
    sta.w MDMAEN
    ldx.w #$7AB9
    stx.w VMADDL
    ldx.w #$5C81
    stx.w A1T7L
    sty.w DAS7L
    sta.w MDMAEN
    jmp.w BattleGfxSendHitPoints

; @routine C2:AD2F BattleGfxSendGauge4
; WHAT IT DOES: Sends the fourth member's gauge, then a line of hit points if one waits.
; HOW: Six tiles from $5C99, to all three places of the window.
; WAITS: no.
; Entry: a the DMA channel's bit, y the number of bytes. Exit: as C2:AD65.
    %at($C2AD2F, $C2AD2F)
BattleGfxSendGauge4:
    ldx.w #$78F9
    stx.w VMADDL
    ldx.w #$5C99
    stx.w A1T7L
    sty.w DAS7L
    sta.w MDMAEN
    ldx.w #$79F9
    stx.w VMADDL
    ldx.w #$5C99
    stx.w A1T7L
    sty.w DAS7L
    sta.w MDMAEN
    ldx.w #$7AF9
    stx.w VMADDL
    ldx.w #$5C99
    stx.w A1T7L
    sty.w DAS7L
    sta.w MDMAEN

; @routine C2:AD65 BattleGfxSendHitPoints
; WHAT IT DOES: Sends the line of hit points that was drawn last, if it waits to be sent.
; HOW: $7B9C asks and is cleared; $7B9D has the line, $FF for none. Four tiles from $5C0D
; plus 16 for each line go to the three places C2:ADB9 has for it.
; WAITS: no.
; Entry: the high byte of A goes back when nothing is sent.
; Exit: 0 in the low byte if nothing was asked for, $FF if there was no line, 0 when sent.
    %at($C2AD65, $C2AD65)
BattleGfxSendHitPoints:
    plb
    sep #$10
if !JP == 0
    lda.w party_hp_send_asked
else
    lda.w jp_party_hp_send_asked
endif
    beq .L2
if !JP == 0
    stz.w party_hp_send_asked
else
    stz.w jp_party_hp_send_asked
endif
    lda.w party_hp_line
    cmp.b #$FF
    beq .L2
    asl a
    tax
    rep #$20
    lda.l hp_line_offset,x
    tay
    txa
    asl a
    asl a
    tax
    lda.w #$0003
    sta.b battle_nmi_scratch_6
.L1:
    lda.l hp_line_vram,x
    sta.l VMADDL
    lda.w party_hp_tiles,y
    sta.l VMDATAL
    lda.w party_hp_tiles+2,y
    sta.l VMDATAL
    lda.w party_hp_tiles+4,y
    sta.l VMDATAL
    lda.w party_hp_tiles+6,y
    sta.l VMDATAL
    inx
    inx
    dec.b battle_nmi_scratch_6
    bne .L1
    tdc
    sep #$20
.L2:
    rep #$10
    rtl

; The jump table of BattleGfxSendPartyWindow.
    %at($C2AC7C, $C2AC7C)
BattleGfxSendGaugeTable:
    dw lo16(BattleGfxSendGauge1)
    dw lo16(BattleGfxSendGauge2)
    dw lo16(BattleGfxSendGauge3)
    dw lo16(BattleGfxSendGauge4)
