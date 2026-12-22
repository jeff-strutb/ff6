; The arena behind the two fighters on the colosseum's screen.

; @routine C3:B34B MenuArenaBackdrop
; WHAT IT DOES: Brings in the arena's picture: tiles, tile map and colours.
; HOW: Two packed sets of tiles go to video memory at $6800 and $7000, $1000 bytes each. The tile map
; is unpacked and laid out for the menu. 96 bytes of colours go to $7E:30C9.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3B34B, $C3BCB8)
MenuArenaBackdrop:
    rep #$20
    lda.l arena_tiles_first
    sta.b menu_scratch_word_2
    sep #$20
    lda.l arena_tiles_first+2
    sta.b menu_scratch_word_3
    jsr.w MenuUnpack
    ldy.w #$6800
    sty.w VMADDL
    ldy.w #$1000
    sty.b menu_scratch_address_1
    ldx.b zero_word
    jsr.w MenuUnpackedSend
    rep #$20
    lda.l arena_tiles_second
    sta.b menu_scratch_word_2
    sep #$20
    lda.l arena_tiles_second+2
    sta.b menu_scratch_word_3
    jsr.w MenuUnpack
    ldy.w #$7000
    sty.w VMADDL
    ldy.w #$1000
    sty.b menu_scratch_address_1
    ldx.b zero_word
    jsr.w MenuUnpackedSend
    rep #$20
    lda.l arena_map_address
    sta.b menu_scratch_word_2
    sep #$20
    lda.b #$E7
    sta.b menu_scratch_word_3
    jsr.w MenuUnpack
    jsr.w MenuArenaMap
    rep #$20
    lda.w #$0AB0
    sta.b menu_scratch_address_1
    sep #$20
    lda.b #$E7
    sta.b menu_scratch_bank_1
    ldx.w #$30C9
    stx.w WMADDL
    ldy.b zero_word
.L1:
    lda.b [menu_scratch_address_1],y
    sta.w WMDATA
    iny
    cpy.w #$0060
    bne .L1
    rts

; @routine C3:B3C6 MenuUnpackedSend
; WHAT IT DOES: Sends unpacked data to video memory.
; HOW: Words from $7E:B68D on.
; WAITS: no.
; Entry: X is where to begin, $E7 where to end; the video memory address is set. Exit: nothing.
    %at($C3B3C6, $C3BD33)
MenuUnpackedSend:
    rep #$20
.L1:
    lda.l menu_unpacked,x
    sta.w VMDATAL
    inx
    inx
    cpx.b menu_scratch_address_1
    bne .L1
    sep #$20
    rts

; @routine C3:B3D8 MenuArenaMap
; WHAT IT DOES: Lays the arena's tile map into the menu's map in work RAM.
; HOW: 22 rows go to $7E:5949, each word $380 lower because the menu keeps the tiles elsewhere.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3B3D8, $C3BD45)
MenuArenaMap:
    ldx.b zero_word
    rep #$20
.L1:
    lda.l menu_unpacked,x
    sec
    sbc.w #$0380
    sta.l colosseum_arena_map,x
    inx
    inx
    cpx.w #$0580
    bne .L1
    sep #$20
    rts

; @routine C3:B3F2 MenuUnpack
; WHAT IT DOES: Unpacks data to $7E:B68D.
; HOW: Sets the place to unpack to at $F6 and calls the shared unpacker, with the data bank on work
; RAM meanwhile.
; WAITS: no.
; Entry: $F3 is the packed data's 24-bit address. Exit: nothing.
    %at($C3B3F2, $C3BD5F)
MenuUnpack:
    ldy.w #$B68D
    sty.b menu_scratch_word_3+1
    lda.b #$7E
    sta.b menu_digits+1
    phb
    lda.b #$7E
    pha
    plb
    jsl BattleGfxUnpack
    plb
    rts
