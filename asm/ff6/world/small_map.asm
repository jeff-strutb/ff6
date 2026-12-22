; The small map in the lower right corner: 16 large sprites and the marks on it.

; @routine EE:412D WorldSmallMapShow
; WHAT IT DOES: Puts up the small map, four by four large sprites from $B0 across and $9C down.
; HOW: The sprites are the fourth to the nineteenth. Tiles go by twos within a row, and the
; masked step of $12 at a row's end takes them to the next row that large sprites use. The
; attributes are $0B: second tile page, color group 5, lowest priority.
; WAITS: no.
; Entry: nothing. Exit: $40, the size of the map in the sprite table.
    %at($EE412D, $EE4127)
WorldSmallMapShow:
    phb
    php
    sep #$20
    sep #$10
    lda.b #$7E
    pha
    plb
    clc
    ldx.b #$00
    ldy.b #$00
.L1:
    tya
    sta.w world_sprites+18,x
    adc.b #$12
    and.b #$2E
    tay
    lda.b #$0B
    sta.w world_sprites+19,x
    txa
    adc.b #$04
    tax
    cmp.b #$40
    bcc .L1
    clc
    ldx.b #$00
    ldy.b #$B0
.L2:
    tya
    sta.w world_sprites+16,x
    sta.w world_sprites+32,x
    sta.w world_sprites+48,x
    sta.w world_sprites+64,x
    adc.b #$10
    tay
    txa
    adc.b #$04
    tax
    cmp.b #$10
    bcc .L2
    clc
    ldx.b #$00
    ldy.b #$9C
.L3:
    tya
    sta.w world_sprites+17,x
    sta.w world_sprites+21,x
    sta.w world_sprites+25,x
    sta.w world_sprites+29,x
    adc.b #$10
    tay
    txa
    adc.b #$10
    tax
    cmp.b #$40
    bcc .L3
    plp
    plb
    rts

; @routine EE:418F WorldSmallMapHide
; WHAT IT DOES: Takes the small map off the screen.
; HOW: Puts its 16 sprites below the picture.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($EE418F, $EE4189)
WorldSmallMapHide:
    phb
    php
    sep #$20
    sep #$10
    lda.b #$7E
    pha
    plb
    clc
    ldx.b #$00
.L1:
    lda.b #$E0
    sta.w world_sprites+17,x
    sta.w world_sprites+21,x
    sta.w world_sprites+25,x
    sta.w world_sprites+29,x
    txa
    adc.b #$10
    tax
    cmp.b #$40
    bcc .L1
    plp
    plb
    rts

; @routine EE:41B5 WorldSmallMapMarks
; WHAT IT DOES: Puts the mark of the party's place on the small map, and by it the dot that shows
; which way the view looks.
; HOW: A dot of the small map is 64 dots of the world, so the place ($34 across, $38 down) is
; divided by 64. The second dot stands off by the top two bits of the sine and cosine left in $9B
; and $9D, on the side the quarter of the angle $73 (0 to 359 degrees) calls for. In mode 3 of $20
; there is no second dot. The words written to the sprite table overlap; what the later one puts
; there counts.
; WAITS: no.
; Entry: $34 and $38 the place, $73, $9B, $9D the direction. Exit: nothing.
    %at($EE41B5, $EE41AF)
WorldSmallMapMarks:
    php
    phb
    sep #$20
    lda.b #$7E
    pha
    plb
    rep #$30
    lda.b world_place_x
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    clc
    adc.w #$00AF
    sta.b world_scratch_long_1
    sta.w world_sprites
    lda.b world_place_y
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    clc
    adc.w #$009B
    sta.b world_scratch_long_2
    sta.w world_sprites+1
    lda.w #$1B80
    sta.w world_sprites+2
    sep #$20
    lda.b world_view_mode
    cmp.b #$03
    bne .L1
    jmp.w .L6
.L1:
    rep #$20
    lda.b world_cosine
    asl a
    asl a
    xba
    and.w #$0003
    sta.b world_scratch_1
    lda.b world_sine
    asl a
    asl a
    xba
    and.w #$0003
    sta.b world_scratch_2
    lda.b world_heading
    cmp.w #$00B4
    bcc .L3
    cmp.w #$010E
    bcc .L2
    lda.b world_scratch_long_1
    sec
    adc.b world_scratch_2
    sta.w world_sprites+4
    lda.b world_scratch_long_2
    sec
    sbc.b world_scratch_1
    inc a
    sta.w world_sprites+5
    bra .L5
.L2:
    lda.b world_scratch_long_1
    sec
    adc.b world_scratch_2
    sta.w world_sprites+4
    lda.b world_scratch_long_2
    sec
    adc.b world_scratch_1
    sta.w world_sprites+5
    bra .L5
.L3:
    cmp.w #$005A
    bcc .L4
    lda.b world_scratch_long_1
    sec
    sbc.b world_scratch_2
    inc a
    sta.w world_sprites+4
    lda.b world_scratch_long_2
    sec
    adc.b world_scratch_1
    sta.w world_sprites+5
    bra .L5
.L4:
    lda.b world_scratch_long_1
    sec
    sbc.b world_scratch_2
    inc a
    sta.w world_sprites+4
    lda.b world_scratch_long_2
    sec
    sbc.b world_scratch_1
    inc a
    sta.w world_sprites+5
.L5:
    lda.w #$1B82
    sta.w world_sprites+6
.L6:
    plb
    plp
    rts

; @routine EE:426C WorldSmallMapMarksHide
; WHAT IT DOES: Takes the two marks of the small map off the screen.
; HOW: Puts the first two sprites below the picture. The writes are words, so their tiles become 0.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($EE426C, $EE4266)
WorldSmallMapMarksHide:
    php
    rep #$20
    lda.w #$00E0
    sta.l world_sprites+1
    sta.l world_sprites+5
    plp
    rts
