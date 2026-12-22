; Walking on the world map: steps, what the ground allows, random battles, and the pad.

; @routine EE:1D0E WorldWalkFrame
; WHAT IT DOES: One frame of walking on the world map. Between two tiles the party just goes on.
; On a tile it looks for an event, an entrance or a random battle there, then lets a running
; script or the pad take the next step.
; HOW: The places at $DF and $E1 have the tile in the high byte; a low byte that is not 0 means
; the party is between tiles. Events and entrances are looked for once after each step (bit 1 of
; $E7), and a battle only when neither was found and bit 5 of $1EB9 is off. The tile word's high
; byte tells the battle check what ground it is. The direct page is put aside at $0A00 around that
; check, and the party's place is taken from that copy. After a battle the routine ends at once,
; with bit 4 of $E8 set for the main loop. What a step does to the party's health is worked out
; by the field program; if it was harmed the pixels go coarse, with a sound.
; WAITS: only when a battle comes: its opening waits for frames, and the battle is fought.
; Entry: nothing. Exit: nothing.
    %at($EE1D0E, $EE1D0E)
WorldWalkFrame:
    php
    phb
    rep #$20
    rep #$10
    lda.b world_place_y
    asl a
    asl a
    asl a
    asl a
    and.w #$FF00
    sta.b world_scratch_1
    lda.b world_place_x
    lsr a
    lsr a
    lsr a
    lsr a
    clc
    adc.b world_scratch_1
    tax
    lda.l world_map,x
    and.w #$00FF
    sta.b world_tile_number
    asl a
    tax
    lda.l world_tile_kinds,x
    sta.b world_tile_properties
    lda.b world_place_x
    sta.b world_tile_x
    lda.b world_place_y
    sta.b world_tile_y
    sep #$20
    lda.b world_party_place_x
    bne .L1
    lda.b world_party_place_y
    bne .L1
    bra .L2
.L1:
    jsr.w WorldMosaicEase
    jmp.w .L11
.L2:
    rep #$20
    ldx.w #$0000
    ldy.w #$0000
    jsr.w WorldTileNearParty
    bit.w #$0020
    beq .L3
    lda.b world_party_state
    ora.w #$0010
    sta.b world_party_state
.L3:
    sep #$20
    lda.b world_party_state
    bit.b #$02
    bne .L4
    jmp.w .L9
.L4:
    lda.b world_party_state
    and.b #$FD
    sta.b world_party_state
    lda.b world_party_state
    bit.b #$01
    beq .L5
    jmp.w .L9
.L5:
    jsr.w WorldFindEvent
    jsr.w WorldFindEntrance
    beq .L6
    jmp.w .L9
.L6:
    sep #$20
    lda.b world_request_flags
    bit.b #$08
    beq .L7
    jmp.w .L9
.L7:
    ora.b #$08
    sta.b world_request_flags
    lda.w event_flags+57
    bit.b #$20
    bne .L9
    rep #$20
    tdc
    tax
    txy
    jsr.w WorldTileNearParty
    sep #$20
    bit.b #$40
    beq .L9
    xba
    sta.w world_ground_kind
    jsr.w WorldKeepDirectPage
    jsl FieldDoorWorldEncounter
    cmp.b #$00
    beq .L8
    jsr.w WorldDirectPageBack
    stz.w map_change_event
    stz.w map_change_event+1
    stz.w map_change_event+2
    lda.l bank0(world_direct_page_kept)+224
    sta.w world_party_place
    lda.l bank0(world_direct_page_kept)+226
    sta.w world_party_place+1
    lda.b world_request_flags
    ora.b #$20
    sta.b world_request_flags
    jsr.w WorldWalkBattleZoom
    jsr.w WorldFieldStateBack
    lda.b #$80
    sta.w INIDISP
    stz.w NMITIMEN
    stz.w HDMAEN
    sei
    lda.b world_party_facing
    sta.w return_facing
    php
    phb
    jsl BattleDoorFight
    plb
    plp
    lda.b #$80
    sta.w INIDISP
    stz.w NMITIMEN
    stz.w HDMAEN
    sei
    lda.b world_request_flags
    and.b #$BE
    ora.b #$10
    sta.b world_request_flags
    stz.w world_transport
    jmp.w .L14
.L8:
    jsr.w WorldDirectPageBack
.L9:
    lda.b world_party_state
    bit.b #$01
    beq .L10
    jsr.w WorldWalkScriptFrame
.L10:
    lda.b world_party_state
    bit.b #$01
    bne .L11
    jsr.w WorldWalkPad
    lda.b world_party_state
    bit.b #$02
    beq .L11
    stz.w mosaic_speed
    jsl FieldDoorStepEffects
    lda.w mosaic_speed
    beq .L11
    lda.b #$78
    sta.b world_mosaic_left
    lda.b #$80
    sta.w APUIO2
    lda.b #$EC
    sta.w APUIO1
    lda.b #$18
    sta.w APUIO0
.L11:
    rep #$20
    lda.b world_party_place_x
    clc
    adc.b world_party_speed_x
    sta.b world_party_place_x
    lda.b world_party_place_y
    clc
    adc.b world_party_speed_y
    sta.b world_party_place_y
    lda.b world_party_speed_x
    bne .L12
    lda.b world_party_speed_y
    bne .L12
    lda.b world_party_state
    and.w #$FFF7
    sta.b world_party_state
    bra .L13
.L12:
    lda.b world_party_state
    ora.w #$0008
    sta.b world_party_state
.L13:
    lda.b world_party_speed_x
    asl a
    asl a
    asl a
    asl a
    clc
    adc.b world_gone_x
    sta.b world_gone_x
    lda.b world_party_speed_y
    asl a
    asl a
    asl a
    asl a
    clc
    adc.b world_gone_y
    sta.b world_gone_y
    lda.b world_party_place_x
    lsr a
    lsr a
    lsr a
    lsr a
    and.w #$0FFF
    sta.b world_place_x
    lda.b world_party_place_y
    lsr a
    lsr a
    lsr a
    lsr a
    and.w #$0FFF
    sta.b world_place_y
.L14:
    plb
    plp
    rts

; @routine EE:1EAD WorldWalkPad
; WHAT IT DOES: What the pad does while the party stands on a tile of the world map: take a step,
; open the menu, show or hide the small map, board the airship.
; HOW: Right, left, down and up are asked in that order and the first counts. The party always
; turns, but goes only if the next tile does not bar walking; leaving overgrown ground for open
; ground clears bit 4 of $E7. The menu opens only when no step was begun and nothing found on the
; tile. The airship is boarded with A on its own tile, when event bit 1 of $1EB7 says it is there;
; with bit 2 a script runs instead. In the Japanese version that is also looked at in the frame
; that opens the menu, so both can be asked for at once; the US version leaves it then.
; WAITS: no.
; Entry: buttons held at $04, newly pressed at $08. Exit: the speeds at $E3 and $E5.
    %at($EE1EAD, $EE1EAD)
WorldWalkPad:
    php
    rep #$20
    stz.b world_party_speed_x
    stz.b world_party_speed_y
    lda.b world_pad_held
    lda.b world_party_state
    and.w #$FF7F
    sta.b world_party_state
    lda.b world_pad_held
    bit.w #$0100
    beq .L5
    sep #$30
    lda.b #$01
    sta.b world_party_facing
    jsr.w WorldFigurePose
    rep #$30
    lda.b world_party_state
    bit.w #$0080
    bne .L3
    ldx.w #$0001
    ldy.w #$0000
    jsr.w WorldTileNearParty
    bit.w #$0010
    bne .L4
    bit.w #$0020
    beq .L1
    bra .L2
.L1:
    lda.b world_party_state
    and.w #$FFEF
    sta.b world_party_state
.L2:
    lda.b world_party_state
    ora.w #$0002
    sta.b world_party_state
.L3:
    ldx.w #$0010
    stx.b world_party_speed_x
    lda.b world_request_flags
    and.w #$FFF7
    sta.b world_request_flags
    jsr.w WorldCountStep
    rep #$20
.L4:
    jmp.w .L19
.L5:
    bit.w #$0200
    beq .L10
    sep #$30
    lda.b #$03
    sta.b world_party_facing
    jsr.w WorldFigurePose
    rep #$30
    lda.b world_party_state
    bit.w #$0080
    bne .L8
    ldx.w #$FFFF
    ldy.w #$0000
    jsr.w WorldTileNearParty
    bit.w #$0010
    bne .L9
    bit.w #$0020
    beq .L6
    bra .L7
.L6:
    lda.b world_party_state
    and.w #$FFEF
    sta.b world_party_state
.L7:
    lda.b world_party_state
    ora.w #$0002
    sta.b world_party_state
.L8:
    ldx.w #$FFF0
    stx.b world_party_speed_x
    lda.b world_request_flags
    and.w #$FFF7
    sta.b world_request_flags
    jsr.w WorldCountStep
    rep #$20
.L9:
    jmp.w .L19
.L10:
    bit.w #$0400
    beq .L15
    sep #$30
    lda.b #$02
    sta.b world_party_facing
    jsr.w WorldFigurePose
    rep #$30
    lda.b world_party_state
    bit.w #$0080
    bne .L13
    ldx.w #$0000
    ldy.w #$0001
    jsr.w WorldTileNearParty
    bit.w #$0010
    bne .L14
    bit.w #$0020
    beq .L11
    bra .L12
.L11:
    lda.b world_party_state
    and.w #$FFEF
    sta.b world_party_state
.L12:
    lda.b world_party_state
    ora.w #$0002
    sta.b world_party_state
.L13:
    ldx.w #$0010
    stx.b world_party_speed_y
    lda.b world_request_flags
    and.w #$FFF7
    sta.b world_request_flags
    jsr.w WorldCountStep
    rep #$20
.L14:
    bra .L19
.L15:
    bit.w #$0800
    beq .L19
    sep #$30
    lda.b #$00
    sta.b world_party_facing
    jsr.w WorldFigurePose
    rep #$30
    lda.b world_party_state
    bit.w #$0080
    bne .L18
    ldx.w #$0000
    ldy.w #$FFFF
    jsr.w WorldTileNearParty
    bit.w #$0010
    bne .L19
    bit.w #$0020
    beq .L16
    bra .L17
.L16:
    lda.b world_party_state
    and.w #$FFEF
    sta.b world_party_state
.L17:
    lda.b world_party_state
    ora.w #$0002
    sta.b world_party_state
.L18:
    ldx.w #$FFF0
    stx.b world_party_speed_y
    lda.b world_request_flags
    and.w #$FFF7
    sta.b world_request_flags
    jsr.w WorldCountStep
    rep #$20
.L19:
    sep #$20
    lda.b #$10
    sta.b world_walk_speed
    rep #$20
    lda.b world_party_speed_y
    bne .L20
    lda.b world_party_speed_x
    bne .L20
    sep #$20
    lda.b world_scene_flags
    bit.b #$10
    bne .L20
    lda.b world_buttons_new
    bit.b #$40
    beq .L20
    lda.b world_request_flags
    ora.b #$01
    sta.b world_request_flags
    lda.w world_flags
    ora.b #$04
    sta.w world_flags
.L20:
    rep #$20
    lda.b world_pad_before+1
    bit.w #$0010
    bne .L22
    lda.b world_pad_held+1
    bit.w #$0010
    beq .L22
    lda.w world_flags
    bit.w #$0001
    bne .L21
    ora.w #$0001
    sta.w world_flags
    jsr.w WorldSmallMapHide
    jsr.w WorldSmallMapMarksHide
    bra .L22
.L21:
    and.w #$FFFE
    sta.w world_flags
    jsr.w WorldSmallMapShow
.L22:
    lda.b world_pad_held
    sta.b world_pad_before
    sep #$20
if !JP == 0
    lda.b world_request_flags
    bit.b #$01
    bne .L24
endif
    lda.b world_scene_flags
    bit.b #$04
    beq .L24
    lda.w event_flags+55
    bit.b #$02
    beq .L24
    lda.b world_buttons_new
    bit.b #$80
    beq .L24
    lda.b world_party_place_x+1
    cmp.w world_airship_place
    bne .L24
    lda.b world_party_place_y+1
    cmp.w world_airship_place+1
    bne .L24
    lda.w event_flags+55
    bit.b #$04
    bne .L23
    lda.b world_request_flags
    ora.b #$40
    sta.b world_request_flags
    lda.w world_flags
    ora.b #$0C
    sta.w world_flags
    bra .L24
.L23:
    lda.l airship_tile_script
    sta.b world_script_pointer
    lda.l airship_tile_script+1
    sta.b world_script_pointer+1
    lda.l airship_tile_script+2
    clc
    adc.b #$CA
    sta.b world_script_pointer+2
    stz.b world_script_place
    stz.b world_script_place+1
    lda.b world_party_state
    ora.b #$41
    sta.b world_party_state
.L24:
    plp
    rts

; @routine EE:20B3 WorldCountStep
; WHAT IT DOES: Counts one step more, up to 9999999.
; HOW: A 24-bit number at $1866.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($EE20B3, $EE20AD)
WorldCountStep:
    php
    rep #$20
    lda.w party_steps
    cmp.w #$967F
    bne .L1
    lda.w party_steps+2
    and.w #$00FF
    cmp.w #$0098
    beq .L2
.L1:
    clc
    lda.w party_steps
    adc.w #$0001
    sta.w party_steps
    sep #$20
    lda.w party_steps+2
    adc.b #$00
    sta.w party_steps+2
.L2:
    plp
    rts

; @routine EE:21D7 WorldTileNearParty
; WHAT IT DOES: Tells what kind of tile lies at a distance from the party on the world map.
; HOW: The place wraps at 256 tiles both ways. The tile's number leads into a table of one word a
; tile, with 256 words for each world.
; WAITS: no.
; Entry: tiles across and down from the party, $FF for one back. Exit: the tile's bits: $10 bars
; walking, $20 overgrown ground, $40 random battles, the high byte the kind of battle ground.
    %at($EE21D7, $EE21D1)
WorldTileNearParty:
    lda.l bank0(map_number_with_flags)
    and.w #$00FF
    xba
    asl a
    sta.b world_scratch_7
    txa
    clc
    adc.b world_party_place_x+1
    and.w #$00FF
    sta.b world_scratch_1
    tya
    clc
    adc.b world_party_place_y+1
    and.w #$00FF
    xba
    clc
    adc.b world_scratch_1
    tax
    lda.l world_map,x
    and.w #$00FF
    asl a
    clc
    adc.b world_scratch_7
    tax
    lda.l world_tile_kinds,x
    rts
