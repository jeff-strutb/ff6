; The field screen's rows of scroll: the layers' places, waves on them, and the dialogue window's.

; @routine C0:4032 FieldScrollTablesInit
; WHAT IT DOES: Points the rows of the three scroll tables at the layers'
; lines, and builds the scroll the dialogue window's frame and text need.
; HOW: Layers 1 and 2 have 16 lines each that repeat down the screen, two sets
; that take turns; layer 3 has 8. That is 26 rows; row 0 is left alone. The
; window's lines come next: $8313 no scroll, then 128 lines that squeeze the
; frame while it opens, 56 for 7 rows, 40 for 5, 24 for 3 and 8 for 1; $8533
; and $8553 two even sets; $8573 32 lines and $85F3 72 lines that space out the
; lines of text; $8713 and $8733 even sets that bring the text elsewhere on the
; screen. The ROM tables' high bytes are not used: only the low 8 bits
; matter, as the maps are 256 lines high there.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C04032, $C04032)
FieldScrollTablesInit:
    lda.b #$7E
    pha
    plb
    rep #$20
    ldx.b zero_word
.L1:
    lda.w #$8273
    sta.w layer1_scroll_table+4,x
    lda.w #$8293
    sta.w layer1_scroll_table+7,x
    lda.w #$82B3
    sta.w layer2_scroll_table+4,x
    lda.w #$82D3
    sta.w layer2_scroll_table+7,x
    lda.w #$82F3
    sta.w layer3_scroll_table+4,x
    sta.w layer3_scroll_table+7,x
    inx
    inx
    inx
    inx
    inx
    inx
    cpx.w #$004E
    bne .L1
    ldx.b zero_word
    tdc
.L2:
    sta.w frame_scroll_open,x
    inx
    inx
    cpx.w #$0220
    bne .L2
    ldx.b zero_word
    txy
.L3:
    lda.l window_squeeze_scroll,x
    and.w #$00FF
    sta.w frame_scroll_squeezed+2,y
    iny
    iny
    iny
    iny
    inx
    cpx.w #$0080
    bne .L3
    ldx.b zero_word
    txy
.L4:
    tdc
    sta.w dialog_text_scroll,y
    lda.l window_text_line_scroll,x
    and.w #$00FF
    sta.w dialog_text_scroll+2,y
    inx
    inx
    iny
    iny
    iny
    iny
    cpy.w #$0120
    bne .L4
    ldx.b zero_word
    txy
.L5:
    tdc
    sta.w title_text_scroll,y
    lda.l window_text_line_scroll_b,x
    and.w #$00FF
    sta.w title_text_scroll+2,y
    inx
    inx
    iny
    iny
    iny
    iny
    cpy.w #$0080
    bne .L5
    ldx.b zero_word
    tdc
.L6:
    sta.w title_frame_scroll,x
    inx
    inx
    cpx.w #$0020
    bne .L6
    ldx.b zero_word
    tdc
.L7:
    tdc
    sta.w title_frame_scroll+32,x
    lda.w #$0028
    sta.w title_frame_scroll+34,x
    inx
    inx
    inx
    inx
    cpx.w #$0020
    bne .L7
    ldx.b zero_word
.L8:
    lda.w #$00B0
    sta.w spare_text_scroll+2,x
    tdc
    sta.w spare_text_scroll,x
    inx
    inx
    inx
    inx
    cpx.w #$0020
    bne .L8
    ldx.b zero_word
.L9:
    lda.w #$00B8
    sta.w low_text_scroll+2,x
    tdc
    sta.w low_text_scroll,x
    inx
    inx
    inx
    inx
    cpx.w #$0020
    bne .L9
    tdc
    sep #$20
    tdc
    pha
    plb
    rts

; @routine C0:42B6 FieldScrollUpdate
; WHAT IT DOES: Brings the three layers' scroll to the screen. It runs every
; vertical blank.
; HOW: Layer 2 goes straight to its registers, down with its shake offset.
; Then the 16 lines of layers 1 and 2 and the 8 of layer 3 are written with
; the scroll across less 8, as the screen starts 8 dots into the map. The
; scroll down has the shake offset too, and for a layer whose bit in $0521 is
; set the lines sway by a wave table: bit 4 layer 1, bit 3 layer 2 (its lines
; down are only written then, as its HDMA is off otherwise), bit 2 layer 3.
; The wave moves on with the frame counter, every 2 frames, or 8 for layer 3,
; and with the scroll, so that it stays with the map. Layer 3 without a wave
; uses the zeros after its table. A waving layer 1 or 2 loses its shake.
; WAITS: no.
; Entry: nothing. Exit: 0.
    %at($C042B6, $C042B6)
FieldScrollUpdate:
    rep #$20
    lda.b layer2_scroll_x
    sec
    sbc.w #$0008
    sep #$20
    sta.w BG2HOFS
    xba
    sta.w BG2HOFS
    rep #$20
    lda.b layer2_scroll_y
    clc
    adc.w shake_layer_2
    sep #$20
    sta.w BG2VOFS
    xba
    sta.w BG2VOFS
    tdc
    lda.b #$7E
    pha
    plb
    rep #$20
    lda.b layer1_scroll_x
    sec
    sbc.w #$0008
    sta.w layer1_scroll_lines
    sta.w layer1_scroll_lines+4
    sta.w layer1_scroll_lines+8
    sta.w layer1_scroll_lines+12
    sta.w layer1_scroll_lines+16
    sta.w layer1_scroll_lines+20
    sta.w layer1_scroll_lines+24
    sta.w layer1_scroll_lines+28
    sta.w layer1_scroll_lines+32
    sta.w layer1_scroll_lines+36
    sta.w layer1_scroll_lines+40
    sta.w layer1_scroll_lines+44
    sta.w layer1_scroll_lines+48
    sta.w layer1_scroll_lines+52
    sta.w layer1_scroll_lines+56
    sta.w layer1_scroll_lines+60
    lda.b layer2_scroll_x
    sec
    sbc.w #$0008
    sta.w layer2_scroll_lines
    sta.w layer2_scroll_lines+4
    sta.w layer2_scroll_lines+8
    sta.w layer2_scroll_lines+12
    sta.w layer2_scroll_lines+16
    sta.w layer2_scroll_lines+20
    sta.w layer2_scroll_lines+24
    sta.w layer2_scroll_lines+28
    sta.w layer2_scroll_lines+32
    sta.w layer2_scroll_lines+36
    sta.w layer2_scroll_lines+40
    sta.w layer2_scroll_lines+44
    sta.w layer2_scroll_lines+48
    sta.w layer2_scroll_lines+52
    sta.w layer2_scroll_lines+56
    sta.w layer2_scroll_lines+60
    lda.b layer3_scroll_x
    sec
    sbc.w #$0008
    sta.w layer3_scroll_lines
    sta.w layer3_scroll_lines+4
    sta.w layer3_scroll_lines+8
    sta.w layer3_scroll_lines+12
    sta.w layer3_scroll_lines+16
    sta.w layer3_scroll_lines+20
    sta.w layer3_scroll_lines+24
    sta.w layer3_scroll_lines+28
    lda.b layer1_scroll_y
    clc
    adc.w shake_layer_1
    sta.w layer1_scroll_lines+2
    sta.w layer1_scroll_lines+6
    sta.w layer1_scroll_lines+10
    sta.w layer1_scroll_lines+14
    sta.w layer1_scroll_lines+18
    sta.w layer1_scroll_lines+22
    sta.w layer1_scroll_lines+26
    sta.w layer1_scroll_lines+30
    sta.w layer1_scroll_lines+34
    sta.w layer1_scroll_lines+38
    sta.w layer1_scroll_lines+42
    sta.w layer1_scroll_lines+46
    sta.w layer1_scroll_lines+50
    sta.w layer1_scroll_lines+54
    sta.w layer1_scroll_lines+58
    sta.w layer1_scroll_lines+62
    tdc
    sep #$20
    lda.w map_flags
    and.b #$10
    bne .L1
    jmp.w .L2
.L1:
    lda.b field_frame_count_2
    lsr a
    clc
    adc.b layer1_scroll_y
    and.b #$0F
    asl a
    tax
    rep #$20
    ldy.b layer1_scroll_y
    tya
    clc
    adc.l wave_table,x
    sta.w layer1_scroll_lines+2
    tya
    clc
    adc.l wave_table+2,x
    sta.w layer1_scroll_lines+6
    tya
    clc
    adc.l wave_table+4,x
    sta.w layer1_scroll_lines+10
    tya
    clc
    adc.l wave_table+6,x
    sta.w layer1_scroll_lines+14
    tya
    clc
    adc.l wave_table+8,x
    sta.w layer1_scroll_lines+18
    tya
    clc
    adc.l wave_table+10,x
    sta.w layer1_scroll_lines+22
    tya
    clc
    adc.l wave_table+12,x
    sta.w layer1_scroll_lines+26
    tya
    clc
    adc.l wave_table+14,x
    sta.w layer1_scroll_lines+30
    tya
    clc
    adc.l wave_table+16,x
    sta.w layer1_scroll_lines+34
    tya
    clc
    adc.l wave_table+18,x
    sta.w layer1_scroll_lines+38
    tya
    clc
    adc.l wave_table+20,x
    sta.w layer1_scroll_lines+42
    tya
    clc
    adc.l wave_table+22,x
    sta.w layer1_scroll_lines+46
    tya
    clc
    adc.l wave_table+24,x
    sta.w layer1_scroll_lines+50
    tya
    clc
    adc.l wave_table+26,x
    sta.w layer1_scroll_lines+54
    tya
    clc
    adc.l wave_table+28,x
    sta.w layer1_scroll_lines+58
    tya
    clc
    adc.l wave_table+30,x
    sta.w layer1_scroll_lines+62
.L2:
    tdc
    sep #$20
    lda.w map_flags
    and.b #$08
    bne .L3
    jmp.w .L4
.L3:
    lda.b field_frame_count_2
    lsr a
    clc
    adc.b layer2_scroll_y
    clc
    adc.b #$08
    and.b #$0F
    asl a
    tax
    rep #$20
    ldy.b layer2_scroll_y
    tya
    clc
    adc.l wave_table,x
    sta.w layer2_scroll_lines+2
    tya
    clc
    adc.l wave_table+2,x
    sta.w layer2_scroll_lines+6
    tya
    clc
    adc.l wave_table+4,x
    sta.w layer2_scroll_lines+10
    tya
    clc
    adc.l wave_table+6,x
    sta.w layer2_scroll_lines+14
    tya
    clc
    adc.l wave_table+8,x
    sta.w layer2_scroll_lines+18
    tya
    clc
    adc.l wave_table+10,x
    sta.w layer2_scroll_lines+22
    tya
    clc
    adc.l wave_table+12,x
    sta.w layer2_scroll_lines+26
    tya
    clc
    adc.l wave_table+14,x
    sta.w layer2_scroll_lines+30
    tya
    clc
    adc.l wave_table+16,x
    sta.w layer2_scroll_lines+34
    tya
    clc
    adc.l wave_table+18,x
    sta.w layer2_scroll_lines+38
    tya
    clc
    adc.l wave_table+20,x
    sta.w layer2_scroll_lines+42
    tya
    clc
    adc.l wave_table+22,x
    sta.w layer2_scroll_lines+46
    tya
    clc
    adc.l wave_table+24,x
    sta.w layer2_scroll_lines+50
    tya
    clc
    adc.l wave_table+26,x
    sta.w layer2_scroll_lines+54
    tya
    clc
    adc.l wave_table+28,x
    sta.w layer2_scroll_lines+58
    tya
    clc
    adc.l wave_table+30,x
    sta.w layer2_scroll_lines+62
.L4:
    tdc
    sep #$20
    lda.b field_frame_count_2
    lsr a
    lsr a
    lsr a
    clc
    adc.b layer3_scroll_y
    and.b #$07
    asl a
    tax
    lda.w map_flags
    and.b #$04
    bne .L5
    ldx.w #$0020
.L5:
    rep #$21
    lda.b layer3_scroll_y
    adc.w shake_layer_3
    tay
    clc
    adc.l layer3_wave_table,x
    sta.w layer3_scroll_lines+2
    tya
    clc
    adc.l layer3_wave_table+2,x
    sta.w layer3_scroll_lines+6
    tya
    clc
    adc.l layer3_wave_table+4,x
    sta.w layer3_scroll_lines+10
    tya
    clc
    adc.l layer3_wave_table+6,x
    sta.w layer3_scroll_lines+14
    tya
    clc
    adc.l layer3_wave_table+8,x
    sta.w layer3_scroll_lines+18
    tya
    clc
    adc.l layer3_wave_table+10,x
    sta.w layer3_scroll_lines+22
    tya
    clc
    adc.l layer3_wave_table+12,x
    sta.w layer3_scroll_lines+26
    tya
    clc
    adc.l layer3_wave_table+14,x
    sta.w layer3_scroll_lines+30
    tdc
    sep #$20
    tdc
    pha
    plb
    rts
