; What goes into video RAM and the palettes for the objects when a map is loaded.

; @routine C0:50EB FieldLoadObjectPalettes
; WHAT IT DOES: Loads the objects' eight palettes.
; HOW: 256 bytes from E6:8000 go to the object half of both palette copies,
; at $7300 and at $7500.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C050EB, $C050EB)
FieldLoadObjectPalettes:
    ldx.b zero_word
.L1:
    lda.l object_colour_sets,x
    sta.l object_colours_kept,x
    sta.l object_colours,x
    inx
    cpx.w #$0100
    bne .L1
    rts

; @routine C0:5104 FieldLoadPortrait
; WHAT IT DOES: Loads a character's portrait for showing on the map, if an
; event has asked for one.
; HOW: Flag $40 of $1EB8 asks, $0795 is the portrait's number. Its 32 palette
; bytes go to the last object palette, 4 KB of video RAM at $7000 are cleared
; from the zero byte at $0000, then its 25 tiles go in one at a time: the
; table at C0:51DA says which tile of the packed picture comes next, the one
; at C0:51F3 which of video RAM's tiles it becomes, so that the picture lies
; there as a square of 5 by 5.
; WAITS: no.
; Entry: A, whose high byte is added to the palette's place by the swap and
; is 0 in the game. Exit: nothing.
    %at($C05104, $C05104)
FieldLoadPortrait:
    lda.l bank0(event_flags)+56
    and.b #$40
    bne .L1
    rts
.L1:
    lda.w portrait_number
    rep #$20
    xba
    lsr a
    lsr a
    lsr a
    tax
    tdc
    sep #$20
    lda.b #$7E
    pha
    plb
    ldy.b zero_word
.L2:
    lda.l portrait_palettes,x
    sta.w object_colours+224,y
    inx
    iny
    cpy.w #$0020
    bne .L2
    tdc
    pha
    plb
    stz.w MDMAEN
    ldx.w #$7000
    stx.w VMADDL
    lda.b #$80
    sta.w VMAIN
    lda.b #$09
    sta.w DMAP0
    lda.b #$18
    sta.w BBAD0
    ldx.w #$0000
    stx.w A1T0L
    lda.b #$00
    sta.w A1B0
    sta.w DASB0
    ldx.w #$1000
    stx.w DAS0L
    lda.b #$01
    sta.w MDMAEN
    stz.w MDMAEN
    lda.b #$41
    sta.w DMAP0
    lda.w portrait_number
    asl a
    tax
    rep #$21
    lda.l portrait_places,x
    sta.b field_scratch_pointer
    tdc
    sep #$20
    ldx.b zero_word
.L3:
    lda.l portrait_tile_order,x
    rep #$21
    xba
    lsr a
    lsr a
    lsr a
    clc
    adc.b field_scratch_pointer
    sta.w A1T0L
    tdc
    sep #$20
    lda.b #$ED
    sta.w A1B0
    ldy.w #$0020
    sty.w DAS0L
    lda.l portrait_vram_tiles,x
    rep #$21
    asl a
    asl a
    asl a
    asl a
    clc
    adc.w #$7000
    sta.w VMADDL
    tdc
    sep #$20
    lda.b #$01
    sta.w MDMAEN
    inx
    cpx.w #$0019
    bne .L3
    rts

; @routine C0:5454 ObjectLoadSpecialGraphicsAll
; WHAT IT DOES: Loads the graphics of every map object of the special kind.
; HOW: The special ones have $80 and nothing else in the top three bits of
; $0868. Goes through as many objects as the map brought, from the first
; after the 16 characters.
; WAITS: no.
; Entry: A, whose high byte comes back when the map has no objects. Exit: A
; the number of objects.
    %at($C05454, $C05454)
ObjectLoadSpecialGraphicsAll:
    lda.w map_object_count
    beq .L3
    ldy.w #$0290
    tdc
.L1:
    pha
    lda.w object_look,y
    and.b #$E0
    cmp.b #$80
    bne .L2
    phy
    jsr.w ObjectLoadSpecialGraphics
    ply
.L2:
    rep #$21
    tya
    adc.w #$0029
    tay
    tdc
    sep #$20
    pla
    inc a
    cmp.w map_object_count
    bne .L1
.L3:
    rts

; @routine C0:547E ObjectLoadSpecialGraphics
; WHAT IT DOES: Loads the pictures of one special map object into video RAM.
; HOW: The graphics number at $0879 picks the 24-bit source from C0:D0F2 and
; C0:D23C. The object's byte $0889 says where in video RAM it goes, in steps
; of two tiles from $7000, and its top bit becomes the walking bit of $0868.
; Bits $18 of $088C are the number of pictures less one. A picture is 2 by 2
; tiles, or 4 by 4 when $087C has $20 set. The low bytes of the source and of
; both video addresses are kept at $2A, $2D and $3B.
; WAITS: no.
; Entry: A, whose high byte takes part in the graphics index and is 0 in the
; game; Y the object. Exit: nothing.
    %at($C0547E, $C0547E)
ObjectLoadSpecialGraphics:
    lda.w object_movement,y
    ora.b #$10
    sta.w object_movement,y
    lda.w object_picture_set,y
    rep #$20
    asl a
    tax
    lda.l picture_set_low,x
    sta.b field_scratch_pointer
    tdc
    sep #$20
    lda.l picture_set_bank,x
    sta.b field_scratch_pointer+2
    lda.w object_event,y
    asl a
    tdc
    rol a
    sta.b field_scratch_1+1
    lda.w object_look,y
    and.b #$FE
    ora.b field_scratch_1+1
    sta.w object_look,y
    lda.w object_event,y
    and.b #$7F
    xba
    rep #$20
    lsr a
    lsr a
    lsr a
    clc
    adc.w #$7000
    sta.b vram_send_to
    tdc
    sep #$20
    lda.w object_draw_flags,y
    and.b #$18
    lsr a
    lsr a
    lsr a
    inc a
    sta.b field_scratch_1+1
    lda.w object_movement,y
    and.b #$20
    bne .L3
    lda.b #$41
    sta.w DMAP0
    lda.b #$80
    sta.w VMAIN
    lda.b #$18
    sta.w BBAD0
.L1:
    ldx.b vram_send_to
    stx.b field_scratch_pointer_2
    ldy.w #$0002
.L2:
    stz.w MDMAEN
    ldx.b field_scratch_pointer_2
    stx.w VMADDL
    ldx.b field_scratch_pointer
    stx.w A1T0L
    lda.b field_scratch_pointer+2
    sta.w A1B0
    ldx.w #$0040
    stx.w DAS0L
    lda.b #$01
    sta.w MDMAEN
    rep #$21
    lda.b field_scratch_pointer_2
    adc.w #$0100
    sta.b field_scratch_pointer_2
    lda.b field_scratch_pointer
    clc
    adc.w #$0040
    sta.b field_scratch_pointer
    tdc
    sep #$20
    adc.b field_scratch_pointer+2
    sta.b field_scratch_pointer+2
    dey
    bne .L2
    rep #$21
    lda.b vram_send_to
    adc.w #$0020
    sta.b vram_send_to
    tdc
    sep #$20
    dec.b field_scratch_1+1
    bne .L1
    rts
.L3:
    lda.b #$41
    sta.w DMAP0
    lda.b #$80
    sta.w VMAIN
    lda.b #$18
    sta.w BBAD0
.L4:
    ldx.b vram_send_to
    stx.b field_scratch_pointer_2
    ldy.w #$0004
.L5:
    stz.w MDMAEN
    ldx.b field_scratch_pointer_2
    stx.w VMADDL
    ldx.b field_scratch_pointer
    stx.w A1T0L
    lda.b field_scratch_pointer+2
    sta.w A1B0
    ldx.w #$0080
    stx.w DAS0L
    lda.b #$01
    sta.w MDMAEN
    rep #$21
    lda.b field_scratch_pointer_2
    adc.w #$0100
    sta.b field_scratch_pointer_2
    lda.b field_scratch_pointer
    clc
    adc.w #$0080
    sta.b field_scratch_pointer
    tdc
    sep #$20
    adc.b field_scratch_pointer+2
    sta.b field_scratch_pointer+2
    dey
    bne .L5
    rep #$21
    lda.b vram_send_to
    adc.w #$0040
    sta.b vram_send_to
    tdc
    sep #$20
    dec.b field_scratch_1+1
    bne .L4
    rts

; @routine C0:566A ObjectClearPlaceMap
; WHAT IT DOES: Empties the map of who stands where.
; HOW: Fills the 16 KB at $7E:2000 with $FF through the work RAM port.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C0566A, $C0566A)
ObjectClearPlaceMap:
    ldx.w #$2000
    stx.w WMADDL
    stz.w WMADDH
    ldx.w #$4000
    lda.b #$FF
.L1:
    sta.w WMDATA
    dex
    bne .L1
    rts

; @routine C0:567F FieldLoadCommonObjectTiles
; WHAT IT DOES: Loads the tiles all maps share for their objects.
; HOW: One transfer of 7 KB from D8:3000 to video RAM $7200.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C0567F, $C0567F)
FieldLoadCommonObjectTiles:
    stz.w MDMAEN
    lda.b #$80
    sta.w VMAIN
    ldx.w #$7200
    stx.w VMADDL
    lda.b #$41
    sta.w DMAP0
    lda.b #$18
    sta.w BBAD0
    ldx.w #$3000
    stx.w A1T0L
    lda.b #$D8
    sta.w A1B0
    sta.w DASB0
    ldx.w #$1C00
    stx.w DAS0L
    lda.b #$01
    sta.w MDMAEN
    rts

; @routine C0:56B1 FieldClearObjectTiles
; WHAT IT DOES: Clears the first half of the objects' video RAM.
; HOW: One transfer of 8 KB to video RAM $6000, all from the byte at $81, which
; is set to zero first and does not advance.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C056B1, $C056B1)
FieldClearObjectTiles:
    stz.w vram_clear_byte
    lda.b #$80
    sta.w VMAIN
    ldx.w #$6000
    stx.w VMADDL
    lda.b #$09
    sta.w DMAP0
    lda.b #$18
    sta.w BBAD0
    ldx.w #$0081
    stx.w A1T0L
    lda.b #$00
    sta.w A1B0
    sta.w DASB0
    ldx.w #$2000
    stx.w DAS0L
    lda.b #$01
    sta.w MDMAEN
    rts
