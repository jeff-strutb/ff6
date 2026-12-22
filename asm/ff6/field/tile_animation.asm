; Map tiles that move: eight groups of four tiles, and the third layer's own picture.

; @routine C0:8ED5 MapAnimationLoad
; WHAT IT DOES: Sets up all the moving tiles of a map.
; HOW: First the groups of the first two layers, then the third layer's picture.
; WAITS: no.
; Entry: A's high byte, zero in practice, reaches an index. Exit: nothing.
    %at($C08ED5, $C08E0A)
MapAnimationLoad:
    jsr.w MapTileAnimationLoad
    jsr.w MapLayer3AnimationLoad
    rts

; @routine C0:8EDC MapTileAnimationLoad
; WHAT IT DOES: Sets up the eight groups of moving tiles that the map asks for
; and sends their first pictures to video memory.
; HOW: The low five bits of $053B pick a start in C0:91FF from the table at
; C0:91D5. Eight records are filled from there, clocks at 0. Then the first
; pictures, 128 bytes each from bank E6, are gathered at $7E:9F00 and sent to
; word $2800. That second pass takes sixteen groups, twice what the first one
; does: the tiles behind the eight moving groups come from the eight that
; follow in the table and stand still.
; WAITS: no.
; Entry: A's high byte, zero in practice, reaches the index. Exit: 1, a leftover.
    %at($C08EDC, $C08E11)
MapTileAnimationLoad:
    lda.w map_animation
    and.b #$1F
    asl a
    tax
    rep #$20
    lda.l tile_anim_sets,x
    tax
    tdc
    sep #$20
    ldy.b zero_word
.L1:
    lda.b #$E6
    sta.w tile_anim_bank,y
    rep #$21
    tdc
    sta.w tile_anim_clock,y
    lda.l tile_anim_table,x
    sta.w tile_anim_speed,y
    lda.l tile_anim_table+2,x
    sta.w tile_anim_pictures,y
    lda.l tile_anim_table+4,x
    sta.w tile_anim_pictures+2,y
    lda.l tile_anim_table+6,x
    sta.w tile_anim_pictures+4,y
    lda.l tile_anim_table+8,x
    sta.w tile_anim_pictures+6,y
    txa
    adc.w #$000A
    tax
    tya
    adc.w #$000D
    tay
    tdc
    sep #$20
    cpy.w #$0068
    bne .L1
    lda.b #$10
    sta.b field_scratch_1
    ldy.w #$9F00
    sty.w WMADDL
    lda.b #$7E
    sta.w WMADDH
    lda.w map_animation
    and.b #$1F
    asl a
    tax
    rep #$20
    lda.l tile_anim_sets,x
    tay
    tdc
    sep #$20
.L2:
    tyx
    rep #$21
    lda.l tile_anim_table+2,x
    tax
    tdc
    sep #$20
    lda.b #$80
    sta.b field_scratch_1+1
.L3:
    lda.l moving_tile_pictures,x
    sta.w WMDATA
    inx
    dec.b field_scratch_1+1
    bne .L3
    rep #$20
    tya
    clc
    adc.w #$000A
    tay
    tdc
    sep #$20
    dec.b field_scratch_1
    bne .L2
    stz.w HDMAEN
    stz.w MDMAEN
    lda.b #$80
    sta.w VMAIN
    ldx.w #$2800
    stx.w VMADDL
    lda.b #$41
    sta.w DMAP0
    lda.b #$18
    sta.w BBAD0
    ldx.w #$9F00
    stx.w A1T0L
    lda.b #$7E
    sta.w A1B0
    sta.w DASB0
    ldx.w #$0800
    stx.w DAS0L
    lda.b #$01
    sta.w MDMAEN
    stz.w MDMAEN
    rts

; @routine C0:8FB1 MapLayer3AnimationLoad
; WHAT IT DOES: Sets up the third layer's moving picture and unpacks all its
; phases.
; HOW: The top three bits of $053B, less one, pick 20 bytes at C0:97AD through
; the table at C0:979F: speed, size and eight places of a phase, copied to
; $10D3; the clock $10D1 starts at 0. The packed picture is found through the
; 24-bit offsets at E6:CDA0, counted from E6:CDC0, and unpacked to $7E:BF00.
; With those bits 0 there is none.
; WAITS: no.
; Entry: A's high byte, zero in practice, reaches the index. Exit: nothing.
    %at($C08FB1, $C08EE6)
MapLayer3AnimationLoad:
    lda.w map_animation
    and.b #$E0
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    bne .L1
    rts
.L1:
    dec a
    tay
    asl a
    tax
    rep #$20
    lda.l layer3_anim_sets,x
    tax
    tdc
    sta.w layer3_anim_clock
    lda.l layer3_anim_table,x
    sta.w layer3_anim_speed
    lda.l layer3_anim_table+2,x
    sta.w layer3_anim_size
    lda.l layer3_anim_table+4,x
    sta.w layer3_anim_places
    lda.l layer3_anim_table+6,x
    sta.w layer3_anim_places+2
    lda.l layer3_anim_table+8,x
    sta.w layer3_anim_places+4
    lda.l layer3_anim_table+10,x
    sta.w layer3_anim_places+6
    lda.l layer3_anim_table+12,x
    sta.w layer3_anim_places+8
    lda.l layer3_anim_table+14,x
    sta.w layer3_anim_places+10
    lda.l layer3_anim_table+16,x
    sta.w layer3_anim_places+12
    lda.l layer3_anim_table+18,x
    sta.w layer3_anim_places+14
    tdc
    sep #$20
    tya
    sta.b field_scratch_1
    asl a
    clc
    adc.b field_scratch_1
    tax
    rep #$21
    lda.l layer3_anim_packed,x
    clc
    adc.w #$CDC0
    sta.b unpack_source
    tdc
    sep #$20
    lda.b #$E6
    sta.b unpack_source+2
    ldx.w #$BF00
    stx.b unpack_target
    lda.b #$7E
    sta.b unpack_target+2
    jsl FieldUnpack
    rts

; @routine C0:903F MapTileAnimationSend
; WHAT IT DOES: On every other frame, near the bottom of the screen, blanks the
; screen and sends the present pictures of the eight groups of moving tiles to
; video memory.
; HOW: Short waits put the blanking behind the end of the line; the original
; counts them out in instructions. Each group's clock is moved on by its speed
; and its bits 9 and 10 pick one of four pictures. Only the low byte of the
; transfer's count is set, the high one being 0 after the transfer before. The
; groups follow each other in video memory from word $2800, which is set only
; once. With $053B at 0 it only blanks the screen. The original points the
; direct page at the records and writes the eight groups out one by one.
; WAITS: no, but for that short fixed delay.
; Entry: nothing. Exit: nothing.
    %at($C0903F, $C08F74)
MapTileAnimationSend:
    lda.w map_animation
    bne .L2
    ldx.w #$0008
.L1:
    dex
    bne .L1
    lda.b #$80
    sta.w INIDISP
    rts
.L2:
    stz.w MDMAEN
    lda.b #$80
    sta.w VMAIN
    ldx.w #$2800
    stx.w VMADDL
    lda.b #$41
    sta.w DMAP0
    lda.b #$18
    sta.w BBAD0
    ldx.w #$1000
    phx
    pld
    sep #$10
    rep #$21
    ldy.b #$01
    nop
    nop
    nop
    nop
    nop
    ldx.b #$80
    stx.w INIDISP
    lda.b tile_anim_clock
    clc
    adc.b tile_anim_speed
    sta.b tile_anim_clock
    and.w #$0600
    xba
    tax
    lda.b tile_anim_pictures,x
    sta.w A1T0L
    ldx.b tile_anim_bank
    stx.w A1B0
    ldx.b #$80
    stx.w DAS0L
    sty.w MDMAEN
    lda.b tile_anim_clock+13
    clc
    adc.b tile_anim_clock+15
    sta.b tile_anim_clock+13
    and.w #$0600
    xba
    tax
    lda.b tile_anim_clock+18,x
    sta.w A1T0L
    ldx.b tile_anim_clock+17
    stx.w A1B0
    ldx.b #$80
    stx.w DAS0L
    sty.w MDMAEN
    lda.b tile_anim_clock+26
    clc
    adc.b tile_anim_clock+28
    sta.b tile_anim_clock+26
    and.w #$0600
    xba
    tax
    lda.b tile_anim_clock+31,x
    sta.w A1T0L
    ldx.b tile_anim_clock+30
    stx.w A1B0
    ldx.b #$80
    stx.w DAS0L
    sty.w MDMAEN
    lda.b tile_anim_clock+39
    clc
    adc.b tile_anim_clock+41
    sta.b tile_anim_clock+39
    and.w #$0600
    xba
    tax
    lda.b tile_anim_clock+44,x
    sta.w A1T0L
    ldx.b tile_anim_clock+43
    stx.w A1B0
    ldx.b #$80
    stx.w DAS0L
    sty.w MDMAEN
    lda.b tile_anim_clock+52
    clc
    adc.b tile_anim_clock+54
    sta.b tile_anim_clock+52
    and.w #$0600
    xba
    tax
    lda.b tile_anim_clock+57,x
    sta.w A1T0L
    ldx.b tile_anim_clock+56
    stx.w A1B0
    ldx.b #$80
    stx.w DAS0L
    sty.w MDMAEN
    lda.b tile_anim_clock+65
    clc
    adc.b tile_anim_clock+67
    sta.b tile_anim_clock+65
    and.w #$0600
    xba
    tax
    lda.b tile_anim_clock+70,x
    sta.w A1T0L
    ldx.b tile_anim_clock+69
    stx.w A1B0
    ldx.b #$80
    stx.w DAS0L
    sty.w MDMAEN
    lda.b tile_anim_clock+78
    clc
    adc.b tile_anim_clock+80
    sta.b tile_anim_clock+78
    and.w #$0600
    xba
    tax
    lda.b tile_anim_clock+83,x
    sta.w A1T0L
    ldx.b tile_anim_clock+82
    stx.w A1B0
    ldx.b #$80
    stx.w DAS0L
    sty.w MDMAEN
    lda.b tile_anim_clock+91
    clc
    adc.b tile_anim_clock+93
    sta.b tile_anim_clock+91
    and.w #$0600
    xba
    tax
    lda.b tile_anim_clock+96,x
    sta.w A1T0L
    ldx.b tile_anim_clock+95
    stx.w A1B0
    ldx.b #$80
    stx.w DAS0L
    sty.w MDMAEN
    sep #$20
    rep #$10
    ldx.w #$0000
    phx
    pld
    tdc
    rts

; @routine C0:9178 MapLayer3AnimationSend
; WHAT IT DOES: On the frames between, near the bottom of the screen, blanks the
; screen and sends the third layer's present phase to video memory.
; HOW: The clock $10D1 is moved on by its speed and bits 9 to 11 pick one of
; eight places in the pictures unpacked at $7E:BF00; $10D5 bytes go to word
; $3000. A short wait puts the blanking behind the end of the line. With the top
; three bits of $053B at 0 it only blanks the screen.
; WAITS: no, but for that short fixed delay.
; Entry: nothing. Exit: nothing.
    %at($C09178, $C090AD)
MapLayer3AnimationSend:
    stz.w MDMAEN
    lda.b #$80
    sta.w VMAIN
    ldx.w #$3000
    stx.w VMADDL
    lda.b #$41
    sta.w DMAP0
    lda.b #$18
    sta.w BBAD0
    ldx.w #$0005
.L1:
    dex
    bne .L1
    lda.b #$80
    sta.w INIDISP
    lda.w map_animation
    and.b #$E0
    beq .L2
    rep #$21
    lda.w layer3_anim_size
    sta.w DAS0L
    lda.w layer3_anim_clock
    adc.w layer3_anim_speed
    sta.w layer3_anim_clock
    tdc
    sep #$20
    lda.w layer3_anim_clock+1
    and.b #$0E
    tax
    rep #$21
    lda.w layer3_anim_places,x
    adc.w #$BF00
    sta.w A1T0L
    tdc
    sep #$20
    lda.b #$7E
    sta.w A1B0
    lda.b #$01
    sta.w MDMAEN
.L2:
    rts
