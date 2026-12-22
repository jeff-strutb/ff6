; From the list of pictures at $7E:B5D0 to sprites: each picture is made of several.

; @routine EE:427C WorldPicturesDrawMap
; WHAT IT DOES: Turns the first eight pictures of the list into sprites while the map is up: the
; party, what it rides and what stands by.
; HOW: A list entry is a picture number (0 for none), its place across and its place down, words,
; and a spare word. $7E:93D0 gives each picture's place in $7E:95D0: a count, then four bytes to a
; part. The parts go to the sprites from the 20th on; what is left up to the 51st is hidden. The
; places are added as bytes, so a picture at an edge comes round the other side.
; WAITS: no.
; Entry: the list. Exit: nothing.
    %at($EE427C, $EE4276)
WorldPicturesDrawMap:
    sep #$20
    phb
    lda.b #$7E
    pha
    plb
    rep #$20
    rep #$10
    lda.w #$0008
    sta.b world_loop_count_1
    ldx.w #$0050
    stx.b world_scratch_3
    ldx.w #$0000
.L1:
    lda.w world_picture_list+2,x
    sta.b world_scratch_1
    lda.w world_picture_list+4,x
    sta.b world_scratch_2
    lda.w world_picture_list,x
    phx
    beq .L3
    asl a
    tay
    lda.w world_picture_offsets,y
    tay
    sep #$20
    lda.w world_picture_parts,y
    iny
    sta.b world_loop_count_2
    ldx.b world_scratch_3
.L2:
    lda.w world_picture_parts,y
    clc
    adc.b world_scratch_1
    sta.w world_sprites,x
    lda.w world_picture_parts+1,y
    clc
    adc.b world_scratch_2
    sta.w world_sprites+1,x
    rep #$21
    lda.w world_picture_parts+2,y
    sta.w world_sprites+2,x
    tya
    adc.w #$0004
    tay
    txa
    adc.w #$0004
    tax
    sep #$20
    dec.b world_loop_count_2
    bne .L2
    stx.b world_scratch_3
.L3:
    rep #$21
    pla
    adc.w #$0008
    tax
    cmp.w #$0040
    bcc .L1
    lda.b world_scratch_3
.L4:
    cmp.w #$00D0
    bcs .L5
    tax
    lda.w #$E000
    sta.w world_sprites,x
    txa
    adc.w #$0004
    bra .L4
.L5:
    plb
    rts

; @routine EE:4302 WorldPicturesDrawCut
; WHAT IT DOES: Turns all ten pictures of the list into sprites, for flight and scenes in which a
; picture may leave the screen at the sides.
; HOW: As WorldPicturesDrawMap, but each part's place across is worked out with the high byte of
; the picture's place, and a part that is off the screen goes to column 0 instead of coming round
; the other side. Everything up to the 128th sprite is hidden after the last part.
; WAITS: no.
; Entry: the list. Exit: nothing.
    %at($EE4302, $EE42FC)
WorldPicturesDrawCut:
    sep #$20
    phb
    lda.b #$7E
    pha
    plb
    rep #$20
    rep #$10
    ldx.w #$0050
    stx.b world_scratch_3
    ldx.w #$0000
.L1:
    lda.w world_picture_list+2,x
    sta.b world_scratch_1
    lda.w world_picture_list+4,x
    sta.b world_scratch_2
    lda.w world_picture_list,x
    phx
    beq .L9
    asl a
    tay
    lda.w world_picture_offsets,y
    tay
    sep #$20
    lda.w world_picture_parts,y
    iny
    sta.b world_loop_count_2
    ldx.b world_scratch_3
.L2:
    lda.b world_scratch_1+1
    beq .L6
    bmi .L4
    lda.w world_picture_parts,y
    bmi .L3
    tdc
    bra .L8
.L3:
    clc
    adc.b world_scratch_1
    bmi .L8
    tdc
    bra .L8
.L4:
    lda.w world_picture_parts,y
    bpl .L5
    tdc
    bra .L8
.L5:
    clc
    adc.b world_scratch_1
    bpl .L8
    tdc
    bra .L8
.L6:
    lda.w world_picture_parts,y
    bmi .L7
    clc
    adc.b world_scratch_1
    bcc .L8
    tdc
    bra .L8
.L7:
    clc
    adc.b world_scratch_1
    cmp.b world_scratch_1
    bcc .L8
    tdc
.L8:
    sta.w world_sprites,x
    lda.w world_picture_parts+1,y
    clc
    adc.b world_scratch_2
    sta.w world_sprites+1,x
    rep #$20
    lda.w world_picture_parts+2,y
    sta.w world_sprites+2,x
    tya
    clc
    adc.w #$0004
    tay
    txa
    adc.w #$0004
    tax
    sep #$20
    dec.b world_loop_count_2
    bne .L2
    stx.b world_scratch_3
.L9:
    rep #$20
    pla
    clc
    adc.w #$0008
    tax
    cmp.w #$0050
    bcs .L10
    jmp.w .L1
.L10:
    lda.b world_scratch_3
.L11:
    cmp.w #$0200
    bcs .L12
    tax
    lda.w #$E000
    sta.w world_sprites,x
    txa
    adc.w #$0004
    bra .L11
.L12:
    plb
    rts
