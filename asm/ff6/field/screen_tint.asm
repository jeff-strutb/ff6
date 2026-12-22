; The colored light laid over the field: its fade and the map's own setting.

; @routine C0:1123 FieldTintStart
; WHAT IT DOES: Starts tinting the screen with a color, from an event command.
; HOW: The command byte holds the color's blue, green and red bits at the top,
; the speed in bits 3 and 4 and the strength in bits 0 to 2. The color bits and
; the strength as 4 * strength + 3 go to $54; the speed picks one of four fade
; steps, all with the top bit that makes the tint grow, for $4B. The vertical
; blank does the rest.
; WAITS: no.
; Entry: the command byte in the low half; the high half is part of the table
; index and is zero. Exit: nothing.
    %at($C01123, $C01123)
FieldTintStart:
    pha
    pha
    and.b #$E0
    sta.b field_scratch_1
    pla
    and.b #$07
    asl a
    asl a
    clc
    adc.b #$03
    ora.b field_scratch_1
    sta.b tint_colour
    pla
    and.b #$18
    lsr a
    lsr a
    lsr a
    tax
    lda.l tint_steps,x
    sta.b tint_step
    rts

; @routine C0:1638 FieldTintLoadMapSetting
; WHAT IT DOES: Sets the color math and the main and sub screens the map asks for.
; HOW: The map's setting number picks three bytes: which layers take part in
; the color math ($4F), the main screen's layers ($51, layer 1 always on) and the
; sub screen's ($53, and the register at once). $4E and $52 are the ones in use
; now; while a tint is fading ($4B) they are left alone, and the fade's end
; brings the new ones in.
; WAITS: no.
; Entry: the high half of a is part of the table index and is zero. Exit: nothing.
    %at($C01638, $C01638)
FieldTintLoadMapSetting:
    lda.w map_color_math_no
    asl a
    clc
    adc.w map_color_math_no
    tax
    lda.l color_math_settings,x
    sta.b colour_math_layers_kept
    lda.b #$22
    sta.b colour_math_control
    lda.b tint_step
    bne .L1
    lda.b colour_math_layers_kept
    sta.b colour_math_layers
.L1:
    lda.l color_math_settings+1,x
    ora.b #$01
    sta.b main_screen_layers
    lda.l color_math_settings+2,x
    sta.b sub_screen_layers_kept
    sta.w TS
    lda.b tint_step
    bne .L2
    lda.b sub_screen_layers_kept
    sta.b sub_screen_layers
.L2:
    rts
