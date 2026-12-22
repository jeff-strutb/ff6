; The world map's sprite table at $7E:6B30: clearing it and setting the sizes.

; @routine EE:3FC4 WorldSpritesInit
; WHAT IT DOES: Sets up five rows of 15 small sprites, 16 dots apart, and hides every sprite.
; HOW: The rows are the sprites from the 52nd on. Each gets its place across, from 8, and its
; attributes, $16 in the first two rows and $08 in the other three. Then all 128 sprites are put
; below the picture. $58 is left with the last place across.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($EE3FC4, $EE3FBE)
WorldSpritesInit:
    phb
    lda.b #$7E
    pha
    plb
    ldx.w #$0000
    ldy.w #$000F
    lda.b #$08
.L1:
    sta.b world_scratch_1
    sta.w world_sprites+208,x
    sta.w world_sprites+268,x
    sta.w world_sprites+328,x
    sta.w world_sprites+388,x
    sta.w world_sprites+448,x
    lda.b #$16
    sta.w world_sprites+211,x
    sta.w world_sprites+271,x
    lda.b #$08
    sta.w world_sprites+331,x
    sta.w world_sprites+391,x
    sta.w world_sprites+451,x
    lda.b world_scratch_1
    clc
    adc.b #$10
    inx
    inx
    inx
    inx
    dey
    bne .L1
    ldy.w #$0080
    ldx.w #$0000
    lda.b #$E0
.L2:
    sta.w world_sprites+1,x
    inx
    inx
    inx
    inx
    dey
    bne .L2
    plb
    rts

; @routine EE:4015 WorldSpritesHide
; WHAT IT DOES: Hides all 128 sprites of the world map.
; HOW: Each is put on line $E0, below the picture.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($EE4015, $EE400F)
WorldSpritesHide:
    sep #$20
    rep #$10
    phb
    lda.b #$7E
    pha
    plb
    ldy.w #$0080
    ldx.w #$0000
    lda.b #$E0
.L1:
    sta.w world_sprites+1,x
    inx
    inx
    inx
    inx
    dey
    bne .L1
    plb
    rts

; @routine EE:4032 WorldSpriteSizesMapBoot
; WHAT IT DOES: Sets the sprite sizes for the world map: 20 large, 32 small, 76 large.
; HOW: Writes the 32 bytes of size bits after the sprite table through the work RAM port. The
; same as WorldSpriteSizesMap, for a caller whose data bank reaches the hardware.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($EE4032, $EE402C)
WorldSpriteSizesMapBoot:
    php
    rep #$20
    lda.w #$6D30
    sta.w WMADDL
    sep #$20
    stz.w WMADDH
    lda.b #$AA
    sta.w WMDATA
    sta.w WMDATA
    sta.w WMDATA
    sta.w WMDATA
    sta.w WMDATA
    stz.w WMDATA
    stz.w WMDATA
    stz.w WMDATA
    stz.w WMDATA
    stz.w WMDATA
    stz.w WMDATA
    stz.w WMDATA
    stz.w WMDATA
    ldx.w #$0013
.L1:
    sta.w WMDATA
    dex
    bne .L1
    plp
    rts

; @routine EE:4074 WorldSpriteSizesMap
; WHAT IT DOES: Sets the sprite sizes for the world map: 20 large, 32 small, 76 large.
; HOW: Writes the 32 bytes of size bits after the sprite table through the work RAM port, with
; the data bank set for it and put back.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($EE4074, $EE406E)
WorldSpriteSizesMap:
    php
    phb
    sep #$20
    lda.b #$00
    pha
    plb
    rep #$20
    lda.w #$6D30
    sta.w WMADDL
    sep #$20
    stz.w WMADDH
    lda.b #$AA
    sta.w WMDATA
    sta.w WMDATA
    sta.w WMDATA
    sta.w WMDATA
    sta.w WMDATA
    stz.w WMDATA
    stz.w WMDATA
    stz.w WMDATA
    stz.w WMDATA
    stz.w WMDATA
    stz.w WMDATA
    stz.w WMDATA
    stz.w WMDATA
    ldx.w #$0013
.L1:
    sta.w WMDATA
    dex
    bne .L1
    plb
    plp
    rts

; @routine EE:40BE WorldSpriteSizesFlight
; WHAT IT DOES: Sets the sprite sizes for flight and for scenes: 20 large, all others small.
; HOW: Writes the 32 bytes of size bits after the sprite table through the work RAM port, with
; the data bank set for it and put back.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($EE40BE, $EE40B8)
WorldSpriteSizesFlight:
    php
    sep #$20
    phb
    lda.b #$00
    pha
    plb
    rep #$20
    lda.w #$6D30
    sta.w WMADDL
    sep #$20
    stz.w WMADDH
    lda.b #$AA
    sta.w WMDATA
    sta.w WMDATA
    sta.w WMDATA
    sta.w WMDATA
    sta.w WMDATA
    ldx.w #$001B
.L1:
    stz.w WMDATA
    dex
    bne .L1
    plb
    plp
    rts

; @routine EE:40F0 WorldSpriteRowsHide
; WHAT IT DOES: Hides the five rows of 15 small sprites.
; HOW: Puts the 75 sprites from the 52nd on below the picture.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($EE40F0, $EE40EA)
WorldSpriteRowsHide:
    php
    phb
    sep #$20
    lda.b #$7E
    pha
    plb
    ldx.w #$00D0
    lda.b #$E0
.L1:
    sta.w world_sprites+1,x
    sta.w world_sprites+61,x
    sta.w world_sprites+121,x
    sta.w world_sprites+181,x
    sta.w world_sprites+241,x
    inx
    inx
    inx
    inx
    cpx.w #$010C
    bne .L1
    plb
    plp
    rts

; @routine EE:4118 WorldPicturesClear
; WHAT IT DOES: Clears the list of pictures the world map draws with sprites.
; HOW: Zeroes 128 bytes from $7E:B5D0. A picture number of 0 draws nothing.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($EE4118, $EE4112)
WorldPicturesClear:
    php
    phb
    sep #$30
    lda.b #$7E
    pha
    plb
    ldx.b #$00
.L1:
    stz.w world_picture_list,x
    inx
    cpx.b #$80
    bne .L1
    plb
    plp
    rts
