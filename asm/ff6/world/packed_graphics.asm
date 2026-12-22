; Unpacking the world map's graphics and maps from ROM into work RAM.

; @routine EE:A476 WorldUnpack
; WHAT IT DOES: Unpacks a block of graphics or map data from ROM to work RAM.
; HOW: The block starts with its own packed length, two bytes included. Then
; come groups of a flag byte and eight items, lowest flag first: a 1 is a
; byte as it stands, a 0 is two bytes that copy 3 to 34 bytes from the window
; of the last 2 KB written (eleven bits of place, five of length). The window
; is $7E:F800 to $7E:FFFF, cleared first and filled from $FFDE on. The bytes go
; out through the work RAM port, so the target may lie in either bank.
; WAITS: no.
; Entry: $D2 the packed block (24 bits), $D5 the target (24 bits). Exit: nothing;
; $D8 to $DE were used as scratch.
    %at($EEA476, $EEA46D)
WorldUnpack:
    phb
    phd
    ldx.w #$0000
    phx
    pld
    rep #$20
    lda.b [world_unpack_from]
    sta.b world_unpack_length
    lda.b world_unpack_to
    sta.l WMADDL
    sep #$20
    lda.b world_unpack_to+2
    and.b #$01
    sta.l WMADDH
    lda.b #$01
    sta.b world_unpack_flags_left
    ldy.w #$0002
    lda.b #$7E
    pha
    plb
    ldx.w #$F800
    tdc
.L1:
    sta.w world_direct_page,x
    inx
    bne .L1
    ldx.w #$FFDE
.L2:
    dec.b world_unpack_flags_left
    bne .L3
    lda.b #$08
    sta.b world_unpack_flags_left
    lda.b [world_unpack_from],y
    sta.b world_unpack_flags
    iny
.L3:
    lsr.b world_unpack_flags
    bcc .L4
    lda.b [world_unpack_from],y
    sta.l WMDATA
    sta.w world_direct_page,x
    inx
    bne .L8
    ldx.w #$F800
    bra .L8
.L4:
    lda.b [world_unpack_from],y
    xba
    iny
    sty.b world_unpack_place
    lda.b [world_unpack_from],y
    lsr a
    lsr a
    lsr a
    clc
    adc.b #$03
    sta.b world_unpack_copy_left
    lda.b [world_unpack_from],y
    ora.b #$F8
    xba
    tay
.L5:
    lda.w world_direct_page,y
    sta.l WMDATA
    sta.w world_direct_page,x
    inx
    bne .L6
    ldx.w #$F800
.L6:
    iny
    bne .L7
    ldy.w #$F800
.L7:
    dec.b world_unpack_copy_left
    bne .L5
    ldy.b world_unpack_place
.L8:
    iny
    cpy.b world_unpack_length
    bne .L2
    tdc
    xba
    pld
    plb
    rts
