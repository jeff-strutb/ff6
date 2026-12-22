; The item list as the player goes through it, and turning the page of any long list.

; @routine C3:1EF6 MenuItemStepEnd
; WHAT IT DOES: The way out of the item step after a page was turned.
; HOW: A bare return.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C31EF6, $C31F5C)
MenuItemStepEnd:
    rts

; @routine C3:1EF7 MenuStepItem
; WHAT IT DOES: Menu step $08: going through the item list.
; HOW: L and R turn pages, which ends the step for this frame; else the cursor is moved and the item
; under it described. B goes up to the choices use, arrange and rare: the place in the
; list is kept at $022F to $0231, and with the cursor setting on "Memory" the choice made last time
; is taken from $0234.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C31EF7, $C31F5D)
MenuStepItem:
    lda.b #$10
    trb.b menu_mode_flags
    tdc
    sta.b menu_list_kind
    jsr.w MenuAskLayer1
    jsr.w MenuListTurnPage
    bcs MenuItemStepEnd
    jsr.w MenuItemListMove
    jsr.w MenuItemDescribe
    lda.b menu_buttons_new+1
    bit.b #$80
    beq MenuItemTake
    jsr.w MenuSoundHandAlways
    ldy.b menu_hand_list_column
    sty.w item_cursor_kept
    lda.b menu_list_first_row
    sta.w item_top_kept
    jsr.w MenuItemChoiceLayout
    lda.w config_display
    and.b #$40
    beq MenuItemChoicesBegin
    ldy.w menu_bag_option_place
    sty.b menu_hand_column

; @routine C3:1F2E MenuItemChoicesBegin
; WHAT IT DOES: Puts the cursor on the choices above the item list; step $17 comes next.
; HOW: Places the cursor, wipes a short piece of text, and has the tile map it was in sent in the next
; vertical blank.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C31F2E, $C31F94)
MenuItemChoicesBegin:
    jsr.w MenuItemChoicePlace
    lda.b #$17
    sta.b menu_step
    jsr.w MenuItemKindsBlank
    jmp.w MenuAskLayer3

; @routine C3:1F3B MenuItemTake
; WHAT IT DOES: With A, takes hold of the item under the cursor; step $19 comes next.
; HOW: Its place in the list goes to $28, and a second hand stays there.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C31F3B, $C31FA1)
MenuItemTake:
    lda.b menu_buttons_new
    bit.b #$80
    beq .L1
    jsr.w MenuSoundChosen
    lda.b menu_hand_number
    sta.b menu_chosen_number
    lda.b #$19
    sta.b menu_step
    jmp.w MenuChosenHandStartAbove
.L1:
    rts

; @routine C3:1F50 MenuListToFirst
; WHAT IT DOES: Puts the cursor on the list's first row, for turning back from the first page.
; HOW: The page itself stays, so nothing is drawn.
; WAITS: no.
; Entry: nothing. Exit: true, something was done.
    %at($C31F50, $C31FB6)
MenuListToFirst:
    stz.b menu_hand_list_row
    stz.b menu_hand_row
    sec
    rts

; @routine C3:1F56 MenuListToLast
; WHAT IT DOES: Puts the cursor on the list's last row, for turning on from the last page.
; HOW: The last row in the window, and the same counted in the list.
; WAITS: no.
; Entry: nothing. Exit: true, something was done.
    %at($C31F56, $C31FBC)
MenuListToLast:
    lda.b menu_hand_rows
    dec a
    sta.b menu_hand_row
    clc
    adc.b menu_list_first_row
    sta.b menu_hand_list_row
    sec
    rts

; @routine C3:1F62 MenuListPageNone
; WHAT IT DOES: The answer that no page was turned.
; HOW: Clears the carry.
; WAITS: no.
; Entry: nothing. Exit: false.
    %at($C31F62, $C31FC8)
MenuListPageNone:
    clc
    rts

; @routine C3:1F64 MenuListTurnPage
; WHAT IT DOES: Turns a long list by a page: R on, L back.
; HOW: The step is a page or what is left up to the end. The cursor keeps its row in the window. On
; the outermost page it goes to the outermost row instead. $2A says which list it is and so
; how it is drawn, by the table of routines. Nothing happens while a wait at $20 runs.
; WAITS: no.
; Entry: nothing. Exit: true if anything was done.
    %at($C31F64, $C31FCA)
MenuListTurnPage:
    lda.b menu_wait_frames
    bne MenuListPageNone
    lda.b menu_buttons_repeating
    bit.b #$10
    beq .L3
    lda.b menu_list_first_row
    cmp.b menu_list_last_first_row
    beq MenuListToLast
    lda.b menu_list_last_first_row
    sec
    sbc.b menu_list_first_row
    cmp.b menu_list_page_rows
    bcs .L1
    bra .L2
.L1:
    lda.b menu_list_page_rows
.L2:
    sta.b menu_scratch_byte_1
    lda.b menu_list_first_row
    clc
    adc.b menu_scratch_byte_1
    sta.b menu_list_first_row
    lda.b menu_hand_list_row
    clc
    adc.b menu_scratch_byte_1
    sta.b menu_hand_list_row
    bra .L6
.L3:
    lda.b menu_buttons_repeating
    bit.b #$20
    beq MenuListPageNone
    lda.b menu_list_first_row
    beq MenuListToFirst
    cmp.b menu_list_page_rows
    bcs .L4
    lda.b menu_list_first_row
    bra .L5
.L4:
    lda.b menu_list_page_rows
.L5:
    sta.b menu_scratch_byte_1
    lda.b menu_list_first_row
    sec
    sbc.b menu_scratch_byte_1
    sta.b menu_list_first_row
    lda.b menu_hand_list_row
    sec
    sbc.b menu_scratch_byte_1
    sta.b menu_hand_list_row
.L6:
    jsr.w MenuSoundHand
    tdc
    lda.b menu_list_kind
    asl a
    tax
    jsr.w (MenuListDrawPageTable,x)
    sec
    rts

; @routine C3:1FD0 MenuListDrawItems
; WHAT IT DOES: Draws the item list anew after its page was turned.
; HOW: Finds the first tile map row, then writes all rows.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C31FD0, $C32036)
MenuListDrawItems:
    jsr.w MenuItemScrollTable
    jmp.w MenuItemRows

; @routine C3:1FD6 MenuListDrawMagic
; WHAT IT DOES: Draws the list of spells anew after its page was turned.
; HOW: Finds the first tile map row, then writes all rows.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C31FD6, $C3203C)
MenuListDrawMagic:
    jsr.w MenuListScrollTable
    jmp.w MenuMagicLines

; @routine C3:1FDC MenuListDrawLores
; WHAT IT DOES: Draws the list of lores anew after its page was turned.
; HOW: Finds the first tile map row, then writes all rows.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C31FDC, $C32042)
MenuListDrawLores:
    jsr.w MenuListScrollTable
    jmp.w MenuLoreLines

; @routine C3:1FE2 MenuListDrawRages
; WHAT IT DOES: Draws the list of rages anew after its page was turned.
; HOW: Finds the first tile map row, then writes all rows.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C31FE2, $C32048)
MenuListDrawRages:
    jsr.w MenuListScrollTable
    jmp.w MenuRageLines

; @routine C3:1FE8 MenuListDrawEspers
; WHAT IT DOES: Draws the list of espers anew after its page was turned.
; HOW: Finds the first tile map row, then writes all rows.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C31FE8, $C3204E)
MenuListDrawEspers:
    jsr.w MenuListScrollTable
    jmp.w MenuEsperLines

; @routine C3:1FEE MenuListDrawGear
; WHAT IT DOES: Draws the list of what a member can put on anew after its page was turned.
; HOW: Finds the first tile map row, then writes all rows.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C31FEE, $C32054)
MenuListDrawGear:
    jsr.w MenuGearListLines
    jmp.w MenuWearListDraw

; The jump table of MenuListTurnPage.
    %at($C31FC4, $C3202A)
MenuListDrawPageTable:
    dw lo16(MenuListDrawItems)
    dw lo16(MenuListDrawMagic)
    dw lo16(MenuListDrawLores)
    dw lo16(MenuListDrawRages)
    dw lo16(MenuListDrawEspers)
    dw lo16(MenuListDrawGear)
