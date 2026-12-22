; The list of rare items, those kept as bits and not in the bag.

; @routine C3:838B MenuRareListShow
; WHAT IT DOES: Makes the list of rare items and draws it.
; HOW: Wipes the first tile map, turns the bits into a list of numbers, draws ten rows.
; WAITS: for the part of a line outside the picture.
; Entry: carry as the caller has it. Exit: nothing.
    %at($C3838B, $C38B0C)
MenuRareListShow:
    jsr.w MenuClearLayer1
    jsr.w MenuRareListMake
    jmp.w MenuRareListDraw

; @routine C3:8394 MenuRareListMake
; WHAT IT DOES: Lists the numbers of the rare items the party has.
; HOW: One bit for each item in the four bytes at $1EBA, lowest first; the numbers go to $7E:9D89, $FF
; behind them. The US version has 20 such items and drops the last byte: it masks it as if to
; keep four bits, but stores 0. The Japanese version keeps 30.
; WAITS: no.
; Entry: carry as the caller has it, which changes nothing. Exit: nothing.
    %at($C38394, $C38B15)
MenuRareListMake:
    ldx.w #$9D89
    stx.w WMADDL
    ldy.w #ver($0014,$0021)
    lda.b #$FF
.L1:
    sta.w WMDATA
    dey
    bne .L1
    ldx.w #$9D89
    stx.w WMADDL
    ldx.w rare_items_held
    stx.b menu_scratch_address_3
    lda.w rare_items_held+2
    sta.b menu_scratch_word_1
    lda.w rare_items_held+3
if !JP == 0
    and.b #$0F
    stz.b menu_scratch_word_1+1
else
    and.b #$3F
    sta.b menu_scratch_word_1+1
endif
    tdc
    sta.b menu_scratch_byte_1
    tax
    lda.b #$04
    sta.b menu_scratch_byte_2
.L2:
    ldy.w #$0008
    lda.b menu_scratch_address_3,x
.L3:
    ror a
    pha
    bcc .L4
    lda.b menu_scratch_byte_1
    sta.w WMDATA
.L4:
    inc.b menu_scratch_byte_1
    pla
    dey
    bne .L3
    inx
    dec.b menu_scratch_byte_2
    bne .L2
    rts

; @routine C3:83DE MenuRareListDraw
; WHAT IT DOES: Draws the ten rows of the list of rare items.
; HOW: The first line comes from the common routine, the entries begin at 0.
; WAITS: for the part of a line outside the picture.
; Entry: the list at $7E:9D89. Exit: nothing.
    %at($C383DE, $C38B5F)
MenuRareListDraw:
    jsr.w MenuListFirstRow
    stz.b menu_scratch_entry
    ldy.w #$000A
.L1:
    phy
    jsr.w MenuRareListRow
    lda.b menu_scratch_row
    inc a
    inc a
    and.b #$1F
    sta.b menu_scratch_row
    ply
    dey
    bne .L1
    rts

; @routine C3:841B MenuRareListRow
; WHAT IT DOES: Draws one row of rare items: two names, in the Japanese version three.
; HOW: Each name at its own column; the entry number at $E5 goes on by one each time.
; WAITS: for the part of a line outside the picture.
; Entry: $E5 is the first entry, $E6 the line. Exit: nothing.
    %at($C3841B, $C38B9C)
MenuRareListRow:
    lda.b #$20
    sta.b menu_text_attribute
    jsr.w MenuRareNamesTable
    ldx.w #$0003
    jsr.w MenuRareNameDraw
    inc.b menu_scratch_entry
    jsr.w MenuRareNamesTable
    ldx.w #ver($0011,$000C)
if !JP
    jsr.w MenuRareNameDraw
    inc.b menu_scratch_entry
    jsr.w MenuRareNamesTable
    ldx.w #$0015
endif
    jsr.w MenuRareNameDraw
    inc.b menu_scratch_entry
    rts

; @routine C3:8436 MenuRareNamesTable
; WHAT IT DOES: Points at the names of the rare items.
; HOW: The length of a name at $EB, the table's address at $EF.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C38436, $C38BC2)
MenuRareNamesTable:
    ldy.w #ver($000D,$0008)
    sty.b menu_scratch_address_2
    ldy.w #$FBA0
    sty.b menu_scratch_address_3
    lda.b #$CE
    sta.b menu_scratch_word_1
    rts

; @routine C3:8445 MenuRareNameDraw
; WHAT IT DOES: Draws the name of one entry of the list of rare items, or nothing at its end.
; HOW: Finds the place in the tile map, builds the text at $7E:9E89 and writes it.
; WAITS: for the part of a line outside the picture.
; Entry: X is the column; $E5 the entry, $E6 the line. Exit: nothing.
    %at($C38445, $C38BD1)
MenuRareNameDraw:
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
    jsr.w MenuBuildName
    jmp.w MenuBuiltText
.L1:
    rts

; @routine C3:8467 MenuBuildName
; WHAT IT DOES: Takes a name out of a table of names of one length, as text to be written.
; HOW: Number times length gives the place; the letters go behind the place word at $7E:9E89, with a 0
; at the end.
; WAITS: for the part of a line outside the picture.
; Entry: A is the number; $EB the length, $EF the table's address. Exit: nothing.
    %at($C38467, $C38BF2)
MenuBuildName:
    pha
    ldx.w #$9E8B
    stx.w WMADDL
.L1:
    lda.w HVBJOY
    and.b #$40
    beq .L1
    pla
    sta.w M7A
    stz.w M7A
    tdc
    lda.b menu_scratch_address_2
    sta.w M7B
    sta.w M7B
    ldy.w MPYL
    ldx.b menu_scratch_address_2
.L2:
    lda.b [menu_scratch_address_3],y
    sta.w WMDATA
    iny
    dex
    bne .L2
    stz.w WMDATA
    rts
