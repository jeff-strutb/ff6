; Unpacking the tiles of an animation and sending them to video memory.

; @routine C1:A1AE BattleGfxSendSpriteTiles
; WHAT IT DOES: Sends the tiles of a spell's sprites to video memory.
; HOW: 128 tiles to word address $2400.
; WAITS: yes, frame by frame while they are sent.
; Entry: the first word of the animation's header. Exit: nothing.
    %at($C1A1AE, $C1A15F)
BattleGfxSendSpriteTiles:
    stx.b display_scratch_1
    ldx.w #$0080
    stx.b display_scratch_4
    ldx.w #$2400
    stx.b display_scratch_6
    jmp.w BattleGfxSendAnimationTiles

; @routine C1:A1BD BattleGfxSendWeaponTiles
; WHAT IT DOES: Sends the tiles of a weapon's sprites to video memory.
; HOW: 96 tiles to word address $2600.
; WAITS: yes, frame by frame while they are sent.
; Entry: the first word of the animation's header. Exit: nothing.
    %at($C1A1BD, $C1A16E)
BattleGfxSendWeaponTiles:
    stx.b display_scratch_1
    ldx.w #$0060
    stx.b display_scratch_4
    ldx.w #$2600
    stx.b display_scratch_6
    jmp.w BattleGfxSendAnimationTiles

; @routine C1:A1CC BattleGfxSendLayer3Tiles
; WHAT IT DOES: Sends the tiles of an animation on layer 3 to video memory.
; HOW: 128 four colour tiles to word address $5000.
; WAITS: yes, frame by frame while they are sent.
; Entry: the first word of the animation's header. Exit: 0 in the high byte.
    %at($C1A1CC, $C1A17D)
BattleGfxSendLayer3Tiles:
    stx.b display_scratch_1
    ldx.w #$0080
    stx.b display_scratch_4
    ldx.w #$5000
    stx.b display_scratch_6
    lda.b display_scratch_1+1
    jmp.w BattleGfxSendFourColourTiles

; @routine C1:A1DD BattleGfxSendLayer1Tiles
; WHAT IT DOES: Sends the tiles of an animation on layer 1 to video memory.
; HOW: 160 tiles to word address 0.
; WAITS: yes, frame by frame while they are sent.
; Entry: the first word of the animation's header. Exit: 0 in the high byte.
    %at($C1A1DD, $C1A18E)
BattleGfxSendLayer1Tiles:
    stx.b display_scratch_1
    ldx.w #$00A0
    stx.b display_scratch_4
    ldx.w #$0000
    stx.b display_scratch_6
    jmp.w BattleGfxSendAnimationTiles

; @routine C1:A1EC BattleGfxSendAnimationTiles
; WHAT IT DOES: Builds an animation's tiles in work RAM and sends them to video memory.
; HOW: The animation has a list in bank $D2, a word for each tile: its number with the
; two mirror bits on top. Bit 7 of the header tells the kind. Clear: eight colours, 24
; bytes from $D3:0000 on, whose third plane's bytes are spread to words. Set: four
; colours, 16 bytes from $D8:7000 on, with the other two planes 0, and the list $C000
; further on. A tile that stands on its head is built from its last line to its first.
; WAITS: yes, frame by frame while they are sent.
; Entry: $0010 the header's first word, $0016 how many tiles, $001A where they go.
; Exit: 0 in the high byte.
    %at($C1A1EC, $C1A19D)
BattleGfxSendAnimationTiles:
    lda.b display_scratch_1
    bmi .L1
    lda.b display_scratch_1+1
    jmp.w .L2
.L1:
    lda.b display_scratch_1+1
    jmp.w .L13
.L2:
    sta.b display_scratch_1+1
    lda.b display_scratch_1
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    and.b #$01
    sta.b display_scratch_1
    rep #$20
    lda.b display_scratch_1
    xba
    asl a
    asl a
    asl a
    asl a
    asl a
    asl a
    clc
    adc.w #$0000
    sta.b display_scratch_1
    tdc
    sep #$20
    lda.b #$D2
    sta.b display_scratch_2
    lda.b #$7F
    sta.b display_scratch_13
    ldx.w #$E400
    stx.b display_scratch_12
    rep #$20
    lda.b display_scratch_4
    pha
.L3:
    stz.b display_scratch_11
    lda.b [display_scratch_1]
    and.w #$3FFF
    asl a
    asl a
    rol.b display_scratch_11
    asl a
    sta.b display_scratch_10
    asl a
    rol.b display_scratch_11
    clc
    adc.b display_scratch_10
    sta.b display_scratch_10
    lda.b display_scratch_11
    adc.w #$0000
    sta.b display_scratch_11
    lda.b display_scratch_10
    clc
    adc.w #$0000
    sta.b display_scratch_10
    lda.b display_scratch_11
    adc.w #$00D3
    sta.b display_scratch_11
    lda.b [display_scratch_1]
    and.w #$4000
    sta.b display_scratch_3
    lda.b [display_scratch_1]
    and.w #$8000
    bne .L7
    tdc
    tay
.L4:
    lda.b [display_scratch_10]
    jsr.w BattleGfxMirrorTileBytes
    sta.b [display_scratch_12],y
    lda.b display_scratch_10
    clc
    adc.w #$0002
    sta.b display_scratch_10
    lda.b display_scratch_11
    adc.w #$0000
    sta.b display_scratch_11
    iny
    iny
    cpy.w #$0010
    bne .L4
.L5:
    lda.b [display_scratch_10]
    jsr.w BattleGfxMirrorTileBytes
    and.w #$00FF
    sta.b [display_scratch_12],y
    inc.b display_scratch_10
    bne .L6
    inc.b display_scratch_11
.L6:
    iny
    iny
    cpy.w #$0020
    bne .L5
    jmp.w .L11
.L7:
    ldy.w #$000E
.L8:
    lda.b [display_scratch_10]
    jsr.w BattleGfxMirrorTileBytes
    sta.b [display_scratch_12],y
    lda.b display_scratch_10
    clc
    adc.w #$0002
    sta.b display_scratch_10
    lda.b display_scratch_11
    adc.w #$0000
    sta.b display_scratch_11
    dey
    dey
    cpy.w #$FFFE
    bne .L8
    ldy.w #$001E
.L9:
    lda.b [display_scratch_10]
    jsr.w BattleGfxMirrorTileBytes
    and.w #$00FF
    sta.b [display_scratch_12],y
    inc.b display_scratch_10
    bne .L10
    inc.b display_scratch_11
.L10:
    dey
    dey
    cpy.w #$000E
    bne .L9
.L11:
    lda.b display_scratch_12
    clc
    adc.w #$0020
    sta.b display_scratch_12
    inc.b display_scratch_1
    inc.b display_scratch_1
    dec.b display_scratch_4
    beq .L12
    jmp.w .L3
.L12:
    pla
    asl a
    asl a
    asl a
    asl a
    asl a
    sta.b display_scratch_1
    tdc
    sep #$20
    ldx.w #$E400
    lda.b #$7F
    ldy.b display_scratch_6
    jmp.w BattleGfxSendInPieces
.L13:
    sta.b display_scratch_1+1
    lda.b display_scratch_1
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    and.b #$01
    sta.b display_scratch_1
    rep #$20
    lda.b display_scratch_1
    xba
    asl a
    asl a
    asl a
    asl a
    asl a
    asl a
    clc
    adc.w #$C000
    sta.b display_scratch_1
    tdc
    sep #$20
    lda.b #$D2
    sta.b display_scratch_2
    lda.b #$D8
    sta.b display_scratch_11
    lda.b #$7F
    sta.b display_scratch_13
    ldx.w #$E400
    stx.b display_scratch_12
    rep #$20
    lda.b display_scratch_4
    pha
.L14:
    lda.b [display_scratch_1]
    and.w #$3FFF
    asl a
    asl a
    asl a
    asl a
    clc
    adc.w #$7000
    sta.b display_scratch_10
    lda.b [display_scratch_1]
    and.w #$4000
    sta.b display_scratch_3
    lda.b [display_scratch_1]
    and.w #$8000
    bne .L17
    tdc
    tay
.L15:
    lda.b [display_scratch_10]
    jsr.w BattleGfxMirrorTileBytes
    sta.b [display_scratch_12],y
    inc.b display_scratch_10
    inc.b display_scratch_10
    iny
    iny
    cpy.w #$0010
    bne .L15
    tdc
.L16:
    sta.b [display_scratch_12],y
    iny
    iny
    cpy.w #$0020
    bne .L16
    jmp.w .L20
.L17:
    ldy.w #$000E
.L18:
    lda.b [display_scratch_10]
    jsr.w BattleGfxMirrorTileBytes
    sta.b [display_scratch_12],y
    inc.b display_scratch_10
    inc.b display_scratch_10
    dey
    dey
    cpy.w #$FFFE
    bne .L18
    ldy.w #$001E
    tdc
.L19:
    sta.b [display_scratch_12],y
    inc.b display_scratch_10
    dey
    dey
    cpy.w #$000E
    bne .L19
.L20:
    lda.b display_scratch_12
    clc
    adc.w #$0020
    sta.b display_scratch_12
    inc.b display_scratch_1
    inc.b display_scratch_1
    dec.b display_scratch_4
    beq .L21
    jmp.w .L14
.L21:
    pla
    asl a
    asl a
    asl a
    asl a
    asl a
    sta.b display_scratch_1
    tdc
    sep #$20
    ldx.w #$E400
    lda.b #$7F
    ldy.b display_scratch_6
    jmp.w BattleGfxSendInPieces

; @routine C1:A3C5 BattleGfxSendFourColourTiles
; WHAT IT DOES: Builds an animation's four colour tiles and sends them to video memory.
; HOW: As the routine before does its second kind, but the tiles stay 16 bytes.
; WAITS: yes, frame by frame while they are sent.
; Entry: the header's second byte, its first in $0010; $0016 how many tiles, $001A where
; they go. Exit: 0 in the high byte.
    %at($C1A3C5, $C1A376)
BattleGfxSendFourColourTiles:
    sta.b display_scratch_1+1
    lda.b display_scratch_1
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    and.b #$01
    sta.b display_scratch_1
    rep #$20
    lda.b display_scratch_1
    xba
    asl a
    asl a
    asl a
    asl a
    asl a
    asl a
    clc
    adc.w #$C000
    sta.b display_scratch_1
    tdc
    sep #$20
    lda.b #$D2
    sta.b display_scratch_2
    lda.b #$D8
    sta.b display_scratch_11
    lda.b #$7F
    sta.b display_scratch_13
    ldx.w #$E400
    stx.b display_scratch_12
    rep #$20
    lda.b display_scratch_4
    pha
.L1:
    lda.b [display_scratch_1]
    and.w #$3FFF
    asl a
    asl a
    asl a
    asl a
    clc
    adc.w #$7000
    sta.b display_scratch_10
    lda.b [display_scratch_1]
    and.w #$4000
    sta.b display_scratch_3
    lda.b [display_scratch_1]
    and.w #$8000
    bne .L3
    tdc
    tay
.L2:
    lda.b [display_scratch_10]
    jsr.w BattleGfxMirrorTileBytes
    sta.b [display_scratch_12],y
    inc.b display_scratch_10
    inc.b display_scratch_10
    iny
    iny
    cpy.w #$0010
    bne .L2
    jmp.w .L5
.L3:
    ldy.w #$000E
.L4:
    lda.b [display_scratch_10]
    jsr.w BattleGfxMirrorTileBytes
    sta.b [display_scratch_12],y
    inc.b display_scratch_10
    inc.b display_scratch_10
    dey
    dey
    cpy.w #$FFFE
    bne .L4
.L5:
    lda.b display_scratch_12
    clc
    adc.w #$0010
    sta.b display_scratch_12
    inc.b display_scratch_1
    inc.b display_scratch_1
    dec.b display_scratch_4
    beq .L6
    jmp.w .L1
.L6:
    pla
    asl a
    asl a
    asl a
    asl a
    sta.b display_scratch_1
    tdc
    sep #$20
    ldx.w #$E400
    lda.b #$7F
    ldy.b display_scratch_6
    jmp.w BattleGfxSendInPieces

; @routine C1:A46D BattleGfxMirrorTileBytes
; WHAT IT DOES: Mirrors one line of a tile, two planes at a time, if the tile asks for it.
; HOW: Turns the bits of each of the two bytes round: the bytes are swapped, then all 16
; bits go out at the top of $0018 and in at the top of the result.
; WAITS: no.
; Entry: the two bytes; $0014 not 0 to mirror them. Exit: the two bytes.
    %at($C1A46D, $C1A41E)
BattleGfxMirrorTileBytes:
    pha
    lda.b display_scratch_3
    beq .L2
    pla
    xba
    sta.b display_scratch_5
    phx
    ldx.w #$0010
.L1:
    asl.b display_scratch_5
    ror a
    dex
    bne .L1
    plx
    rts
.L2:
    pla
    rts
