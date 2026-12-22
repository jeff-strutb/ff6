; Starting the world map: the registers, and the interrupts of each kind of view.

; @routine EE:8FAF WorldClearRegisters
; WHAT IT DOES: Puts the picture chip and the processor's registers in the state every view of
; the world map starts from, and clears the world map's variables.
; HOW: Mode 7 with the maps of the other layers at $4000, $4500 and $4C00, windows that cut 8 dots
; off each side, layers 1 and 2 and sprites on the main screen, sprites on the sub screen, and a
; colour math of half the sum for layers 1, 2 and the back. Interrupts and table channels are off.
; Then the sprite places at $7E:B5D0 to $B74F and the direct page from $19 up are cleared.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($EE8FAF, $EE8FA9)
WorldClearRegisters:
    tdc
    pha
    plb
    sta.w HDMAEN
    lda.b #$03
    sta.w OBSEL
    stz.w OAMADDL
    stz.w OAMADDH
    lda.b #$07
    sta.w BGMODE
    lda.b #$40
    stz.w MOSAIC
    sta.w BG1SC
    lda.b #$45
    sta.w BG2SC
    lda.b #$4C
    sta.w BG3SC
    stz.w BG4SC
    lda.b #$55
    sta.w BG12NBA
    stz.w BG34NBA
    stz.w BG3HOFS
    stz.w BG3HOFS
    stz.w BG3VOFS
    stz.w BG3VOFS
    lda.b #$80
    sta.w VMAIN
    stz.w M7SEL
    lda.b #$33
    sta.w W12SEL
    stz.w W34SEL
    lda.b #$33
    sta.w WOBJSEL
    lda.b #$08
    sta.w WH0
    lda.b #$F7
    sta.w WH1
    stz.w WH2
    stz.w WH3
    stz.w WBGLOG
    stz.w WOBJLOG
    lda.b #$13
    sta.w TM
    lda.b #$10
    sta.w TS
    lda.b #$13
    sta.w TMW
    lda.b #$10
    sta.w TSW
    lda.b #$02
    sta.w CGWSEL
    lda.b #$23
    sta.w CGADSUB
    lda.b #$E0
    sta.w COLDATA
    stz.w SETINI
    stz.w NMITIMEN
    lda.b #$FF
    sta.w WRIO
    stz.w WRMPYA
    stz.w WRMPYB
    stz.w WRDIVL
    stz.w WRDIVH
    stz.w WRDIVB
    stz.w HTIMEL
    stz.w HTIMEH
    stz.w VTIMEL
    stz.w VTIMEH
    stz.w MDMAEN
    stz.w HDMAEN
    phb
    lda.b #$7E
    pha
    plb
    rep #$20
    ldx.w #$0000
.L1:
    stz.w world_picture_list,x
    inx
    inx
    cpx.w #$0180
    bne .L1
    plb
    sep #$20
    ldx.w #$0019
.L2:
    stz.w world_direct_page,x
    inx
    cpx.w #$0100
    bne .L2
    rts

; @routine EE:9146 WorldStartRide
; WHAT IT DOES: Sets the interrupts for a ride over the world map, in the air, on a chocobo or along
; the sea floor, and starts its main loop.
; HOW: A long jump to the vertical blank routine goes to $1500 and one to the screen timer's
; routine to $1504. The chocobo, view 2, has a timer routine of its own.
; WAITS: as the main loop does.
; Entry: the map and pictures loaded, the kind of view in $20. Exit: nothing.
    %at($EE9146, $EE9140)
WorldStartRide:
    sep #$20
    rep #$10
    lda.b #$5C
    sta.w interrupt_jump_vblank
    ldx.w #lo16(WorldVehicleVblank)
    stx.w interrupt_jump_vblank+1
    lda.b #$EE
    sta.w interrupt_jump_vblank+3
    lda.b #$5C
    sta.w interrupt_jump_timer
    lda.w world_view_mode
    cmp.b #$02
    beq .L1
    ldx.w #lo16(WorldVehicleLine)
    stx.w interrupt_jump_timer+1
    lda.b #$EE
    sta.w interrupt_jump_timer+3
    bra .L2
.L1:
    ldx.w #lo16(WorldTwoLines)
    stx.w interrupt_jump_timer+1
    lda.b #$EE
    sta.w interrupt_jump_timer+3
.L2:
    jmp.w WorldRideLoop

; @routine EE:9181 WorldStartWalk
; WHAT IT DOES: Sets the interrupts for the world map on foot and starts its main loop.
; HOW: Long jumps to the vertical blank routine at $1500 and to the screen timer's at $1504.
; WAITS: as the main loop does.
; Entry: the map and pictures loaded. Exit: nothing.
    %at($EE9181, $EE917B)
WorldStartWalk:
    sep #$20
    rep #$10
    lda.b #$5C
    sta.w interrupt_jump_vblank
    ldx.w #lo16(WorldWalkVblank)
    stx.w interrupt_jump_vblank+1
    lda.b #$EE
    sta.w interrupt_jump_vblank+3
    lda.b #$5C
    sta.w interrupt_jump_timer
    ldx.w #lo16(WorldWalkLine)
    stx.w interrupt_jump_timer+1
    lda.b #$EE
    sta.w interrupt_jump_timer+3
    jmp.w WorldWalkLoop

; @routine EE:91A8 WorldStartTunnelRide
; WHAT IT DOES: Sets the interrupts for the ride through the tunnel and starts its loop.
; HOW: Long jumps to the vertical blank routine at $1500 and to the screen timer's at $1504.
; WAITS: as the ride does.
; Entry: the ride's pictures loaded. Exit: nothing.
    %at($EE91A8, $EE91A2)
WorldStartTunnelRide:
    sep #$20
    rep #$10
    tdc
    pha
    plb
    lda.b #$5C
    sta.w interrupt_jump_vblank
    ldx.w #lo16(WorldPictureVblank)
    stx.w interrupt_jump_vblank+1
    lda.b #$EE
    sta.w interrupt_jump_vblank+3
    lda.b #$5C
    sta.w interrupt_jump_timer
    ldx.w #lo16(WorldPictureLines)
    stx.w interrupt_jump_timer+1
    lda.b #$EE
    sta.w interrupt_jump_timer+3
    jmp.w WorldTunnelRideLoop
