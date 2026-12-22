; The dialogue window opening and shutting, a step a frame.

; @routine C0:3081 FieldWindowOpenClose
; WHAT IT DOES: Takes the dialogue window one step further open or shut. It
; is called once a frame; opening grows it from one row of 8 lines to nine.
; HOW: $BA is the window's state (0 none, top bit set shutting, else opening),
; $BB the step, 0 to 5, $BC the row of the screen it starts at. Each step has
; nine words in the ROM tables, one for each row. Opening, a row that the
; step reaches for the first time has its pointers saved, and every row
; inside the window gets the window's. Shutting, the row's pointers are put
; back in the same order of steps, backwards. $0564 says whether the window
; has a background or is text over the map, which has fewer tables to change.
; At step 5 opening does nothing more; shutting past step 0 clears $BA.
; The high byte of A goes into both indexes; it is always 0.
; WAITS: no.
; Entry: a, only its high byte counts. Exit: A.
    %at($C03081, $C03081)
FieldWindowOpenClose:
    lda.b dialog_window_state
    bne .L2
.L1:
    rts
.L2:
    lda.b dialog_window_first_row
    asl a
    clc
    adc.b dialog_window_first_row
    tax
    lda.b dialog_window_state
    bpl .L3
    jmp.w .L13
.L3:
    lda.b dialog_window_step
    cmp.b #$05
    beq .L1
    asl a
    sta.b field_scratch_1
    asl a
    asl a
    asl a
    clc
    adc.b field_scratch_1
    tay
    lda.w dialog_text_only
    beq .L4
    jmp.w .L8
.L4:
    lda.b #$C0
    pha
    plb
    rep #$20
    lda.w #$0009
    sta.b field_scratch_3
.L5:
    lda.w window_step_new_rows,y
    beq .L6
    lda.l layer1_scroll_table+1,x
    sta.l layer1_scroll_table_saved,x
    lda.l layer3_scroll_table+1,x
    sta.l layer3_scroll_table_saved,x
    lda.l window_shape_table+1,x
    sta.l window_shape_table_saved,x
    lda.l colour_math_table+1,x
    sta.l colour_math_table_saved,x
if !JP == 0
    lda.l tilemap_table+1,x
else
    lda.l tilemap_table+49,x
endif
    sta.l tilemap_table_saved,x
    lda.l fixed_colour_table+1,x
    sta.l fixed_colour_table_saved,x
    lda.l layers_table+1,x
    sta.l layers_table_saved,x
.L6:
    lda.w window_step_frame_scroll,y
    beq .L7
    sta.l layer1_scroll_table+1,x
    lda.w window_step_text_scroll,y
    sta.l layer3_scroll_table+1,x
    lda.w window_step_shape,y
    sta.l window_shape_table+1,x
    lda.w window_step_math,y
    sta.l colour_math_table+1,x
    lda.w window_step_tilemaps,y
if !JP == 0
    sta.l tilemap_table+1,x
else
    sta.l tilemap_table+49,x
endif
    lda.w window_step_colour,y
    sta.l fixed_colour_table+1,x
    lda.w window_step_layers,y
    sta.l layers_table+1,x
.L7:
    iny
    iny
    inx
    inx
    inx
    dec.b field_scratch_3
    bne .L5
    tdc
    sep #$20
    inc.b dialog_window_step
    tdc
    pha
    plb
    rts
.L8:
    lda.b #$C0
    pha
    plb
    rep #$20
    lda.w #$0009
    sta.b field_scratch_3
.L9:
    lda.w window_step_new_rows,y
    beq .L10
    lda.l layer3_scroll_table+1,x
    sta.l layer3_scroll_table_saved,x
    lda.l window_shape_table+1,x
    sta.l window_shape_table_saved,x
if !JP == 0
    lda.l tilemap_table+1,x
else
    lda.l tilemap_table+49,x
endif
    sta.l tilemap_table_saved,x
    lda.l colour_math_table+1,x
    sta.l colour_math_table_saved,x
    lda.l layers_table+1,x
    sta.l layers_table_saved,x
.L10:
    lda.w window_step_text_scroll,y
    beq .L12
    sta.l layer3_scroll_table+1,x
    lda.w window_step_shape,y
    sta.l window_shape_table+1,x
    lda.w text_step_tilemaps,y
if !JP == 0
    sta.l tilemap_table+1,x
else
    sta.l tilemap_table+49,x
endif
    lda.l bank0(event_flags)+88
    and.w #$0001
    bne .L11
    lda.w #$8C73
    sta.l colour_math_table+1,x
    lda.w text_step_layers,y
    sta.l layers_table+1,x
    bra .L12
.L11:
    lda.w #$81A3
    sta.l layers_table+1,x
.L12:
    iny
    iny
    inx
    inx
    inx
    dec.b field_scratch_3
    bne .L9
    tdc
    sep #$20
    inc.b dialog_window_step
    tdc
    pha
    plb
    rts
.L13:
    lda.b dialog_window_step
    bne .L14
    jmp.w .L21
.L14:
    dec.b dialog_window_step
    lda.b dialog_window_step
    asl a
    sta.b field_scratch_1
    asl a
    asl a
    asl a
    clc
    adc.b field_scratch_1
    tay
    lda.w dialog_text_only
    beq .L15
    jmp.w .L18
.L15:
    lda.b #$C0
    pha
    plb
    rep #$20
    lda.w #$0009
    sta.b field_scratch_3
.L16:
    lda.w window_step_new_rows,y
    beq .L17
    lda.l layer1_scroll_table_saved,x
    sta.l layer1_scroll_table+1,x
    lda.l layer3_scroll_table_saved,x
    sta.l layer3_scroll_table+1,x
    lda.l window_shape_table_saved,x
    sta.l window_shape_table+1,x
    lda.l colour_math_table_saved,x
    sta.l colour_math_table+1,x
    lda.l tilemap_table_saved,x
if !JP == 0
    sta.l tilemap_table+1,x
else
    sta.l tilemap_table+49,x
endif
    lda.l fixed_colour_table_saved,x
    sta.l fixed_colour_table+1,x
    lda.l layers_table_saved,x
    sta.l layers_table+1,x
.L17:
    iny
    iny
    inx
    inx
    inx
    dec.b field_scratch_3
    bne .L16
    tdc
    sep #$20
    tdc
    pha
    plb
    rts
.L18:
    lda.b #$C0
    pha
    plb
    rep #$20
    lda.w #$0009
    sta.b field_scratch_3
.L19:
    lda.w window_step_new_rows,y
    beq .L20
    lda.l layer3_scroll_table_saved,x
    sta.l layer3_scroll_table+1,x
    lda.l window_shape_table_saved,x
    sta.l window_shape_table+1,x
    lda.l tilemap_table_saved,x
if !JP == 0
    sta.l tilemap_table+1,x
else
    sta.l tilemap_table+49,x
endif
    lda.l colour_math_table_saved,x
    sta.l colour_math_table+1,x
    lda.l layers_table_saved,x
    sta.l layers_table+1,x
.L20:
    iny
    iny
    inx
    inx
    inx
    dec.b field_scratch_3
    bne .L19
    tdc
    sep #$20
    tdc
    pha
    plb
    rts
.L21:
    stz.b dialog_window_state
    rts
