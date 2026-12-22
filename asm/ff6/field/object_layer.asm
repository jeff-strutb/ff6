; Which layer a map object is drawn in: before or behind the parts of the map it walks through.

; @routine C0:7C2D ObjectRaiseLayer
; WHAT IT DOES: Brings an object to the front layer where the ground it stands on asks for it.
; HOW: A layer fixed at bits 1 and 2 of $0868 goes first. Else the ground's byte at $7600
; decides: $F7 or bit 2 puts both halves in the middle, bit 3 brings the upper half to
; the front, bit 4 the lower one. Nothing is lowered by the last two; that is
; ObjectLowerLayer's part, called when a step begins.
; WAITS: no.
; Entry: A, whose high byte is part of the ground's index (0 in the game), and the object.
; Exit: nothing.
    %at($C07C2D, $C07C2D)
ObjectRaiseLayer:
    lda.w object_look,y
    and.b #$06
    bne ObjectFixedLayer
    ldx.w object_tile_x,y
    lda.l layer1_layout,x
    tax
    lda.l tile_floors,x
    cmp.b #$F7
    beq ObjectMiddleLayer
    and.b #$04
    bne ObjectMiddleLayer
    lda.l tile_floors,x
    and.b #$08
    beq .L1
    lda.w object_upper_attributes,y
    ora.b #$30
    sta.w object_upper_attributes,y
.L1:
    lda.l tile_floors,x
    and.b #$10
    beq .L2
    lda.w object_lower_attributes,y
    ora.b #$30
    sta.w object_lower_attributes,y
.L2:
    rts

; @routine C0:7C69 ObjectFixedLayer
; WHAT IT DOES: Puts an object in the layer that was fixed for it.
; HOW: 2 brings the upper half to the front and the lower to the middle, 4 brings both to
; the front, 6 puts both in the middle.
; WAITS: no.
; Entry: bits 1 and 2 of $0868, and the object. Exit: nothing.
    %at($C07C69, $C07C69)
ObjectFixedLayer:
    lsr a
    dec a
    bne .L1
    lda.w object_upper_attributes,y
    ora.b #$30
    sta.w object_upper_attributes,y
    lda.w object_lower_attributes,y
    and.b #$CF
    ora.b #$20
    sta.w object_lower_attributes,y
    rts
.L1:
    dec a
    bne ObjectMiddleLayer
    lda.w object_upper_attributes,y
    ora.b #$30
    sta.w object_upper_attributes,y
    lda.w object_lower_attributes,y
    ora.b #$30
    sta.w object_lower_attributes,y
    rts

; @routine C0:7C94 ObjectMiddleLayer
; WHAT IT DOES: Puts both halves of an object in the middle layer.
; HOW: Bits 4 and 5 of $0880 and $0881 become 2.
; WAITS: no.
; Entry: the object. Exit: nothing.
    %at($C07C94, $C07C94)
ObjectMiddleLayer:
    lda.w object_upper_attributes,y
    and.b #$CF
    ora.b #$20
    sta.w object_upper_attributes,y
    lda.w object_lower_attributes,y
    and.b #$CF
    ora.b #$20
    sta.w object_lower_attributes,y
    rts

; @routine C0:7CA9 ObjectLowerLayer
; WHAT IT DOES: Puts an object back in the middle layer where the ground ahead does not ask
; for the front one.
; HOW: The counterpart of ObjectRaiseLayer, for the tile a step leads to: each half whose
; bit (3 the upper, 4 the lower) is not set goes to the middle.
; WAITS: no.
; Entry: the kind of ground, and the object. Exit: nothing.
    %at($C07CA9, $C07CA9)
ObjectLowerLayer:
    lda.w object_look,y
    and.b #$06
    bne ObjectFixedLayer
    lda.l tile_floors,x
    cmp.b #$F7
    beq ObjectMiddleLayer
    and.b #$04
    bne ObjectMiddleLayer
    lda.l tile_floors,x
    and.b #$08
    bne .L1
    lda.w object_upper_attributes,y
    and.b #$CF
    ora.b #$20
    sta.w object_upper_attributes,y
.L1:
    lda.l tile_floors,x
    and.b #$10
    bne .L2
    lda.w object_lower_attributes,y
    and.b #$CF
    ora.b #$20
    sta.w object_lower_attributes,y
.L2:
    rts
