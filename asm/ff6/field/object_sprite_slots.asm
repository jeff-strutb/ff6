; The 24 places in video RAM where objects have their pictures: who has which.

; @routine C0:5592 ObjectTakeSlot
; WHAT IT DOES: Gives an object the first free picture place.
; HOW: Looks through the first 23. If none is free it takes the 24th from
; whoever has it.
; WAITS: no.
; Entry: Y the object. Exit: A twice the place's number, also at $088F.
    %at($C05592, $C05592)
ObjectTakeSlot:
    ldx.b zero_word
    rep #$20
.L1:
    lda.w tile_slot_objects,x
    cmp.w #$07B0
    beq .L2
    inx
    inx
    cpx.w #$002E
    bne .L1
.L2:
    tya
    sta.w tile_slot_objects,x
    tdc
    sep #$20
    txa
    sta.w object_tile_slot,y
    rts

; @routine C0:55B1 ObjectGiveUpSlot
; WHAT IT DOES: Frees an object's picture place.
; HOW: The place's number is at $088F.
; WAITS: no.
; Entry: A, whose high byte takes part in the index and is 0 in the game; Y
; the object. Exit: A 0.
    %at($C055B1, $C055B1)
ObjectGiveUpSlot:
    lda.w object_tile_slot,y
    tax
    rep #$20
    lda.w #$07B0
    sta.w tile_slot_objects,x
    tdc
    sep #$20
    rts

; @routine C0:55C1 ObjectGiveSlotsAll
; WHAT IT DOES: Hands out the picture places when a map starts.
; HOW: Every object that is there ($40 in $0867) gets the next one, in order,
; until the objects or the 24 places run out.
; WAITS: no.
; Entry: nothing. Exit: A 0, or $2E when all the places are taken.
    %at($C055C1, $C055C1)
ObjectGiveSlotsAll:
    ldy.b zero_word
    tyx
.L1:
    lda.w object_flags,y
    and.b #$40
    beq .L2
    rep #$20
    tya
    sta.w tile_slot_objects,x
    tdc
    sep #$20
    txa
    sta.w object_tile_slot,y
    inx
    inx
    cpx.w #$0030
    beq .L3
.L2:
    rep #$21
    tya
    adc.w #$0029
    tay
    tdc
    sep #$20
    cpy.w #$07B0
    bne .L1
.L3:
    rts

; @routine C0:55EF ObjectFreeSlotsAll
; WHAT IT DOES: Marks all 24 picture places as free.
; HOW: Also clears the three bytes from $48, where the transfer of pictures
; keeps the place it is at.
; WAITS: no.
; Entry: nothing. Exit: A 0.
    %at($C055EF, $C055EF)
ObjectFreeSlotsAll:
    rep #$20
    stz.w tile_slot_sent
    stz.w tile_slot_sent+1
    ldx.b zero_word
    lda.w #$07B0
.L1:
    sta.w tile_slot_objects,x
    inx
    inx
    cpx.w #$0030
    bne .L1
    tdc
    sep #$20
    rts

; @routine C0:560A ObjectResetForMap
; WHAT IT DOES: Makes the objects' memory ready for a new map.
; HOW: Empties the map of who stands where, clears and loads the tiles in
; video RAM, and frees the picture places.
; WAITS: no.
; Entry: nothing. Exit: A 0.
    %at($C0560A, $C0560A)
ObjectResetForMap:
    jsr.w ObjectClearPlaceMap
    jsr.w FieldClearObjectTiles
    jsr.w FieldLoadCommonObjectTiles
    jsr.w ObjectFreeSlotsAll
    rts
