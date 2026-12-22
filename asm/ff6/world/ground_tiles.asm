; The ground of the world maps: its tiles, laid on the Mode 7 layer whole or a row or column at a time.

; @routine EE:3363 WorldGroundScrollLarge
; WHAT IT DOES: On the large world maps, gets ready the row or the column of ground that comes into the
; layer when the party has gone 16 dots.
; HOW: $40 and $3C count how far the party has gone down and across, in 1/256 dot. When $40 has reached
; 16 dots either way, they are taken off and the row of 64 squares at that edge is put as characters at
; $7E:6D50, with its place in the layer in $44; $46 is then $8000, for no column, and a column waits for the
; next frame. If there is no row, $44 is $8000 and $3C is looked at the same way for a column, at $7E:6E50
; with its place in $46. The map is 256 by 256 squares and wraps.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($EE3363, $EE335D)
WorldGroundScrollLarge:
    sep #$20
    rep #$10
    phb
    lda.b #$7E
    pha
    plb
    lda.b #$7F
    sta.b world_scratch_5
    rep #$20
    lda.b world_place_x
    sec
    sbc.w #$0200
    and.w #$0FFF
    sta.b world_scratch_2
    lda.b world_place_y
    sec
    sbc.w #$0200
    and.w #$0FFF
    sta.b world_scratch_3
    rep #$20
    lda.b world_scratch_2
    lsr a
    lsr a
    lsr a
    and.w #$007E
    tax
    lda.b world_gone_y
    cmp.w #$1000
    bpl .L1
    cmp.w #$0000
    bmi .L2
    lda.w #$8000
    sta.b world_row_to_send
    jmp.w .L5
.L1:
    lda.b world_gone_y
    sec
    sbc.w #$1000
    sta.b world_gone_y
    lda.b world_scratch_3
    asl a
    asl a
    asl a
    asl a
    clc
    adc.w #$3F00
    and.w #$FF00
    sta.b world_scratch_4
    lda.b world_scratch_3
    asl a
    asl a
    asl a
    asl a
    sec
    sbc.w #$0100
    and.w #$3F00
    sta.b world_row_to_send
    bra .L3
.L2:
    lda.b world_gone_y
    clc
    adc.w #$1000
    sta.b world_gone_y
    lda.b world_scratch_3
    asl a
    asl a
    asl a
    asl a
    and.w #$FF00
    sta.b world_scratch_4
    lda.b world_scratch_3
    asl a
    asl a
    asl a
    asl a
    and.w #$3F00
    sta.b world_row_to_send
.L3:
    lda.b world_scratch_2
    lsr a
    lsr a
    lsr a
    lsr a
    and.w #$00FF
    tay
    lda.w #$0040
    sta.b world_loop_count_1
.L4:
    lda.b [world_scratch_4],y
    phy
    and.w #$00FF
    asl a
    asl a
    tay
    lda.w world_tile_quarters,y
    sta.w world_new_row_tiles,x
    lda.w world_tile_quarters+2,y
    sta.w world_new_row_tiles+128,x
    pla
    inc a
    and.w #$00FF
    tay
    txa
    inc a
    inc a
    and.w #$007F
    tax
    dec.b world_loop_count_1
    bne .L4
    lda.w #$8000
    sta.b world_column_to_send
    jmp.w .L10
.L5:
    rep #$20
    lda.b world_scratch_3
    lsr a
    lsr a
    lsr a
    and.w #$007E
    tax
    lda.b world_gone_x
    cmp.w #$1000
    bpl .L6
    cmp.w #$0000
    bmi .L7
    lda.w #$8000
    sta.b world_column_to_send
    jmp.w .L10
.L6:
    lda.b world_gone_x
    sec
    sbc.w #$1000
    sta.b world_gone_x
    lda.b world_scratch_2
    lsr a
    lsr a
    lsr a
    lsr a
    clc
    adc.w #$003F
    and.w #$00FF
    sta.b world_scratch_4
    lda.b world_scratch_2
    lsr a
    lsr a
    lsr a
    dec a
    dec a
    and.w #$007E
    sta.b world_column_to_send
    bra .L8
.L7:
    lda.b world_gone_x
    clc
    adc.w #$1000
    sta.b world_gone_x
    lda.b world_scratch_2
    lsr a
    lsr a
    lsr a
    lsr a
    and.w #$00FF
    sta.b world_scratch_4
    lda.b world_scratch_2
    lsr a
    lsr a
    lsr a
    and.w #$007E
    sta.b world_column_to_send
.L8:
    lda.b world_scratch_3
    asl a
    asl a
    asl a
    asl a
    and.w #$FF00
    tay
    lda.w #$0040
    sta.b world_loop_count_1
.L9:
    lda.b [world_scratch_4],y
    phy
    and.w #$00FF
    asl a
    asl a
    tay
    sep #$20
    lda.w world_tile_quarters,y
    sta.w world_new_column_left,x
    lda.w world_tile_quarters+1,y
    sta.w world_new_column_right,x
    lda.w world_tile_quarters+2,y
    sta.w world_new_column_left+1,x
    lda.w world_tile_quarters+3,y
    sta.w world_new_column_right+1,x
    rep #$20
    pla
    clc
    adc.w #$0100
    and.w #$FF00
    tay
    txa
    inc a
    inc a
    and.w #$007F
    tax
    dec.b world_loop_count_1
    bne .L9
.L10:
    plb
    rts

; @routine EE:34D5 WorldGroundLayLarge
; WHAT IT DOES: Lays the whole ground layer round the party on the large world maps.
; HOW: The 64 by 64 squares are put as characters at $7E:2000, each where the scrolling will look for it,
; and sent to video memory by DMA. A word store to $420A starts the DMA with its high byte.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($EE34D5, $EE34CF)
WorldGroundLayLarge:
    sep #$20
    rep #$10
    phb
    lda.b #$7E
    pha
    plb
    lda.b #$7F
    sta.b world_scratch_5
    rep #$20
    lda.b world_place_y
    sec
    sbc.w #$0200
    sta.b world_scratch_3
    asl a
    asl a
    asl a
    asl a
    and.w #$FF00
    sta.b world_scratch_4
    and.w #$3F00
    sta.b world_scratch_long_1
    lda.b world_place_x
    sec
    sbc.w #$0200
    and.w #$0FFF
    sta.b world_scratch_2
    lsr a
    lsr a
    lsr a
    and.w #$007E
    ora.b world_scratch_long_1
    tax
    lda.b world_scratch_2
    lsr a
    lsr a
    lsr a
    lsr a
    and.w #$00FF
    tay
    lda.w #$0040
    sta.b world_loop_count_1
.L1:
    lda.w #$0040
    sta.b world_loop_count_2
.L2:
    lda.b [world_scratch_4],y
    phy
    and.w #$00FF
    asl a
    asl a
    tay
    lda.w world_tile_quarters,y
    sta.w tunnel_pictures,x
    lda.w world_tile_quarters+2,y
    sta.w tunnel_pictures+128,x
    pla
    inc a
    and.w #$00FF
    tay
    txa
    inc a
    inc a
    and.w #$3F7F
    tax
    dec.b world_loop_count_2
    bne .L2
    tya
    sec
    sbc.w #$0040
    and.w #$00FF
    tay
    txa
    clc
    adc.w #$0100
    and.w #$3F7F
    tax
    lda.b world_scratch_4
    adc.w #$0100
    sta.b world_scratch_4
    dec.b world_loop_count_1
    bne .L1
    plb
    stz.w VMAIN
    stz.w VMADDL
    lda.w #$1800
    sta.w DMAP0
    lda.w #$2000
    sta.w A1T0L
    lda.w #$007E
    sta.w A1B0
    lda.w #$4000
    sta.w DAS0L
    lda.w #$0100
    sta.w VTIMEH
    rts

; @routine EE:358B WorldGroundScrollSmall
; WHAT IT DOES: On the small world map, gets ready the row or the column of ground that comes into the
; layer when the party has gone 16 dots.
; HOW: The same as for the large maps, with a map of 128 by 128 squares.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($EE358B, $EE3585)
WorldGroundScrollSmall:
    sep #$20
    rep #$10
    phb
    lda.b #$7E
    pha
    plb
    lda.b #$7F
    sta.b world_scratch_5
    rep #$20
    lda.b world_place_x
    sec
    sbc.w #$0200
    and.w #$07FF
    sta.b world_scratch_2
    lda.b world_place_y
    sec
    sbc.w #$0200
    and.w #$07FF
    sta.b world_scratch_3
    rep #$20
    lda.b world_scratch_2
    lsr a
    lsr a
    lsr a
    and.w #$007E
    tax
    lda.b world_gone_y
    cmp.w #$1000
    bpl .L1
    cmp.w #$0000
    bmi .L2
    lda.w #$8000
    sta.b world_row_to_send
    jmp.w .L5
.L1:
    lda.b world_gone_y
    sec
    sbc.w #$1000
    sta.b world_gone_y
    lda.b world_scratch_3
    asl a
    asl a
    asl a
    clc
    adc.w #$1F80
    and.w #$3F80
    sta.b world_scratch_4
    lda.b world_scratch_3
    asl a
    asl a
    asl a
    asl a
    sec
    sbc.w #$0100
    and.w #$3F00
    sta.b world_row_to_send
    bra .L3
.L2:
    lda.b world_gone_y
    clc
    adc.w #$1000
    sta.b world_gone_y
    lda.b world_scratch_3
    asl a
    asl a
    asl a
    and.w #$3F80
    sta.b world_scratch_4
    lda.b world_scratch_3
    asl a
    asl a
    asl a
    asl a
    and.w #$3F00
    sta.b world_row_to_send
.L3:
    lda.b world_scratch_2
    lsr a
    lsr a
    lsr a
    lsr a
    and.w #$007F
    tay
    lda.w #$0040
    sta.b world_loop_count_1
.L4:
    lda.b [world_scratch_4],y
    phy
    and.w #$00FF
    asl a
    asl a
    tay
    lda.w world_tile_quarters,y
    sta.w world_new_row_tiles,x
    lda.w world_tile_quarters+2,y
    sta.w world_new_row_tiles+128,x
    pla
    inc a
    and.w #$007F
    tay
    txa
    inc a
    inc a
    and.w #$007F
    tax
    dec.b world_loop_count_1
    bne .L4
    lda.w #$8000
    sta.b world_column_to_send
    jmp.w .L10
.L5:
    rep #$20
    lda.b world_scratch_3
    lsr a
    lsr a
    lsr a
    and.w #$007E
    tax
    lda.b world_gone_x
    cmp.w #$1000
    bpl .L6
    cmp.w #$0000
    bmi .L7
    lda.w #$8000
    sta.b world_column_to_send
    jmp.w .L10
.L6:
    lda.b world_gone_x
    sec
    sbc.w #$1000
    sta.b world_gone_x
    lda.b world_scratch_2
    lsr a
    lsr a
    lsr a
    lsr a
    clc
    adc.w #$003F
    and.w #$007F
    sta.b world_scratch_4
    lda.b world_scratch_2
    lsr a
    lsr a
    lsr a
    dec a
    dec a
    and.w #$007E
    sta.b world_column_to_send
    bra .L8
.L7:
    lda.b world_gone_x
    clc
    adc.w #$1000
    sta.b world_gone_x
    lda.b world_scratch_2
    lsr a
    lsr a
    lsr a
    lsr a
    and.w #$007F
    sta.b world_scratch_4
    lda.b world_scratch_2
    lsr a
    lsr a
    lsr a
    and.w #$007E
    sta.b world_column_to_send
.L8:
    lda.b world_scratch_3
    asl a
    asl a
    asl a
    and.w #$3F80
    tay
    lda.w #$0040
    sta.b world_loop_count_1
.L9:
    lda.b [world_scratch_4],y
    phy
    and.w #$00FF
    asl a
    asl a
    tay
    sep #$20
    lda.w world_tile_quarters,y
    sta.w world_new_column_left,x
    lda.w world_tile_quarters+1,y
    sta.w world_new_column_right,x
    lda.w world_tile_quarters+2,y
    sta.w world_new_column_left+1,x
    lda.w world_tile_quarters+3,y
    sta.w world_new_column_right+1,x
    rep #$20
    pla
    clc
    adc.w #$0080
    and.w #$3F80
    tay
    txa
    inc a
    inc a
    and.w #$007F
    tax
    dec.b world_loop_count_1
    bne .L9
.L10:
    plb
    rts

; @routine EE:36FA WorldGroundLaySmall
; WHAT IT DOES: Lays the whole ground layer round the party on the small world map.
; HOW: The same as for the large maps, with a map of 128 by 128 squares.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($EE36FA, $EE36F4)
WorldGroundLaySmall:
    sep #$20
    rep #$10
    phb
    lda.b #$7E
    pha
    plb
    lda.b #$7F
    sta.b world_scratch_5
    rep #$20
    lda.b world_place_y
    sec
    sbc.w #$0200
    and.w #$07FF
    sta.b world_scratch_3
    asl a
    asl a
    asl a
    and.w #$3F80
    sta.b world_scratch_4
    asl a
    and.w #$3F00
    sta.b world_scratch_long_1
    lda.b world_place_x
    sec
    sbc.w #$0200
    and.w #$07FF
    sta.b world_scratch_2
    lsr a
    lsr a
    lsr a
    and.w #$007E
    ora.b world_scratch_long_1
    tax
    lda.b world_scratch_2
    lsr a
    lsr a
    lsr a
    lsr a
    and.w #$007F
    tay
    lda.w #$0040
    sta.b world_loop_count_1
.L1:
    lda.w #$0040
    sta.b world_loop_count_2
.L2:
    lda.b [world_scratch_4],y
    phy
    and.w #$00FF
    asl a
    asl a
    tay
    lda.w world_tile_quarters,y
    sta.w tunnel_pictures,x
    lda.w world_tile_quarters+2,y
    sta.w tunnel_pictures+128,x
    pla
    inc a
    and.w #$007F
    tay
    txa
    inc a
    inc a
    and.w #$3F7F
    tax
    dec.b world_loop_count_2
    bne .L2
    tya
    sec
    sbc.w #$0040
    and.w #$007F
    tay
    txa
    clc
    adc.w #$0100
    and.w #$3F7F
    tax
    lda.b world_scratch_4
    adc.w #$0080
    and.w #$3F80
    sta.b world_scratch_4
    dec.b world_loop_count_1
    bne .L1
    plb
    stz.w VMAIN
    stz.w VMADDL
    lda.w #$1800
    sta.w DMAP0
    lda.w #$2000
    sta.w A1T0L
    lda.w #$007E
    sta.w A1B0
    lda.w #$4000
    sta.w DAS0L
    lda.w #$0100
    sta.w VTIMEH
    rts
