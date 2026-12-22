; Keeping the 16 characters' maps, squares and palettes in the saved game.

; @routine C0:6E88 ObjectSavePlaces
; WHAT IT DOES: Notes on which map and square each of the 16 characters is.
; HOW: The map goes to $1F81, a word each; the square across and down, the place
; in pixels divided by 16, to $1FD3, two bytes each.
; WAITS: no.
; Entry: nothing. Exit: 0.
    %at($C06E88, $C06E88)
ObjectSavePlaces:
    ldx.b zero_word
    txy
.L1:
    rep #$21
    lda.w object_map,x
    sta.w saved_maps,y
    lda.w object_x,x
    lsr a
    lsr a
    lsr a
    lsr a
    sep #$20
    sta.w saved_squares,y
    rep #$20
    lda.w object_y,x
    lsr a
    lsr a
    lsr a
    lsr a
    sep #$20
    sta.w saved_squares+1,y
    rep #$21
    txa
    adc.w #$0029
    tax
    tdc
    sep #$20
    iny
    iny
    cpy.w #$0020
    bne .L1
    rts

; @routine C0:6EBF ObjectRestoreMaps
; WHAT IT DOES: Gives each of the 16 characters the map noted for it.
; HOW: Copies the words at $1F81 into the objects.
; WAITS: no.
; Entry: nothing. Exit: 0.
    %at($C06EBF, $C06EBF)
ObjectRestoreMaps:
    ldx.b zero_word
    txy
.L1:
    rep #$21
    lda.w saved_maps,y
    sta.w object_map,x
    txa
    adc.w #$0029
    tax
    tdc
    sep #$20
    iny
    iny
    cpy.w #$0020
    bne .L1
    rts

; @routine C0:6EDA ObjectRestorePlaces
; WHAT IT DOES: Puts each of the 16 characters on the square noted for it, drawn
; with the usual priority.
; HOW: The squares at $1FD3 times 16 are the places in pixels, with the parts of
; a pixel cleared. Bit 5 of both attribute bytes is set; bit 4 stays.
; WAITS: no.
; Entry: nothing. Exit: 0.
    %at($C06EDA, $C06EDA)
ObjectRestorePlaces:
    ldx.b zero_word
    txy
.L1:
    tdc
    sta.w object_x_part,x
    sta.w object_y_part,x
    lda.w object_upper_attributes,x
    ora.b #$20
    sta.w object_upper_attributes,x
    lda.w object_lower_attributes,x
    ora.b #$20
    sta.w object_lower_attributes,x
    rep #$20
    lda.w saved_squares,y
    and.w #$00FF
    asl a
    asl a
    asl a
    asl a
    sta.w object_x,x
    lda.w saved_squares+1,y
    and.w #$00FF
    asl a
    asl a
    asl a
    asl a
    sta.w object_y,x
    txa
    clc
    adc.w #$0029
    tax
    tdc
    sep #$20
    iny
    iny
    cpy.w #$0020
    bne .L1
    rts

; @routine C0:6F21 ObjectSavePalettes
; WHAT IT DOES: Notes the palette of each of the 16 characters.
; HOW: The palette bits of the first attribute byte go to $1F70, a byte each.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C06F21, $C06F21)
ObjectSavePalettes:
    ldx.b zero_word
    txy
.L1:
    lda.w object_upper_attributes,x
    and.b #$0E
    sta.w saved_palettes,y
    rep #$21
    txa
    adc.w #$0029
    tax
    tdc
    sep #$20
    iny
    cpy.w #$0010
    bne .L1
    rts

; @routine C0:6F3D ObjectRestorePalettes
; WHAT IT DOES: Gives each of the 16 characters the palette noted for it.
; HOW: Puts the bits at $1F70 into both attribute bytes.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C06F3D, $C06F3D)
ObjectRestorePalettes:
    ldx.b zero_word
    txy
.L1:
    lda.w object_upper_attributes,x
    and.b #$F1
    ora.w saved_palettes,y
    sta.w object_upper_attributes,x
    lda.w object_lower_attributes,x
    and.b #$F1
    ora.w saved_palettes,y
    sta.w object_lower_attributes,x
    rep #$21
    txa
    adc.w #$0029
    tax
    tdc
    sep #$20
    iny
    cpy.w #$0010
    bne .L1
    rts
