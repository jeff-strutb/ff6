; The monster on the colosseum's screen: its tiles, its place on the ground and its colours.

; @routine C3:AF00 MenuMonsterMap
; WHAT IT DOES: Lays the monster's tiles into the first layer's tile map.
; HOW: A square of 8 or 16 tiles a side, numbered on from tile 1 of palette 3, from the place at $91.
; WAITS: no.
; Entry: $91 is the place in work RAM, $99 the stencil's bytes. Exit: the carry
; of the last step down, false for every place the picture has.
    %at($C3AF00, $C3B86D)
MenuMonsterMap:
    ldx.b menu_saved_first_sum
    stx.b menu_scratch_bank_2
    lda.b menu_screen_value_1
    cmp.b #$08
    beq .L1
    ldx.w #$0010
    stx.b menu_scratch_word_1
    ldx.w #$0010
    stx.b menu_scratch_byte_1
    bra .L2
.L1:
    ldx.w #$0008
    stx.b menu_scratch_word_1
    stx.b menu_scratch_byte_1
.L2:
    lda.b #$7E
    sta.b menu_scratch_address_3
    rep #$20
    lda.w #$2C01
    sta.b menu_scratch_address_1
.L3:
    ldx.b menu_scratch_byte_1
    ldy.b zero_word
.L4:
    lda.b menu_scratch_address_1
    sta.b [menu_scratch_bank_2],y
    iny
    iny
    inc.b menu_scratch_address_1
    dex
    bne .L4
    lda.b menu_scratch_bank_2
    clc
    adc.w #$0040
    sta.b menu_scratch_bank_2
    dec.b menu_scratch_word_1
    bne .L3
    sep #$20
    rts

; @routine C3:AF46 MenuMonsterSend
; WHAT IT DOES: Finds the match for the item bet and sends the monster's tiles to video memory.
; HOW: Five bytes for each monster at D2:7000: the tiles' place (its top bit: tiles of three planes
; instead of four), the two bytes of the colours with bit 7 of the first for a large picture and bit 6
; as the stencil's ninth bit, and the stencil's number. Goes through the stencil bit by bit, sending
; the next tile for a 1 and an empty one for a 0, from $5010 on. Then works out where the picture
; stands and sets its colours.
; WAITS: no.
; Entry: $0205 is the item bet. Exit: $91 is the picture's place, $99 the stencil's bytes.
    %at($C3AF46, $C3B8B3)
MenuMonsterSend:
    jsr.w MenuColosseumMatch
    lda.w menu_next_operand
    sta.w WRMPYA
    lda.b #$05
    sta.w WRMPYB
    ldy.w #$5010
    sty.w VMADDL
    nop
    nop
    ldx.w RDMPYL
    lda.l enemy_pictures,x
    sta.b menu_scratch_address_1
    lda.l enemy_pictures+1,x
    sta.b menu_scratch_address_1+1
    lda.l enemy_pictures+2,x
    sta.b menu_scratch_word_1+1
    lda.l enemy_pictures+3,x
    sta.b menu_scratch_word_1
    lda.l enemy_pictures+4,x
    sta.b menu_scratch_bank_1
    lda.b menu_scratch_address_1+1
    bmi .L1
    stz.b menu_scratch_byte_6
    bra .L2
.L1:
    lda.b #$01
    sta.b menu_scratch_byte_6
    lda.b #$80
    trb.b menu_scratch_address_1+1
.L2:
    lda.b #$E9
    sta.b menu_digits
    rep #$20
    lda.w #$7000
    sta.b menu_scratch_word_3
    lda.b menu_scratch_address_1
    sta.b menu_digits+2
    stz.b menu_digits+4
    asl.b menu_digits+2
    rol.b menu_digits+4
    asl.b menu_digits+2
    rol.b menu_digits+4
    asl.b menu_digits+2
    rol.b menu_digits+4
    clc
    lda.b menu_digits+2
    adc.b menu_scratch_word_3
    sta.b menu_scratch_word_3
    lda.b menu_digits+4
    adc.b menu_digits
    sta.b menu_digits
    ldx.b zero_word
    sep #$20
    lda.b menu_scratch_word_1+1
    bmi .L3
    ldy.w #$A820
    sty.b menu_scratch_byte_4
    lda.b #$08
    bra .L4
.L3:
    ldy.w #$A822
    sty.b menu_scratch_byte_4
    lda.b #$20
.L4:
    sta.b menu_scratch_row
    sta.b menu_screen_value_1
    lda.b #$D2
    sta.b menu_scratch_entry
    lda.b menu_scratch_word_1+1
    and.b #$40
    rol a
    rol a
    rol a
    sta.b menu_scratch_bank_1+1
    lda.b menu_scratch_word_1+1
    bmi .L5
    rep #$20
    lda.b menu_scratch_bank_1
    asl a
    asl a
    asl a
    bra .L6
.L5:
    rep #$20
    lda.b menu_scratch_bank_1
    asl a
    asl a
    asl a
    asl a
    asl a
.L6:
    clc
    adc.b [menu_scratch_byte_4]
    sta.b menu_scratch_byte_1
    sep #$20
    lda.b #$D2
    sta.b menu_scratch_byte_3
.L7:
    ldy.w #$0008
    phx
    tdc
    lda.b menu_scratch_row
    tax
    lda.b [menu_scratch_byte_1]
    sta.l monster_stencil_base,x
    plx
.L8:
    clc
    phy
    rol a
    pha
    bcc .L9
    jsr.w MenuMonsterTile
    bra .L10
.L9:
    jsr.w MenuTileEmpty
.L10:
    pla
    ply
    dey
    bne .L8
    rep #$20
    inc.b menu_scratch_byte_1
    sep #$20
    dec.b menu_scratch_row
    bne .L7
    jsr.w MenuMonsterPlace
    jmp.w MenuMonsterColours

; @routine C3:B033 MenuMonsterPlace
; WHAT IT DOES: Works out where on the tile map the monster's picture goes, so that it stands on the
; ground and in the middle.
; HOW: Counts the empty rows at the bottom, $E0, and the empty columns at the right, $E4; each pair of
; columns moves it a tile to the right. For a large picture only the right half's columns count. A
; byte for each monster at EC:E800 then chooses how high it stands. In a small picture the original
; compares the wrong register at the end of the row count, so only a row with something in it ends it;
; every picture has one.
; WAITS: no.
; Entry: the stencil at $7E:9D89, $99 its bytes. Exit: $91 is the place.
    %at($C3B033, $C3B9A0)
MenuMonsterPlace:
    stz.b menu_scratch_byte_1
    stz.b menu_scratch_byte_5
    stz.b menu_scratch_entry
    stz.b menu_scratch_byte_4
    ldx.b zero_word
    lda.b menu_screen_value_1
    cmp.b #$08
    bne .L6
.L1:
    lda.l menu_list_entries,x
    bne .L2
    inc.b menu_scratch_byte_1
    inx
    cmp.b #$08
    bne .L1
.L2:
    ldx.b zero_word
.L3:
    lda.l menu_list_entries,x
    ora.b menu_scratch_byte_4
    sta.b menu_scratch_byte_4
    inx
    cpx.w #$0008
    bne .L3
.L4:
    ror.b menu_scratch_byte_4
    bcs .L5
    inc.b menu_scratch_byte_5
    bra .L4
.L5:
    lsr.b menu_scratch_byte_5
    asl.b menu_scratch_byte_5
    rep #$21
    lda.b menu_scratch_byte_5
    adc.w #$3A51
    sta.b menu_scratch_address_1
    sep #$20
    bra .L11
.L6:
    lda.l menu_list_entries,x
    ora.l menu_counted_list,x
    bne .L7
    inc.b menu_scratch_byte_1
    inx
    inx
    cpx.w #$0020
    bne .L6
.L7:
    ldx.b zero_word
.L8:
    lda.l menu_list_entries,x
    ora.b menu_scratch_byte_4
    sta.b menu_scratch_byte_4
    inx
    inx
    cpx.w #$0020
    bne .L8
.L9:
    ror.b menu_scratch_byte_4
    bcs .L10
    inc.b menu_scratch_byte_5
    bra .L9
.L10:
    lsr.b menu_scratch_byte_5
    asl.b menu_scratch_byte_5
    rep #$21
    lda.b menu_scratch_byte_5
    adc.w #$3849
    sta.b menu_scratch_address_1
    sep #$20
.L11:
    jmp.w .L12
.L12:
    tdc
    lda.w menu_next_operand
    tax
    lda.l size_placed_step_choice,x
    rep #$20
    asl a
    tax
    sep #$20
    jmp.w (MenuMonsterPlaceTable,x)

; @routine C3:B0D3 MenuMonsterFloats
; WHAT IT DOES: Places a monster that floats: three rows above the corner, whatever is empty below it.
; HOW: Takes three rows of the tile map from the place at $E7.
; WAITS: no.
; Entry: $E7 is the place. Exit: $91 is the final place.
    %at($C3B0D3, $C3BA40)
MenuMonsterFloats:
    stz.b menu_scratch_byte_1
    rep #$20
    lda.b menu_scratch_address_1
    sec
    sbc.w #$00C0
    sta.b menu_saved_first_sum
    sep #$20
    rts

; @routine C3:B0E2 MenuMonsterRowHigher
; WHAT IT DOES: Places a monster one row higher than the ground.
; HOW: One less of the empty rows is made up for, never less than none.
; WAITS: no.
; Entry: $E0 is the empty rows, $E7 the place. Exit: $91 is the final place.
    %at($C3B0E2, $C3BA4F)
MenuMonsterRowHigher:
    dec.b menu_scratch_byte_1
    bpl .L1
    stz.b menu_scratch_byte_1
.L1:
    bra MenuMonsterStands

; @routine C3:B0EA MenuMonsterRowLower
; WHAT IT DOES: Places a monster one row lower than the ground.
; HOW: One more row is made up for.
; WAITS: no.
; Entry: $E0 is the empty rows, $E7 the place. Exit: $91 is the final place.
    %at($C3B0EA, $C3BA57)
MenuMonsterRowLower:
    inc.b menu_scratch_byte_1
    bra MenuMonsterStands

; @routine C3:B0EE MenuMonsterThreeRowsHigher
; WHAT IT DOES: Places a monster three rows higher than the ground.
; HOW: Three less of the empty rows are made up for, never less than none.
; WAITS: no.
; Entry: $E0 is the empty rows, $E7 the place. Exit: $91 is the final place.
    %at($C3B0EE, $C3BA5B)
MenuMonsterThreeRowsHigher:
    dec.b menu_scratch_byte_1
    dec.b menu_scratch_byte_1
    dec.b menu_scratch_byte_1
    bpl MenuMonsterStands
    stz.b menu_scratch_byte_1

; @routine C3:B0F8 MenuMonsterStands
; WHAT IT DOES: Places a monster so that its lowest row with something in it stands on the ground.
; HOW: Moves the place down by as many rows of the tile map as $E0 says.
; WAITS: no.
; Entry: $E0 is the rows, $E7 the place. Exit: $91 is the final place.
    %at($C3B0F8, $C3BA65)
MenuMonsterStands:
    tdc
    lda.b menu_scratch_byte_1
    rep #$21
    asl a
    asl a
    asl a
    asl a
    asl a
    asl a
    adc.b menu_scratch_address_1
    sta.b menu_saved_first_sum
    sep #$20
    rts

; @routine C3:B10A MenuTileEmpty
; WHAT IT DOES: Sends one empty tile to video memory.
; HOW: 16 words of 0.
; WAITS: no.
; Entry: the video memory address is set. Exit: nothing.
    %at($C3B10A, $C3BA77)
MenuTileEmpty:
    ldy.w #$0010
    sty.b menu_scratch_byte_4
    rep #$20
    ldy.b zero_word
.L1:
    stz.w VMDATAL
    iny
    cpy.b menu_scratch_byte_4
    bne .L1
    sep #$20
    rts

; @routine C3:B11E MenuMonsterTile
; WHAT IT DOES: Sends one tile of the monster to video memory.
; HOW: A tile of four planes is 16 words. One of three planes is 8 words and 8 bytes, each byte sent
; as a word so that the fourth plane is empty.
; WAITS: no.
; Entry: X is the tile's offset from the pointer at $F5; $FF is not 0 for three planes. Exit: X is the
; next tile's offset.
    %at($C3B11E, $C3BA8B)
MenuMonsterTile:
    lda.b menu_scratch_byte_6
    bne .L1
    ldy.w #$0010
    sty.b menu_scratch_byte_4
    bra MenuMonsterTileWords
.L1:
    ldy.w #$0008
    sty.b menu_scratch_byte_4
    jsr.w MenuMonsterTileWords
    txy
    ldx.w #$0008
    tdc
.L2:
    lda.b [menu_scratch_word_3],y
    rep #$20
    sta.w VMDATAL
    sep #$20
    iny
    dex
    bne .L2
    tyx
    rts

; @routine C3:B145 MenuMonsterTileWords
; WHAT IT DOES: Sends words of the monster's tiles to video memory.
; HOW: As many as $E3 says, from the pointer at $F5.
; WAITS: no.
; Entry: X is the offset. Exit: X is the offset after the last word.
    %at($C3B145, $C3BAB2)
MenuMonsterTileWords:
    txy
    ldx.b zero_word
    rep #$20
.L1:
    lda.b [menu_scratch_word_3],y
    sta.w VMDATAL
    iny
    iny
    inx
    cpx.b menu_scratch_byte_4
    bne .L1
    sep #$20
    tyx
    rts

; @routine C3:B15A MenuMonsterColours
; WHAT IT DOES: Sets the monster's 16 colours.
; HOW: The low ten bits of the number at $F1, times 16, lead into the monsters' colours at D2:7820.
; 32 bytes go to the menu's colours at $7E:30A9.
; WAITS: no.
; Entry: $F1 and $F2 from the monster's record. Exit: nothing.
    %at($C3B15A, $C3BAC7)
MenuMonsterColours:
    rep #$20
    lda.b menu_scratch_word_1
    and.w #$03FF
    asl a
    asl a
    asl a
    asl a
    tax
    sep #$20
    ldy.w #$30A9
    sty.w WMADDL
    ldy.w #$0020
.L1:
    lda.l enemy_palette_colours,x
    sta.w WMDATA
    inx
    dey
    bne .L1
    rts

; The jump table of MenuMonsterPlace.
    %at($C3B0C9, $C3BA36)
MenuMonsterPlaceTable:
    dw lo16(MenuMonsterFloats)
    dw lo16(MenuMonsterStands)
    dw lo16(MenuMonsterRowHigher)
    dw lo16(MenuMonsterRowLower)
    dw lo16(MenuMonsterThreeRowsHigher)
