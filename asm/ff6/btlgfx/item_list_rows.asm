; The lists of the battle menus: scrolling them, redrawing them, and the bar beside them.

; @routine C1:8839 BattleGfxShortListDown
; WHAT IT DOES: Scrolls the list of entries of three bytes at $4005 down by a line.
; HOW: Writes the line that comes in, asks for its row to be sent, and moves on to the
; next of the five rows, round and round.
; WAITS: no.
; Entry: a is the line now at the top. Exit: $30; carry set if the row used was the last.
    %at($C18839, $C187EB)
BattleGfxShortListDown:
    clc
    adc.b #$03
    jsr.w BattleGfxDrawToolPairRow
    lda.b #$17
    sta.w menu_steps
    jsr.w BattleGfxSendRingRow
    lda.w list_ring_row
    cmp.b #$04
    beq .L1
    inc a
    bra .L2
.L1:
    tdc
.L2:
    sta.w list_ring_row
    bra BattleGfxShortListScrollThen

; @routine C1:8857 BattleGfxShortListUp
; WHAT IT DOES: Scrolls the list of entries of three bytes at $4005 up by a line.
; HOW: As for down, but the line written is the new top one and the rows go backwards.
; WAITS: no.
; Entry: a is the line now at the top. Exit: $30; carry as the row's request left it.
    %at($C18857, $C18809)
BattleGfxShortListUp:
    jsr.w BattleGfxDrawToolPairRow
    lda.b #$18
    sta.w menu_steps
    jsr.w BattleGfxSendRingRow
    lda.w list_ring_row
    beq .L1
    dec a
    bra .L2
.L1:
    lda.b #$04
.L2:
    sta.w list_ring_row

; @routine C1:886F BattleGfxShortListScrollThen
; WHAT IT DOES: Sets how long the scroll takes and that the short list goes on after it.
; HOW: Three steps at $7BA8, and the list's own step of the menus as the one to follow.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C1886F, $C18821)
BattleGfxShortListScrollThen:
    lda.b #$03
    sta.w list_scroll_frames
    lda.b #$30
    sta.w menu_steps+1
    rts

; @routine C1:898C BattleGfxPlaceListBar
; WHAT IT DOES: Works out where the mark beside a list stands, and which mark it is.
; HOW: The line number times $002E is a height in 256ths of a pixel; $A1 is the top of
; the bar. The mark is 1 at the head of the list, 2 at its end and 0 between.
; WAITS: no.
; Entry: a is the line at the top of the window, z true if it is 0; $0036 the last line it
; can be; $002E the height of a line.
; Exit: $F0; carry set if the sum passed 255, which it does not in these lists.
    %at($C1898C, $C18940)
BattleGfxPlaceListBar:
    sta.b battle_nmi_scratch_1
    bne .L1
    lda.b #$01
    bra .L3
.L1:
    cmp.b battle_nmi_scratch_6
    bne .L2
    lda.b #$02
    bra .L3
.L2:
    tdc
.L3:
    sta.w list_bar_kind
    stz.b battle_nmi_scratch_1+1
    rep #$20
    jsr.w BattleGfxMultiplyWordByByte
    tdc
    sep #$20
    lda.b battle_nmi_scratch_3+1
    clc
    adc.b #$A1
    sta.w list_bar_y
    lda.b #$F0
    sta.w list_bar_x
    inc.w scroll_mark_shown
    rts

; @routine C1:8CE6 BattleGfxItemListDown
; WHAT IT DOES: Scrolls the battle inventory down by a line.
; HOW: Writes the line that comes in, moves the hand that marks a held item up by 4 dots,
; asks for the row to be sent and goes on to the next of the five rows.
; WAITS: no.
; Entry: a is the new top line. Exit: $0A.
    %at($C18CE6, $C18C9F)
BattleGfxItemListDown:
    clc
    adc.b #$03
    jsr.w BattleGfxDrawItemRow
    ldx.w held_mark_y
    dex
    dex
    dex
    dex
    stx.w held_mark_y
    lda.b #$17
    sta.w menu_steps
    jsr.w BattleGfxSendRingRow
    lda.w list_ring_row
    cmp.b #$04
    beq .L1
    inc a
    bra .L2
.L1:
    tdc
.L2:
    sta.w list_ring_row
    bra BattleGfxItemListScrollThen

; @routine C1:8D0E BattleGfxItemListUp
; WHAT IT DOES: Scrolls the battle inventory up by a line.
; HOW: As for down, with the new top line, the hand that marks a held item going down by
; 4 dots and the rows used backwards.
; WAITS: no.
; Entry: a is the new top line. Exit: $0A.
    %at($C18D0E, $C18CC7)
BattleGfxItemListUp:
    jsr.w BattleGfxDrawItemRow
    ldx.w held_mark_y
    inx
    inx
    inx
    inx
    stx.w held_mark_y
    lda.b #$18
    sta.w menu_steps
    jsr.w BattleGfxSendRingRow
    lda.w list_ring_row
    beq .L1
    dec a
    bra .L2
.L1:
    lda.b #$04
.L2:
    sta.w list_ring_row

; @routine C1:8D30 BattleGfxItemListScrollThen
; WHAT IT DOES: Sets how long the scroll takes and that the item menu goes on after it.
; HOW: Three steps at $7BA8, and the item menu as the step to follow.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C18D30, $C18CE9)
BattleGfxItemListScrollThen:
    lda.b #$03
    sta.w list_scroll_frames
    lda.b #$0A
    sta.w menu_steps+1
    rts

; @routine C1:8D3B BattleGfxItemListRedrawLine
; WHAT IT DOES: One step of redrawing the item list where it stands: writes one line and
; asks for it to be sent.
; HOW: $7BA7 is the line, $7BA6 the row it goes to, $7BA5 how many are left. A table has
; each row's place in video memory. After the last line the menus wait for the row and
; then take the step that was put down as the next.
; WAITS: no; one line at each call.
; Entry: a's high byte goes on. Exit: the next row, or 2 after the last line; carry set if
; the row used was the last of the five.
    %at($C18D3B, $C18CF4)
BattleGfxItemListRedrawLine:
    lda.w redraw_line
    jsr.w BattleGfxDrawItemRow
    lda.w list_next_row
    asl a
    tax
    lda.l list_ring_vram,x
    sta.w list_row_vram
    lda.l list_ring_vram+1,x
    sta.w list_row_vram+1
    inc.w list_row_send
    inc.w redraw_line
    lda.w list_next_row
    cmp.b #$04
    beq .L1
    inc a
    bra .L2
.L1:
    tdc
.L2:
    sta.w list_next_row
    dec.w list_rows_count
    bne .L3
    lda.b #$02
    sta.w menu_steps
.L3:
    rts

; @routine C1:8D73 BattleGfxItemListRedraw
; WHAT IT DOES: Starts redrawing the four lines of the item list that can be seen.
; HOW: The first goes to the row after the one the next scroll would use; the step itself
; does a line at each call.
; WAITS: no.
; Entry: a's high byte goes on. Exit: $31, the member whose menu it is, and carry set if the next
; scroll's row is the last of the five.
    %at($C18D73, $C18D2C)
BattleGfxItemListRedraw:
    ldy.w menu_member
    lda.w list_ring_row
    cmp.b #$04
    bne .L1
    tdc
    bra .L2
.L1:
    inc a
.L2:
    sta.w list_next_row
    lda.w item_menu_top,y
    sta.w redraw_line
    lda.b #$04
    sta.w list_rows_count
    lda.b #$31
    sta.w menu_steps
    rts
