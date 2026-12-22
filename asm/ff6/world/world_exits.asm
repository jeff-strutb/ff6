; The ways out of the world map, and what is handed to the field program with them.

; @routine EE:91D2 WorldRideLeave
; WHAT IT DOES: Ends a ride over the world map: either the party gets off and the map starts
; again, or the party goes to another map.
; HOW: When $11F6 asks for it and the party is on a chocobo, the chocobo is first shown leaving. The
; picture and the interrupts go off. $19 other than $FF is getting off: the field's variables come
; back, transport and event are cleared, and the world map is loaded anew for walking. Otherwise
; the map at $F4, the place at $1C, the transport at $F1 and the rest of the script at $EA are
; handed over in $1F64, $1F60 or $1F66, $11FA and $11FD. A script whose top address bit was only
; added for the world map loses it for a world map and is dropped for any other.
; WAITS: as the chocobo's leaving does.
; Entry: as above. Exit: nothing.
    %at($EE91D2, $EE91CC)
WorldRideLeave:
    sep #$20
    lda.w world_flags
    bit.b #$10
    beq .L2
    lda.b world_view_mode
    cmp.b #$02
    beq .L1
    bra .L2
.L1:
    jsr.w WorldChocoboLeaves
.L2:
    lda.b #$80
    sta.w INIDISP
    lda.b #$00
    sta.w NMITIMEN
    sta.w HDMAEN
    sei
    lda.b world_leave_asked
    cmp.b #$FF
    beq .L3
    jsr.w WorldFieldStateBack
    stz.w world_transport
    stz.w map_change_event
    stz.w map_change_event+1
    stz.w map_change_event+2
    jmp.w WorldEnterAgain
.L3:
    rep #$30
    lda.b world_map_number
    and.w #$01FF
    cmp.w #$0003
    bcs .L5
    sep #$20
    lda.b world_script_pointer
    pha
    lda.b world_script_pointer+1
    pha
    lda.b world_party_state
    bit.b #$40
    beq .L4
    lda.b world_script_pointer+2
    sec
    sbc.b #$80
    pha
    bra .L7
.L4:
    lda.b world_script_pointer+2
    pha
    bra .L7
.L5:
    sep #$20
    lda.b world_party_state
    bit.b #$40
    bne .L6
    lda.b world_script_pointer
    pha
    lda.b world_script_pointer+1
    pha
    lda.b world_script_pointer+2
    pha
    bra .L7
.L6:
    lda.b #$00
    pha
    pha
    lda.b #$CA
    pha
.L7:
    lda.b world_next_map_flags
    pha
    rep #$20
    lda.b world_next_map_place
    pha
    lda.b world_map_number
    pha
    jsr.w WorldFieldStateBack
    pla
    sta.w map_number_with_flags
    and.w #$01FF
    cmp.w #$0002
    bcs .L8
    pla
    sta.w world_party_place
    bra .L9
.L8:
    pla
    sta.w camera_start_place
.L9:
    sep #$20
    pla
    sta.w world_transport
    pla
    sta.w map_change_event+2
    pla
    sta.w map_change_event+1
    pla
    sta.w map_change_event
    rtl

; @routine EE:9284 WorldWalkLeave
; WHAT IT DOES: The way from walking on the world map to another map.
; HOW: Picture and interrupts off, then the same handing over as at the end of a ride: map,
; place, transport and the rest of the script.
; WAITS: no.
; Entry: the new map in $F4, the place in $1C, the transport in $F1, the script in $EA and $E7.
; Exit: nothing.
    %at($EE9284, $EE927E)
WorldWalkLeave:
    sep #$20
    lda.b #$7E
    pha
    plb
    lda.b #$80
    sta.l INIDISP
    lda.b #$00
    sta.l NMITIMEN
    sta.l HDMAEN
    sei
    rep #$30
    lda.b world_map_number
    and.w #$01FF
    cmp.w #$0003
    bcs .L2
    sep #$20
    lda.b world_script_pointer
    pha
    lda.b world_script_pointer+1
    pha
    lda.b world_party_state
    bit.b #$40
    beq .L1
    lda.b world_script_pointer+2
    sec
    sbc.b #$80
    pha
    bra .L4
.L1:
    lda.b world_script_pointer+2
    pha
    bra .L4
.L2:
    sep #$20
    lda.b world_party_state
    bit.b #$40
    bne .L3
    lda.b world_script_pointer
    pha
    lda.b world_script_pointer+1
    pha
    lda.b world_script_pointer+2
    pha
    bra .L4
.L3:
    lda.b #$00
    pha
    pha
    lda.b #$CA
    pha
.L4:
    lda.b world_next_map_flags
    pha
    rep #$20
    lda.b world_next_map_place
    pha
    lda.b world_map_number
    pha
    jsr.w WorldFieldStateBack
    pla
    sta.l bank0(map_number_with_flags)
    and.w #$01FF
    cmp.w #$0002
    bcs .L5
    pla
    sta.l bank0(world_party_place)
    bra .L6
.L5:
    pla
    sta.l bank0(camera_start_place)
.L6:
    sep #$20
    pla
    sta.l bank0(world_transport)
    pla
    sta.l bank0(map_change_event)+2
    pla
    sta.l bank0(map_change_event)+1
    pla
    sta.l bank0(map_change_event)
    rtl

; @routine EE:931A WorldTunnelRideLeave
; WHAT IT DOES: Ends the ride through the tunnel.
; HOW: Picture, interrupts and table channels off, and the field's variables back.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($EE931A, $EE9314)
WorldTunnelRideLeave:
    sep #$20
    lda.b #$00
    pha
    plb
    lda.b #$80
    sta.w INIDISP
    stz.w NMITIMEN
    stz.w HDMAEN
    sei
    lda.b #$7E
    pha
    plb
    sei
    jsr.w WorldFieldStateBack
    rtl

; @routine EE:9335 WorldLeaveAfterDefeat
; WHAT IT DOES: The way out of the world map after a battle that ended with bit 0 of $1DD1 set:
; sends the field program to map 3 with the event at CA:002E.
; HOW: Picture and interrupts off, the field's variables back, then map and event stored for the
; field program, and the mark of a return from battle taken off $11F6.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($EE9335, $EE932F)
WorldLeaveAfterDefeat:
    sep #$20
    tdc
    pha
    plb
    lda.b #$80
    sta.w INIDISP
    stz.w NMITIMEN
    stz.w HDMAEN
    sei
    jsr.w WorldFieldStateBack
    lda.b #$03
    sta.l bank0(map_number_with_flags)
    tdc
    sta.l bank0(map_number_with_flags)+1
    lda.b #$CA
    sta.l bank0(map_change_event)+2
    tdc
    sta.l bank0(map_change_event)+1
    lda.b #$2E
    sta.l bank0(map_change_event)
    lda.w world_flags
    and.b #$FD
    sta.w world_flags
    rtl

; @routine EE:936E WorldLand
; WHAT IT DOES: The airship lands, or the party gets off its chocobo, if the ground allows it.
; HOW: Looks at the tile's properties in $C2 and $C3. For all but the chocobo: bit 1 of $C2 forbids
; landing, and in the second world bits 7 and 6 of $C3 mark two places where a script starts
; instead of a landing. Otherwise bit 5 of $C3 is kept in bit 3 of $1EB7, $19 becomes 3, bit 0 of
; $1E is set, the speeds stop, and the place in dots becomes the party's place in tiles at $1F60.
; The airship, view 1, stays there: the place goes to $1F62 too.
; WAITS: no.
; Entry: the place in $34 and $38, the tile's properties in $C2, the view in $20. Exit: nothing.
    %at($EE936E, $EE9368)
WorldLand:
    php
    phb
    sep #$20
    lda.b world_view_mode
    cmp.b #$02
    beq .L3
    lda.b world_tile_properties
    bit.b #$02
    beq .L1
    jmp.w .L5
.L1:
    lda.w map_number_with_flags
    cmp.b #$01
    bne .L3
    lda.b world_tile_properties+1
    bit.b #$80
    beq .L2
    lda.l world_landing_script_first
    sta.b world_script_pointer
    lda.l world_landing_script_first+1
    sta.b world_script_pointer+1
    lda.l world_landing_script_first+2
    clc
    adc.b #$CA
    sta.b world_script_pointer+2
    stz.b world_script_place
    stz.b world_script_place+1
    lda.b world_party_state
    ora.b #$41
    sta.b world_party_state
    bra .L5
.L2:
    bit.b #$40
    beq .L3
    lda.l world_landing_script_second
    sta.b world_script_pointer
    lda.l world_landing_script_second+1
    sta.b world_script_pointer+1
    lda.l world_landing_script_second+2
    clc
    adc.b #$CA
    sta.b world_script_pointer+2
    stz.b world_script_place
    stz.b world_script_place+1
    lda.b world_party_state
    ora.b #$41
    sta.b world_party_state
    bra .L5
.L3:
    lda.b world_tile_properties+1
    bit.b #$20
    beq .L4
    lda.w event_flags+55
    ora.b #$08
    sta.w event_flags+55
.L4:
    lda.b #$03
    sta.b world_leave_asked
    lda.b world_flight_off
    ora.b #$01
    sta.b world_flight_off
    ldx.w #$0000
    stx.b world_turn_speed
    stx.b world_turn_speed+2
    stx.b world_speed
    stz.b world_speed+2
    stx.b world_climb_speed
    rep #$20
    lda.b world_place_x
    lsr a
    lsr a
    lsr a
    lsr a
    and.w #$00FF
    sta.l bank0(world_party_place)
    lda.b world_place_y
    asl a
    asl a
    asl a
    asl a
    and.w #$FF00
    clc
    adc.l bank0(world_party_place)
    sta.l bank0(world_party_place)
    lda.b world_view_mode
    and.w #$00FF
    cmp.w #$0001
    bne .L5
    lda.l bank0(world_party_place)
    sta.l bank0(world_airship_place)
.L5:
    plb
    plp
    rts
