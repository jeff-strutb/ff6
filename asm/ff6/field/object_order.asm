; The order in which map objects are handled: the party in front, then the rest.

; @routine C0:70D8 ObjectLeavePartyPlace
; WHAT IT DOES: Takes an object out of the four places of the shown party.
; HOW: Looks for it from the first place on, and empties the place it has together with
; every place behind it. An object without a place changes nothing.
; WAITS: no.
; Entry: the object's offset. Exit: nothing.
    %at($C070D8, $C070D8)
ObjectLeavePartyPlace:
    cpy.w party_objects
    bne .L1
    ldy.w #$07D9
    sty.w party_objects
    sty.w party_objects+2
    sty.w party_objects+4
    sty.w party_objects+6
    bra .L4
.L1:
    cpy.w party_objects+2
    bne .L2
    ldy.w #$07D9
    sty.w party_objects+2
    sty.w party_objects+4
    sty.w party_objects+6
    bra .L4
.L2:
    cpy.w party_objects+4
    bne .L3
    ldy.w #$07D9
    sty.w party_objects+4
    sty.w party_objects+6
    bra .L4
.L3:
    cpy.w party_objects+6
    bne .L4
    ldy.w #$07D9
    sty.w party_objects+6
.L4:
    rts

; @routine C0:711D ObjectPartyToThisMap
; WHAT IT DOES: Marks every present character of the active party as being on the current
; map. Nothing calls it.
; HOW: Goes through the sixteen character objects and copies the map word at $82 to
; $088D of each that is present and has the active party's number.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C0711D, $C0711D)
ObjectPartyToThisMap:
    ldy.b zero_word
.L1:
    lda.w object_flags,y
    and.b #$40
    beq .L2
    lda.w object_flags,y
    and.b #$07
    cmp.w party_number
    bne .L2
    rep #$20
    lda.b map_number
    sta.w object_map,y
    tdc
    sep #$20
.L2:
    rep #$21
    tya
    adc.w #$0029
    tay
    tdc
    sep #$20
    cpy.w #$0290
    bne .L1
    rts

; @routine C0:714A ObjectBuildOrder
; WHAT IT DOES: Makes the list of objects that are handled from now on: the shown party in
; its order, its other members, the camera, the remaining characters that are on this
; map, and the map's own objects that are present.
; HOW: Writes offsets to $0803 through the work RAM port and counts them in $1B. A party
; place whose object is not present is emptied together with those behind it. Members of
; the active party are noted as being on this map on the way. Characters of no party
; are always taken, those of another party only if their map is this one. The count
; doubled goes to $DD, and the wish for a new list at $0798 is cleared.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C0714A, $C0714A)
ObjectBuildOrder:
    ldx.w #$0803
    stx.w WMADDL
    lda.b #$00
    sta.w WMADDH
    stz.b field_scratch_1+1
    ldy.w party_objects
    cpy.w #$07D9
    beq .L2
    lda.w object_flags,y
    and.b #$40
    bne .L1
    ldy.w #$07D9
    sty.w party_objects
    sty.w party_objects+2
    sty.w party_objects+4
    sty.w party_objects+6
    jmp.w .L8
.L1:
    lda.w object_flags,y
    and.b #$07
    cmp.w party_number
    bne .L2
    lda.b map_number
    sta.w object_map,y
    lda.b map_number+1
    sta.w object_map+1,y
    lda.w party_objects
    sta.w WMDATA
    lda.w party_objects+1
    sta.w WMDATA
    inc.b field_scratch_1+1
.L2:
    ldy.w party_objects+2
    cpy.w #$07D9
    beq .L4
    lda.w object_flags,y
    and.b #$40
    bne .L3
    ldy.w #$07D9
    sty.w party_objects+2
    sty.w party_objects+4
    sty.w party_objects+6
    jmp.w .L8
.L3:
    lda.w object_flags,y
    and.b #$07
    cmp.w party_number
    bne .L4
    lda.b map_number
    sta.w object_map,y
    lda.b map_number+1
    sta.w object_map+1,y
    lda.w party_objects+2
    sta.w WMDATA
    lda.w party_objects+3
    sta.w WMDATA
    inc.b field_scratch_1+1
.L4:
    ldy.w party_objects+4
    cpy.w #$07D9
    beq .L6
    lda.w object_flags,y
    and.b #$40
    bne .L5
    ldy.w #$07D9
    sty.w party_objects+4
    sty.w party_objects+6
    bra .L8
.L5:
    lda.w object_flags,y
    and.b #$07
    cmp.w party_number
    bne .L6
    lda.b map_number
    sta.w object_map,y
    lda.b map_number+1
    sta.w object_map+1,y
    lda.w party_objects+4
    sta.w WMDATA
    lda.w party_objects+5
    sta.w WMDATA
    inc.b field_scratch_1+1
.L6:
    ldy.w party_objects+6
    cpy.w #$07D9
    beq .L8
    lda.w object_flags,y
    and.b #$40
    bne .L7
    ldy.w #$07D9
    sty.w party_objects+6
    bra .L8
.L7:
    lda.w object_flags,y
    and.b #$07
    cmp.w party_number
    bne .L8
    lda.b map_number
    sta.w object_map,y
    lda.b map_number+1
    sta.w object_map+1,y
    lda.w party_objects+6
    sta.w WMDATA
    lda.w party_objects+7
    sta.w WMDATA
    inc.b field_scratch_1+1
.L8:
    ldx.b zero_word
.L9:
    ldy.w object_offsets,x
    cpy.w party_objects
    beq .L10
    cpy.w party_objects+2
    beq .L10
    cpy.w party_objects+4
    beq .L10
    cpy.w party_objects+6
    beq .L10
    lda.w object_flags,y
    and.b #$40
    beq .L10
    lda.w object_flags,y
    and.b #$07
    cmp.w party_number
    bne .L10
    lda.b map_number
    sta.w object_map,y
    lda.b map_number+1
    sta.w object_map+1,y
    lda.w object_offsets,x
    sta.w WMDATA
    sta.b field_scratch_2
    lda.w object_offsets+1,x
    sta.w WMDATA
    sta.b field_scratch_2+1
    inc.b field_scratch_1+1
.L10:
    inx
    inx
    cpx.w #$0020
    bne .L9
    lda.b #$B0
    sta.w WMDATA
    lda.b #$07
    sta.w WMDATA
    inc.b field_scratch_1+1
    ldx.b zero_word
.L11:
    ldy.w object_offsets,x
    lda.w object_flags,y
    and.b #$40
    beq .L13
    lda.w object_flags,y
    and.b #$07
    beq .L12
    cmp.w party_number
    beq .L13
    phx
    ldx.w object_map,y
    txy
    plx
    cpy.b map_number
    bne .L13
.L12:
    lda.w object_offsets,x
    sta.w WMDATA
    lda.w object_offsets+1,x
    sta.w WMDATA
    inc.b field_scratch_1+1
.L13:
    inx
    inx
    cpx.w #$0020
    bne .L11
    ldx.w #$0020
.L14:
    ldy.w object_offsets,x
    lda.w object_flags,y
    and.b #$40
    beq .L15
    lda.w object_offsets,x
    sta.w WMDATA
    lda.w object_offsets+1,x
    sta.w WMDATA
    inc.b field_scratch_1+1
.L15:
    inx
    inx
    cpx.w #$0060
    bne .L14
    lda.b field_scratch_1+1
    asl a
    sta.b object_list_length
    stz.w object_list_stale
    rts
