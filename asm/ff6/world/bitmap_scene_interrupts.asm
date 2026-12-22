; The interrupts of the scene that draws its picture into work RAM and sends it whole.

; @routine EE:A94D WorldPictureVblank
; WHAT IT DOES: Vertical blank of the scene with the drawn picture. Sets the matrix and
; sends either the colours or the lower 62 rows of the picture.
; HOW: The matrix comes from $3D to $42, its centre is fixed at $200, $1E0. With $24
; at 0 the colours and the scroll go out; else the picture is ready and its
; lower part goes to the map, the upper part follows at the foot of the screen
; (WorldPictureLines). Then the scan line interrupt is set for line $10, where the
; screen comes on.
; WAITS: no.
; Entry: installed as the vertical blank interrupt. Exit: nothing; every register is
; as it was.
    %at($EEA94D, $EEA944)
WorldPictureVblank:
    php
    phb
    rep #$20
    pha
    rep #$10
    phx
    phy
    phd
    lda.w #$0000
    tcd
    sep #$20
    tdc
    pha
    plb
    cmp.w RDNMI
    inc.w world_vblank_word_1
    jsl MenuDoorPlayTime
    lda.b #$02
    stz.w M7X
    sta.w M7X
    lda.b #$E0
    sta.w M7Y
    lda.b #$01
    sta.w M7Y
    lda.b trench_matrix_a
    sta.w M7A
    lda.b trench_matrix_a+1
    sta.w M7A
    lda.b trench_matrix_b
    sta.w M7B
    lda.b world_gone_y
    sta.w M7B
    lda.b trench_matrix_c
    sta.w M7C
    lda.b trench_matrix_c+1
    sta.w M7C
    lda.b trench_matrix_a
    sta.w M7D
    lda.b trench_matrix_a+1
    sta.w M7D
    lda.b world_frames_passed
    bne .L1
    stz.w CGADD
    ldx.w #$2200
    stx.w DMAP0
    ldx.w #$E000
    stx.w A1T0L
    lda.b #$7E
    sta.w A1B0
    ldx.w #$0200
    stx.w DAS0L
    lda.b #$01
    sta.w MDMAEN
    sep #$20
    lda.b #$80
    sta.w BG1HOFS
    lda.b #$01
    sta.w BG1HOFS
    lda.b #$70
    sta.w BG1VOFS
    lda.b #$01
    sta.w BG1VOFS
    jmp.w .L3
.L1:
    stz.w VMAIN
    ldx.w #$A618
    ldy.w #$1318
.L2:
    sep #$20
    sty.w VMADDL
    stz.w DMAP0
    lda.b #$18
    sta.w BBAD0
    stx.w A1T0L
    lda.b #$7F
    sta.w A1B0
    lda.b #$50
    sta.w DAS0L
    stz.w DAS0H
    lda.b #$01
    sta.w MDMAEN
    rep #$21
    tya
    adc.w #$0080
    tay
    txa
    adc.w #$0100
    tax
    cmp.w #$E418
    bne .L2
.L3:
    sep #$20
    stz.b tunnel_line_turn
    lda.b #$10
    sta.w VTIMEL
    lda.b #$B1
    sta.w NMITIMEN
    pld
    rep #$10
    ply
    plx
    rep #$20
    pla
    plb
    plp
    rti

; @routine EE:AA35 WorldPictureLines
; WHAT IT DOES: Scan line interrupt of the scene with the drawn picture: turns the
; screen on at its top line and off again at its bottom line, and uses the dark lines
; below to send the picture's first 16 rows.
; HOW: $FE says which of the two it is. The first asks for line $D0 next and sets the
; brightness at $23; the second turns the scan line interrupts off for this
; frame, turns the screen off and sends rows if $24 says the picture is ready.
; WAITS: no.
; Entry: installed as the scan line interrupt. Exit: nothing; every register is as it
; was.
    %at($EEAA35, $EEAA2C)
WorldPictureLines:
    php
    rep #$30
    pha
    phx
    phy
    phb
    sep #$20
    lda.b #$00
    pha
    plb
    cmp.w TIMEUP
    lda.w tunnel_line_turn
    bne .L1
    inc.w tunnel_line_turn
    lda.b #$D0
    sta.w VTIMEL
    lda.w world_brightness
    sta.w INIDISP
    bra .L3
.L1:
    lda.b #$81
    sta.w NMITIMEN
    lda.b #$80
    sta.w INIDISP
    lda.w world_frames_passed
    beq .L3
    stz.w VMAIN
    ldx.w #$9618
    ldy.w #$0B18
.L2:
    sep #$20
    sty.w VMADDL
    stz.w DMAP0
    lda.b #$18
    sta.w BBAD0
    stx.w A1T0L
    lda.b #$7F
    sta.w A1B0
    lda.b #$50
    sta.w DAS0L
    stz.w DAS0H
    lda.b #$01
    sta.w MDMAEN
    rep #$21
    tya
    adc.w #$0080
    tay
    txa
    adc.w #$0100
    tax
    cmp.w #$A618
    bne .L2
.L3:
    plb
    rep #$30
    ply
    plx
    pla
    plp
    rti
