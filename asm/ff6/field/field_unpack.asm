; The unpacker for the maps, tile sets and other packed data the field uses.

; @routine C0:046C FieldUnpack
; WHAT IT DOES: Unpacks a packed block from ROM into work RAM.
; HOW: The block starts with its own packed length (which counts itself). After that, each
; byte of flags stands for eight items, lowest bit first: 1 is a byte as it is, 0 is two bytes that
; name a place in the last 2 KB unpacked (eleven bits) and a length of 3 to 34 (the top five).
; That window is $7F:F800 to $7F:FFFF, starts full of zeros and is first written at $FFDE. The result
; goes out through the work RAM port. The counter of items is at $FE, the flags at $FF, the copy's
; length at $FB, the place in the block during a copy at $F9, and the block's length at $FC.
; WAITS: no.
; Entry: the 24-bit pointers to the block at $F3 and to where it goes at $F6. Exit: 0.
    %at($C0046C, $C0046C)
FieldUnpack:
    phb
    rep #$20
    lda.b [unpack_source]
    sta.b unpack_length
    lda.b unpack_target
    sta.l WMADDL
    sep #$20
    lda.b unpack_target+2
    and.b #$01
    sta.l WMADDH
    lda.b #$01
    sta.b unpack_items_left
    ldy.w #$0002
    lda.b #$7F
    pha
    plb
    ldx.w #$F800
    tdc
.L1:
    sta.w layer1_layout,x
    inx
    bne .L1
    ldx.w #$FFDE
.L2:
    dec.b unpack_items_left
    bne .L3
    lda.b #$08
    sta.b unpack_items_left
    lda.b [unpack_source],y
    sta.b unpack_flags
    iny
.L3:
    lsr.b unpack_flags
    bcc .L4
    lda.b [unpack_source],y
    sta.l WMDATA
    sta.w layer1_layout,x
    inx
    bne .L8
    ldx.w #$F800
    bra .L8
.L4:
    lda.b [unpack_source],y
    xba
    iny
    sty.b unpack_place_kept
    lda.b [unpack_source],y
    lsr a
    lsr a
    lsr a
    clc
    adc.b #$03
    sta.b unpack_copy_length
    lda.b [unpack_source],y
    ora.b #$F8
    xba
    tay
.L5:
    lda.w layer1_layout,y
    sta.l WMDATA
    sta.w layer1_layout,x
    inx
    bne .L6
    ldx.w #$F800
.L6:
    iny
    bne .L7
    ldy.w #$F800
.L7:
    dec.b unpack_copy_length
    bne .L5
    ldy.b unpack_place_kept
.L8:
    iny
    cpy.b unpack_length
    bne .L2
    tdc
    xba
    plb
    rtl
