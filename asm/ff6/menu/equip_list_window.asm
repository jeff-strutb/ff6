; The window with the things a member can put on: its rows, its cursor, its scroll bar.

; @routine C3:9AD3 MenuWearListCursor
; WHAT IT DOES: Moves the hand in the list of things to wear.
; HOW: Up to nine things stand still. A longer list scrolls: list kind 5 at $2A is the one for
; turning its pages, and if no page was turned the hand moves a row.
; WAITS: for the part of a line outside the picture, if a page is turned.
; Entry: the list's length at $9D89. Exit: nothing.
    %at($C39AD3, $C3A2C2)
MenuWearListCursor:
    lda.l menu_list_entries
    cmp.b #$0A
    bcs .L1
    jmp.w MenuGearListShortHandMove
.L1:
    lda.b #$05
    sta.b menu_list_kind
    jsr.w MenuListTurnPage
    bcs .L2
    jmp.w MenuGearListLongHandMove
.L2:
    rts

; @routine C3:9AEB MenuWearListOpen
; WHAT IT DOES: Puts the hand on the list of things to wear, and leaves a second hand on the slot.
; HOW: With up to nine things the hand's rows are as many as the things. With more, a scroll bar
; is started as well. Nothing is done for an empty list.
; WAITS: no.
; Entry: the list's length at $9D89. Exit: nothing.
    %at($C39AEB, $C3A2DA)
MenuWearListOpen:
    lda.l menu_list_entries
    beq .L2
    cmp.b #$0A
    bcs .L1
    jsr.w MenuSlotHandStart
    stz.b menu_list_first_row
    jsr.w MenuGearListShortHandLayout
    lda.l menu_list_entries
    sta.b menu_hand_rows
    jmp.w MenuGearListShortHandPlace
.L1:
    jsr.w MenuSlotHandStart
    jsr.w MenuWearListOpenLong
.L2:
    rts

; @routine C3:9B0D MenuWearListOpenLong
; WHAT IT DOES: Sets up the list of things to wear when it is longer than its window: the scroll
; bar, the hand, and how far it can go.
; HOW: The bar begins at line $60, and moves $6000 divided by the rows that are out of sight, in
; 256ths of a line, for each row.
; WAITS: no; the divider has the time it needs.
; Entry: the list's length at $9D89, 10 or more. Exit: nothing.
    %at($C39B0D, $C3A2FC)
MenuWearListOpenLong:
    stz.b menu_list_first_row
    jsr.w MenuListArrowStartMiddle
    rep #$20
    lda.w #$0060
    sta.l menu_task_bar_begin,x
    lda.w #$6000
    sta.w WRDIVL
    sep #$20
    lda.l menu_list_entries
    sec
    sbc.b #$09
    sta.w WRDIVB
    nop
    nop
    nop
    nop
    nop
    rep #$20
    lda.w RDDIVL
    sta.l menu_task_bar_step,x
    sep #$20
    ldy.b zero_word
    sty.b menu_hand_list_column
    jsr.w MenuGearListLongHandLayout
    jsr.w MenuGearListLongHandPlace
    lda.l menu_list_entries
    sec
    sbc.b #$09
    sta.b menu_list_last_first_row
    lda.b #$09
    sta.b menu_list_page_rows
    lda.b #$01
    sta.b menu_list_columns
    rts

; @routine C3:9C87 MenuNewFiguresWipe
; WHAT IT DOES: Wipes the column with the figures the item under the hand would give.
; HOW: Three tiles in each of nine lines, two lines apart, from $7CBF. The first line gets tile 0;
; the others get their own offset in the map, $80, $100 and so on, since the original's loop goes
; back past the clearing of A. Those words name other tiles than 0.
; WAITS: no.
; Entry: nothing. Exit: false.
    %at($C39C87, $C3A476)
MenuNewFiguresWipe:
    tdc
    tax
    ldy.w #$0009
    rep #$20
.L1:
    sta.l menu_new_figures_map,x
    inx
    inx
    sta.l menu_new_figures_map,x
    inx
    inx
    sta.l menu_new_figures_map,x
    inx
    inx
    txa
    clc
    adc.w #$007A
    tax
    dey
    bne .L1
    sep #$20
    rts

; @routine C3:9CAC MenuWearListDraw
; WHAT IT DOES: Draws the window's nine rows of the list of things to wear.
; HOW: The first thing shown and the map line it goes to come from the list's top row; the lines
; go round at 32. The word at $9BD0 in the scroll table is cleared to bring the list into view.
; If the list is empty nothing is drawn and the step at $27, the one the hand came from, is next.
; WAITS: for the part of a line outside the picture, where the multiplier may be used.
; Entry: the list's length at $9D89. Exit: nothing.
    %at($C39CAC, $C3A49B)
MenuWearListDraw:
    lda.l menu_list_entries
    beq .L3
    jsr.w MenuListFirstRow
    tdc
    lda.l menu_list_entries
    cmp.b #$09
    bcc .L1
    lda.b #$09
.L1:
    tay
.L2:
    phy
    jsr.w MenuWearListRow
    inc.b menu_scratch_entry
    lda.b menu_scratch_row
    inc a
    inc a
    and.b #$1F
    sta.b menu_scratch_row
    ply
    dey
    bne .L2
    rep #$20
    tdc
    sta.l menu_line_scroll_table+7
    sep #$20
    rts
.L3:
    lda.b menu_step_next
    sta.b menu_step
    rts

; @routine C3:9CE2 MenuWearListRow
; WHAT IT DOES: Draws one row of the list of things to wear.
; HOW: The name is plain ($20) if the item may go in the chosen slot, else in the colour $28. It is
; built at $9E89 with its place in front, and written. The Japanese version also writes how many
; of it the bag has.
; WAITS: for the part of a line outside the picture, where the multiplier may be used.
; Entry: the item's number in the list at $E5, the map line at $E6. Exit: nothing.
    %at($C39CE2, $C3A4D1)
MenuWearListRow:
    jsr.w MenuEquipSlotPlace
    tdc
    lda.b menu_scratch_entry
    jsr.w MenuEquipMayTake
    bcs .L1
    lda.b #$28
    bra .L2
.L1:
    lda.b #$20
.L2:
    sta.b menu_text_attribute
if !JP
    tdc
    lda.b menu_scratch_entry
    tax
    lda.l menu_counted_list,x
    tay
    lda.w bag_counts,y
    jsr.w MenuNumberByte
endif
    lda.b menu_scratch_row
    inc a
    ldx.w #ver($0002,$000C)
if !JP
    jsr.w MenuMapPlace
    jsr.w MenuDigitsLastTwoOfThree
    lda.b menu_scratch_row
    ldx.w #$0002
endif
    jsr.w MenuMapPlace
    rep #$20
    txa
    sta.l menu_built_text
    sep #$20
    tdc
    lda.b menu_scratch_entry
    tay
    jsr.w MenuWearListName
    jmp.w MenuBuiltText

; @routine C3:9D11 MenuWearListName
; WHAT IT DOES: Copies the name of an item of the list to the text that is built at $9E8B.
; HOW: Names have 13 letters in the US version and 9 in the Japanese, where the sign $CF follows;
; a 0 ends the text. For no item there are 13 or 12 blanks. The screen's multiplier finds the name.
; WAITS: for the part of a line outside the picture, where the multiplier may be used.
; Entry: Y is the item's number in the list. Exit: true if there was no item.
    %at($C39D11, $C3A51A)
MenuWearListName:
    ldx.w #$9E8B
    stx.w WMADDL
.L1:
    lda.w HVBJOY
    and.b #$40
    beq .L1
    tyx
    tdc
    lda.l menu_counted_list,x
    tay
    lda.w bag_items,y
    cmp.b #$FF
    beq .L3
    sta.w M7A
    stz.w M7A
if !JP == 0
    lda.b #$0D
else
    lda.b #$09
endif
    sta.w M7B
    sta.w M7B
    ldx.w MPYL
    ldy.w #ver($000D,$0009)
.L2:
    lda.l item_names,x
    sta.w WMDATA
    inx
    dey
    bne .L2
if !JP
    lda.b #$CF
    sta.w WMDATA
endif
    stz.w WMDATA
    rts
.L3:
    ldy.w #ver($000D,$000C)
    lda.b #$FF
.L4:
    sta.w WMDATA
    dey
    bne .L4
    stz.w WMDATA
    rts

; @routine C3:9DC4 MenuSlotHandStart
; WHAT IT DOES: Starts the task that leaves a hand on the chosen slot while the list has the other.
; HOW: A task of group 2, placed where the hand now stands.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C39DC4, $C3A5D2)
MenuSlotHandStart:
    lda.b #$02
    ldy.w #lo16(MenuSlotHandTask)
    jsr.w MenuTaskStart
    rep #$20
    lda.b menu_hand_place_x
    sta.l menu_task_across,x
    lda.b menu_hand_place_y
    sta.l menu_task_down,x
    sep #$20
    rts

; @routine C3:9DDD MenuSlotHandTask
; WHAT IT DOES: Task: the hand left on the chosen slot.
; HOW: Jump table of two states.
; WAITS: no.
; Entry: A is twice the state. Exit: false ends the task.
    %at($C39DDD, $C3A5EB)
MenuSlotHandTask:
    tax
    jmp.w (MenuSlotHandStateTable,x)

; @routine C3:9DE5 MenuSlotHandBegin
; WHAT IT DOES: First state of the hand on the slot: sets its pictures and draws it.
; HOW: Bit 0 of $46 is set to say it is wanted; the task's state goes on by one.
; WAITS: no.
; Entry: the task at $2D. Exit: as the second state.
    %at($C39DE5, $C3A5F3)
MenuSlotHandBegin:
    ldx.b menu_task_slot
    lda.b #$01
    tsb.b menu_hands_shown
    rep #$20
    lda.w #ver($088D,$0912)
    sta.w menu_task_animation,x
    sep #$20
    lda.b #$C3
    sta.w menu_task_animation_bank,x
    jsr.w MenuPicturesBegin
    inc.w menu_task_state,x

; @routine C3:9E00 MenuSlotHandDraw
; WHAT IT DOES: Second state of the hand on the slot: draws it as long as it is wanted.
; HOW: Bit 0 of $46; once it is clear the task ends.
; WAITS: no.
; Entry: the task at $2D. Exit: false ends the task, true keeps it.
    %at($C39E00, $C3A60E)
MenuSlotHandDraw:
    lda.b menu_hands_shown
    bit.b #$01
    beq .L1
    ldx.b menu_task_slot
    jsr.w MenuTaskDraw
    sec
    rts
.L1:
    clc
    rts

; The jump table of MenuSlotHandTask.
    %at($C39DE1, $C3A5EF)
MenuSlotHandStateTable:
    dw lo16(MenuSlotHandBegin)
    dw lo16(MenuSlotHandDraw)
