; Loading a battle's background: its tiles, its two screen maps and its colours.

; @routine C1:1BD1 BattleGfxLoadNextBackground
; WHAT IT DOES: Brings in the next background beside the one on the screen, for the
; battles that travel from one background to another.
; HOW: Raises $E9DE, by which the loaders put tiles, map and colours into second places,
; and leaves out the second map.
; WAITS: for frames, while the pieces are sent.
; Entry: the background's number, $FF for none. Exit: as C1:1BE2.
    %at($C11BD1, $C11BA9)
BattleGfxLoadNextBackground:
    stz.w background_keep_map_2
    stz.w background_is_next
    inc.w background_is_next
    bra BattleGfxLoadBackgroundInBattle

; @routine C1:1BDC BattleGfxLoadOtherBackground
; WHAT IT DOES: Replaces the battle background while the battle is on the screen, both
; maps too.
; HOW: Clears $E9DF and runs on into C1:1BDF.
; WAITS: for frames, while the pieces are sent.
; Entry: the background's number, $FF for none. Exit: nothing.
    %at($C11BDC, $C11BB4)
BattleGfxLoadOtherBackground:
    stz.w background_keep_map_2

; @routine C1:1BDF BattleGfxChangeBackgroundPart
; WHAT IT DOES: Replaces the battle background; the caller's $E9DF, when it is not 0,
; keeps the second map as it is.
; HOW: Clears $E9DE and runs on into C1:1BE2.
; WAITS: for frames, while the pieces are sent.
; Entry: the background's number, $FF for none. Exit: as C1:1BE2.
    %at($C11BDF, $C11BB7)
BattleGfxChangeBackgroundPart:
    stz.w background_is_next

; @routine C1:1BE2 BattleGfxLoadBackgroundInBattle
; WHAT IT DOES: Loads a background's tiles, maps and colours while the battle is on the
; screen.
; HOW: The record of six bytes at E7:0000 names three tile sets, two maps and the colours
; with the ripple flag. $E9DC tells the loaders to send through the frame interrupt,
; $E9DD that the third tile set is sent 32 bytes short, so that the empty tile behind it
; lives. A next background ($E9DE) gets only the first 32 of its 48 colours, in palettes
; of their own. Colours go to the live palettes and to their clean copy. Last, the lines'
; scroll table is chosen by the background on record at $ECB8.
; WAITS: for frames, while the pieces are sent.
; Entry: the background's number, $FF to load nothing. Exit: the accumulator as C1:03E2
; leaves it; the callers want its high byte, 0.
    %at($C11BE2, $C11BBA)
BattleGfxLoadBackgroundInBattle:
    stz.w background_by_frames
    inc.w background_by_frames
    stz.w background_tiles_short
    cmp.b #$FF
    bne .L1
    jmp.w .L5
.L1:
    sta.b display_scratch_10
    lda.b #$06
    sta.b display_scratch_11
    jsr.w BattleGfxMultiplyBytes
    ldx.b display_scratch_12
    ldy.w #$1000
    jsr.w BattleGfxLoadBackgroundTiles
    inx
if !JP == 0
    ldy.w #lo16(BattleGfxSendSound)
else
    ldy.w #$1800
endif
    jsr.w BattleGfxLoadBackgroundTiles
    inx
    inc.w background_tiles_short
    ldy.w #$4800
    jsr.w BattleGfxLoadBackgroundTiles
    inx
    ldy.w #$6000
    jsr.w BattleGfxLoadBackgroundMap
    inx
    lda.w background_keep_map_2
    bne .L2
    lda.w background_is_next
    bne .L2
    ldy.w #$6400
    jsr.w BattleGfxLoadBackgroundMap
.L2:
    inx
    lda.l battle_background_records,x
    and.b #$80
    sta.w background_wave_on
    lda.l battle_background_records,x
    and.b #$7F
    rep #$20
    asl a
    asl a
    asl a
    asl a
    asl a
    sta.b display_scratch_10
    asl a
    clc
    adc.b display_scratch_10
    tax
    tdc
    sep #$20
    tay
    lda.w background_is_next
    beq .L4
.L3:
    lda.l battle_background_colours,x
    sta.w layer_palettes,y
    sta.w layer_palettes_copy,y
    inx
    iny
    cpy.w #$0040
    bne .L3
    bra .L5
.L4:
    lda.l battle_background_colours,x
    sta.w background_palettes,y
    sta.w background_palettes_copy,y
    inx
    iny
    cpy.w #$0060
    bne .L4
.L5:
    jsr.w BattleGfxPickBackgroundScroll
    rts

; @routine C1:1C7B BattleGfxLoadBackgroundMap
; WHAT IT DOES: Loads one of a background's screen maps into video memory.
; HOW: The record's byte picks a packed map, which is unpacked to $7F:C400. The map of a
; next background ($E9DE) has 6 taken from each entry's high byte, which moves it to the
; tiles 512 further on and to other palettes, and goes to its own place $65A0, 19 rows of
; it. Otherwise 2048 bytes go where the caller says, at once or through the interrupt
; ($E9DC).
; WAITS: for frames when it goes through the interrupt.
; Entry: X is the byte's place in E7:0000, Y the place in video memory. Exit: the last
; value used. X and Y are kept.
    %at($C11C7B, $C11C53)
BattleGfxLoadBackgroundMap:
    phx
    phy
    lda.l battle_background_records,x
    cmp.b #$FF
    beq .L4
    asl a
    tax
    lda.l background_map_addresses,x
    sta.b unpack_source
    lda.l background_map_addresses+1,x
    sta.b unpack_source+1
    lda.b #$E7
    sta.b unpack_source+2
    jsr.w BattleGfxUnpackToBuffer
    phy
    jsl BattleGfxUnpack
    ply
    lda.w background_is_next
    beq .L2
    phb
    lda.b #$7F
    pha
    plb
    tdc
    tax
.L1:
    lda.w layer1_frame_maps+1,x
    inc a
    inc a
    sec
    sbc.b #$08
    sta.w layer1_frame_maps+1,x
    inx
    inx
    cpx.w #$0800
    bne .L1
    plb
    ldx.w #$04C0
    stx.b display_scratch_1
    lda.b #$7F
    ldx.w #$C400
    ldy.w #$65A0
    jsr.w BattleGfxSendInPieces
    bra .L4
.L2:
    lda.w background_by_frames
    bne .L3
    ldx.w #$0800
    stx.b battle_nmi_scratch_6
    lda.b #$7F
    ldx.w #$C400
    jsr.w BattleGfxSendToVideo
    bra .L4
.L3:
    ldx.w #$0800
    stx.b display_scratch_1
    lda.b #$7F
    ldx.w #$C400
    jsr.w BattleGfxSendInPieces
.L4:
    ply
    plx
    rts

; @routine C1:1CF5 BattleGfxLoadBackgroundTiles
; WHAT IT DOES: Loads one of a background's tile sets into video memory.
; HOW: The record's byte picks a 24-bit address from the table at E7:1650. Sets in banks
; below $E7 lie there unpacked and are copied to $7F:C400, the others are unpacked to it.
; Bit 7 of the byte says 8192 bytes, not 4096; $E9DD sends 32 bytes less. $E9DC sends
; through the interrupt, and only then does a next background ($E9DE) go 8192 words
; further on.
; WAITS: for frames when it goes through the interrupt.
; Entry: X is the byte's place in E7:0000, Y the place in video memory. Exit: the last
; value used. X and Y are kept.
    %at($C11CF5, $C11CCD)
BattleGfxLoadBackgroundTiles:
    phx
    phy
    lda.l battle_background_records,x
    cmp.b #$FF
    bne .L1
    jmp.w .L11
.L1:
    phx
    and.b #$7F
    sta.b unpack_source
    asl a
    clc
    adc.b unpack_source
    tax
    lda.l background_tile_addresses,x
    sta.b unpack_source
    lda.l background_tile_addresses+1,x
    sta.b unpack_source+1
    lda.l background_tile_addresses+2,x
    sta.b unpack_source+2
    cmp.b #$E7
    bcc .L2
    bra .L4
.L2:
    phy
    phb
    lda.b #$7F
    pha
    plb
    rep #$20
    tdc
    tay
.L3:
    lda.b [unpack_source],y
    sta.w layer1_frame_maps,y
    iny
    iny
    cpy.w #$2000
    bne .L3
    tdc
    sep #$20
    plb
    lda.b #$7F
    sta.w background_tiles_from+2
    ldx.w #$C400
    stx.w background_tiles_from
    ply
    bra .L5
.L4:
    lda.b #$7F
    sta.w background_tiles_from+2
    ldx.w #$C400
    stx.w background_tiles_from
    jsr.w BattleGfxUnpackToBuffer
    phy
    jsl BattleGfxUnpack
    ply
.L5:
    plx
    lda.l battle_background_records,x
    bmi .L6
    ldx.w #$1000
    bra .L7
.L6:
    ldx.w #$2000
.L7:
    lda.w background_tiles_short
    beq .L8
    rep #$20
    txa
    sec
    sbc.w #$0020
    tax
    tdc
    sep #$20
.L8:
    lda.w background_by_frames
    bne .L9
    stx.b battle_nmi_scratch_6
    ldx.w background_tiles_from
    lda.w background_tiles_from+2
    jsr.w BattleGfxSendToVideo
    bra .L11
.L9:
    stx.b display_scratch_1
    lda.w background_is_next
    beq .L10
    rep #$20
    tya
    clc
    adc.w #$2000
    tay
    tdc
    sep #$20
.L10:
    ldx.w background_tiles_from
    lda.w background_tiles_from+2
    jsr.w BattleGfxSendInPieces
.L11:
    ply
    plx
    rts

; @routine C1:1DAF BattleGfxLoadBackground
; WHAT IT DOES: Loads the background of a battle that is about to open.
; HOW: As C1:1BE2 with the background's number from $ECB8, but at once, the screen being
; off, with both maps and the third tile set whole, and the colours into the live palettes
; alone. Then clears the 16 words at $57F0 in video memory, an empty tile.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C11DAF, $C11D87)
BattleGfxLoadBackground:
    stz.w background_by_frames
    stz.w background_tiles_short
    stz.w background_is_next
    lda.w battle_background_shown
    sta.b display_scratch_10
    lda.b #$06
    sta.b display_scratch_11
    jsr.w BattleGfxMultiplyBytes
    ldx.b display_scratch_12
    ldy.w #$1000
    jsr.w BattleGfxLoadBackgroundTiles
    inx
if !JP == 0
    ldy.w #lo16(BattleGfxSendSound)
else
    ldy.w #$1800
endif
    jsr.w BattleGfxLoadBackgroundTiles
    inx
    ldy.w #$4800
    jsr.w BattleGfxLoadBackgroundTiles
    inx
    ldy.w #$6000
    jsr.w BattleGfxLoadBackgroundMap
    inx
    ldy.w #$6400
    jsr.w BattleGfxLoadBackgroundMap
    inx
    lda.l battle_background_records,x
    and.b #$80
    sta.w background_wave_on
    lda.l battle_background_records,x
    and.b #$7F
    rep #$20
    asl a
    asl a
    asl a
    asl a
    asl a
    sta.b display_scratch_10
    asl a
    clc
    adc.b display_scratch_10
    tax
    tdc
    sep #$20
    tay
.L1:
    lda.l battle_background_colours,x
    sta.w background_palettes,y
    inx
    iny
    cpy.w #$0060
    bne .L1
    rep #$20
    lda.w #$57F0
    sta.l VMADDL
    ldx.w #$0010
    tdc
.L2:
    sta.l VMDATAL
    dex
    bne .L2
    sep #$20
    rts

; @routine C1:1E2F BattleGfxUnpackToBuffer
; WHAT IT DOES: Sets the unpacker's destination to the buffer at $7F:C400.
; HOW: The three bytes at $00F6.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C11E2F, $C11E07)
BattleGfxUnpackToBuffer:
    lda.b #$00
    sta.b unpack_target
    lda.b #$C4
    sta.b unpack_target+1
    lda.b #$7F
    sta.b unpack_target+2
    rts
