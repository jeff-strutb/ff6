; The item list's window made by scrolling line by line: the tables, and how a row slides in.

; @routine C3:7E2B MenuItemListEffects
; WHAT IT DOES: Sets the three line by line tables of the item screen.
; HOW: HDMA channel 5 writes layer 3's vertical scroll from a table in ROM, channel 6 layer 1's
; horizontal scroll from $7E:9A09, channel 7 layer 1's vertical scroll from $7E:9849, which
; moves with the list. $43 has the channels that are switched on.
; WAITS: no.
; Entry: the list's scroll at $49. Exit: carry set.
    %at($C37E2B, $C385DA)
MenuItemListEffects:
    lda.b #$02
    sta.w DMAP5
    lda.b #$12
    sta.w BBAD5
    ldy.w #ver($7F57,$8706)
    sty.w A1T5L
    lda.b #$C3
    sta.w A1B5
    lda.b #$C3
    sta.w DASB5
    lda.b #$20
    tsb.b menu_table_channels
    jsr.w MenuItemScrollTable
    ldx.b zero_word
.L1:
    lda.l item_across_table,x
    sta.l menu_layer_line_table,x
    inx
    cpx.w #$000D
    bne .L1
    lda.b #$02
    sta.w DMAP6
    lda.b #$0D
    sta.w BBAD6
    ldy.w #$9A09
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

; @routine C3:7E95 MenuItemScrollTable
; WHAT IT DOES: Builds the table that scrolls the item list's lines, for the row it is scrolled to.
; HOW: Copies C3:7EE7 to $7E:9849: a head of six entries, thirty for the ten rows, and the end.
; An entry is a count of lines and a word; sixteen times $49 is added to the words of the rows.
; WAITS: no.
; Entry: the scroll in rows at $49. Exit: nothing.
    %at($C37E95, $C38644)
MenuItemScrollTable:
    ldx.b zero_word
.L1:
    lda.l list_scroll_table_start,x
    sta.l menu_list_scroll_table,x
    inx
    cpx.w #$0012
    bne .L1
.L2:
    lda.l list_scroll_table_start,x
    sta.l menu_list_scroll_table,x
    inx
    tdc
    lda.b menu_list_map_row
    asl a
    asl a
    asl a
    asl a
    and.b #$FF
    rep #$20
    clc
    adc.l list_scroll_table_start,x
    sta.l menu_list_scroll_table,x
    sep #$20
    inx
    inx
    cpx.w #$006C
    bne .L2
.L3:
    lda.l list_scroll_table_start,x
    sta.l menu_list_scroll_table,x
    inx
    cpx.w #$0070
    bne .L3
    rts

; @routine C3:8105 MenuListSlide
; WHAT IT DOES: One frame of a list sliding by a row.
; HOW: Each row has three entries in the table at $7E:9849, and each of these moves by its own
; amount in a frame, so that the letters are squeezed at the edges. The amounts are at C3:815F,
; C3:816B and C3:8177, three words for the frames of one direction and three for the other;
; the sign of $41 says which.
; WAITS: no.
; Entry: frames left at $20. Exit: nothing.
    %at($C38105, $C38886)
MenuListSlide:
    ldx.w #$0012
.L1:
    sep #$20
    lda.l menu_list_scroll_table,x
    cmp.b #$1E
    beq .L4
    inx
    phx
    tdc
    lda.b menu_wait_frames
    rep #$20
    ldy.b menu_list_scroll_moved
    bmi .L2
    bra .L3
.L2:
    clc
    adc.w #$0003
.L3:
    asl a
    tax
    tay
    lda.l list_slide_upper,x
    plx
    clc
    adc.l menu_list_scroll_table,x
    sta.l menu_list_scroll_table,x
    inx
    inx
    inx
    phx
    tyx
    lda.l list_slide_middle,x
    plx
    clc
    adc.l menu_list_scroll_table,x
    sta.l menu_list_scroll_table,x
    inx
    inx
    inx
    phx
    tyx
    lda.l list_slide_lower,x
    plx
    clc
    adc.l menu_list_scroll_table,x
    sta.l menu_list_scroll_table,x
    inx
    inx
    bra .L1
.L4:
    rts

; @routine C3:8183 MenuListSlideTask
; WHAT IT DOES: The task that lets a list slide by a row when it is scrolled.
; HOW: Four states: back, on, the start of the wait, and the wait. Whoever scrolls the list sets the first
; or the second. The sliding itself is MenuListSlide, at the end of each frame.
; WAITS: no.
; Entry: A is twice the state. Exit: true while the task goes on, false when it is over.
    %at($C38183, $C38904)
MenuListSlideTask:
    tax
    jmp.w (MenuListSlideStateTable,x)

; @routine C3:818F MenuListSlideBack
; WHAT IT DOES: First state: the list slides back.
; HOW: The dots of a frame at $41 are -4; then the wait starts.
; WAITS: no.
; Entry: $2D is the task's slot. Exit: true while the task goes on, false when it is over.
    %at($C3818F, $C38910)
MenuListSlideBack:
    ldx.b menu_task_slot
    rep #$20
    lda.w #$FFFC
    sta.b menu_list_scroll_moved
    sep #$20
    bra MenuListSlideStart

; @routine C3:819C MenuListSlideOn
; WHAT IT DOES: Second state: the list slides on.
; HOW: The dots of a frame at $41 are 4; then the wait starts.
; WAITS: no.
; Entry: $2D is the task's slot. Exit: true while the task goes on, false when it is over.
    %at($C3819C, $C3891D)
MenuListSlideOn:
    ldx.b menu_task_slot
    rep #$20
    lda.w #$0004
    sta.b menu_list_scroll_moved
    sep #$20

; @routine C3:81A7 MenuListSlideStart
; WHAT IT DOES: Starts the wait for the sliding: three frames.
; HOW: The count at $20 is the one that the vertical blank takes down. The fourth state follows, at once
; for the first time.
; WAITS: no.
; Entry: $2D is the task's slot. Exit: true while the task goes on, false when it is over.
    %at($C381A7, $C38928)
MenuListSlideStart:
    ldx.b menu_task_slot
    lda.b #$03
    sta.w menu_task_state,x
    sta.b menu_wait_frames

; @routine C3:81B0 MenuListSlideWait
; WHAT IT DOES: Fourth state: asks for the sliding until the frames are over, then ends it.
; HOW: Bit 5 of $46 asks for it. At the end the bit is cleared and $41 is 0 again, so that what moves
; with the list stands still.
; WAITS: no.
; Entry: $2D is the task's slot. Exit: true while the task goes on, false when it is over.
    %at($C381B0, $C38931)
MenuListSlideWait:
    ldx.b menu_task_slot
    lda.b menu_wait_frames
    beq .L1
    lda.b #$20
    tsb.b menu_hands_shown
    sec
    rts
.L1:
    ldy.b zero_word
    sty.b menu_list_scroll_moved
    lda.b #$20
    trb.b menu_hands_shown
    clc
    rts

; The jump table of MenuListSlideTask.
    %at($C38187, $C38908)
MenuListSlideStateTable:
    dw lo16(MenuListSlideBack)
    dw lo16(MenuListSlideOn)
    dw lo16(MenuListSlideStart)
    dw lo16(MenuListSlideWait)
