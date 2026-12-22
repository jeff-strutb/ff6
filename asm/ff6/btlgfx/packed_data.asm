; The unpacker for everything that is stored packed outside the field program's bank.

; @routine C2:FF6D BattleGfxUnpack
; WHAT IT DOES: Unpacks a packed block into work RAM; the menus and the cutscenes use it too.
; HOW: The block begins with its packed size. Then comes a byte of eight flags, lowest
; first, for each eight items. A set flag is a plain byte. A clear one is two bytes that
; name a piece written before: 11 bits of its place in the window at $7F:F800 and 5 bits
; of its length, less 3. The window starts as zeros and is filled from $FFDE on. The
; output goes through the work RAM port, whose address counts up by itself.
; WAITS: no.
; Entry: $F3 the block, $F6 where it goes, both 24 bits. Exit: 0.
    %at($C2FF6D, $C2FF6D)
BattleGfxUnpack:
    phb
    phd
    ldx.w #$0000
    phx
    pld
    rep #$20
    lda.b [unpack_source]
    sta.b unpack_size
    lda.b unpack_target
    sta.l WMADDL
    sep #$20
    lda.b unpack_target+2
    and.b #$01
    sta.l WMADDH
    lda.b #$01
    sta.b unpack_flags_left
    ldy.w #$0002
    lda.b #$7F
    pha
    plb
    ldx.w #$F800
    tdc
.L1:
    sta.w picture_ram,x
    inx
    bne .L1
    ldx.w #$FFDE
.L2:
    dec.b unpack_flags_left
    bne .L3
    lda.b #$08
    sta.b unpack_flags_left
    lda.b [unpack_source],y
    sta.b unpack_flags
    iny
.L3:
    lsr.b unpack_flags
    bcc .L4
    lda.b [unpack_source],y
    sta.l WMDATA
    sta.w picture_ram,x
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
    sta.b unpack_copy_left
    lda.b [unpack_source],y
    ora.b #$F8
    xba
    tay
.L5:
    lda.w picture_ram,y
    sta.l WMDATA
    sta.w picture_ram,x
    inx
    bne .L6
    ldx.w #$F800
.L6:
    iny
    bne .L7
    ldy.w #$F800
.L7:
    dec.b unpack_copy_left
    bne .L5
    ldy.b unpack_place_kept
.L8:
    iny
    cpy.b unpack_size
    bne .L2
    tdc
    xba
    pld
    plb
    rtl
