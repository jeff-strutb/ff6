; Fading the picture in and out, fading the added or subtracted colour, and the mosaic flash.

; @routine C0:0E37 FieldMosaicFlash
; WHAT IT DOES: The mosaic that runs over the picture when poison hurts the party, or an event
; asks for it: the blocks grow and shrink again.
; HOW: $0796 counts down by sixteen times the speed plus one each frame; its high byte picks the
; mosaic register's value from a table that goes up and down. That value goes to the eight
; lines' worth of the mosaic column in the table sent line by line. When the count falls below 0
; it is held at 0 and the speed is cleared (a 16-bit write, which also clears $11F1). At speed 0 the
; mosaic is off.
; WAITS: no.
; Entry: what the accumulator holds; its high byte counts in the first sum and should be 0. Exit: nothing.
    %at($C00E37, $C00E37)
FieldMosaicFlash:
    lda.w mosaic_speed
    beq .L2
    inc a
    rep #$20
    asl a
    asl a
    asl a
    asl a
    sta.b vblank_scratch_2
    lda.w mosaic_count
    sec
    sbc.b vblank_scratch_2
    sta.w mosaic_count
    bpl .L1
    stz.w mosaic_count
    stz.w mosaic_speed
.L1:
    tdc
    sep #$20
    lda.w mosaic_count+1
    tax
    lda.l mosaic_flash_table,x
.L2:
    sta.l tilemap_set_map
    sta.l tilemap_set_map+4
    sta.l tilemap_set_map+8
    sta.l tilemap_set_map+12
    sta.l tilemap_set_map+16
    sta.l tilemap_set_map+20
    sta.l tilemap_set_map+24
    sta.l tilemap_set_map+28
    rts

; @routine C0:0F4D FieldFadeIn
; WHAT IT DOES: Starts the fade in after a map was brought in.
; HOW: One step of brightness a frame, from the first.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C00F4D, $C00F4D)
FieldFadeIn:
    lda.b #$10
    sta.b field_fade_step
    lda.b #$10
    sta.b fade_brightness
    rts

; @routine C0:0F56 FieldFadeOut
; WHAT IT DOES: Starts the fade out before a map, a battle or the menu.
; HOW: One step of brightness a frame, from the brightest.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C00F56, $C00F56)
FieldFadeOut:
    lda.b #$90
    sta.b field_fade_step
    lda.b #$F0
    sta.b fade_brightness
    rts

; @routine C0:0F5F FieldFadeFrame
; WHAT IT DOES: Moves the picture's fade on by a frame and sets the brightness.
; HOW: The level at $4C has the brightness in its upper four bits, so that slow fades are possible.
; Going in stops when those are full, going out when the whole level is 0; a finished fade
; clears its order at $4A. A step that does not divide the level would run past the end.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C00F5F, $C00F5F)
FieldFadeFrame:
    lda.b field_fade_step
    bmi .L1
    lda.b fade_brightness
    and.b #$F0
    cmp.b #$F0
    beq .L2
    lda.b field_fade_step
    and.b #$1F
    clc
    adc.b fade_brightness
    sta.b fade_brightness
    bra .L3
.L1:
    lda.b fade_brightness
    beq .L2
    lda.b field_fade_step
    and.b #$1F
    sta.b vblank_scratch_2
    lda.b fade_brightness
    sec
    sbc.b vblank_scratch_2
    sta.b fade_brightness
    bra .L3
.L2:
    stz.b field_fade_step
.L3:
    lda.b fade_brightness
    lsr a
    lsr a
    lsr a
    lsr a
    sta.w INIDISP
    rts

; @routine C0:102B FieldColourAddFade
; WHAT IT DOES: Starts a fade that adds a colour to the picture.
; HOW: Keeps the layers' settings, takes the second screen away so that the fixed colour is
; what is added, and sets the adding.
; WAITS: no.
; Entry: the event's byte: colour in the top three bits, speed in the next two, strength in
; the low three. Exit: nothing.
    %at($C0102B, $C0102B)
FieldColourAddFade:
    pha
    lda.b colour_math_layers
    sta.b colour_math_layers_kept
    lda.b sub_screen_layers
    sta.b sub_screen_layers_kept
    stz.b sub_screen_layers
    lda.b #$07
    sta.b colour_math_layers
    pla
    bra FieldColourFadeSet

; @routine C0:103D FieldColourTakeFade
; WHAT IT DOES: Starts a fade that takes a colour away from the picture.
; HOW: As the adding one, with the mathematics set to subtract.
; WAITS: no.
; Entry: the event's byte: colour, speed and strength. Exit: nothing.
    %at($C0103D, $C0103D)
FieldColourTakeFade:
    pha
    lda.b colour_math_layers
    sta.b colour_math_layers_kept
    lda.b sub_screen_layers
    sta.b sub_screen_layers_kept
    stz.b sub_screen_layers
    lda.b #$87
    sta.b colour_math_layers
    pla

; @routine C0:104D FieldColourFadeSet
; WHAT IT DOES: The end both colour fades share: takes the event's byte apart and starts from
; no colour at all.
; HOW: The byte gives the colour with its strength ($54) and the speed ($4B).
; WAITS: no.
; Entry: the event's byte. Exit: nothing.
    %at($C0104D, $C0104D)
FieldColourFadeSet:
    jsr.w FieldTintStart
    stz.b tint_strength
    rts

; @routine C0:1053 FieldColourFadeFrame
; WHAT IT DOES: Moves the colour fade on by a frame and sets the fixed colour and the
; layers' mathematics for the picture.
; HOW: The strength is at $4D, eight times what the picture chip takes. With bit 7 of the
; speed at $4B set it rises to the strength asked for (going past it only drops the odd
; part, which holds it there as the speeds divide eight). Otherwise it falls, and at 0 the settings kept when
; the fade began come back. The values go into the first eight entries of the tables that are
; sent line by line, not to the registers.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C01053, $C01053)
FieldColourFadeFrame:
    lda.b tint_step
    bpl .L1
    and.b #$7F
    clc
    adc.b tint_strength
    sta.b tint_strength
    lda.b tint_colour
    and.b #$1F
    asl a
    asl a
    asl a
    cmp.b tint_strength
    bcs .L3
    lda.b tint_strength
    and.b #$F8
    sta.b tint_strength
    jmp.w .L3
.L1:
    lda.b tint_strength
    beq .L2
    sec
    sbc.b tint_step
    sta.b tint_strength
    bra .L3
.L2:
    lda.b colour_math_layers_kept
    sta.b colour_math_layers
    lda.b sub_screen_layers_kept
    sta.b sub_screen_layers
    stz.b tint_step
.L3:
    lda.b tint_strength
    lsr a
    lsr a
    lsr a
    sta.b vblank_scratch_1
    beq .L4
    lda.b tint_colour
    and.b #$E0
    beq .L4
    ora.b vblank_scratch_1
    bra .L5
.L4:
    lda.b #$E0
.L5:
    sta.l fixed_colour_none
    sta.l fixed_colour_none+2
    sta.l fixed_colour_none+4
    sta.l fixed_colour_none+6
    sta.l fixed_colour_none+8
    sta.l fixed_colour_none+10
    sta.l fixed_colour_none+12
    sta.l fixed_colour_none+14
    lda.b colour_math_layers
    sta.l colour_math_set_map+1
    sta.l colour_math_set_map+3
    sta.l colour_math_set_map+5
    sta.l colour_math_set_map+7
    sta.l colour_math_set_map+9
    sta.l colour_math_set_map+11
    sta.l colour_math_set_map+13
    sta.l colour_math_set_map+15
    lda.b colour_math_control
    sta.l colour_math_set_map
    sta.l colour_math_set_map+2
    sta.l colour_math_set_map+4
    sta.l colour_math_set_map+6
    sta.l colour_math_set_map+8
    sta.l colour_math_set_map+10
    sta.l colour_math_set_map+12
    sta.l colour_math_set_map+14
    lda.b sub_screen_layers
    sta.l layers_set_map+1
    sta.l layers_set_map+3
    sta.l layers_set_map+5
    sta.l layers_set_map+7
    sta.l layers_set_map+9
    sta.l layers_set_map+11
    sta.l layers_set_map+13
    sta.l layers_set_map+15
    rts
