; The look of the menu windows: tiles, colours and frames, for the player and for each saved game.

; @routine C3:3A87 MenuWindowDesignSet
; WHAT IT DOES: Gives the menu the window design the player has chosen: the transfer of its
; tiles, its colours and the list of frame tiles.
; HOW: Tiles are to go to video memory $7800, colours to palette 7.
; WAITS: no.
; Entry: the design in the low four bits of $1D4E. Exit: nothing; the transfer is described at
; $12 to $18 for the vertical blank.
    %at($C33A87, $C33B5B)
MenuWindowDesignSet:
    ldy.w #$7800
    sty.b menu_send_first_to
    lda.w config_display
    jsr.w MenuWindowTilesDescribe
    lda.w config_display
    ldx.w #$0060
    jsr.w MenuWindowColoursCopy
    ldy.w #$1C00
if !JP == 0
    jmp.w MenuFrameTilesOrText
else
    jmp.w MenuFrameTiles
endif

; @routine C3:3AA1 MenuWindowDesignSaveOne
; WHAT IT DOES: Brings in the window tiles of the first saved game, for its box on the save screens.
; HOW: The design comes from the saved options, or is 0 with no game there; the tiles are sent
; to video memory $7A00 at once.
; WAITS: no.
; Entry: not 0 at $91 when the game is there. Exit: nothing.
    %at($C33AA1, $C33B75)
MenuWindowDesignSaveOne:
    ldy.w #$7A00
    sty.b menu_send_first_to
    ldy.b menu_saved_first_sum
    beq .L1
    lda.l saved_games+1870
    bra .L2
.L1:
    tdc
.L2:
    jsr.w MenuWindowTilesDescribe
    jsr.w MenuSendVideoFirst
    ldy.w #$1820
if !JP == 0
    jmp.w MenuFrameTilesOrText
else
    jmp.w MenuFrameTiles
endif

; @routine C3:3ABD MenuWindowDesignSaveTwo
; WHAT IT DOES: Brings in the window tiles of the second saved game.
; HOW: As for the first, to video memory $7C00.
; WAITS: no.
; Entry: not 0 at $93 when the game is there. Exit: nothing.
    %at($C33ABD, $C33B91)
MenuWindowDesignSaveTwo:
    ldy.w #$7C00
    sty.b menu_send_first_to
    ldy.b menu_saved_second_sum
    beq .L1
    lda.l saved_games+4430
    bra .L2
.L1:
    tdc
.L2:
    jsr.w MenuWindowTilesDescribe
    jsr.w MenuSendVideoFirst
    ldy.w #$1440
if !JP == 0
    jmp.w MenuFrameTilesOrText
else
    jmp.w MenuFrameTiles
endif

; @routine C3:3AD9 MenuWindowDesignSaveThree
; WHAT IT DOES: Brings in the window tiles of the third saved game.
; HOW: As for the first, to video memory $7E00.
; WAITS: no.
; Entry: not 0 at $95 when the game is there. Exit: nothing.
    %at($C33AD9, $C33BAD)
MenuWindowDesignSaveThree:
    ldy.w #$7E00
    sty.b menu_send_first_to
    ldy.b menu_saved_third_sum
    beq .L1
    lda.l saved_games+6990
    bra .L2
.L1:
    tdc
.L2:
    jsr.w MenuWindowTilesDescribe
    jsr.w MenuSendVideoFirst
    ldy.w #$1060
if !JP == 0
    jmp.w MenuFrameTilesOrText
else
    jmp.w MenuFrameTiles
endif

; @routine C3:3AF5 MenuWindowColoursSaveOne
; WHAT IT DOES: Brings in the window colours for the box of the first saved game.
; HOW: The colours are those now at $1D57 for the design that game uses; they go into palette 6
; of the copy, which is then sent if colours are to be sent at all.
; WAITS: no.
; Entry: not 0 at $91 when the game is there. Exit: nothing.
    %at($C33AF5, $C33BC9)
MenuWindowColoursSaveOne:
    ldy.b menu_saved_first_sum
    beq .L1
    lda.l saved_games+1870
    bra .L2
.L1:
    tdc
.L2:
    ldx.w #$0040
    jsr.w MenuWindowColoursCopy
    jmp.w MenuSendColours

; @routine C3:3B09 MenuWindowColoursSaveTwo
; WHAT IT DOES: Brings in the window colours for the box of the second saved game.
; HOW: As for the first, into palette 5.
; WAITS: no.
; Entry: not 0 at $93 when the game is there. Exit: nothing.
    %at($C33B09, $C33BDD)
MenuWindowColoursSaveTwo:
    ldy.b menu_saved_second_sum
    beq .L1
    lda.l saved_games+4430
    bra .L2
.L1:
    tdc
.L2:
    ldx.w #$0020
    jsr.w MenuWindowColoursCopy
    jmp.w MenuSendColours

; @routine C3:3B1D MenuWindowColoursSaveThree
; WHAT IT DOES: Brings in the window colours for the box of the third saved game.
; HOW: As for the first, into palette 4.
; WAITS: no.
; Entry: not 0 at $95 when the game is there. Exit: nothing.
    %at($C33B1D, $C33BF1)
MenuWindowColoursSaveThree:
    ldy.b menu_saved_third_sum
    beq .L1
    lda.l saved_games+6990
    bra .L2
.L1:
    tdc
.L2:
    ldx.b zero_word
    jsr.w MenuWindowColoursCopy
    jmp.w MenuSendColours

; @routine C3:3B30 MenuWindowTilesDescribe
; WHAT IT DOES: Describes the transfer of a window design's tiles: $400 bytes from bank $ED.
; HOW: The designs lie $380 bytes apart from ED:0000 on; the product is made by adding, with
; the count at $E0 going down.
; WAITS: no.
; Entry: A's low four bits are the design. Exit: nothing; source at $16, bank at $18, length at $12.
    %at($C33B30, $C33C04)
MenuWindowTilesDescribe:
    and.b #$0F
    sta.b menu_scratch_byte_1
    stz.b menu_scratch_byte_2
    ldy.w #$0000
    sty.b menu_send_first_from
    lda.b #$ED
    sta.b menu_send_first_from+2
    rep #$20
    tdc
.L1:
    ldy.b menu_scratch_byte_1
    beq .L2
    clc
    adc.w #$0380
    dec.b menu_scratch_byte_1
    bra .L1
.L2:
    clc
    adc.b menu_send_first_from
    sta.b menu_send_first_from
    sep #$20
    ldy.w #$0400
    sty.b menu_send_first_size
    rts

; @routine C3:3B5B MenuWindowColoursCopy
; WHAT IT DOES: Copies the seven colours of a window design into the copy of colour memory.
; HOW: The player's colours are at $1D57, 14 bytes to a design; the address is made by adding,
; with the count at $E0 going down, and used through the pointer at $E7. Colour 0 of the
; palette is left as it is.
; WAITS: no.
; Entry: A's low four bits are the design, X the palette's offset from $7E:30C9. Exit: X 14
; further on.
    %at($C33B5B, $C33C2F)
MenuWindowColoursCopy:
    and.b #$0F
    sta.b menu_scratch_byte_1
    phx
    lda.b #$00
    sta.b menu_scratch_bank_1
    stz.b menu_scratch_byte_2
    rep #$20
    lda.w #$1D57
.L1:
    ldy.b menu_scratch_byte_1
    beq .L2
    clc
    adc.w #$000E
    dec.b menu_scratch_byte_1
    bra .L1
.L2:
    sta.b menu_scratch_address_1
    sep #$20
    ldy.b zero_word
    plx
.L3:
    lda.b [menu_scratch_address_1],y
    sta.l colosseum_arena_colours+2,x
    iny
    inx
    cpy.w #$000E
    bne .L3
    rts
