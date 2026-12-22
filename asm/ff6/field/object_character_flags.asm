; The characters' map objects: their flags kept with the party data, and the table of object offsets.

; @routine C0:7077 ObjectLoadCharacterFlags
; WHAT IT DOES: Gives the sixteen character objects the flags (shown, present, party
; number) that the party data keeps for them.
; HOW: Copies the byte at $1850 of each character to $0867 of its object; objects are
; $29 bytes apart. Counting starts from the zero word at $00.
; WAITS: no.
; Entry: nothing. Exit: A is 0.
    %at($C07077, $C07077)
ObjectLoadCharacterFlags:
    ldx.b zero_word
    txy
.L1:
    lda.w character_flags,y
    sta.w object_flags,x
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

; @routine C0:7091 ObjectSaveCharacterFlags
; WHAT IT DOES: Puts the flags of the sixteen character objects back in the party data.
; HOW: The reverse of ObjectLoadCharacterFlags, but bits 3 and 4 of the party data
; are its own and stay as they are.
; WAITS: no.
; Entry: nothing. Exit: A is 0.
    %at($C07091, $C07091)
ObjectSaveCharacterFlags:
    ldx.b zero_word
    txy
.L1:
    lda.w object_flags,x
    and.b #$E7
    sta.b field_scratch_1
    lda.w character_flags,y
    and.b #$18
    ora.b field_scratch_1
    sta.w character_flags,y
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

; @routine C0:70B6 ObjectBuildOffsetTable
; WHAT IT DOES: Fills the table that turns an object's number into its offset.
; HOW: 49 words at $0799, number times $29, worked out by the multiplier. The numbers
; are used doubled, so that they index the words.
; WAITS: no.
; Entry: nothing. Exit: A is 0.
    %at($C070B6, $C070B6)
ObjectBuildOffsetTable:
    lda.b #$29
    sta.w WRMPYA
    ldx.b zero_word
.L1:
    txa
    lsr a
    sta.w WRMPYB
    nop
    nop
    nop
    rep #$20
    lda.w RDMPYL
    sta.w object_offsets,x
    tdc
    sep #$20
    inx
    inx
    cpx.w #$0062
    bne .L1
    rts
