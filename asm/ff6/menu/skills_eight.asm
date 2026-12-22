; The skill lists of eight: SwdTech, Blitz with its buttons, and Dance.

; @routine C3:52D7 MenuSwordTechDraw
; WHAT IT DOES: Draws the list of sword skills with its heading.
; HOW: The US version writes the names from ROM; the Japanese one, where the player names them
; himself, has a routine of its own for that.
; WAITS: for the part of a line outside the picture.
; Entry: carry, without effect. Exit: nothing.
    %at($C352D7, $C359B0)
MenuSwordTechDraw:
    jsr.w MenuClearLayer1
    jsr.w MenuSwordTechList
if !JP == 0
    lda.b #$20
    sta.b menu_text_attribute
    jsr.w MenuSwordTechLines
else
    jsr.w MenuSmallSwordTechTiles
endif
    lda.b #$2C
    sta.b menu_text_attribute
    ldy.w #ver($5CB8,$631B)
if !JP == 0
    jsr.w MenuTextHere
else
    jsr.w MenuFrameTilesOrText
endif
    jsr.w MenuStatusPortraitStart
if !JP == 0
    jmp.w MenuAskLayer3Second
else
    jmp.w MenuAskLayer3Second
endif

if !JP == 0
; @routine C3:52F4 MenuSwordTechLines
; WHAT IT DOES: Writes the four lines of the list of sword skills.
; HOW: The list does not scroll, so the entries begin at 0.
; WAITS: for the part of a line outside the picture.
; Entry: nothing. Exit: nothing.
    %at($C352F4, $C352F4)
MenuSwordTechLines:
    jsr.w MenuListFirstRow
    inc.b menu_scratch_row
    stz.b menu_scratch_entry
    ldy.w #$0004
.L1:
    phy
    jsr.w MenuSwordTechLine
    lda.b menu_scratch_row
    inc a
    inc a
    inc a
    inc a
    and.b #$1F
    sta.b menu_scratch_row
    ply
    dey
    bne .L1
    rts
endif

if !JP == 0
; @routine C3:5311 MenuSwordTechLine
; WHAT IT DOES: Writes one line of the list: two sword skills.
; HOW: The names' table is set before each.
; WAITS: for the part of a line outside the picture.
; Entry: the entry at $E5, the map row at $E6. Exit: nothing.
    %at($C35311, $C35311)
MenuSwordTechLine:
    jsr.w MenuSwordTechNames
    ldx.w #$0003
    jsr.w MenuSwordTechEntry
    inc.b menu_scratch_entry
    jsr.w MenuSwordTechNames
    ldx.w #$0011
    jsr.w MenuSwordTechEntry
    inc.b menu_scratch_entry
    rts
endif

if !JP == 0
; @routine C3:5328 MenuSwordTechNames
; WHAT IT DOES: Chooses the table of the sword skills' names for the name writer.
; HOW: Twelve letters to a name at $EB, the table CF:3C40 at $EF.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C35328, $C35328)
MenuSwordTechNames:
    ldy.w #$000C
    sty.b menu_scratch_address_2
    ldy.w #$3C40
    sty.b menu_scratch_address_3
    lda.b #$CF
    sta.b menu_scratch_word_1
    rts
endif

if !JP == 0
; @routine C3:5337 MenuSwordTechEntry
; WHAT IT DOES: Writes one sword skill's name, or blanks if it is not known.
; HOW: The entry is the number of the name.
; WAITS: for the part of a line outside the picture.
; Entry: X is the column; the entry at $E5, the map row at $E6. Exit: nothing.
    %at($C35337, $C35337)
MenuSwordTechEntry:
    lda.b menu_scratch_row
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
    ldy.w #$000C
    ldx.w #$9E8B
    stx.w WMADDL
    lda.b #$FF
.L2:
    sta.w WMDATA
    dey
    bne .L2
    stz.w WMDATA
    jmp.w MenuBuiltText
endif

; @routine C3:536E MenuSwordTechList
; WHAT IT DOES: Lists the sword skills that are known.
; HOW: The eight bits of $1CF7 become eight entries at $7E:9D89, the number or $FF.
; WAITS: no.
; Entry: carry, which is only turned into the byte and lost. Exit: nothing.
    %at($C3536E, $C359C9)
MenuSwordTechList:
    ldx.w #$9D89
    stx.w WMADDL
    ldy.w #$0008
    stz.b menu_scratch_byte_1
    tdc
    lda.w sword_techniques_known
.L1:
    ror a
    pha
    bcc .L2
    lda.b menu_scratch_byte_1
    bra .L3
.L2:
    lda.b #$FF
.L3:
    sta.w WMDATA
    inc.b menu_scratch_byte_1
    pla
    dey
    bne .L1
    rts

; @routine C3:55D4 MenuBlitzDraw
; WHAT IT DOES: Draws the list of blitzes, as buttons to press, with its heading.
; HOW: Clears layer 1's first map, writes the lines, then the heading.
; WAITS: for the part of a line outside the picture.
; Entry: carry, without effect. Exit: nothing.
    %at($C355D4, $C35C2D)
MenuBlitzDraw:
    jsr.w MenuClearLayer1
    jsr.w MenuBlitzLines
    lda.b #$2C
    sta.b menu_text_attribute
    ldy.w #ver($5CB0,$6312)
if !JP == 0
    jsr.w MenuTextHere
else
    jsr.w MenuFrameTilesOrText
endif
    jsr.w MenuStatusPortraitStart
    jmp.w MenuAskLayer3Second

; @routine C3:55EA MenuBlitzLines
; WHAT IT DOES: Writes the four lines of the list of blitzes.
; HOW: The first is one row down, Japanese three.
; WAITS: for the part of a line outside the picture.
; Entry: carry, without effect. Exit: nothing.
    %at($C355EA, $C35C43)
MenuBlitzLines:
    jsr.w MenuBlitzList
    jsr.w MenuListFirstRow
    stz.b menu_scratch_entry
    inc.b menu_scratch_row
if !JP
    inc.b menu_scratch_row
    inc.b menu_scratch_row
endif
    ldy.w #$0004
.L1:
    phy
    jsr.w MenuBlitzLine
    lda.b menu_scratch_row
    inc a
    inc a
    inc a
    inc a
    and.b #$1F
    sta.b menu_scratch_row
    ply
    dey
    bne .L1
    rts

; @routine C3:560A MenuBlitzLine
; WHAT IT DOES: Writes one line of the list: two blitzes.
; HOW: The entry's number goes on after each.
; WAITS: for the part of a line outside the picture.
; Entry: the entry at $E5, the map row at $E6. Exit: nothing.
    %at($C3560A, $C35C67)
MenuBlitzLine:
    ldx.w #ver($0004,$0005)
    jsr.w MenuBlitzEntry
    inc.b menu_scratch_entry
    ldx.w #ver($0012,$0013)
    jsr.w MenuBlitzEntry
    inc.b menu_scratch_entry
    rts

; @routine C3:561B MenuBlitzList
; WHAT IT DOES: Lists the blitzes that are known.
; HOW: The eight bits of $1D28, by the common part.
; WAITS: no.
; Entry: carry, without effect. Exit: nothing.
    %at($C3561B, $C35C78)
MenuBlitzList:
    lda.w blitzes_known
    bra MenuListOfEight

; @routine C3:5620 MenuDanceList
; WHAT IT DOES: Lists the dances that are known.
; HOW: The eight bits of $1D4C, by the common part.
; WAITS: no.
; Entry: carry, without effect. Exit: nothing.
    %at($C35620, $C35C7D)
MenuDanceList:
    lda.w dances_known

; @routine C3:5623 MenuListOfEight
; WHAT IT DOES: Lists which of eight skills are known.
; HOW: Each bit becomes an entry at $7E:9D89, its number or $FF.
; WAITS: no.
; Entry: A is the bits; carry, which is only turned through them and lost. Exit: nothing.
    %at($C35623, $C35C80)
MenuListOfEight:
    ldx.w #$9D89
    stx.w WMADDL
    ldx.b zero_word
    ldy.w #$0008
.L1:
    ror a
    pha
    bcc .L2
    txa
    sta.w WMDATA
    bra .L3
.L2:
    lda.b #$FF
    sta.w WMDATA
.L3:
    inx
    pla
    dey
    bne .L1
    rts

; @routine C3:5643 MenuBlitzEntry
; WHAT IT DOES: Writes the buttons of one blitz, or blanks if it is not known.
; HOW: The buttons are whole tiles with attributes of their own, so they have their own writer.
; WAITS: for the part of a line outside the picture.
; Entry: X is the column; the entry at $E5, the map row at $E6. Exit: nothing.
    %at($C35643, $C35CA0)
MenuBlitzEntry:
    lda.b menu_scratch_row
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
    jsr.w MenuBlitzButtons
    ldy.w #$9E89
    sty.b menu_scratch_address_1
    lda.b #$7E
    sta.b menu_scratch_bank_1
    jmp.w MenuTilesWrite
.L1:
    ldy.w #$0008
    ldx.w #$9E8B
    stx.w WMADDL
    lda.b #$FF
.L2:
    sta.w WMDATA
    dey
    bne .L2
    stz.w WMDATA
    jmp.w MenuBuiltText

; @routine C3:5683 MenuBlitzButtons
; WHAT IT DOES: Puts the buttons of a blitz together as tiles.
; HOW: Twelve bytes to a blitz at C4:7A40; the first ten are codes, each with a tile word in the
; list C3:5C1C, 0 for nothing. A zero word ends the row at $7E:9E8B.
; WAITS: no.
; Entry: A is the blitz, its high byte 0. Exit: nothing.
    %at($C35683, $C35CE0)
MenuBlitzButtons:
    pha
    asl a
    asl a
    asl a
    sta.b menu_scratch_byte_1
    pla
    asl a
    asl a
    clc
    adc.b menu_scratch_byte_1
    tax
    ldy.w #$9E8B
    sty.w WMADDL
    ldy.w #$000A
.L1:
    phx
    lda.l blitz_codes,x
    asl a
    tax
    lda.l blitz_button_tiles,x
    sta.w WMDATA
    inx
    lda.l blitz_button_tiles,x
    sta.w WMDATA
    inx
    plx
    inx
    dey
    bne .L1
    stz.w WMDATA
    stz.w WMDATA
    rts

; @routine C3:56BC MenuTilesWrite
; WHAT IT DOES: Writes a row of tiles, with their attributes, into a tile map.
; HOW: Like the text writer, but whole words: the place in bank $7E first, then the tiles, ended
; by a word of 0.
; WAITS: no.
; Entry: the 24-bit pointer at $E7; it is left behind the place. Exit: nothing.
    %at($C356BC, $C35D19)
MenuTilesWrite:
    ldy.b zero_word
    rep #$20
    lda.b [menu_scratch_address_1]
    sta.b menu_scratch_address_2
    inc.b menu_scratch_address_1
    inc.b menu_scratch_address_1
    sep #$20
    lda.b #$7E
    sta.b menu_scratch_bank_2
.L1:
    rep #$20
    lda.b [menu_scratch_address_1],y
    beq .L2
    sta.b [menu_scratch_address_2],y
    sep #$20
    iny
    iny
    bra .L1
.L2:
    sep #$20
    rts

; @routine C3:5774 MenuDanceDraw
; WHAT IT DOES: Draws the list of dances with its heading.
; HOW: Clears layer 1's first map, writes the lines, then the heading.
; WAITS: for the part of a line outside the picture.
; Entry: carry, without effect. Exit: nothing.
    %at($C35774, $C35DD1)
MenuDanceDraw:
    jsr.w MenuClearLayer1
    jsr.w MenuDanceLines
    lda.b #$2C
    sta.b menu_text_attribute
    ldy.w #ver($5C9F,$6300)
if !JP == 0
    jsr.w MenuTextHere
else
    jsr.w MenuFrameTilesOrText
endif
    jsr.w MenuStatusPortraitStart
    jmp.w MenuAskLayer3Second

; @routine C3:578A MenuDanceLines
; WHAT IT DOES: Writes the four lines of the list of dances.
; HOW: The first is one row down, Japanese two.
; WAITS: for the part of a line outside the picture.
; Entry: carry, without effect. Exit: nothing.
    %at($C3578A, $C35DE7)
MenuDanceLines:
    jsr.w MenuDanceList
    jsr.w MenuListFirstRow
    inc.b menu_scratch_row
if !JP
    inc.b menu_scratch_row
endif
    stz.b menu_scratch_entry
    ldy.w #$0004
.L1:
    phy
    jsr.w MenuDanceLine
    lda.b menu_scratch_row
    inc a
    inc a
    inc a
    inc a
    and.b #$1F
    sta.b menu_scratch_row
    ply
    dey
    bne .L1
    rts

; @routine C3:57AA MenuDanceLine
; WHAT IT DOES: Writes one line of the list: two dances.
; HOW: The names' table is set before each.
; WAITS: for the part of a line outside the picture.
; Entry: the entry at $E5, the map row at $E6. Exit: nothing.
    %at($C357AA, $C35E09)
MenuDanceLine:
    jsr.w MenuDanceNames
    ldx.w #ver($0003,$0005)
    jsr.w MenuDanceEntry
    inc.b menu_scratch_entry
    jsr.w MenuDanceNames
    ldx.w #ver($0011,$0013)
    jsr.w MenuDanceEntry
    inc.b menu_scratch_entry
    rts

; @routine C3:57C1 MenuDanceNames
; WHAT IT DOES: Chooses the table of dance names for the name writer.
; HOW: Letters to a name at $EB, the table's pointer at $EF.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C357C1, $C35E20)
MenuDanceNames:
    ldy.w #ver($000C,$0008)
    sty.b menu_scratch_address_2
    ldy.w #ver($FF9D,$7C51)
    sty.b menu_scratch_address_3
if !JP == 0
    lda.b #$E6
else
    lda.b #$ED
endif
    sta.b menu_scratch_word_1
    rts

; @routine C3:57D0 MenuDanceEntry
; WHAT IT DOES: Writes one dance's name, or blanks if it is not known.
; HOW: The entry is the number of the name.
; WAITS: for the part of a line outside the picture.
; Entry: X is the column; the entry at $E5, the map row at $E6. Exit: nothing.
    %at($C357D0, $C35E2F)
MenuDanceEntry:
    lda.b menu_scratch_row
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
    ldy.w #ver($000C,$0008)
    ldx.w #$9E8B
    stx.w WMADDL
    lda.b #$FF
.L2:
    sta.w WMDATA
    dey
    bne .L2
    stz.w WMDATA
    jmp.w MenuBuiltText
