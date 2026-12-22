; Unpacking the layouts of a map's three layers into bank $7F.

; @routine C0:2883 MapLoadLayouts
; WHAT IT DOES: Loads the layouts of the map's three layers to $7F:0000, $7F:4000 and $7F:8000.
; HOW: The layouts' numbers are 10 bits each, packed from bit 0 of $052D on.
; Each is unpacked and its lines are spread to 256 bytes apart. Layout 0
; stands for an empty layer, which is cleared.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C02883, $C02883)
MapLoadLayouts:
    rep #$20
    lda.w map_layouts
    and.w #$03FF
    sta.b field_scratch_3
    asl a
    clc
    adc.b field_scratch_3
    tax
    lda.l map_layout_offsets,x
    clc
    adc.w #$D1B0
    sta.b unpack_source
    tdc
    sep #$20
    lda.l map_layout_offsets+2,x
    adc.b #$D9
    sta.b unpack_source+2
    cpx.b zero_word
    beq .L1
    ldx.w #$D040
    stx.b unpack_target
    lda.b #$7F
    sta.b unpack_target+2
    jsl FieldUnpack
    ldx.w #$0000
    lda.b layer1_mask_x
    jsr.w MapSpreadLayout
    bra .L3
.L1:
    ldx.w #$0000
    stx.w WMADDL
    lda.b #$7F
    sta.w WMADDH
    ldx.w #$4000
.L2:
    stz.w WMDATA
    dex
    bne .L2
.L3:
    rep #$20
    lda.w map_layouts+1
    lsr a
    and.w #$07FE
    sta.b field_scratch_3
    lsr a
    clc
    adc.b field_scratch_3
    tax
    lda.l map_layout_offsets,x
    clc
    adc.w #$D1B0
    sta.b unpack_source
    tdc
    sep #$20
    lda.l map_layout_offsets+2,x
    adc.b #$D9
    sta.b unpack_source+2
    cpx.b zero_word
    beq .L4
    ldx.w #$D040
    stx.b unpack_target
    lda.b #$7F
    sta.b unpack_target+2
    jsl FieldUnpack
    ldx.w #$4000
    lda.b layer2_mask_x
    jsr.w MapSpreadLayout
    bra .L6
.L4:
    ldx.w #$4000
    stx.w WMADDL
    lda.b #$7F
    sta.w WMADDH
    ldx.w #$4000
.L5:
    stz.w WMDATA
    dex
    bne .L5
.L6:
    rep #$20
    lda.w map_layouts+2
    lsr a
    lsr a
    lsr a
    and.w #$07FE
    sta.b field_scratch_3
    lsr a
    clc
    adc.b field_scratch_3
    tax
    lda.l map_layout_offsets,x
    clc
    adc.w #$D1B0
    sta.b unpack_source
    tdc
    sep #$20
    lda.l map_layout_offsets+2,x
    adc.b #$D9
    sta.b unpack_source+2
    cpx.b zero_word
    beq .L7
    ldx.w #$D040
    stx.b unpack_target
    lda.b #$7F
    sta.b unpack_target+2
    jsl FieldUnpack
    ldx.w #$8000
    lda.b layer3_mask_x
    jsr.w MapSpreadLayout
    rts
.L7:
    ldx.w #$8000
    stx.w WMADDL
    lda.b #$7F
    sta.w WMADDH
    ldx.w #$4000
.L8:
    stz.w WMDATA
    dex
    bne .L8
    rts

; @routine C0:2980 MapSpreadLayout
; WHAT IT DOES: Copies an unpacked layout to its layer, by the map's width.
; HOW: The mask of the map's columns chooses the copy for 16, 32 or 64
; columns; anything else is taken for 128.
; WAITS: no.
; Entry: a the map's width less one, x where the layer starts in bank $7F. Exit: nothing.
    %at($C02980, $C02980)
MapSpreadLayout:
    cmp.b #$0F
    bne .L1
    jmp.w MapSpreadLayout16
.L1:
    cmp.b #$1F
    bne .L2
    jmp.w MapSpreadLayout32
.L2:
    cmp.b #$3F
    bne .L3
    jmp.w MapSpreadLayout64
.L3:
    jmp.w MapSpreadLayout128

; @routine C0:2998 MapSpreadLayout64Unused
; WHAT IT DOES: Spreads a layout 64 columns wide. Nothing calls it.
; HOW: Sets the work RAM port and runs on into the copy, which sets it again.
; WAITS: no.
; Entry: x where the layer starts in bank $7F. Exit: nothing.
    %at($C02998, $C02998)
MapSpreadLayout64Unused:
    ldy.w #$D040
    sty.w WMADDL
    lda.b #$7F
    sta.w WMADDH

; @routine C0:29A3 MapSpreadLayout64
; WHAT IT DOES: Spreads a layout 64 columns wide into lines 256 bytes apart.
; HOW: Reads the unpacked bytes at $7F:D040 through the work RAM port, 64 to each of 64 lines.
; WAITS: no.
; Entry: x where the layer starts in bank $7F. Exit: nothing.
    %at($C029A3, $C029A3)
MapSpreadLayout64:
    ldy.w #$D040
    sty.w WMADDL
    lda.b #$7F
    sta.w WMADDH
.L1:
    tdc
    ldy.w #$0040
.L2:
    lda.w WMDATA
    sta.l layer1_layout,x
    inx
    dey
    bne .L2
    rep #$21
    txa
    adc.w #$00C0
    tax
    xba
    sep #$20
    and.b #$3F
    bne .L1
    rts

; @routine C0:29CC MapSpreadLayout32
; WHAT IT DOES: Spreads a layout 32 columns wide into lines 256 bytes apart.
; HOW: Reads the unpacked bytes at $7F:D040 through the work RAM port, 32 to each of 64 lines.
; WAITS: no.
; Entry: x where the layer starts in bank $7F. Exit: nothing.
    %at($C029CC, $C029CC)
MapSpreadLayout32:
    ldy.w #$D040
    sty.w WMADDL
    lda.b #$7F
    sta.w WMADDH
.L1:
    tdc
    ldy.w #$0020
.L2:
    lda.w WMDATA
    sta.l layer1_layout,x
    inx
    dey
    bne .L2
    rep #$21
    txa
    adc.w #$00E0
    tax
    xba
    sep #$20
    and.b #$3F
    bne .L1
    rts

; @routine C0:29F5 MapSpreadLayout16
; WHAT IT DOES: Spreads a layout 16 columns wide into lines 256 bytes apart.
; HOW: Reads the unpacked bytes at $7F:D040 through the work RAM port, 16 to each of 64 lines.
; WAITS: no.
; Entry: x where the layer starts in bank $7F. Exit: nothing.
    %at($C029F5, $C029F5)
MapSpreadLayout16:
    ldy.w #$D040
    sty.w WMADDL
    lda.b #$7F
    sta.w WMADDH
.L1:
    tdc
    ldy.w #$0010
.L2:
    lda.w WMDATA
    sta.l layer1_layout,x
    inx
    dey
    bne .L2
    rep #$21
    txa
    adc.w #$00F0
    tax
    xba
    sep #$20
    and.b #$3F
    bne .L1
    rts

; @routine C0:2A1E MapSpreadLayout128
; WHAT IT DOES: Spreads a layout 128 columns wide into lines 256 bytes apart.
; HOW: Reads the unpacked bytes at $7F:D040 through the work RAM port, 128 to
; each of 64 lines, whatever the map's height, so that it reads on past a lower map's end.
; WAITS: no.
; Entry: x where the layer starts in bank $7F. Exit: nothing.
    %at($C02A1E, $C02A1E)
MapSpreadLayout128:
    ldy.w #$D040
    sty.w WMADDL
    lda.b #$7F
    sta.w WMADDH
.L1:
    tdc
    ldy.w #$0080
.L2:
    lda.w WMDATA
    sta.l layer1_layout,x
    inx
    dey
    bne .L2
    rep #$21
    txa
    adc.w #$0080
    tax
    xba
    sep #$20
    and.b #$3F
    bne .L1
    rts
