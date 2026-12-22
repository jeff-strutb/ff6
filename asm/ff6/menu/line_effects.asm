; Two effects that change from line to line: the status screen's scrolling and the window that hides
; what runs over a list's edge.

; @routine C3:620B MenuStatusLineEffect
; WHAT IT DOES: Sets up the scrolling of layer 3 on the status screen, by which lines of text stand
; closer or further apart than the tiles allow.
; HOW: Channel 5 gives the layer's scroll down from a list in ROM; bit 5 of $43 asks for it.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3620B, $C36854)
MenuStatusLineEffect:
    lda.b #$02
    sta.w DMAP5
    lda.b #$12
    sta.w BBAD5
    ldy.w #ver($622A,$6873)
    sty.w A1T5L
    lda.b #$C3
    sta.w A1B5
    lda.b #$C3
    sta.w DASB5
    lda.b #$20
    tsb.b menu_table_channels
    rts

; @routine C3:69DC MenuWindowMaskStart
; WHAT IT DOES: Sets up the picture chip's window that masks the screen, line by line.
; HOW: Channel 2 gives the first window's left and right edges from a list in ROM: 8 to 247 on most
; lines, nearly the whole width on the first and last ones. Bit 2 of $43 asks for it.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C369DC, $C37170)
MenuWindowMaskStart:
    lda.b #$01
    sta.w DMAP2
    lda.b #$26
    sta.w BBAD2
    ldy.w #ver($69FB,$718F)
    sty.w A1T2L
    lda.b #$C3
    sta.w A1B2
    lda.b #$C3
    sta.w DASB2
    lda.b #$04
    tsb.b menu_table_channels
    rts

; @routine C3:6A08 MenuWindowMaskStop
; WHAT IT DOES: Ends the masking line by line and opens the window to the whole width.
; HOW: Bit 2 of $43 off, edges 0 and 255.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C36A08, $C3719C)
MenuWindowMaskStop:
    lda.b #$04
    trb.b menu_table_channels
    stz.w WH0
    lda.b #$FF
    sta.w WH1
    rts
