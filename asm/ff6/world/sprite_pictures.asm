; The world map's sprite pictures: how each is put together from small sprites.

; @routine EE:5711 WorldSpritePicturesLoad
; WHAT IT DOES: Brings the table of the world map's sprite pictures into work RAM.
; HOW: Copies 108 words from EE:573E to $7E:93D0, the offset of each picture, and $13D6 bytes from
; EE:5816 to $7E:95D0, the pictures: a count, then for each small sprite its place across and down
; and its two bytes of tile and attributes.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($EE5711, $EE570B)
WorldSpritePicturesLoad:
    php
    phb
    phk
    plb
    rep #$10
    rep #$20
    ldx.w #$0000
.L1:
    lda.w world_picture_offsets_rom,x
    sta.l world_picture_offsets,x
    inx
    inx
    cpx.w #$00D8
    bne .L1
    ldx.w #$0000
.L2:
    lda.w world_pictures_rom,x
    sta.l world_picture_parts,x
    inx
    inx
    cpx.w #$13D6
    bne .L2
    plb
    plp
    rts
