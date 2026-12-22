; The cursor on the item screen: its layouts and the way it moves in a list that scrolls.

; @routine C3:7D1C MenuItemListLayout
; WHAT IT DOES: Loads the cursor's layout for a list of items: ten rows in the window, one
; column, two in the Japanese version.
; HOW: Layout in this bank. Three entries of the table of menu steps hold this address too.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C37D1C, $C384A3)
MenuItemListLayout:
    ldy.w #ver($7D2B,$84B2)
    jmp.w MenuHandLayoutHere

; @routine C3:7D22 MenuItemListMove
; WHAT IT DOES: Moves the cursor in a list of items.
; HOW: Moves, then finds the place.
; WAITS: for the part of a line outside the picture.
; Entry: buttons at $0B. Exit: nothing.
    %at($C37D22, $C384A9)
MenuItemListMove:
    jsr.w MenuListCursorMove

; @routine C3:7D25 MenuItemListPlace
; WHAT IT DOES: Finds where the cursor is drawn in a list of items.
; HOW: The list of places is in this bank.
; WAITS: for the part of a line outside the picture.
; Entry: nothing. Exit: nothing.
    %at($C37D25, $C384AC)
MenuItemListPlace:
    ldy.w #ver($7D30,$84B7)
    jmp.w MenuHandPlaceInList

; @routine C3:7D44 MenuRareItemsLayout
; WHAT IT DOES: Loads the cursor's layout for the rare items: two columns, ten rows.
; HOW: Layout in this bank.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C37D44, $C384DF)
MenuRareItemsLayout:
    ldy.w #ver($7D53,$84EE)
    jmp.w MenuHandLayoutHere

; @routine C3:7D4A MenuRareItemsMove
; WHAT IT DOES: Moves the cursor among the rare items.
; HOW: Moves, then finds the place.
; WAITS: for the part of a line outside the picture.
; Entry: buttons at $0B. Exit: nothing.
    %at($C37D4A, $C384E5)
MenuRareItemsMove:
    jsr.w MenuHandMove

; @routine C3:7D4D MenuRareItemsPlace
; WHAT IT DOES: Finds where the cursor is drawn among the rare items.
; HOW: The places are counted along the rows.
; WAITS: for the part of a line outside the picture.
; Entry: nothing. Exit: carry as the cursor's routine leaves it.
    %at($C37D4D, $C384E8)
MenuRareItemsPlace:
    ldy.w #ver($7D58,$84F3)
    jmp.w MenuHandPlaceAcrossFirst

; @routine C3:7D80 MenuItemChoiceLayout
; WHAT IT DOES: Loads the cursor's layout for the three words at the top of the item screen.
; HOW: Layout in this bank.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C37D80, $C3852F)
MenuItemChoiceLayout:
    ldy.w #ver($7D98,$8547)
    jmp.w MenuHandLayoutHere

; @routine C3:7D86 MenuItemChoicePlace
; WHAT IT DOES: Finds where the cursor is drawn beside "USE", "ARRANGE" and "RARE".
; HOW: The list of places is in this bank.
; WAITS: for the part of a line outside the picture.
; Entry: nothing. Exit: carry as the cursor's routine leaves it.
    %at($C37D86, $C38535)
MenuItemChoicePlace:
    ldy.w #ver($7D9D,$854C)
    jmp.w MenuHandPlaceAcrossFirst

; @routine C3:7D8C MenuItemChoiceMove
; WHAT IT DOES: Moves the cursor among the three words and keeps its place for the next time.
; HOW: Column and row go to $0234.
; WAITS: for the part of a line outside the picture.
; Entry: buttons at $0B. Exit: nothing.
    %at($C37D8C, $C3853B)
MenuItemChoiceMove:
    jsr.w MenuHandMove
    jsr.w MenuItemChoicePlace
    ldy.b menu_hand_column
    sty.w menu_bag_option_place
    rts

; @routine C3:81C6 MenuListCursorStays
; WHAT IT DOES: Nothing.
; HOW: The return that the next routine branches back to.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C381C6, $C38947)
MenuListCursorStays:
    rts

; @routine C3:81C7 MenuListCursorMove
; WHAT IT DOES: Moves the cursor in a list that scrolls, with its sound.
; HOW: Up, down, left and right are looked at in this order. $4D and $4E are column and row in
; the window, $4F and $50 in the whole list, $4A is the first row shown and $5C the last that
; can be. Past the window's edge the list scrolls by a row. Left from the first column goes to
; the end of the row before, right from the last to the beginning of the next. A step down
; inside the window does not end the routine, so left or right held with it count too.
; WAITS: for the part of a line outside the picture, when the list scrolls down.
; Entry: buttons at $0B; nothing moves while $20 counts down. Exit: nothing.
    %at($C381C7, $C38948)
MenuListCursorMove:
    lda.b menu_wait_frames
    bne MenuListCursorStays
    lda.b menu_buttons_repeating+1
    bit.b #$08
    beq .L2
    lda.b menu_hand_row
    bne .L1
    lda.b menu_list_first_row
    beq MenuListCursorStays
    dec.b menu_hand_list_row
    jsr.w MenuListScrollBack
    jsr.w MenuSoundHand
    rts
.L1:
    dec.b menu_hand_list_row
    dec.b menu_hand_row
    jsr.w MenuSoundHand
    rts
.L2:
    lda.b menu_buttons_repeating+1
    bit.b #$04
    beq .L5
    lda.b menu_hand_rows
    dec a
    cmp.b menu_hand_row
    bne .L4
    lda.b menu_list_first_row
    cmp.b menu_list_last_first_row
    beq .L3
    inc.b menu_hand_list_row
    jsr.w MenuListScrollOn
    jsr.w MenuSoundHand
    rts
.L3:
    jmp.w .L11
.L4:
    inc.b menu_hand_list_row
    inc.b menu_hand_row
    jsr.w MenuSoundHand
.L5:
    lda.b menu_buttons_repeating+1
    bit.b #$02
    beq .L8
    lda.b menu_hand_column
    bne .L7
    lda.b menu_hand_row
    beq .L6
    dec.b menu_hand_row
    dec.b menu_hand_list_row
    lda.b menu_hand_columns
    dec a
    sta.b menu_hand_column
    sta.b menu_hand_list_column
    jsr.w MenuSoundHand
    rts
.L6:
    lda.b menu_list_first_row
    beq MenuListCursorStays
    jsr.w MenuListScrollBack
    lda.b menu_hand_columns
    dec a
    sta.b menu_hand_column
    sta.b menu_hand_list_column
    dec.b menu_hand_list_row
    jsr.w MenuSoundHand
    rts
.L7:
    dec.b menu_hand_column
    dec.b menu_hand_list_column
    jsr.w MenuSoundHand
    rts
.L8:
    lda.b menu_buttons_repeating+1
    bit.b #$01
    beq .L11
    lda.b menu_hand_columns
    dec a
    cmp.b menu_hand_column
    bne .L10
    lda.b menu_hand_rows
    dec a
    cmp.b menu_hand_row
    beq .L9
    tdc
    sta.b menu_hand_column
    sta.b menu_hand_list_column
    inc.b menu_hand_row
    inc.b menu_hand_list_row
    jsr.w MenuSoundHand
    rts
.L9:
    lda.b menu_list_first_row
    cmp.b menu_list_last_first_row
    beq .L11
    jsr.w MenuListScrollOn
    tdc
    sta.b menu_hand_column
    sta.b menu_hand_list_column
    inc.b menu_hand_list_row
    jsr.w MenuSoundHand
    rts
.L10:
    inc.b menu_hand_column
    inc.b menu_hand_list_column
    jsr.w MenuSoundHand
.L11:
    rts
