; One step of the palette effects an event can put on the field's colors.

; @routine C0:1147 FieldBgColorsStepUpToLimit
; WHAT IT DOES: Brightens a range of the background colors by one step, up to
; a given color.
; HOW: Red, blue and green each go up by one unit while they are below the
; limits at $1A, $1B and $20.
; WAITS: no.
; Entry: the range at $DF and $E0, the limits. Exit: zero.
    %at($C01147, $C01147)
FieldBgColorsStepUpToLimit:
    lda.b #$7E
    pha
    plb
    sep #$10
    ldy.b color_range_first
.L1:
    lda.w background_colours,y
    and.b #$1F
    cmp.b field_scratch_1
    bcs .L2
    inc a
.L2:
    sta.b field_scratch_3
    lda.w background_colours+1,y
    and.b #$7C
    cmp.b field_scratch_1+1
    bcs .L3
    adc.b #$04
.L3:
    sta.b field_scratch_3+1
    rep #$20
    lda.w background_colours,y
    and.w #$03E0
    cmp.b field_scratch_4
    bcs .L4
    adc.w #$0020
.L4:
    ora.b field_scratch_3
    sta.w background_colours,y
    tdc
    sep #$20
    iny
    iny
    cpy.b color_range_end
    bne .L1
    rep #$10
    tdc
    pha
    plb
    rts

; @routine C0:118B FieldBgColorsStepDownToLoaded
; WHAT IT DOES: Brings a range of the background colors one step down towards
; the palette the map was loaded with.
; HOW: Each component that is not yet the loaded one goes down by one unit. It
; only ever goes down, so it is right only after an effect that brightened. A
; component below its goal loses one bit more in blue and green, since the
; subtraction keeps the compare's borrow.
; WAITS: no.
; Entry: the range at $DF and $E0. Exit: zero.
    %at($C0118B, $C0118B)
FieldBgColorsStepDownToLoaded:
    lda.b #$7E
    pha
    plb
    sep #$10
    ldy.b color_range_first
.L1:
    lda.w background_colours_kept,y
    and.b #$1F
    sta.b field_scratch_1
    lda.w background_colours,y
    and.b #$1F
    cmp.b field_scratch_1
    beq .L2
    dec a
.L2:
    sta.b field_scratch_3
    lda.w background_colours_kept+1,y
    and.b #$7C
    sta.b field_scratch_1+1
    lda.w background_colours+1,y
    and.b #$7C
    cmp.b field_scratch_1+1
    beq .L3
    sbc.b #$04
.L3:
    sta.b field_scratch_3+1
    rep #$20
    lda.w background_colours_kept,y
    and.w #$03E0
    sta.b field_scratch_4
    lda.w background_colours,y
    and.w #$03E0
    cmp.b field_scratch_4
    beq .L4
    sbc.w #$0020
.L4:
    ora.b field_scratch_3
    sta.w background_colours,y
    tdc
    sep #$20
    iny
    iny
    cpy.b color_range_end
    bne .L1
    rep #$10
    tdc
    pha
    plb
    rts

; @routine C0:11E5 FieldBgColorsStepDownToLimit
; WHAT IT DOES: Darkens a range of the background colors by one step, down to
; a given color.
; HOW: Red, blue and green each go down by one unit while they are above the
; limits at $1A, $1B and $20.
; WAITS: no.
; Entry: the range at $DF and $E0, the limits. Exit: zero.
    %at($C011E5, $C011E5)
FieldBgColorsStepDownToLimit:
    lda.b #$7E
    pha
    plb
    sep #$10
    ldy.b color_range_first
.L1:
    lda.w background_colours,y
    and.b #$1F
    cmp.b field_scratch_1
    beq .L2
    bcc .L2
    dec a
.L2:
    sta.b field_scratch_3
    lda.w background_colours+1,y
    and.b #$7C
    cmp.b field_scratch_1+1
    beq .L3
    bcc .L3
    sbc.b #$04
.L3:
    sta.b field_scratch_3+1
    rep #$20
    lda.w background_colours,y
    and.w #$03E0
    cmp.b field_scratch_4
    beq .L4
    bcc .L4
    sbc.w #$0020
.L4:
    ora.b field_scratch_3
    sta.w background_colours,y
    tdc
    sep #$20
    iny
    iny
    cpy.b color_range_end
    bne .L1
    rep #$10
    tdc
    pha
    plb
    rts

; @routine C0:122F FieldBgColorsStepUpToLoaded
; WHAT IT DOES: Brings a range of the background colors one step up towards
; the palette the map was loaded with.
; HOW: Each component that is not yet the loaded one goes up by one unit. It
; only ever goes up, so it is right only after an effect that darkened. A
; component above its goal gains one bit more in blue and green, since the
; addition keeps the compare's carry.
; WAITS: no.
; Entry: the range at $DF and $E0. Exit: zero.
    %at($C0122F, $C0122F)
FieldBgColorsStepUpToLoaded:
    lda.b #$7E
    pha
    plb
    sep #$10
    ldy.b color_range_first
.L1:
    lda.w background_colours_kept,y
    and.b #$1F
    sta.b field_scratch_1
    lda.w background_colours,y
    and.b #$1F
    cmp.b field_scratch_1
    beq .L2
    inc a
.L2:
    sta.b field_scratch_3
    lda.w background_colours_kept+1,y
    and.b #$7C
    sta.b field_scratch_1+1
    lda.w background_colours+1,y
    and.b #$7C
    cmp.b field_scratch_1+1
    beq .L3
    adc.b #$04
.L3:
    sta.b field_scratch_3+1
    rep #$20
    lda.w background_colours_kept,y
    and.w #$03E0
    sta.b field_scratch_4
    lda.w background_colours,y
    and.w #$03E0
    cmp.b field_scratch_4
    beq .L4
    adc.w #$0020
.L4:
    ora.b field_scratch_3
    sta.w background_colours,y
    tdc
    sep #$20
    iny
    iny
    cpy.b color_range_end
    bne .L1
    rep #$10
    tdc
    pha
    plb
    rts

; @routine C0:1289 FieldBgColorsWhite
; WHAT IT DOES: Turns a range of the background colors white.
; HOW: Adds full red, blue and green and holds each at its most.
; WAITS: no.
; Entry: the range at $DF and $E0. Exit: zero; the amounts are left at $1A,
; $1B and $20.
    %at($C01289, $C01289)
FieldBgColorsWhite:
    lda.b #$1F
    sta.b field_scratch_1
    lda.b #$7C
    sta.b field_scratch_1+1
    ldx.w #$03E0
    stx.b field_scratch_4
    lda.b #$7E
    pha
    plb
    sep #$10
    ldy.b color_range_first
.L1:
    lda.w background_colours,y
    and.b #$1F
    clc
    adc.b field_scratch_1
    cmp.b #$1F
    bcc .L2
    lda.b #$1F
.L2:
    sta.b field_scratch_3
    lda.w background_colours+1,y
    and.b #$7C
    clc
    adc.b field_scratch_1+1
    cmp.b #$7C
    bcc .L3
    lda.b #$7C
.L3:
    sta.b field_scratch_3+1
    rep #$20
    lda.w background_colours,y
    and.w #$03E0
    clc
    adc.b field_scratch_4
    cmp.w #$03E0
    bcc .L4
    lda.w #$03E0
.L4:
    ora.b field_scratch_3
    sta.w background_colours,y
    tdc
    sep #$20
    iny
    iny
    cpy.b color_range_end
    bne .L1
    rep #$10
    tdc
    pha
    plb
    rts

; @routine C0:12E5 FieldBgColorsSubtract
; WHAT IT DOES: Darkens a range of the background colors by a given amount at once.
; HOW: Adds four units to the amounts at $1A, $1B and $20, then takes them from
; each component; what falls below zero is zero.
; WAITS: no.
; Entry: the range at $DF and $E0, the amounts. Exit: zero.
    %at($C012E5, $C012E5)
FieldBgColorsSubtract:
    lda.b field_scratch_1
    clc
    adc.b #$04
    sta.b field_scratch_1
    lda.b field_scratch_1+1
    clc
    adc.b #$10
    sta.b field_scratch_1+1
    rep #$20
    lda.b field_scratch_4
    clc
    adc.w #$0080
    sta.b field_scratch_4
    tdc
    sep #$20
    lda.b #$7E
    pha
    plb
    sep #$10
    ldy.b color_range_first
.L1:
    lda.w background_colours,y
    and.b #$1F
    sec
    sbc.b field_scratch_1
    bpl .L2
    tdc
.L2:
    sta.b field_scratch_3
    lda.w background_colours+1,y
    and.b #$7C
    sec
    sbc.b field_scratch_1+1
    bpl .L3
    tdc
.L3:
    sta.b field_scratch_3+1
    rep #$20
    lda.w background_colours,y
    and.w #$03E0
    sec
    sbc.b field_scratch_4
    bpl .L4
    tdc
.L4:
    ora.b field_scratch_3
    sta.w background_colours,y
    tdc
    sep #$20
    iny
    iny
    cpy.b color_range_end
    bne .L1
    rep #$10
    tdc
    pha
    plb
    rts

; @routine C0:1344 FieldBgColorsRestore
; WHAT IT DOES: Puts back all the background colors as the map was loaded with them.
; HOW: Copies the 128 colors of the loaded palette over the shown one, whatever
; the range at $DF and $E0 is.
; WAITS: no.
; Entry: nothing. Exit: zero.
    %at($C01344, $C01344)
FieldBgColorsRestore:
    lda.b #$7E
    pha
    plb
    rep #$20
    sep #$10
    ldx.b zero_word
.L1:
    lda.w background_colours_kept,x
    sta.w background_colours,x
    lda.w background_colours_kept+2,x
    sta.w background_colours+2,x
    lda.w background_colours_kept+4,x
    sta.w background_colours+4,x
    lda.w background_colours_kept+6,x
    sta.w background_colours+6,x
    lda.w background_colours_kept+8,x
    sta.w background_colours+8,x
    lda.w background_colours_kept+10,x
    sta.w background_colours+10,x
    lda.w background_colours_kept+12,x
    sta.w background_colours+12,x
    lda.w background_colours_kept+14,x
    sta.w background_colours+14,x
    txa
    clc
    adc.w #$0010
    tax
    bne .L1
    tdc
    sep #$20
    rep #$10
    tdc
    pha
    plb
    rts

; @routine C0:138F FieldSpriteColorsStepUpToLimit
; WHAT IT DOES: Brightens a range of the sprite colors by one step, up to a
; given color.
; HOW: As FieldBgColorsStepUpToLimit, on the sprite half of the palette.
; WAITS: no.
; Entry: the range at $DF and $E0, the limits. Exit: zero.
    %at($C0138F, $C0138F)
FieldSpriteColorsStepUpToLimit:
    lda.b #$7E
    pha
    plb
    sep #$10
    ldy.b color_range_first
.L1:
    lda.w object_colours,y
    and.b #$1F
    cmp.b field_scratch_1
    bcs .L2
    inc a
.L2:
    sta.b field_scratch_3
    lda.w object_colours+1,y
    and.b #$7C
    cmp.b field_scratch_1+1
    bcs .L3
    adc.b #$04
.L3:
    sta.b field_scratch_3+1
    rep #$20
    lda.w object_colours,y
    and.w #$03E0
    cmp.b field_scratch_4
    bcs .L4
    adc.w #$0020
.L4:
    ora.b field_scratch_3
    sta.w object_colours,y
    tdc
    sep #$20
    iny
    iny
    cpy.b color_range_end
    bne .L1
    rep #$10
    tdc
    pha
    plb
    rts

; @routine C0:13D3 FieldSpriteColorsStepDownToLoaded
; WHAT IT DOES: Brings a range of the sprite colors one step down towards the
; palette that was loaded.
; HOW: As FieldBgColorsStepDownToLoaded, on the sprite half of the palette.
; WAITS: no.
; Entry: the range at $DF and $E0. Exit: zero.
    %at($C013D3, $C013D3)
FieldSpriteColorsStepDownToLoaded:
    lda.b #$7E
    pha
    plb
    sep #$10
    ldy.b color_range_first
.L1:
    lda.w object_colours_kept,y
    and.b #$1F
    sta.b field_scratch_1
    lda.w object_colours,y
    and.b #$1F
    cmp.b field_scratch_1
    beq .L2
    dec a
.L2:
    sta.b field_scratch_3
    lda.w object_colours_kept+1,y
    and.b #$7C
    sta.b field_scratch_1+1
    lda.w object_colours+1,y
    and.b #$7C
    cmp.b field_scratch_1+1
    beq .L3
    sbc.b #$04
.L3:
    sta.b field_scratch_3+1
    rep #$20
    lda.w object_colours_kept,y
    and.w #$03E0
    sta.b field_scratch_4
    lda.w object_colours,y
    and.w #$03E0
    cmp.b field_scratch_4
    beq .L4
    sbc.w #$0020
.L4:
    ora.b field_scratch_3
    sta.w object_colours,y
    tdc
    sep #$20
    iny
    iny
    cpy.b color_range_end
    bne .L1
    rep #$10
    tdc
    pha
    plb
    rts

; @routine C0:142D FieldSpriteColorsStepDownToLimit
; WHAT IT DOES: Darkens a range of the sprite colors by one step, down to a
; given color.
; HOW: As FieldBgColorsStepDownToLimit, on the sprite half of the palette.
; WAITS: no.
; Entry: the range at $DF and $E0, the limits. Exit: zero.
    %at($C0142D, $C0142D)
FieldSpriteColorsStepDownToLimit:
    lda.b #$7E
    pha
    plb
    sep #$10
    ldy.b color_range_first
.L1:
    lda.w object_colours,y
    and.b #$1F
    cmp.b field_scratch_1
    beq .L2
    bcc .L2
    dec a
.L2:
    sta.b field_scratch_3
    lda.w object_colours+1,y
    and.b #$7C
    cmp.b field_scratch_1+1
    beq .L3
    bcc .L3
    sbc.b #$04
.L3:
    sta.b field_scratch_3+1
    rep #$20
    lda.w object_colours,y
    and.w #$03E0
    cmp.b field_scratch_4
    beq .L4
    bcc .L4
    sbc.w #$0020
.L4:
    ora.b field_scratch_3
    sta.w object_colours,y
    tdc
    sep #$20
    iny
    iny
    cpy.b color_range_end
    bne .L1
    rep #$10
    tdc
    pha
    plb
    rts

; @routine C0:1477 FieldSpriteColorsStepUpToLoaded
; WHAT IT DOES: Brings a range of the sprite colors one step up towards the
; palette that was loaded.
; HOW: As FieldBgColorsStepUpToLoaded, on the sprite half of the palette.
; WAITS: no.
; Entry: the range at $DF and $E0. Exit: zero.
    %at($C01477, $C01477)
FieldSpriteColorsStepUpToLoaded:
    lda.b #$7E
    pha
    plb
    sep #$10
    ldy.b color_range_first
.L1:
    lda.w object_colours_kept,y
    and.b #$1F
    sta.b field_scratch_1
    lda.w object_colours,y
    and.b #$1F
    cmp.b field_scratch_1
    beq .L2
    inc a
.L2:
    sta.b field_scratch_3
    lda.w object_colours_kept+1,y
    and.b #$7C
    sta.b field_scratch_1+1
    lda.w object_colours+1,y
    and.b #$7C
    cmp.b field_scratch_1+1
    beq .L3
    adc.b #$04
.L3:
    sta.b field_scratch_3+1
    rep #$20
    lda.w object_colours_kept,y
    and.w #$03E0
    sta.b field_scratch_4
    lda.w object_colours,y
    and.w #$03E0
    cmp.b field_scratch_4
    beq .L4
    adc.w #$0020
.L4:
    ora.b field_scratch_3
    sta.w object_colours,y
    tdc
    sep #$20
    iny
    iny
    cpy.b color_range_end
    bne .L1
    rep #$10
    tdc
    pha
    plb
    rts

; @routine C0:14D1 FieldSpriteColorsWhite
; WHAT IT DOES: Turns a range of the sprite colors white.
; HOW: As FieldBgColorsWhite, on the sprite half of the palette.
; WAITS: no.
; Entry: the range at $DF and $E0. Exit: zero; the amounts are left at $1A,
; $1B and $20.
    %at($C014D1, $C014D1)
FieldSpriteColorsWhite:
    lda.b #$1F
    sta.b field_scratch_1
    lda.b #$7C
    sta.b field_scratch_1+1
    ldx.w #$03E0
    stx.b field_scratch_4
    lda.b #$7E
    pha
    plb
    sep #$10
    ldy.b color_range_first
.L1:
    lda.w object_colours,y
    and.b #$1F
    clc
    adc.b field_scratch_1
    cmp.b #$1F
    bcc .L2
    lda.b #$1F
.L2:
    sta.b field_scratch_3
    lda.w object_colours+1,y
    and.b #$7C
    clc
    adc.b field_scratch_1+1
    cmp.b #$7C
    bcc .L3
    lda.b #$7C
.L3:
    sta.b field_scratch_3+1
    rep #$20
    lda.w object_colours,y
    and.w #$03E0
    clc
    adc.b field_scratch_4
    cmp.w #$03E0
    bcc .L4
    lda.w #$03E0
.L4:
    ora.b field_scratch_3
    sta.w object_colours,y
    tdc
    sep #$20
    iny
    iny
    cpy.b color_range_end
    bne .L1
    rep #$10
    tdc
    pha
    plb
    rts

; @routine C0:152D FieldSpriteColorsSubtract
; WHAT IT DOES: Darkens a range of the sprite colors by a given amount at once.
; HOW: As FieldBgColorsSubtract, on the sprite half of the palette.
; WAITS: no.
; Entry: the range at $DF and $E0, the amounts. Exit: zero.
    %at($C0152D, $C0152D)
FieldSpriteColorsSubtract:
    lda.b field_scratch_1
    clc
    adc.b #$04
    sta.b field_scratch_1
    lda.b field_scratch_1+1
    clc
    adc.b #$10
    sta.b field_scratch_1+1
    rep #$20
    lda.b field_scratch_4
    clc
    adc.w #$0080
    sta.b field_scratch_4
    tdc
    sep #$20
    lda.b #$7E
    pha
    plb
    sep #$10
    ldy.b color_range_first
.L1:
    lda.w object_colours,y
    and.b #$1F
    sec
    sbc.b field_scratch_1
    bpl .L2
    tdc
.L2:
    sta.b field_scratch_3
    lda.w object_colours+1,y
    and.b #$7C
    sec
    sbc.b field_scratch_1+1
    bpl .L3
    tdc
.L3:
    sta.b field_scratch_3+1
    rep #$20
    lda.w object_colours,y
    and.w #$03E0
    sec
    sbc.b field_scratch_4
    bpl .L4
    tdc
.L4:
    ora.b field_scratch_3
    sta.w object_colours,y
    tdc
    sep #$20
    iny
    iny
    cpy.b color_range_end
    bne .L1
    rep #$10
    tdc
    pha
    plb
    rts

; @routine C0:158C FieldSpriteColorsRestore
; WHAT IT DOES: Puts back all the sprite colors as they were loaded.
; HOW: Copies the 128 colors of the loaded palette over the shown one.
; WAITS: no.
; Entry: nothing. Exit: zero.
    %at($C0158C, $C0158C)
FieldSpriteColorsRestore:
    lda.b #$7E
    pha
    plb
    rep #$20
    sep #$10
    ldx.b zero_word
.L1:
    lda.w object_colours_kept,x
    sta.w object_colours,x
    lda.w object_colours_kept+2,x
    sta.w object_colours+2,x
    lda.w object_colours_kept+4,x
    sta.w object_colours+4,x
    lda.w object_colours_kept+6,x
    sta.w object_colours+6,x
    lda.w object_colours_kept+8,x
    sta.w object_colours+8,x
    lda.w object_colours_kept+10,x
    sta.w object_colours+10,x
    lda.w object_colours_kept+12,x
    sta.w object_colours+12,x
    lda.w object_colours_kept+14,x
    sta.w object_colours+14,x
    txa
    clc
    adc.w #$0010
    tax
    bne .L1
    tdc
    sep #$20
    rep #$10
    tdc
    pha
    plb
    rts
