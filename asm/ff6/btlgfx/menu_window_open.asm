; Battle menu windows opening from their middle and closing towards it, piece by piece.

; @routine C1:5A59 BattleGfxWindowMoveLines
; WHAT IT DOES: Opens or closes a menu window by 16 bytes of its line table at each end, one
; step a frame.
; HOW: Before the first step the lines it will write over are kept at $55D5. Each step
; copies one piece whose places go down ($7BDE to $7BE0) and one whose places go up ($7BE2
; to $7BE4). $7BE6 counts the steps; after the last the kept lines go to the place at
; $7BE7 and the work is over. $7BEE holds the whole thing back for one frame, and nothing
; is done while a window is on its way to video memory.
; WAITS: no.
; Entry: the high byte of A, handed back when there is nothing to do.
; Exit: 0, or the value that stopped it.
    %at($C15A59, $C15A40)
BattleGfxWindowMoveLines:
    lda.w window_outline_moving
    beq .L3
    lda.w window_send_asked
    bne .L3
    lda.w outline_wait_step
    bne .L2
    lda.w outline_kept
    bne .L1
    inc.w outline_kept
    rep #$20
    ldx.w outline_kept_from
    ldy.w #$55D5
    lda.w outline_kept_size
    mvn $7E,$7E
.L1:
    rep #$20
    lda.w outline_up_from
    tax
    sec
    sbc.w #$0010
    sta.w outline_up_from
    lda.w outline_up_to
    tay
    sec
    sbc.w #$0010
    sta.w outline_up_to
    lda.w #$000F
    mvn $7E,$7E
    ldx.w outline_down_from
    ldy.w outline_down_to
    lda.w #$000F
    mvn $7E,$7E
    stx.w outline_down_from
    sty.w outline_down_to
    tdc
    sep #$20
    dec.w outline_steps
    bne .L2
    stz.w window_outline_moving
    rep #$20
    ldx.w #$55D5
    ldy.w outline_kept_to
    lda.w outline_kept_size
    mvn $7E,$7E
    tdc
    sep #$20
.L2:
    stz.w outline_wait_step
.L3:
    rts

; @routine C1:5ACE BattleGfxWindowSetScroll
; WHAT IT DOES: Sets the scroll of four lines of a background, so that a window drawn off
; the screen shows there, or shows no more.
; HOW: Writes the words $7BD2 and $7BD4, across and down, four times over into one of two
; scroll tables: at $4775, or at $43F5 when the word $7BDB is not 0. That is with a 16-bit
; accumulator, as its caller has it. With an 8-bit one it looks at the low byte of $7BDB and sets
; the low byte of each word alone; nothing comes in that way.
; WAITS: no.
; Entry: offset of the four lines in the table. Exit: nothing.
    %at($C15ACE, $C15AB5)
BattleGfxWindowSetScroll:
    lda.w window_scroll_table
    bne .L1
    lda.w window_scroll_x
    sta.w scroll_table_b,x
    sta.w scroll_table_b+4,x
    sta.w scroll_table_b+8,x
    sta.w scroll_table_b+12,x
    lda.w window_scroll_y
    sta.w scroll_table_b+2,x
    sta.w scroll_table_b+6,x
    sta.w scroll_table_b+10,x
    sta.w scroll_table_b+14,x
    rts
.L1:
    lda.w window_scroll_x
    sta.w scroll_table_a,x
    sta.w scroll_table_a+4,x
    sta.w scroll_table_a+8,x
    sta.w scroll_table_a+12,x
    lda.w window_scroll_y
    sta.w scroll_table_a+2,x
    sta.w scroll_table_a+6,x
    sta.w scroll_table_a+10,x
    sta.w scroll_table_a+14,x
    rts

; @routine C1:5B11 BattleGfxWindowScrollStep
; WHAT IT DOES: Shows or hides four more lines of a window at each end, one step a frame.
; HOW: $7BD7 goes up the screen and $7BD9 down it: when a window opens both start at its
; middle, when it closes they start at the far ends. $7BD6 counts the steps, and $7BD1 is
; cleared after the last. Nothing is done while a window is on its way to video memory.
; WAITS: no.
; Entry: the high byte of A, handed back when there is nothing to do.
; Exit: 0, or the value that stopped it.
    %at($C15B11, $C15AF8)
BattleGfxWindowScrollStep:
    lda.w window_scroll_moving
    beq .L1
    lda.w window_send_asked
    bne .L1
    rep #$20
    ldx.w window_scroll_up_at
    jsr.w BattleGfxWindowSetScroll
    ldx.w window_scroll_down_at
    jsr.w BattleGfxWindowSetScroll
    lda.w window_scroll_up_at
    sec
    sbc.w #$0010
    sta.w window_scroll_up_at
    lda.w window_scroll_down_at
    clc
    adc.w #$0010
    sta.w window_scroll_down_at
    tdc
    sep #$20
    dec.w window_scroll_steps
    bne .L1
    stz.w window_scroll_moving
.L1:
    rts
