; What the world map does in each vertical blank and at its scan line interrupts.

; @routine EE:A509 WorldVehicleVblank
; WHAT IT DOES: The world map's vertical blank while a vehicle is ridden: sends
; the frame that was made ready to the screen.
; HOW: Counts the frame at $24, runs the menu bank's per frame work, sends the
; figure's picture (its number at $F7) through the field's routine, then by DMA the
; new strip of map, the colours, the sprites and, except on the serpent
; trench's map, the sea's tile. Scroll and centre come from the position at $34 and
; $38. Two reads near the end ($E7 and $20) decide nothing: what hung on
; them is gone.
; WAITS: no.
; Entry: installed as the vertical blank interrupt. Exit: nothing; every register is
; as it was.
    %at($EEA509, $EEA500)
WorldVehicleVblank:
    php
    phb
    rep #$20
    pha
    rep #$10
    phx
    phy
    phd
    sep #$20
    tdc
    pha
    plb
    inc.w world_frames_passed
    cmp.w RDNMI
    jsl MenuDoorPlayTime
    lda.b world_leader_pose
    ldx.w #$6F00
    jsl FieldDoorLeaderPicture
    ldx.b world_row_to_send
    bmi .L1
    stx.w VMADDL
    ldx.w #$1800
    stx.w DMAP0
    ldx.w #$6D50
    stx.w A1T0L
    lda.b #$7E
    sta.w A1B0
    ldx.w #$0100
    stx.w DAS0L
    lda.b #$00
    sta.w VMAIN
    lda.b #$01
    sta.w MDMAEN
    bra .L2
.L1:
    ldx.b world_column_to_send
    bmi .L2
    stx.w VMADDL
    ldx.w #$1800
    stx.w DMAP0
    ldx.w #$6E50
    stx.w A1T0L
    lda.b #$7E
    sta.w A1B0
    ldx.w #$0080
    stx.w DAS0L
    lda.b #$02
    sta.w VMAIN
    lda.b #$01
    sta.w MDMAEN
    ldx.b world_column_to_send
    inx
    stx.w VMADDL
    ldx.w #$1800
    stx.w DMAP0
    ldx.w #$6ED0
    stx.w A1T0L
    lda.b #$7E
    sta.w A1B0
    ldx.w #$0080
    stx.w DAS0L
    lda.b #$02
    sta.w VMAIN
    lda.b #$01
    sta.w MDMAEN
.L2:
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
    rep #$20
    lda.b world_place_x
    sec
    sbc.b world_centre_screen_x
    and.w #$1FFF
    sta.w world_scroll_x
    lda.b world_place_y
    sec
    sbc.b world_centre_screen_y
    and.w #$1FFF
    sta.w world_scroll_y
    sep #$20
    lda.b world_scroll_x
    sta.w BG1HOFS
    lda.b world_scroll_x+1
    sta.w BG1HOFS
    lda.b world_scroll_y
    sta.w BG1VOFS
    lda.b world_scroll_y+1
    sta.w BG1VOFS
    lda.b world_place_x
    sta.w M7X
    lda.b world_place_x+1
    sta.w M7X
    lda.b world_place_y
    sta.w M7Y
    lda.b world_place_y+1
    sta.w M7Y
    stz.w DMAP0
    lda.b #$04
    sta.w BBAD0
    ldx.w #$6B30
    stx.w A1T0L
    lda.b #$7E
    sta.w A1B0
    ldx.w #$0220
    stx.w DAS0L
    lda.b #$01
    sta.w MDMAEN
    lda.l bank0(map_number_with_flags)
    cmp.b #$02
    beq .L3
    lda.b #$80
    sta.w VMAIN
    ldx.w #$1100
    stx.w VMADDL
    ldx.w #$1900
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
    ldx.w #$1900
    stx.w DMAP0
    ldx.w #$B7D0
    stx.w A1T0L
    lda.b #$7E
    sta.w A1B0
    ldx.w #$0080
    stx.w DAS0L
    lda.b #$01
    sta.w MDMAEN
.L3:
    lda.b world_party_state
    bit.b #$01
    bne .L4
    lda.b world_view_mode
    cmp.b #$01
    bne .L4
.L4:
    sep #$20
    lda.b world_brightness
    bne .L5
    lda.b #$80
.L5:
    sta.w INIDISP
    stz.b world_vblank_word_1
    lda.b world_scene_flags
    bit.b #$01
    beq .L6
    lda.b world_vblank_word_1
    ora.b #$04
    sta.b world_vblank_word_1
.L6:
    lda.b world_scene_flags
    bit.b #$02
    beq .L7
    lda.b world_vblank_word_1
    ora.b #$08
    sta.b world_vblank_word_1
.L7:
    lda.b #$F2
    ora.b world_vblank_word_1
    sta.w HDMAEN
    pld
    rep #$10
    ply
    plx
    rep #$20
    pla
    plb
    plp
    rti

; @routine EE:A6B7 WorldVehicleLine
; WHAT IT DOES: Scan line interrupt that turns the map's mode on from its line down.
; HOW: Answers the interrupt and sets screen mode 7.
; WAITS: no.
; Entry: installed as the scan line interrupt. Exit: nothing; every register is as it
; was.
    %at($EEA6B7, $EEA6AE)
WorldVehicleLine:
    php
    rep #$20
    pha
    phb
    sep #$20
    tdc
    pha
    plb
    cmp.w TIMEUP
    lda.b #$07
    sta.w BGMODE
    plb
    rep #$20
    pla
    plp
    rti

; @routine EE:A6CF WorldTwoLines
; WHAT IT DOES: Scan line interrupt used when $20 holds 2; it acts at two lines of
; the frame. The first turns on mode 7, the second changes the colour sums.
; HOW: Reads the beam's line (its low eight bits). Before line $90 it sets mode 7 and
; asks for the next interrupt at line $9C; from there on it sets the colour
; arithmetic to $63.
; WAITS: for the end of the horizontal blank.
; Entry: installed as the scan line interrupt. Exit: nothing; every register is as it
; was.
    %at($EEA6CF, $EEA6C6)
WorldTwoLines:
    php
    rep #$20
    pha
    phb
    sep #$20
    tdc
    pha
    plb
    cmp.w TIMEUP
.L1:
    lda.w HVBJOY
    bit.b #$40
    bne .L1
    cmp.w SLHV
    lda.w OPVCT
    cmp.w OPVCT
    cmp.b #$90
    bcs .L2
    lda.b #$9C
    sta.w VTIMEL
    lda.b #$07
    sta.w BGMODE
    bra .L3
.L2:
    lda.b #$63
    sta.w CGADSUB
.L3:
    plb
    rep #$20
    pla
    plp
    rti

; @routine EE:A707 WorldLineWithColourSums
; WHAT IT DOES: Scan line interrupt that turns on mode 7 and sets how colours are
; mixed below that line. Nothing installs it.
; HOW: Answers the interrupt, sets mode 7, colour window control 2 and colour
; arithmetic $A3.
; WAITS: no.
; Entry: A, which is only saved and put back. Exit: nothing; every register is as it
; was.
    %at($EEA707, $EEA6FE)
WorldLineWithColourSums:
    php
    rep #$20
    pha
    sep #$20
    cmp.l TIMEUP
    lda.b #$07
    sta.l BGMODE
    lda.b #$02
    sta.l CGWSEL
    lda.b #$A3
    sta.l CGADSUB
    rep #$20
    pla
    plp
    rti

; @routine EE:A728 WorldWalkVblank
; WHAT IT DOES: The world map's vertical blank while the party is on foot.
; HOW: Counts the frame at $24 and runs the menu bank's per frame work. Bit 5 of $E8
; then allows only the scroll and the matrix tables; bit 7 allows nothing at
; all. Otherwise it sends the figure's picture, the new strip of map, the
; colours, the sprites and the sea's tile, with the view shifted by 8 and 2
; pixels from the party's position.
; WAITS: no.
; Entry: installed as the vertical blank interrupt. Exit: nothing; every register is
; as it was.
    %at($EEA728, $EEA71F)
WorldWalkVblank:
    php
    phb
    rep #$20
    pha
    rep #$10
    phx
    phy
    phd
    sep #$20
    tdc
    pha
    plb
    inc.w world_frames_passed
    cmp.w RDNMI
    jsl MenuDoorPlayTime
    lda.b world_request_flags
    bit.b #$20
    beq .L1
    jmp.w .L7
.L1:
    bit.b #$80
    beq .L2
    jmp.w .L6
.L2:
    lda.b world_leader_pose
    ldx.w #$6F00
    jsl FieldDoorLeaderPicture
    ldx.b world_row_to_send
    bmi .L3
    stx.w VMADDL
    ldx.w #$1800
    stx.w DMAP0
    ldx.w #$6D50
    stx.w A1T0L
    lda.b #$7E
    sta.w A1B0
    ldx.w #$0100
    stx.w DAS0L
    lda.b #$00
    sta.w VMAIN
    lda.b #$01
    sta.w MDMAEN
    bra .L4
.L3:
    ldx.b world_column_to_send
    bmi .L4
    stx.w VMADDL
    ldx.w #$1800
    stx.w DMAP0
    ldx.w #$6E50
    stx.w A1T0L
    lda.b #$7E
    sta.w A1B0
    ldx.w #$0080
    stx.w DAS0L
    lda.b #$02
    sta.w VMAIN
    lda.b #$01
    sta.w MDMAEN
    ldx.b world_column_to_send
    inx
    stx.w VMADDL
    ldx.w #$1800
    stx.w DMAP0
    ldx.w #$6ED0
    stx.w A1T0L
    lda.b #$7E
    sta.w A1B0
    ldx.w #$0080
    stx.w DAS0L
    lda.b #$02
    sta.w VMAIN
    lda.b #$01
    sta.w MDMAEN
.L4:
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
    rep #$20
    lda.b world_place_x
    clc
    adc.w #$0008
    and.w #$0FFF
    sta.w world_vblank_word_1
    lda.b world_place_y
    sec
    sbc.w #$0002
    and.w #$0FFF
    sta.w world_vblank_word_2
    lda.w world_vblank_word_1
    sec
    sbc.b world_centre_screen_x
    and.w #$1FFF
    sta.w world_scroll_x
    lda.w world_vblank_word_2
    sec
    sbc.b world_centre_screen_y
    and.w #$1FFF
    sta.w world_scroll_y
    sep #$20
    lda.b world_scroll_x
    sta.w BG1HOFS
    lda.b world_scroll_x+1
    sta.w BG1HOFS
    lda.b world_scroll_y
    sta.w BG1VOFS
    lda.b world_scroll_y+1
    sta.w BG1VOFS
    lda.w world_vblank_word_1
    sta.w M7X
    lda.w world_vblank_word_1+1
    sta.w M7X
    lda.w world_vblank_word_2
    sta.w M7Y
    lda.w world_vblank_word_2+1
    sta.w M7Y
    stz.w DMAP0
    lda.b #$04
    sta.w BBAD0
    ldx.w #$6B30
    stx.w A1T0L
    lda.b #$7E
    sta.w A1B0
    ldx.w #$0220
    stx.w DAS0L
    lda.b #$01
    sta.w MDMAEN
    lda.b #$80
    sta.w VMAIN
    ldx.w #$1100
    stx.w VMADDL
    ldx.w #$1900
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
    ldx.w #$1900
    stx.w DMAP0
    ldx.w #$B7D0
    stx.w A1T0L
    lda.b #$7E
    sta.w A1B0
    ldx.w #$0080
    stx.w DAS0L
    lda.b #$01
    sta.w MDMAEN
    lda.b #$F0
    sta.w HDMAEN
    lda.b world_brightness
    bne .L5
    lda.b #$80
.L5:
    sta.w INIDISP
.L6:
    pld
    rep #$10
    ply
    plx
    rep #$20
    pla
    plb
    plp
    rti
.L7:
    rep #$20
    lda.b world_place_x
    clc
    adc.w #$0008
    and.w #$0FFF
    sta.w world_vblank_word_1
    lda.b world_place_y
    sec
    sbc.w #$0002
    and.w #$0FFF
    sta.w world_vblank_word_2
    lda.w world_vblank_word_1
    sec
    sbc.b world_centre_screen_x
    and.w #$1FFF
    sta.w world_scroll_x
    lda.w world_vblank_word_2
    sec
    sbc.b world_centre_screen_y
    and.w #$1FFF
    sta.w world_scroll_y
    sep #$20
    lda.b world_scroll_x
    sta.w BG1HOFS
    lda.b world_scroll_x+1
    sta.w BG1HOFS
    lda.b world_scroll_y
    sta.w BG1VOFS
    lda.b world_scroll_y+1
    sta.w BG1VOFS
    lda.w world_vblank_word_1
    sta.w M7X
    lda.w world_vblank_word_1+1
    sta.w M7X
    lda.w world_vblank_word_2
    sta.w M7Y
    lda.w world_vblank_word_2+1
    sta.w M7Y
    lda.b #$F0
    sta.w HDMAEN
    jmp.w .L6

; @routine EE:A93A WorldWalkLine
; WHAT IT DOES: Scan line interrupt while the party is on foot; there is nothing
; to do.
; HOW: Answers the interrupt, so that it does not come again.
; WAITS: no.
; Entry: installed as the scan line interrupt. Exit: nothing; every register is as it
; was.
    %at($EEA93A, $EEA931)
WorldWalkLine:
    php
    rep #$20
    pha
    phb
    sep #$20
    tdc
    pha
    plb
    cmp.w TIMEUP
    plb
    rep #$20
    pla
    plp
    rti

; @routine EE:AB4D WorldPlainVblank
; WHAT IT DOES: A shorter vertical blank for the vehicle view, for a scene whose map
; and figures' pictures stay as they are.
; HOW: As WorldVehicleVblank, without the menu bank's work, the figure's picture, the
; strip of map and the sea's tile: colours, scroll, sprites, brightness and
; the line by line tables.
; WAITS: no.
; Entry: installed as the vertical blank interrupt. Exit: nothing; every register is
; as it was.
    %at($EEAB4D, $EEAB44)
WorldPlainVblank:
    php
    phb
    rep #$20
    pha
    rep #$10
    phx
    phy
    phd
    sep #$20
    tdc
    pha
    plb
    inc.w world_frames_passed
    cmp.w RDNMI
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
    rep #$20
    lda.b world_place_x
    sec
    sbc.b world_centre_screen_x
    and.w #$1FFF
    sta.w world_scroll_x
    lda.b world_place_y
    sec
    sbc.b world_centre_screen_y
    and.w #$1FFF
    sta.w world_scroll_y
    sep #$20
    lda.b world_scroll_x
    sta.w BG1HOFS
    lda.b world_scroll_x+1
    sta.w BG1HOFS
    lda.b world_scroll_y
    sta.w BG1VOFS
    lda.b world_scroll_y+1
    sta.w BG1VOFS
    lda.b world_place_x
    sta.w M7X
    lda.b world_place_x+1
    sta.w M7X
    lda.b world_place_y
    sta.w M7Y
    lda.b world_place_y+1
    sta.w M7Y
    stz.w DMAP0
    lda.b #$04
    sta.w BBAD0
    ldx.w #$6B30
    stx.w A1T0L
    lda.b #$7E
    sta.w A1B0
    ldx.w #$0220
    stx.w DAS0L
    lda.b #$01
    sta.w MDMAEN
    sep #$20
    lda.b world_brightness
    bne .L1
    lda.b #$80
.L1:
    sta.w INIDISP
    stz.b world_vblank_word_1
    lda.b world_scene_flags
    bit.b #$01
    beq .L2
    lda.b world_vblank_word_1
    ora.b #$04
    sta.b world_vblank_word_1
.L2:
    lda.b world_scene_flags
    bit.b #$02
    beq .L3
    lda.b world_vblank_word_1
    ora.b #$08
    sta.b world_vblank_word_1
.L3:
    lda.b #$F2
    ora.b world_vblank_word_1
    sta.w HDMAEN
    pld
    rep #$10
    ply
    plx
    rep #$20
    pla
    plb
    plp
    rti
