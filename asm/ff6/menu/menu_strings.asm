; Letters and window frames written into the menu's tile maps in work RAM.

; @routine C3:02F9 MenuTextHere
; WHAT IT DOES: Writes a text of this bank into a tile map.
; HOW: Sets the pointer's bank and goes on with the common part.
; WAITS: no.
; Entry: Y is the text's address in bank $C3. Exit: as MenuText.
    %at($C302F9, $C302F9)
MenuTextHere:
    sty.b menu_scratch_address_1
    lda.b #$C3
    sta.b menu_scratch_bank_1

; @routine C3:02FF MenuText
; WHAT IT DOES: Writes a text into a tile map: a word with the place in bank $7E, then the
; letters, ended by a 0.
; HOW: Each letter is a tile number, followed in the map by the attribute byte at $29.
; WAITS: no.
; Entry: the text's 24-bit pointer at $E7; it is left behind the place word. Exit: X
; counts the map bytes written.
    %at($C302FF, $C302FF)
MenuText:
    ldx.b zero_word
    txy
    rep #$20
    lda.b [menu_scratch_address_1]
    sta.b menu_scratch_address_2
    inc.b menu_scratch_address_1
    inc.b menu_scratch_address_1
    sep #$20
    lda.b #$7E
    sta.b menu_scratch_bank_2
.L1:
    lda.b [menu_scratch_address_1],y
    beq .L2
    phy
    txy
    sta.b [menu_scratch_address_2],y
    inx
    txy
    lda.b menu_text_attribute
    sta.b [menu_scratch_address_2],y
    inx
    ply
    iny
    bra .L1
.L2:
    rts

; @routine C3:0326 MenuFrameTilesOrText
; WHAT IT DOES: In the US version: builds the list of window frame tiles that the frame drawing
; uses, for one window style. In the Japanese version this address holds the door to the two
; tile text writer for a text of this bank, and the frame tiles are at C3:03A9.
; HOW: US: the 28 words at C3:044E, each with the style's number added, go to $7E:9F19.
; Japanese: sets the pointer's bank and goes on.
; WAITS: no.
; Entry: Y is the number to add (US) or the text's address (Japanese); carry. Exit: US: X
; $38, carry set. Japanese: X and carry as MenuTextTall.
    %at($C30326, $C30326)
MenuFrameTilesOrText:
    sty.b menu_scratch_address_1
if !JP == 0
    ldx.b zero_word
    rep #$20
.L1:
    lda.l menu_frame_tile_list,x
    clc
    adc.b menu_scratch_address_1
    sta.l menu_frame_tiles,x
    inx
    inx
    cpx.w #$0038
    bne .L1
    sep #$20
    rts
else
    lda.b #$C3
    sta.b menu_scratch_bank_1
endif

if !JP
; @routine_jp C3:032C MenuTextTall
; WHAT IT DOES: Writes a Japanese text into a tile map, two tiles to a letter: the kana below
; and its voicing mark, or a blank, above it.
; HOW: Code 1 goes down two lines, to the place under the first letter. Codes from $53 have
; nothing above; $49 to $52 are drawn as the kana $17 further on with the mark $52; $20 to $48
; as the kana $40 further on with the mark $51. A code from 2 to $1F leaves the mark at $E1 as
; the letter before had it.
; WAITS: no.
; Entry: the text's 24-bit pointer at $E7; carry. Exit: A's high byte is that of the last sum
; of places, its low byte 0; X the map offset, carry the last sum's.
    %at($C3032C, $C3032C)
MenuTextTall:
    ldx.b zero_word
    txy
    rep #$20
    lda.b [menu_scratch_address_1]
    sta.b menu_scratch_address_2
    inc.b menu_scratch_address_1
    inc.b menu_scratch_address_1
    sep #$20
    lda.b #$7E
    sta.b menu_scratch_bank_2
.J1:
    lda.b [menu_scratch_address_1],y
    sta.b menu_scratch_byte_1
    beq .J6
    cmp.b #$01
    bne .J2
    rep #$20
    lda.b menu_scratch_address_2
    clc
    adc.w #$0080
    sta.b menu_scratch_address_2
    ldx.b zero_word
    sep #$20
    iny
    bra .J1
.J2:
    phy
    cmp.b #$53
    bcc .J3
    lda.b #$FF
    sta.b menu_scratch_byte_2
    bra .J5
.J3:
    cmp.b #$49
    bcc .J4
    lda.b #$52
    sta.b menu_scratch_byte_2
    lda.b menu_scratch_byte_1
    clc
    adc.b #$17
    sta.b menu_scratch_byte_1
    bra .J5
.J4:
    cmp.b #$20
    bcc .J5
    lda.b #$51
    sta.b menu_scratch_byte_2
    lda.b menu_scratch_byte_1
    clc
    adc.b #$40
    sta.b menu_scratch_byte_1
.J5:
    txy
    lda.b menu_scratch_byte_2
    sta.b [menu_scratch_address_2],y
    iny
    lda.b menu_text_attribute
    sta.b [menu_scratch_address_2],y
    rep #$20
    txa
    clc
    adc.w #$0040
    tay
    sep #$20
    lda.b menu_scratch_byte_1
    sta.b [menu_scratch_address_2],y
    iny
    lda.b menu_text_attribute
    sta.b [menu_scratch_address_2],y
    inx
    inx
    ply
    iny
    bra .J1
.J6:
    rts
endif

if !JP
; @routine_jp C3:03A9 MenuFrameTiles
; WHAT IT DOES: Builds the list of window frame tiles that the frame drawing uses, for one
; window style.
; HOW: The 28 words of the list in ROM, each with the style's number added, go to $7E:9F19.
; WAITS: no.
; Entry: Y is the number to add. Exit: carry set.
    %at($C303A9, $C303A9)
MenuFrameTiles:
    sty.b menu_scratch_address_1
    ldx.b zero_word
    rep #$20
.J1:
    lda.l menu_frame_tile_list,x
    clc
    adc.b menu_scratch_address_1
    sta.l menu_frame_tiles,x
    inx
    inx
    cpx.w #$0038
    bne .J1
    sep #$20
    rts
endif

; @routine C3:0341 MenuWindowHere
; WHAT IT DOES: Draws a window frame described in this bank.
; HOW: Sets the pointer's bank and goes on with the common part.
; WAITS: no.
; Entry: Y is the description's address in bank $C3. Exit: as MenuWindow.
    %at($C30341, $C303C4)
MenuWindowHere:
    lda.b #$C3
    sta.b menu_scratch_bank_1

; @routine C3:0345 MenuWindow
; WHAT IT DOES: Draws a window with its frame and pattern into a tile map.
; HOW: The description is a word with the place in bank $7E, a byte with the width and one with
; the height, both without the frame. They go to $EB, $EF and $F1 as words.
; WAITS: no.
; Entry: Y is the description's address, its bank at $E9. Exit: Y is the map offset of the last
; tile, carry set.
    %at($C30345, $C303C8)
MenuWindow:
    sty.b menu_scratch_address_1
    ldx.b zero_word
    txy
    rep #$20
    lda.b [menu_scratch_address_1],y
    sta.b menu_scratch_address_2
    iny
    iny
    lda.b [menu_scratch_address_1],y
    sta.b menu_scratch_byte_1
    sep #$20
    sta.b menu_scratch_byte_3
    lda.b #$7E
    sta.b menu_scratch_bank_2
    ldx.b zero_word
    txy
    sep #$10
    ldx.b menu_scratch_byte_1
    ldy.b menu_scratch_byte_2
    rep #$10
    stx.b menu_scratch_address_3
    sty.b menu_scratch_word_1
    rep #$20
    jsr.w MenuWindowLines
    sep #$20
    rts

; @routine C3:0375 MenuWindowLines
; WHAT IT DOES: Draws a window line by line: top edge, inside lines, bottom edge.
; HOW: The inside repeats a pattern of 4 by 4 tiles, so the line's number modulo 4 picks one of
; four routines. $F3 holds the map offset of the line.
; WAITS: no.
; Entry: place, width and height at $EB, $EF and $F1. Exit: Y is the map offset of the last
; tile, carry set.
    %at($C30375, $C303F8)
MenuWindowLines:
    jsr.w MenuWindowTop
    ldx.b zero_word
    ldy.w #$0040
    sty.b menu_scratch_word_2
.L1:
    phx
    txa
    and.w #$0003
    asl a
    tax
    jsr.w (MenuWindowLineTable,x)
    lda.b menu_scratch_word_2
    clc
    adc.w #$0040
    sta.b menu_scratch_word_2
    tay
    plx
    inx
    cpx.b menu_scratch_word_1
    bne .L1
    jmp.w MenuWindowBottom

; @routine C3:03A3 MenuWindowTop
; WHAT IT DOES: Draws a window's top edge.
; HOW: The two upper corners, and between them the two edge tiles in turn.
; WAITS: no.
; Entry: place and width at $EB and $EF. Exit: nothing.
    %at($C303A3, $C30426)
MenuWindowTop:
    ldy.b zero_word
    jsr.w MenuWindowRepeatTwo
    lda.l menu_frame_tiles+48
    sta.b menu_scratch_byte_4
    lda.l menu_frame_tiles+50
    sta.b menu_scratch_entry
    ldx.w #$0020
    stx.b menu_scratch_byte_1
    bra MenuWindowLine

; @routine C3:03BB MenuWindowBottom
; WHAT IT DOES: Draws a window's bottom edge.
; HOW: The two lower corners, and between them the two edge tiles in turn.
; WAITS: no.
; Entry: Y is the line's map offset. Exit: Y is the offset of the last tile, carry set.
    %at($C303BB, $C3043E)
MenuWindowBottom:
    jsr.w MenuWindowRepeatTwo
    lda.l menu_frame_tiles+52
    sta.b menu_scratch_byte_4
    lda.l menu_frame_tiles+54
    sta.b menu_scratch_entry
    ldx.w #$0024
    stx.b menu_scratch_byte_1
    bra MenuWindowLine

; @routine C3:03D1 MenuWindowLineFirst
; WHAT IT DOES: Draws an inside line with the pattern's first row.
; HOW: Pattern tiles from offset 0 of the frame list, the first pair of side tiles.
; WAITS: no.
; Entry: Y is the line's map offset. Exit: nothing.
    %at($C303D1, $C30454)
MenuWindowLineFirst:
    jsr.w MenuWindowRepeatFour
    jsr.w MenuWindowSidesOdd
    stz.b menu_scratch_byte_1
    bra MenuWindowLine

; @routine C3:03DB MenuWindowLineSecond
; WHAT IT DOES: Draws an inside line with the pattern's second row.
; HOW: Pattern tiles from offset 8 of the frame list, the second pair of side tiles.
; WAITS: no.
; Entry: Y is the line's map offset. Exit: nothing.
    %at($C303DB, $C3045E)
MenuWindowLineSecond:
    jsr.w MenuWindowRepeatFour
    jsr.w MenuWindowSidesEven
    ldx.w #$0008
    stx.b menu_scratch_byte_1
    bra MenuWindowLine

; @routine C3:03E8 MenuWindowLineThird
; WHAT IT DOES: Draws an inside line with the pattern's third row.
; HOW: Pattern tiles from offset $10 of the frame list, the first pair of side tiles.
; WAITS: no.
; Entry: Y is the line's map offset. Exit: nothing.
    %at($C303E8, $C3046B)
MenuWindowLineThird:
    jsr.w MenuWindowRepeatFour
    jsr.w MenuWindowSidesOdd
    ldx.w #$0010
    stx.b menu_scratch_byte_1
    bra MenuWindowLine

; @routine C3:03F5 MenuWindowLineFourth
; WHAT IT DOES: Draws an inside line with the pattern's fourth row.
; HOW: Pattern tiles from offset $18 of the frame list, the second pair of side tiles.
; WAITS: no.
; Entry: Y is the line's map offset. Exit: nothing.
    %at($C303F5, $C30478)
MenuWindowLineFourth:
    jsr.w MenuWindowRepeatFour
    jsr.w MenuWindowSidesEven
    ldx.w #$0018
    stx.b menu_scratch_byte_1
    bra MenuWindowLine

; @routine C3:0402 MenuWindowRepeatFour
; WHAT IT DOES: Makes the line drawing repeat four tiles, as the inside pattern does.
; HOW: The mask at $F5 is 3.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C30402, $C30485)
MenuWindowRepeatFour:
    ldx.w #$0003
    stx.b menu_scratch_word_3
    rts

; @routine C3:0408 MenuWindowRepeatTwo
; WHAT IT DOES: Makes the line drawing repeat two tiles, as the edges do.
; HOW: The mask at $F5 is 1.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C30408, $C3048B)
MenuWindowRepeatTwo:
    ldx.w #$0001
    stx.b menu_scratch_word_3
    rts

; @routine C3:040E MenuWindowSidesOdd
; WHAT IT DOES: Takes the side tiles for the first and third lines of the pattern.
; HOW: $7E:9F41 and $7E:9F43 go to $E3 and $E5.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3040E, $C30491)
MenuWindowSidesOdd:
    lda.l menu_frame_tiles+40
    sta.b menu_scratch_byte_4
    lda.l menu_frame_tiles+42
    sta.b menu_scratch_entry
    rts

; @routine C3:041B MenuWindowSidesEven
; WHAT IT DOES: Takes the side tiles for the second and fourth lines of the pattern.
; HOW: $7E:9F45 and $7E:9F47 go to $E3 and $E5.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3041B, $C3049E)
MenuWindowSidesEven:
    lda.l menu_frame_tiles+44
    sta.b menu_scratch_byte_4
    lda.l menu_frame_tiles+46
    sta.b menu_scratch_entry
    rts

; @routine C3:0428 MenuWindowLine
; WHAT IT DOES: Draws one line of a window: left tile, the tiles between, right tile.
; HOW: The tiles between come from the frame list at $7E:9F19, from the offset at $E0 on, and
; repeat by the mask at $F5.
; WAITS: no.
; Entry: Y is the line's map offset; end tiles at $E3 and $E5, width at $EF. Exit: Y is the
; offset of the right tile, carry set.
    %at($C30428, $C304AB)
MenuWindowLine:
    ldx.b zero_word
    lda.b menu_scratch_byte_4
    sta.b [menu_scratch_address_2],y
    iny
    iny
.L1:
    phx
    txa
    and.b menu_scratch_word_3
    asl a
    clc
    adc.b menu_scratch_byte_1
    tax
    lda.l menu_frame_tiles,x
    plx
    cpx.b menu_scratch_address_3
    beq .L2
    sta.b [menu_scratch_address_2],y
    iny
    iny
    inx
    bra .L1
.L2:
    lda.b menu_scratch_entry
    sta.b [menu_scratch_address_2],y
    rts

; The jump table of MenuWindowLines.
    %at($C3039B, $C3041E)
MenuWindowLineTable:
    dw lo16(MenuWindowLineFirst)
    dw lo16(MenuWindowLineSecond)
    dw lo16(MenuWindowLineThird)
    dw lo16(MenuWindowLineFourth)
