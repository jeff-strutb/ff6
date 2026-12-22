; The lists of lores and rages on the skills screen.

; @routine C3:51F9 MenuLoreDraw
; WHAT IT DOES: Draws the list of lores with its heading.
; HOW: Clears layer 1's first map, writes the lines, then the heading.
; WAITS: for the part of a line outside the picture.
; Entry: carry, without effect. Exit: nothing.
    %at($C351F9, $C358C8)
MenuLoreDraw:
    jsr.w MenuClearLayer1
    jsr.w MenuLoreLines
    lda.b #$2C
    sta.b menu_text_attribute
    ldy.w #ver($5C91,$62EE)
if !JP == 0
    jsr.w MenuTextHere
else
    jsr.w MenuFrameTilesOrText
endif
    jsr.w MenuStatusPortraitStart
    jmp.w MenuAskLayer3Second

; @routine C3:520F MenuLoreList
; WHAT IT DOES: Lists the lores the party knows.
; HOW: 24 bits from $1D29 become 24 entries at $7E:9D89, the lore's number or $FF.
; WAITS: no.
; Entry: carry, which is only turned through the bytes and lost. Exit: nothing.
    %at($C3520F, $C358DE)
MenuLoreList:
    ldx.w #$9D89
    stx.w WMADDL
    ldx.b zero_word
    stz.b menu_scratch_byte_1
.L1:
    ldy.w #$0008
    lda.w lores_known,x
.L2:
    ror a
    pha
    bcc .L3
    lda.b menu_scratch_byte_1
    sta.w WMDATA
    bra .L4
.L3:
    lda.b #$FF
    sta.w WMDATA
.L4:
    inc.b menu_scratch_byte_1
    pla
    dey
    bne .L2
    inx
    cpx.w #$0003
    bne .L1
    rts

; @routine C3:523C MenuLoreLines
; WHAT IT DOES: Writes the lines of the lore list that are on the screen.
; HOW: Eight lines, Japanese nine.
; WAITS: for the part of a line outside the picture.
; Entry: carry, without effect; the first row at $4A. Exit: nothing.
    %at($C3523C, $C3590B)
MenuLoreLines:
    jsr.w MenuLoreList
    jsr.w MenuListFirstRow
    ldy.w #ver($0008,$0009)
.L1:
    phy
    jsr.w MenuLoreLine
    lda.b menu_scratch_row
    inc a
    inc a
    and.b #$1F
    sta.b menu_scratch_row
    ply
    dey
    bne .L1
    rts

; @routine C3:5256 MenuLoreLine
; WHAT IT DOES: Writes one line of the lore list: one lore, Japanese two.
; HOW: White, with the names' table set before each.
; WAITS: for the part of a line outside the picture.
; Entry: the entry at $E5, the map row at $E6. Exit: nothing.
    %at($C35256, $C35925)
MenuLoreLine:
    lda.b #$20
    sta.b menu_text_attribute
    jsr.w MenuLoreNames
    ldx.w #$0003
    jsr.w MenuLoreEntry
    inc.b menu_scratch_entry
if !JP
    jsr.w MenuLoreNames
    ldx.w #$0011
    jsr.w MenuLoreEntry
    inc.b menu_scratch_entry
endif
    rts

; @routine C3:5266 MenuLoreNames
; WHAT IT DOES: Chooses the table of lore names for the name writer.
; HOW: Letters to a name at $EB, the table's pointer at $EF.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C35266, $C35940)
MenuLoreNames:
    ldy.w #ver($000A,$0008)
    sty.b menu_scratch_address_2
    ldy.w #ver($F9FD,$77B6)
    sty.b menu_scratch_address_3
if !JP == 0
    lda.b #$E6
else
    lda.b #$ED
endif
    sta.b menu_scratch_word_1
    rts

; @routine C3:5275 MenuLoreEntry
; WHAT IT DOES: Writes one lore with what it costs, or blanks if it is not known.
; HOW: The lores are the attacks from $8B on. Name, dots and three digits are put together at
; $7E:9E89.
; WAITS: for the part of a line outside the picture.
; Entry: X is the column; the entry at $E5, the map row at $E6. Exit: nothing.
    %at($C35275, $C3594F)
MenuLoreEntry:
    lda.b menu_scratch_row
if !JP == 0
    inc a
endif
    jsr.w MenuMapPlace
    rep #$20
    txa
    sta.l menu_built_text
    sep #$20
    tdc
    lda.b menu_scratch_entry
    tax
    lda.l menu_list_entries,x
    cmp.b #$FF
    beq .L1
    lda.b menu_scratch_entry
    jsr.w MenuBuildName
    ldx.w #ver($9E95,$9E93)
    stx.w WMADDL
    lda.b #$C7
    sta.w WMDATA
    lda.b menu_scratch_entry
    clc
    adc.b #$8B
    jsr.w MenuAttackCost
    jsr.w MenuNumberByte
    lda.b menu_digits
    sta.w WMDATA
    lda.b menu_digits+1
    sta.w WMDATA
    lda.b menu_digits+2
    sta.w WMDATA
    stz.w WMDATA
    jmp.w MenuBuiltText
.L1:
    ldy.w #ver($000E,$000C)
    ldx.w #$9E8B
    stx.w WMADDL
    lda.b #$FF
.L2:
    sta.w WMDATA
    dey
    bne .L2
    stz.w WMDATA
    jmp.w MenuBuiltText

; @routine C3:5391 MenuRageDraw
; WHAT IT DOES: Draws the list of rages with its heading.
; HOW: As MenuLoreDraw.
; WAITS: for the part of a line outside the picture.
; Entry: carry, without effect. Exit: nothing.
    %at($C35391, $C359EC)
MenuRageDraw:
    jsr.w MenuClearLayer1
    jsr.w MenuRageLines
    lda.b #$2C
    sta.b menu_text_attribute
    ldy.w #ver($5C98,$62F7)
if !JP == 0
    jsr.w MenuTextHere
else
    jsr.w MenuFrameTilesOrText
endif
    jsr.w MenuStatusPortraitStart
    jmp.w MenuAskLayer3Second

; @routine C3:53A7 MenuRageLines
; WHAT IT DOES: Writes the lines of the rage list that are on the screen.
; HOW: Nine lines in both versions, though only eight show in the US one.
; WAITS: for the part of a line outside the picture.
; Entry: carry, without effect; the first row at $4A. Exit: nothing.
    %at($C353A7, $C35A02)
MenuRageLines:
    jsr.w MenuRageList
    jsr.w MenuListFirstRow
    ldy.w #$0009
.L1:
    phy
    jsr.w MenuRageLine
    lda.b menu_scratch_row
    inc a
    inc a
    and.b #$1F
    sta.b menu_scratch_row
    ply
    dey
    bne .L1
    rts

; @routine C3:53C1 MenuRageList
; WHAT IT DOES: Lists the rages that are known.
; HOW: 256 bits from $1D2C become 256 entries at $7E:9D89. Rage 255 cannot be told from a gap.
; WAITS: no.
; Entry: carry, which is only turned through the bytes and lost. Exit: nothing.
    %at($C353C1, $C35A1C)
MenuRageList:
    ldx.w #$9D89
    stx.w WMADDL
    ldx.b zero_word
    stz.b menu_scratch_byte_1
.L1:
    ldy.w #$0008
    lda.w rages_known,x
.L2:
    ror a
    pha
    bcc .L3
    lda.b menu_scratch_byte_1
    sta.w WMDATA
    bra .L4
.L3:
    lda.b #$FF
    sta.w WMDATA
.L4:
    inc.b menu_scratch_byte_1
    pla
    dey
    bne .L2
    inx
    cpx.w #$0020
    bne .L1
    rts

; @routine C3:53EE MenuRageLine
; WHAT IT DOES: Writes one line of the rage list: two of them.
; HOW: White, with the names' table set before each.
; WAITS: for the part of a line outside the picture.
; Entry: the entry at $E5, the map row at $E6. Exit: nothing.
    %at($C353EE, $C35A49)
MenuRageLine:
    lda.b #$20
    sta.b menu_text_attribute
    jsr.w MenuMonsterNames
    ldx.w #$0005
    jsr.w MenuRageEntry
    inc.b menu_scratch_entry
    jsr.w MenuMonsterNames
    ldx.w #$0013
    jsr.w MenuRageEntry
    inc.b menu_scratch_entry
    rts

; @routine C3:5409 MenuMonsterNames
; WHAT IT DOES: Chooses the table of monster names for the name writer.
; HOW: Letters to a name at $EB, the table's pointer at $EF.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C35409, $C35A64)
MenuMonsterNames:
    ldy.w #ver($000A,$0008)
    sty.b menu_scratch_address_2
    ldy.w #ver($C050,$C800)
    sty.b menu_scratch_address_3
    lda.b #$CF
    sta.b menu_scratch_word_1
    rts

; @routine C3:5418 MenuRageEntry
; WHAT IT DOES: Writes one rage, which has its monster's name, or blanks if it is not known.
; HOW: The entry's number is the monster's.
; WAITS: for the part of a line outside the picture.
; Entry: X is the column; the entry at $E5, the map row at $E6. Exit: nothing.
    %at($C35418, $C35A73)
MenuRageEntry:
    lda.b menu_scratch_row
if !JP == 0
    inc a
endif
    jsr.w MenuMapPlace
    rep #$20
    txa
    sta.l menu_built_text
    sep #$20
    tdc
    lda.b menu_scratch_entry
    tax
    lda.l menu_list_entries,x
    cmp.b #$FF
    beq .L1
    lda.b menu_scratch_entry
    jsr.w MenuBuildName
    jmp.w MenuBuiltText
.L1:
    ldy.w #ver($000A,$0008)
    ldx.w #$9E8B
    stx.w WMADDL
    lda.b #$FF
.L2:
    sta.w WMDATA
    dey
    bne .L2
    stz.w WMDATA
    jmp.w MenuBuiltText
