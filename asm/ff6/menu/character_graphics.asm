; The characters in the menu: colours and tiles of their portraits and of their map figures.

; @routine C3:6771 MenuNamePortraitTiles
; WHAT IT DOES: Sends the portrait of the character being named to video memory, in the place of the
; first party member's.
; HOW: The portrait's number is the second byte of the record; a table has where its tiles lie. To
; word address $2600.
; WAITS: no; the screen is off.
; Entry: the character's record at $67. Exit: nothing.
    %at($C36771, $C36E98)
MenuNamePortraitTiles:
    ldy.b menu_member_record
    tdc
    lda.w zero_word+1,y
    rep #$20
    asl a
    tax
    lda.w #$2600
    sta.w VMADDL
    lda.l portrait_tile_offsets,x
    tax
    jsr.w MenuSendPortrait
    sep #$20
    rts

; @routine C3:678C MenuNamePortraitColours
; WHAT IT DOES: Takes the colours for the portrait of the character being named.
; HOW: A table turns the portrait's number into that of its colours. They go into the first place of
; the palette's copy at $7E:3149.
; WAITS: no.
; Entry: the character's record at $67. Exit: nothing.
    %at($C3678C, $C36EB3)
MenuNamePortraitColours:
    lda.b #$10
    sta.b menu_scratch_byte_4
    ldy.b menu_member_record
    tdc
    lda.w zero_word+1,y
    tax
    lda.l portrait_palette_numbers,x
    rep #$20
    asl a
    asl a
    asl a
    asl a
    asl a
    tax
    ldy.b zero_word
.L1:
    rep #$20
    phx
    lda.l portrait_palettes,x
    tyx
    sta.l menu_portrait_colours,x
    sep #$20
    plx
    inx
    inx
    iny
    iny
    dec.b menu_scratch_byte_4
    bne .L1
    sep #$20
    rts

; @routine C3:6C09 MenuPartyPortraitColours
; WHAT IT DOES: Takes the colours for the portraits of all four party members.
; HOW: 16 colours each into the copy of the palette at $7E:3149. An imp has portrait 15; character 1
; always has his own, whatever the second byte of his record says; the others go by that byte. An
; empty place in the party has record 0 and gets whatever that leads to.
; WAITS: no.
; Entry: the members' records at $6D. Exit: X is 8.
    %at($C36C09, $C3739D)
MenuPartyPortraitColours:
    ldx.b zero_word
    txy
.L1:
    rep #$20
    lda.b menu_member_records,x
    phx
    phy
    tay
    tdc
    sep #$20
    lda.b #$10
    sta.b menu_scratch_byte_4
    lda.w menu_send_first_to,y
    and.b #$20
    beq .L2
    lda.b #$0F
    bra .L3
.L2:
    tdc
    lda.w zero_word,y
    cmp.b #$01
    beq .L3
    lda.w zero_word+1,y
.L3:
    tax
    lda.l portrait_palette_numbers,x
    rep #$20
    asl a
    asl a
    asl a
    asl a
    asl a
    tax
    ply
.L4:
    rep #$20
    phx
    lda.l portrait_palettes,x
    tyx
    sta.l menu_portrait_colours,x
    sep #$20
    plx
    inx
    inx
    iny
    iny
    dec.b menu_scratch_byte_4
    bne .L4
    plx
    inx
    inx
    cpx.w #$0008
    bne .L1
    sep #$20
    rts

; @routine C3:6CE9 MenuLoadFigures
; WHAT IT DOES: Sends one standing picture of each of 22 map figures to video memory.
; HOW: A figure is two tiles wide and three high. Its first two rows go one below the other in video
; memory ($100 words further on), which makes one large sprite; the third goes beside the first, with
; an empty row below it, which makes the other. Each figure has its place in the table at CF:F8E5, and
; its tiles' bank and address in the words at CF:F911 and CF:F913.
; WAITS: no; the screen is off.
; Entry: nothing. Exit: Y is the video address of the last empty row.
    %at($C36CE9, $C3747D)
MenuLoadFigures:
    tdc
    tax
.L1:
    phx
    rep #$20
    lda.l figure_tile_places,x
    sta.b menu_scratch_word_2
    txa
    asl a
    tax
    lda.l figure_tile_sources+2,x
    sta.b menu_scratch_address_1
    lda.l figure_tile_sources,x
    sta.b menu_scratch_bank_1
    ldx.b zero_word
.L2:
    lda.l figure_row_offsets,x
    sta.b menu_scratch_address_3
    jsr.w MenuSendTwoTiles
    lda.b menu_scratch_word_2
    clc
    adc.w #$0100
    sta.b menu_scratch_word_2
    inx
    inx
    cpx.w #$0004
    bne .L2
    lda.b menu_scratch_word_2
    sec
    sbc.w #$01E0
    sta.b menu_scratch_word_2
    lda.l figure_row_offsets,x
    sta.b menu_scratch_address_3
    jsr.w MenuSendTwoTiles
    lda.b menu_scratch_word_2
    clc
    adc.w #$0100
    sta.b menu_scratch_word_2
    jsr.w MenuClearTwoTiles
    plx
    inx
    inx
    cpx.w #$002C
    bne .L1
    sep #$20
    rts

; @routine C3:6D44 MenuSendTwoTiles
; WHAT IT DOES: Sends two sprite tiles of a map figure to video memory.
; HOW: 32 words from the figure's 24-bit address at $E7 plus the row's offset at $EF, to the video
; address at $F3. A jump to the next instruction in the middle does nothing.
; WAITS: no.
; Entry: as above. Exit: the source address at $EB.
    %at($C36D44, $C374D8)
MenuSendTwoTiles:
    clc
    lda.b menu_scratch_address_3
    adc.b menu_scratch_address_1
    sta.b menu_scratch_address_2
    tdc
    adc.b menu_scratch_bank_1
    sta.b menu_scratch_bank_2
    ldy.b menu_scratch_word_2
    sty.w VMADDL
    jmp.w .L1
.L1:
    ldy.b zero_word
.L2:
    lda.b [menu_scratch_address_2],y
    sta.w VMDATAL
    iny
    iny
    cpy.w #$0040
    bne .L2
    rts

; @routine C3:6D67 MenuClearTwoTiles
; WHAT IT DOES: Makes two sprite tiles in video memory empty.
; HOW: 32 words of 0 to the video address at $F3, counted at $E7.
; WAITS: no.
; Entry: the address at $F3. Exit: Y is that address.
    %at($C36D67, $C374FB)
MenuClearTwoTiles:
    ldy.b menu_scratch_word_2
    sty.w VMADDL
    lda.w #$0020
    sta.b menu_scratch_address_1
.L1:
    stz.w VMDATAL
    dec.b menu_scratch_address_1
    bne .L1
    rts

; @routine C3:6D79 MenuLoadShopFigures
; WHAT IT DOES: Sends the map figures for a shop to video memory, word address $3000: 32 tiles to each
; pair of characters.
; HOW: The table at C3:6E07 puts the tiles in the order of video memory, the one at C3:6E27 has each
; one's offset in the figures' graphics, $FFFF for an empty tile. A character's graphics take $16A0
; bytes; the picture chip multiplies that by the number of the pair's first character, and the table's
; offsets reach into the second one's. The original then adds a zero base to the address, which
; changes nothing.
; WAITS: no; the screen is off.
; Entry: nothing. Exit: nothing.
    %at($C36D79, $C3750D)
MenuLoadShopFigures:
    ldy.w #$3000
    sty.w VMADDL
    stz.b menu_scratch_byte_4
.L1:
    ldy.b zero_word
.L2:
    sep #$20
    tdc
    tyx
    lda.l shop_figure_tile_order,x
    asl a
    tax
    rep #$20
    lda.l shop_figure_tiles,x
    cmp.w #$FFFF
    beq .L4
    pha
    lda.w #$16A0
    sep #$20
    sta.w M7A
    xba
    sta.w M7A
    lda.b menu_scratch_byte_4
    sta.w M7B
    sta.w M7B
    rep #$20
    pla
    clc
    adc.w MPYL
    sta.b menu_scratch_address_2
    sep #$20
    lda.w MPYH
    adc.b #$D5
    sta.b menu_scratch_bank_2
    rep #$21
    lda.b menu_scratch_address_2
    adc.w #$0000
    sta.b menu_scratch_address_2
    sep #$20
    lda.b menu_scratch_bank_2
    adc.b #$00
    sta.b menu_scratch_bank_2
    rep #$20
    phy
    jsr.w MenuSendTile
    ply
.L3:
    iny
    cpy.w #$0020
    bne .L2
    sep #$20
    inc.b menu_scratch_byte_4
    inc.b menu_scratch_byte_4
    lda.b menu_scratch_byte_4
    cmp.b #$10
    bne .L1
    rts
.L4:
    lda.w #$0010
    sta.b menu_scratch_address_1
.L5:
    stz.w VMDATAL
    dec.b menu_scratch_address_1
    bne .L5
    bra .L3
