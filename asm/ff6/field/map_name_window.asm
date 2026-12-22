; The band of the screen where a map's name is shown: its window put in and taken out.

; @routine C0:2EA8 MapNameOpenWindow
; WHAT IT DOES: Puts the window for a map's name on the screen, 32 lines high,
; from line 8 on, and saves what was there.
; HOW: Of each of seven HDMA tables four pointers are saved and then turned
; to the window's own values. The original writes all 56 moves out one by one.
; WAITS: no.
; Entry: nothing. Exit: 0.
    %at($C02EA8, $C02EA8)
MapNameOpenWindow:
    lda.b #$7E
    pha
    plb
    rep #$20
    lda.w layer1_scroll_table+4
    sta.w layer1_scroll_table_saved+3
    lda.w layer1_scroll_table+7
    sta.w layer1_scroll_table_saved+6
    lda.w layer1_scroll_table+10
    sta.w layer1_scroll_table_saved+9
    lda.w layer1_scroll_table+13
    sta.w layer1_scroll_table_saved+12
    lda.w layer3_scroll_table+4
    sta.w layer3_scroll_table_saved+3
    lda.w layer3_scroll_table+7
    sta.w layer3_scroll_table_saved+6
    lda.w layer3_scroll_table+10
    sta.w layer3_scroll_table_saved+9
    lda.w layer3_scroll_table+13
    sta.w layer3_scroll_table_saved+12
    lda.w window_shape_table+4
    sta.w window_shape_table_saved+3
    lda.w window_shape_table+7
    sta.w window_shape_table_saved+6
    lda.w window_shape_table+10
    sta.w window_shape_table_saved+9
    lda.w window_shape_table+13
    sta.w window_shape_table_saved+12
    lda.w colour_math_table+4
    sta.w colour_math_table_saved+3
    lda.w colour_math_table+7
    sta.w colour_math_table_saved+6
    lda.w colour_math_table+10
    sta.w colour_math_table_saved+9
    lda.w colour_math_table+13
    sta.w colour_math_table_saved+12
if !JP == 0
    lda.w tilemap_table+4
else
    lda.w tilemap_table+52
endif
    sta.w tilemap_table_saved+3
if !JP == 0
    lda.w tilemap_table+7
else
    lda.w tilemap_table+55
endif
    sta.w tilemap_table_saved+6
if !JP == 0
    lda.w tilemap_table+10
else
    lda.w jp_tilemap_table_end
endif
    sta.w tilemap_table_saved+9
if !JP == 0
    lda.w tilemap_table+13
else
    lda.w tilemap_table+61
endif
    sta.w tilemap_table_saved+12
    lda.w fixed_colour_table+4
    sta.w fixed_colour_table_saved+3
    lda.w fixed_colour_table+7
    sta.w fixed_colour_table_saved+6
    lda.w fixed_colour_table+10
    sta.w fixed_colour_table_saved+9
    lda.w fixed_colour_table+13
    sta.w fixed_colour_table_saved+12
    lda.w layers_table+4
    sta.w layers_table_saved+3
    lda.w layers_table+7
    sta.w layers_table_saved+6
    lda.w layers_table+10
    sta.w layers_table_saved+9
    lda.w layers_table+13
    sta.w layers_table_saved+12
    lda.w #$8533
    sta.w layer1_scroll_table+4
    sta.w layer1_scroll_table+7
    sta.w layer1_scroll_table+10
    lda.w #$8553
    sta.w layer1_scroll_table+13
    lda.w #$8573
    sta.w layer3_scroll_table+4
    lda.w #$8583
    sta.w layer3_scroll_table+7
    lda.w #$8593
    sta.w layer3_scroll_table+10
    lda.w #$85A3
    sta.w layer3_scroll_table+13
    lda.w #$8CA3
    sta.w window_shape_table+4
    lda.w #$8CA3
    sta.w window_shape_table+7
    lda.w #$8CA3
    sta.w window_shape_table+10
    lda.w #$8CA3
    sta.w window_shape_table+13
    lda.w #$8BD3
    sta.w colour_math_table+4
    lda.w #$8BE3
    sta.w colour_math_table+7
    lda.w #$8BF3
    sta.w colour_math_table+10
    lda.w #$8C03
    sta.w colour_math_table+13
    lda.w #$81B3
if !JP == 0
    sta.w tilemap_table+4
else
    sta.w tilemap_table+52
endif
if !JP == 0
    sta.w tilemap_table+7
else
    sta.w tilemap_table+55
endif
if !JP == 0
    sta.w tilemap_table+10
else
    sta.w jp_tilemap_table_end
endif
if !JP == 0
    sta.w tilemap_table+13
else
    sta.w tilemap_table+61
endif
    lda.w #$8A43
    sta.w fixed_colour_table+4
    lda.w #$8A53
    sta.w fixed_colour_table+7
    lda.w #$8A63
    sta.w fixed_colour_table+10
    lda.w #$8A73
    sta.w fixed_colour_table+13
    lda.w #$8183
    sta.w layers_table+4
    sta.w layers_table+7
    sta.w layers_table+10
    sta.w layers_table+13
    tdc
    sep #$20
    tdc
    pha
    plb
    rts

; @routine C0:2FED MapNameCloseWindow
; WHAT IT DOES: Takes the window with the map's name off the screen, if there
; is one. It goes when an event is started on the map, and when
; its own clock runs out.
; HOW: Puts the saved pointers back into the seven HDMA tables, then clears
; the flag, the clock at $0567 and the state of the text at $0568.
; WAITS: no.
; Entry: a's high byte is handed back when there is no such window. Exit: 9,
; or a with 0 in its low byte when there was nothing to do.
    %at($C02FED, $C02FED)
MapNameCloseWindow:
    lda.w map_name_wanted
    beq .L2
    lda.b #$7E
    pha
    plb
    ldx.b zero_word
    rep #$20
.L1:
    lda.w layer1_scroll_table_saved+3,x
    sta.w layer1_scroll_table+4,x
    lda.w layer3_scroll_table_saved+3,x
    sta.w layer3_scroll_table+4,x
    lda.w window_shape_table_saved+3,x
    sta.w window_shape_table+4,x
    lda.w colour_math_table_saved+3,x
    sta.w colour_math_table+4,x
    lda.w tilemap_table_saved+3,x
if !JP == 0
    sta.w tilemap_table+4,x
else
    sta.w tilemap_table+52,x
endif
    lda.w fixed_colour_table_saved+3,x
    sta.w fixed_colour_table+4,x
    lda.w layers_table_saved+3,x
    sta.w layers_table+4,x
    inx
    inx
    inx
    cpx.w #$000C
    bne .L1
    tdc
    sep #$20
    tdc
    pha
    plb
    stz.w map_name_wanted
    stz.w map_name_clock
    stz.w dialog_state
    lda.b #$09
    sta.b dialog_clear_step
.L2:
    rts

; @routine C0:3040 FieldSaveWindowBand
; WHAT IT DOES: Saves eight entries, 64 screen lines, of six HDMA tables from
; the text window's top line on. Nothing calls it: the opening of the text
; window saves its entries itself.
; HOW: The first entry is the number at $BC. The table of what is on the main and sub screen is left out.
; WAITS: no.
; Entry: a's high byte would be added to the offset times 256. Exit: nothing.
    %at($C03040, $C03040)
FieldSaveWindowBand:
    lda.b #$7E
    pha
    plb
    lda.b dialog_window_first_row
    asl a
    clc
    adc.b dialog_window_first_row
    tax
    ldy.w #$0008
    rep #$20
if !JP == 0
.L1:
    lda.w tilemap_table+1,x
else
.L1:
    lda.w tilemap_table+49,x
endif
    sta.w tilemap_table_saved,x
    lda.w layer1_scroll_table+1,x
    sta.w layer1_scroll_table_saved,x
    lda.w layer3_scroll_table+1,x
    sta.w layer3_scroll_table_saved,x
    lda.w window_shape_table+1,x
    sta.w window_shape_table_saved,x
    lda.w fixed_colour_table+1,x
    sta.w fixed_colour_table_saved,x
    lda.w colour_math_table+1,x
    sta.w colour_math_table_saved,x
    inx
    inx
    inx
    dey
    bne .L1
    tdc
    sep #$20
    tdc
    pha
    plb
    rts
