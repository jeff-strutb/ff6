; The moving sea of the world map: one tile whose lines drift at their own speeds.

; @routine EE:AAAD WorldMoveSea
; WHAT IT DOES: Moves the sea on by one frame, and in the World of Balance turns
; three colours round every sixteenth frame.
; HOW: The tile is 16 by 16 pixels in four blocks of 8 by 8, a byte to a pixel: the
; upper two at $7E:B750, the lower two at $7E:B7D0. Each line has a counter that goes up
; by 16; when it overflows, which is every 16 frames, that line moves one pixel to
; the left and its first pixel comes back in on the right. The counters start apart, so
; the lines move at different times. The colours are numbers $6D to $6F.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($EEAAAD, $EEAAA4)
WorldMoveSea:
    php
    phb
    sep #$20
    lda.b #$7E
    pha
    plb
    ldx.w #$0000
.L1:
    phx
    lda.b #$00
    xba
    lda.w world_sea_line_counts,x
    clc
    adc.b #$10
    sta.w world_sea_line_counts,x
    bcc .L3
    txa
    cmp.b #$08
    bcc .L2
    adc.b #$07
.L2:
    asl a
    asl a
    asl a
    tax
    lda.w world_sea_tile_upper,x
    pha
    rep #$20
    lda.w world_sea_tile_upper+1,x
    sta.w world_sea_tile_upper,x
    lda.w world_sea_tile_upper+3,x
    sta.w world_sea_tile_upper+2,x
    lda.w world_sea_tile_upper+5,x
    sta.w world_sea_tile_upper+4,x
    sep #$20
    lda.w world_sea_tile_upper+7,x
    sta.w world_sea_tile_upper+6,x
    lda.w world_sea_tile_upper+64,x
    sta.w world_sea_tile_upper+7,x
    rep #$20
    lda.w world_sea_tile_upper+65,x
    sta.w world_sea_tile_upper+64,x
    lda.w world_sea_tile_upper+67,x
    sta.w world_sea_tile_upper+66,x
    lda.w world_sea_tile_upper+69,x
    sta.w world_sea_tile_upper+68,x
    sep #$20
    lda.w world_sea_tile_upper+71,x
    sta.w world_sea_tile_upper+70,x
    pla
    sta.w world_sea_tile_upper+71,x
.L3:
    plx
    inx
    cpx.w #$0010
    bne .L1
    rep #$30
    lda.w map_number_with_flags
    and.w #$0003
    bne .L5
    lda.w world_colour_turn_wait
    dec a
    and.w #$000F
    bne .L4
    ldx.w world_colours+218
    lda.w world_colours+222
    stx.w world_colours+222
    ldx.w world_colours+220
    sta.w world_colours+220
    stx.w world_colours+218
    lda.w #$0010
.L4:
    sta.w world_colour_turn_wait
.L5:
    plb
    plp
    rts

; @routine EE:AE75 WorldFetchSea
; WHAT IT DOES: Makes the moving sea ready: takes a copy of its tile from VRAM and
; sets the starting counter of each of its lines.
; HOW: Two DMAs from VRAM to work RAM, for the upper and the lower half, then sixteen
; counters, each a different multiple of 16.
; WAITS: no.
; Entry: the map's graphics are in VRAM and the screen is off. Exit: nothing.
    %at($EEAE75, $EEAE6C)
WorldFetchSea:
    lda.b #$80
    sta.w VMAIN
    ldx.w #$1100
    stx.w VMADDL
    cmp.w RDVRAMH
    ldx.w #$3A80
    stx.w DMAP0
    ldx.w #$B750
    stx.w A1T0L
    lda.b #$7E
    sta.w A1B0
    ldx.w #$0080
    stx.w DAS0L
    lda.b #$01
    sta.w MDMAEN
    ldx.w #$1500
    stx.w VMADDL
    cmp.w RDVRAMH
    ldx.w #$3A80
    stx.w DMAP0
    ldx.w #$B7D0
    stx.w A1T0L
    lda.b #$7E
    sta.w A1B0
    ldx.w #$0080
    stx.w DAS0L
    lda.b #$01
    sta.w MDMAEN
    rep #$20
    lda.w #$0080
    sta.l world_sea_line_counts
    lda.w #$1040
    sta.l world_sea_line_counts+2
    lda.w #$60A0
    sta.l world_sea_line_counts+4
    lda.w #$B030
    sta.l world_sea_line_counts+6
    lda.w #$20F0
    sta.l world_sea_line_counts+8
    lda.w #$C070
    sta.l world_sea_line_counts+10
    lda.w #$50D0
    sta.l world_sea_line_counts+12
    lda.w #$E090
    sta.l world_sea_line_counts+14
    sep #$20
    rts
