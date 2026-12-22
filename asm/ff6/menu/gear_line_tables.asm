; The tables sent line by line on the screens for equipment and relics: lines set further apart.

; @routine C3:9497 MenuGearOfAllLineSpacing
; WHAT IT DOES: Spaces the rows of letters twelve lines apart on the screen with everyone's gear.
; HOW: Channel 5 scrolls the first layer down by four more lines after every twelve.
; WAITS: no.
; Entry: nothing. Exit: channel 5 marked at $43.
    %at($C39497, $C39C86)
MenuGearOfAllLineSpacing:
    lda.b #$02
    sta.w DMAP5
    lda.b #$0E
    sta.w BBAD5
    ldy.w #ver($95D8,$9DC7)
    sty.w A1T5L
    lda.b #$C3
    sta.w A1B5
    lda.b #$C3
    sta.w DASB5
    lda.b #$20
    tsb.b menu_table_channels
    rts

; @routine C3:94B6 MenuGearLineSpacing
; WHAT IT DOES: Spaces the rows of letters twelve lines apart on the screens for equipment and relics,
; and lets the list of things to put on scroll below the lines that stay.
; HOW: Channel 5 does the third layer from ROM. Channel 7 does the first one with a table in work RAM,
; made from the list's place, and channel 6 moves that layer sideways for some of the lines.
; WAITS: no.
; Entry: the list's first line at $49. Exit: channels 5 to 7 marked at $43.
    %at($C394B6, $C39CA5)
MenuGearLineSpacing:
    lda.b #$02
    sta.w DMAP5
    lda.b #$12
    sta.w BBAD5
    ldy.w #ver($95D8,$9DC7)
    sty.w A1T5L
    lda.b #$C3
    sta.w A1B5
    lda.b #$C3
    sta.w DASB5
    lda.b #$20
    tsb.b menu_table_channels
    jsr.w MenuGearListLines
    ldx.b zero_word
.L1:
    lda.l menu_gear_across_lines,x
    sta.l menu_line_scroll_table,x
    inx
    cpx.w #$000D
    bne .L1
    lda.b #$02
    sta.w DMAP6
    lda.b #$0D
    sta.w BBAD6
    ldy.w #$9BC9
    sty.w A1T6L
    lda.b #$7E
    sta.w A1B6
    lda.b #$7E
    sta.w DASB6
    lda.b #$02
    sta.w DMAP7
    lda.b #$0E
    sta.w BBAD7
    ldy.w #$9849
    sty.w A1T7L
    lda.b #$7E
    sta.w A1B7
    lda.b #$7E
    sta.w DASB7
    lda.b #$C0
    tsb.b menu_table_channels
    rts

; @routine C3:9520 MenuGearListLines
; WHAT IT DOES: Makes the table that spaces the rows and scrolls the list of things to put on.
; HOW: Copies the one in ROM and adds 16 lines for each row the list has moved on to the entries in its
; middle, those of the list's window.
; WAITS: no.
; Entry: the list's first line at $49. Exit: the table at $7E:9849.
    %at($C39520, $C39D0F)
MenuGearListLines:
    ldx.b zero_word
.L1:
    lda.l menu_gear_list_lines,x
    sta.l menu_list_scroll_table,x
    inx
    cpx.w #$0012
    bne .L1
.L2:
    lda.l menu_gear_list_lines,x
    sta.l menu_list_scroll_table,x
    inx
    tdc
    lda.b menu_list_map_row
    asl a
    asl a
    asl a
    asl a
    and.b #$FF
    rep #$21
    adc.l menu_gear_list_lines,x
    sta.l menu_list_scroll_table,x
    sep #$20
    inx
    inx
    cpx.w #$0063
    bne .L2
.L3:
    lda.l menu_gear_list_lines,x
    sta.l menu_list_scroll_table,x
    inx
    cpx.w #$0067
    bne .L3
    rts
