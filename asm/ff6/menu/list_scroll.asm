; Scrolling a list by one row: the new row is drawn at the edge, a task slides the picture.

; @routine C3:8286 MenuListScrollBack
; WHAT IT DOES: Scrolls a list back by one row.
; HOW: The first row at $4A and its line of the tile map, by twos, at $49 go down by one; the row is
; drawn above the others and a task slides the list.
; WAITS: for the part of a line outside the picture.
; Entry: the list's kind at $2A. Exit: nothing.
    %at($C38286, $C38A07)
MenuListScrollBack:
    dec.b menu_list_first_row
    dec.b menu_list_map_row
    jsr.w MenuListFirstRow
    jsr.w MenuListDrawRow
    lda.b #$00
    ldy.w #lo16(MenuListSlideTask)
    jsr.w MenuTaskStart
    tdc
    sta.l menu_task_state,x
    rts

; @routine C3:829E MenuListScrollOn
; WHAT IT DOES: Scrolls a list on by one row.
; HOW: The row that follows the page ($4A plus the rows at $5A) is drawn below the others; then the
; first row and its line of the tile map move on, and a task slides the list. The tile map has 16
; rows of two lines each, used round and round.
; WAITS: for the part of a line outside the picture.
; Entry: the list's kind at $2A. Exit: nothing.
    %at($C3829E, $C38A1F)
MenuListScrollOn:
    lda.w HVBJOY
    and.b #$40
    beq MenuListScrollOn
    lda.b menu_list_page_rows
    clc
    adc.b menu_list_first_row
    sta.w M7A
    stz.w M7A
    lda.b menu_list_columns
    sta.w M7B
    sta.w M7B
    lda.w MPYL
    sta.b menu_scratch_entry
    lda.b menu_list_map_row
    clc
    adc.b menu_list_page_rows
    asl a
    and.b #$1F
    sta.b menu_scratch_row
    inc.b menu_list_first_row
    inc.b menu_list_map_row
    jsr.w MenuListDrawRow
    lda.b #$00
    ldy.w #lo16(MenuListSlideTask)
    jsr.w MenuTaskStart
    lda.b #$01
    sta.l menu_task_state,x
    rts

; @routine C3:82DD MenuListDrawRow
; WHAT IT DOES: Draws one row of the list being shown.
; HOW: Jump table by the list's kind at $2A.
; WAITS: as the drawing does.
; Entry: the row's first entry at $E5, its line of the tile map at $E6. Exit: nothing.
    %at($C382DD, $C38A5E)
MenuListDrawRow:
    tdc
    lda.b menu_list_kind
    asl a
    tax
    jmp.w (MenuListDrawRowTable,x)

; @routine C3:83F7 MenuListFirstRow
; WHAT IT DOES: Finds the first row of a list that is on the screen.
; HOW: Its line of the tile map is twice $49, its first entry the row at $4A times the columns at $5B.
; WAITS: for the part of a line outside the picture.
; Entry: nothing. Exit: the entry at $E5, the line at $E6.
    %at($C383F7, $C38B78)
MenuListFirstRow:
    lda.b menu_list_map_row
    asl a
    and.b #$1F
    sta.b menu_scratch_row
.L1:
    lda.w HVBJOY
    and.b #$40
    beq .L1
    lda.b menu_list_first_row
    sta.w M7A
    stz.w M7A
    lda.b menu_list_columns
    sta.w M7B
    sta.w M7B
    lda.w MPYL
    sta.b menu_scratch_entry
    rts

; The jump table of MenuListDrawRow.
    %at($C382E5, $C38A66)
MenuListDrawRowTable:
    dw lo16(MenuItemRow)
    dw lo16(MenuMagicLine)
    dw lo16(MenuLoreLine)
    dw lo16(MenuRageLine)
    dw lo16(MenuEsperLine)
    dw lo16(MenuWearListRow)
