; The world's ground tiles on their way to video memory.

; @routine EE:3F4F WorldGroundTilesSend
; WHAT IT DOES: Sends the 256 tiles of the world's Mode 7 ground to video memory.
; HOW: The tiles wait at $7E:7350 with four bits to a pixel, 32 bytes each. Mode 7 wants a byte to
; a pixel, so each half byte gets the tile's group of 16 colors as its upper half. The groups are
; at $7E:9350, two tiles to a byte, the first in the low four bits. Only the high bytes of video
; memory from address 0 on are written, which is where Mode 7 keeps its pixels.
; WAITS: no; the screen has to be off.
; Entry: the tiles and their groups in work RAM. Exit: nothing.
    %at($EE3F4F, $EE3F49)
WorldGroundTilesSend:
    php
    phb
    sep #$20
    lda.b #$00
    pha
    plb
    rep #$20
    lda.w #$7350
    sta.w WMADDL
    stz.w VMADDL
    sep #$20
    stz.w WMADDH
    lda.b #$80
    sta.w VMAIN
    sep #$10
    ldx.b #$00
.L1:
    lda.l world_ground_tile_colors,x
    and.b #$0F
    asl a
    asl a
    asl a
    asl a
    sta.b world_scratch_1
    phx
    ldx.b #$20
.L2:
    lda.w WMDATA
    tay
    and.b #$0F
    ora.b world_scratch_1
    sta.w VMDATAH
    tya
    lsr a
    lsr a
    lsr a
    lsr a
    ora.b world_scratch_1
    sta.w VMDATAH
    dex
    bne .L2
    plx
    lda.l world_ground_tile_colors,x
    and.b #$F0
    sta.b world_scratch_1
    phx
    ldx.b #$20
.L3:
    lda.w WMDATA
    tay
    and.b #$0F
    ora.b world_scratch_1
    sta.w VMDATAH
    tya
    lsr a
    lsr a
    lsr a
    lsr a
    ora.b world_scratch_1
    sta.w VMDATAH
    dex
    bne .L3
    plx
    inx
    cpx.b #$80
    bne .L1
    plb
    plp
    rts
