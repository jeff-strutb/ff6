; Turning ordinary tiles into the ones that mode 7 shows.

; @routine C2:C027 BattleGfxTilesForMode7
; WHAT IT DOES: Turns tiles of 16 colours into mode 7 tiles of a byte for each dot.
; HOW: The four bits of a dot are shifted out of the four planes, highest first. A dot that
; is not clear gets $30 added, so that it takes the 16 colours from number $30 on. The bytes
; go to every second place from $7F:C401 on, as mode 7 keeps its map in the others.
; WAITS: no.
; Entry: a and x, bank and address of the tiles; $14, how many. Exit: 0; $10 behind the
; last tile.
    %at($C2C027, $C2BFC9)
BattleGfxTilesForMode7:
    sta.b display_scratch_2
    stx.b display_scratch_1
    phb
    lda.b #$7F
    pha
    plb
    tdc
    tax
.L1:
    lda.b #$08
    sta.b display_scratch_5
.L2:
    rep #$20
    ldy.w #$0010
    lda.b [display_scratch_1]
    sta.b display_scratch_7
    lda.b [display_scratch_1],y
    sta.b display_scratch_6
    tdc
    sep #$20
    ldy.w #$0008
.L3:
    tdc
    asl.b display_scratch_6+1
    rol a
    asl.b display_scratch_6
    rol a
    asl.b display_scratch_7+1
    rol a
    asl.b display_scratch_7
    rol a
    and.b #$1F
    beq .L4
    ora.b #$30
.L4:
    sta.w layer1_frame_maps+1,x
    inx
    inx
    dey
    bne .L3
    ldy.b display_scratch_1
    iny
    iny
    sty.b display_scratch_1
    dec.b display_scratch_5
    bne .L2
    rep #$20
    lda.b display_scratch_1
    clc
    adc.w #$0010
    sta.b display_scratch_1
    tdc
    sep #$20
    dec.b display_scratch_3
    bne .L1
    plb
    rtl
