; The graphics of the text window's frame and background on the map.

; @routine C0:2DE6 FieldLoadWindowGraphics
; WHAT IT DOES: Loads the graphics of the window style the player has chosen to $2E00 of video memory.
; HOW: 28 characters of 32 bytes, word by word. The top bit plane of each is
; filled with ones, so that the window uses only the upper eight colours of
; its palette. The original writes the 16 words of a character out one by one.
; WAITS: no; the screen is off while a map is loaded.
; Entry: a's high byte, 0 from the caller, would be added to the style's table offset. Exit: 0.
    %at($C02DE6, $C02DE6)
FieldLoadWindowGraphics:
    lda.b #$80
    sta.w VMAIN
    ldx.w #$2E00
    stx.w VMADDL
    ldy.w #$001C
    lda.w window_design
    asl a
    tax
    rep #$20
    lda.l window_graphics_offsets,x
    tax
.L1:
    lda.l window_graphics,x
    sta.w VMDATAL
    lda.l window_graphics+2,x
    sta.w VMDATAL
    lda.l window_graphics+4,x
    sta.w VMDATAL
    lda.l window_graphics+6,x
    sta.w VMDATAL
    lda.l window_graphics+8,x
    sta.w VMDATAL
    lda.l window_graphics+10,x
    sta.w VMDATAL
    lda.l window_graphics+12,x
    sta.w VMDATAL
    lda.l window_graphics+14,x
    sta.w VMDATAL
    lda.l window_graphics+16,x
    ora.w #$FF00
    sta.w VMDATAL
    lda.l window_graphics+18,x
    ora.w #$FF00
    sta.w VMDATAL
    lda.l window_graphics+20,x
    ora.w #$FF00
    sta.w VMDATAL
    lda.l window_graphics+22,x
    ora.w #$FF00
    sta.w VMDATAL
    lda.l window_graphics+24,x
    ora.w #$FF00
    sta.w VMDATAL
    lda.l window_graphics+26,x
    ora.w #$FF00
    sta.w VMDATAL
    lda.l window_graphics+28,x
    ora.w #$FF00
    sta.w VMDATAL
    lda.l window_graphics+30,x
    ora.w #$FF00
    sta.w VMDATAL
    txa
    clc
    adc.w #$0020
    tax
    dey
    beq .L2
    jmp.w .L1
.L2:
    tdc
    sep #$20
    rts
