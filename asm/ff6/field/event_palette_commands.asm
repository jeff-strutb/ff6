; Event commands that change colours. The palettes as they should be are at
; $7200 (backgrounds) and $7300 (sprites), those on show at $7400 and $7500.

; @routine C0:A5FD EventTintBackgrounds
; WHAT IT DOES: Event command $50: changes the background colours by one step.
; HOW: Works on colours 4 to 119, so the first four and the last eight are left
; alone. The top three bits of the parameter choose among seven changes.
; WAITS: no.
; Entry: the parameter byte after the command. Exit: the script is left until the next pass.
    %at($C0A5FD, $C0A532)
EventTintBackgrounds:
    lda.b #$08
    sta.b color_range_first
    lda.b #$F0
    sta.b color_range_end
    jsr.w EventTintAmounts
    dec a
    bne .L1
    jsr.w FieldBgColorsStepUpToLimit
    bra .L7
.L1:
    dec a
    bne .L2
    jsr.w FieldBgColorsWhite
    bra .L7
.L2:
    dec a
    bne .L3
    jsr.w FieldBgColorsStepDownToLoaded
    bra .L7
.L3:
    dec a
    bne .L4
    jsr.w FieldBgColorsStepDownToLimit
    bra .L7
.L4:
    dec a
    bne .L5
    jsr.w FieldBgColorsSubtract
    bra .L7
.L5:
    dec a
    bne .L6
    jsr.w FieldBgColorsStepUpToLoaded
    bra .L7
.L6:
    jsr.w FieldBgColorsRestore
.L7:
    lda.b #$02
    jmp.w EventPassCommand

; @routine C0:A640 EventTintBackgroundRange
; WHAT IT DOES: Event command $51: changes some of the background colours by one step.
; HOW: As command $50, for the colours from the first to the last named.
; WAITS: no.
; Entry: parameter, first and last colour after the command. Exit: the script is left until
; the next pass.
    %at($C0A640, $C0A575)
EventTintBackgroundRange:
    lda.b event_parameters+1
    asl a
    sta.b color_range_first
    lda.b event_parameters+2
    inc a
    asl a
    sta.b color_range_end
    jsr.w EventTintAmounts
    dec a
    bne .L1
    jsr.w FieldBgColorsStepUpToLimit
    bra .L7
.L1:
    dec a
    bne .L2
    jsr.w FieldBgColorsWhite
    bra .L7
.L2:
    dec a
    bne .L3
    jsr.w FieldBgColorsStepDownToLoaded
    bra .L7
.L3:
    dec a
    bne .L4
    jsr.w FieldBgColorsStepDownToLimit
    bra .L7
.L4:
    dec a
    bne .L5
    jsr.w FieldBgColorsSubtract
    bra .L7
.L5:
    dec a
    bne .L6
    jsr.w FieldBgColorsStepUpToLoaded
    bra .L7
.L6:
    jsr.w FieldBgColorsRestore
.L7:
    lda.b #$04
    jmp.w EventPassCommand

; @routine C0:A686 EventTintSprites
; WHAT IT DOES: Event command $52: changes all the sprite colours by one step.
; HOW: First and end offset are both zero, which goes round the whole 256 bytes.
; WAITS: no.
; Entry: the parameter byte after the command. Exit: the script is left until the next pass.
    %at($C0A686, $C0A5BB)
EventTintSprites:
    stz.b color_range_first
    stz.b color_range_end
    jsr.w EventTintAmounts
    dec a
    bne .L1
    jsr.w FieldSpriteColorsStepUpToLimit
    bra .L7
.L1:
    dec a
    bne .L2
    jsr.w FieldSpriteColorsWhite
    bra .L7
.L2:
    dec a
    bne .L3
    jsr.w FieldSpriteColorsStepDownToLoaded
    bra .L7
.L3:
    dec a
    bne .L4
    jsr.w FieldSpriteColorsStepDownToLimit
    bra .L7
.L4:
    dec a
    bne .L5
    jsr.w FieldSpriteColorsSubtract
    bra .L7
.L5:
    dec a
    bne .L6
    jsr.w FieldSpriteColorsStepUpToLoaded
    bra .L7
.L6:
    jsr.w FieldSpriteColorsRestore
.L7:
    lda.b #$02
    jmp.w EventPassCommand

; @routine C0:A6C5 EventTintSpriteRange
; WHAT IT DOES: Event command $53: changes some of the sprite colours by one step.
; HOW: As command $52, for the colours from the first to the last named.
; WAITS: no.
; Entry: parameter, first and last colour after the command. Exit: the script is left until
; the next pass.
    %at($C0A6C5, $C0A5FA)
EventTintSpriteRange:
    lda.b event_parameters+1
    asl a
    sta.b color_range_first
    lda.b event_parameters+2
    inc a
    asl a
    sta.b color_range_end
    jsr.w EventTintAmounts
    dec a
    bne .L1
    jsr.w FieldSpriteColorsStepUpToLimit
    bra .L7
.L1:
    dec a
    bne .L2
    jsr.w FieldSpriteColorsWhite
    bra .L7
.L2:
    dec a
    bne .L3
    jsr.w FieldSpriteColorsStepDownToLoaded
    bra .L7
.L3:
    dec a
    bne .L4
    jsr.w FieldSpriteColorsStepDownToLimit
    bra .L7
.L4:
    dec a
    bne .L5
    jsr.w FieldSpriteColorsSubtract
    bra .L7
.L5:
    dec a
    bne .L6
    jsr.w FieldSpriteColorsStepUpToLoaded
    bra .L7
.L6:
    jsr.w FieldSpriteColorsRestore
.L7:
    lda.b #$04
    jmp.w EventPassCommand

; @routine C0:A70B EventTintAmounts
; WHAT IT DOES: Reads a tint command's parameter: which change, on red, green and blue, how strong.
; HOW: Bits 0 and 1 choose the strength from three small tables; bit 4 lets red have it
; (to $1A), bit 3 green (to $20) and bit 2 blue (to $1B), the others getting zero. With
; bit 7 set all three are turned over within their bits.
; WAITS: no.
; Entry: the parameter in $EB. Exit: its top three bits, 0 to 7.
    %at($C0A70B, $C0A640)
EventTintAmounts:
    stz.b field_scratch_1
    stz.b field_scratch_1+1
    stz.b field_scratch_4
    stz.b field_scratch_4+1
    lda.b event_parameters
    and.b #$03
    asl a
    tax
    lda.b event_parameters
    and.b #$10
    beq .L1
    lda.l tint_red_table,x
    sta.b field_scratch_1
.L1:
    lda.b event_parameters
    and.b #$08
    beq .L2
    rep #$20
    lda.l tint_green_table,x
    sta.b field_scratch_4
    tdc
    sep #$20
.L2:
    lda.b event_parameters
    and.b #$04
    beq .L3
    lda.l tint_blue_table,x
    sta.b field_scratch_1+1
.L3:
    lda.b event_parameters
    bpl .L4
    lda.b field_scratch_1
    eor.b all_ones_word
    and.b #$1F
    sta.b field_scratch_1
    lda.b field_scratch_1+1
    eor.b all_ones_word
    and.b #$7C
    sta.b field_scratch_1+1
    rep #$20
    lda.b field_scratch_4
    eor.b all_ones_word
    and.w #$03E0
    sta.b field_scratch_4
    tdc
    sep #$20
.L4:
    lda.b event_parameters
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    rts

; @routine C0:A9FA EventLoadPalette
; WHAT IT DOES: Event command $60: puts another sixteen colours in one of the palettes.
; HOW: Copies 32 bytes from E6:8000 to both the kept palettes at $7200 and those on
; show at $7400. Palettes 8 to 15 are the sprites'.
; WAITS: no.
; Entry: the palette to fill and the set in ROM, after the command. Exit: what the
; script's next commands leave.
    %at($C0A9FA, $C0A92F)
EventLoadPalette:
    rep #$20
    lda.b event_parameters
    and.w #$00FF
    asl a
    asl a
    asl a
    asl a
    asl a
    tay
    lda.b event_parameters+1
    and.w #$00FF
    asl a
    asl a
    asl a
    asl a
    asl a
    tax
    tdc
    sep #$20
    lda.b #$7E
    pha
    plb
    rep #$20
    lda.w #$0010
    sta.b field_scratch_3
.L1:
    lda.l object_colour_sets,x
    sta.w background_colours_kept,y
    sta.w background_colours,y
    inx
    inx
    iny
    iny
    dec.b field_scratch_3
    bne .L1
    tdc
    sep #$20
    tdc
    pha
    plb
    lda.b #$03
    jmp.w EventNextCommand

; @routine C0:AA3D EventColoursToOneShade
; WHAT IT DOES: Event command $61: turns a range of colours into shades of one colour, such as grey.
; HOW: The mean of a colour's red, green and blue, by the hardware divider, is put in all three;
; a mask from an eight entry table then keeps the parts asked for. Reads the kept
; palettes at $7200 and writes those on show at $7400.
; WAITS: no.
; Entry: the shade, the first and the last colour after the command. Exit: what the
; script's next commands leave.
    %at($C0AA3D, $C0A972)
EventColoursToOneShade:
    lda.b event_parameters
    asl a
    tax
    rep #$20
    lda.l shade_mask_table,x
    sta.b field_scratch_4
    tdc
    sep #$20
    lda.b event_parameters+2
    inc a
    sec
    sbc.b event_parameters+1
    tay
    lda.b event_parameters+1
    rep #$20
    asl a
    tax
    tdc
    sep #$20
.L1:
    lda.l background_colours_kept,x
    and.b #$1F
    sta.b field_scratch_3
    lda.l background_colours_kept+1,x
    lsr a
    lsr a
    and.b #$1F
    clc
    adc.b field_scratch_3
    sta.b field_scratch_3
    stz.b field_scratch_3+1
    rep #$20
    lda.l background_colours_kept,x
    asl a
    asl a
    asl a
    xba
    and.w #$001F
    clc
    adc.b field_scratch_3
    sta.w WRDIVL
    sep #$20
    lda.b #$03
    sta.w WRDIVB
    nop
    nop
    nop
    nop
    nop
    inx
    inx
    lda.w RDDIVL
    asl a
    asl a
    xba
    lda.w RDDIVL
    rep #$20
    sta.b field_scratch_3
    lda.w RDDIVL
    xba
    lsr a
    lsr a
    lsr a
    ora.b field_scratch_3
    and.b field_scratch_4
    sta.l object_colours_kept+254,x
    tdc
    sep #$20
    dey
    bne .L1
    lda.b #$04
    jmp.w EventNextCommand
