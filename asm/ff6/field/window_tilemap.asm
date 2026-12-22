; The dialogue window's colours, and its frame and text cells in video memory.

; @routine C0:35FE FieldWindowLoad
; WHAT IT DOES: Makes the dialogue window ready when a map is entered: its
; tiles, its colours, and the tilemaps for its frame and its text.
; HOW: The colours are the player's own, 7 colours for each window design in
; $1D57; the design's number times 14 finds them, and they go to both copies
; of the palettes. The frame is drawn twice, for the window at the top of the
; screen (from row 1) and at the bottom (from row 18). The text layer's map
; gets the four lines of text cells at the same two places, blank between.
; $0000 always holds a zero word, which the loops start from.
; WAITS: no; the screen is off.
; Entry: a, passed on to the tile loader. Exit: nothing.
    %at($C035FE, $C035FE)
FieldWindowLoad:
    jsr.w FieldLoadWindowGraphics
    lda.w window_design
    sta.w WRMPYA
    lda.b #$0E
    sta.w WRMPYB
    nop
    nop
    ldx.b zero_word
    ldy.w RDMPYL
.L1:
    lda.w window_design_colours,y
    sta.l dialog_window_colours,x
    sta.l dialog_window_colours_shown,x
    inx
    iny
    cpx.w #$000E
    bne .L1
    lda.b #$80
    sta.w VMAIN
    ldx.w #$4020
    stx.w VMADDL
    ldx.b zero_word
.L2:
    lda.l window_frame_cells,x
    sta.w VMDATAL
    lda.b #$3E
    sta.w VMDATAH
    inx
    cpx.w #$0120
    bne .L2
    ldx.w #$4240
    stx.w VMADDL
    ldx.b zero_word
.L3:
    lda.l window_frame_cells,x
    sta.w VMDATAL
    lda.b #$3E
    sta.w VMDATAH
    inx
    cpx.w #$0120
    bne .L3
    ldx.w #$4400
    stx.w VMADDL
    ldx.w #$0020
.L4:
    lda.b #$FF
    sta.w VMDATAL
    lda.b #$21
    sta.w VMDATAH
    dex
    bne .L4
    jsr.w FieldWindowTextCells
    ldx.w #$0120
.L5:
    lda.b #$FF
    sta.w VMDATAL
    lda.b #$21
    sta.w VMDATAH
    dex
    bne .L5
    jsr.w FieldWindowTextCells
    ldx.w #$0020
.L6:
    lda.b #$FF
    sta.w VMDATAL
    lda.b #$21
    sta.w VMDATAH
    dex
    bne .L6
    rts

; @routine C0:369B FieldWindowTextCells
; WHAT IT DOES: Writes the tilemap cells for the dialogue window's four lines
; of text, each two cells high. The letters themselves are drawn into the
; tiles these cells name.
; HOW: One line's 64 cells come from a table: a value with the top bit set is
; a blank margin cell and is used as it is, any other is a tile number within
; the line. Every line has 64 tiles, so the line's first tile goes up by 64
; until it wraps to 0. The high byte of A is part of that counter; it is
; always 0, as anything else would never end.
; WAITS: no.
; Entry: a, only its high byte counts; the video address is set. Exit: nothing.
    %at($C0369B, $C0369B)
FieldWindowTextCells:
    ldy.b zero_word
.L1:
    ldx.b zero_word
.L2:
    lda.l dialog_line_cells,x
    bmi .L3
    tya
    clc
    adc.l dialog_line_cells,x
.L3:
    sta.w VMDATAL
    lda.b #$21
    sta.w VMDATAH
    inx
    cpx.w #$0040
    bne .L2
    tya
    clc
    adc.b #$40
    tay
    bne .L1
    rts
