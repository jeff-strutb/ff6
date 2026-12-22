; Loading the sea floor's map, and the pictures of the second scene the events can ask for.

; @routine EE:8D48 WorldSeaFloorSetUp
; WHAT IT DOES: Loads everything for the drift along the sea floor and starts the ride: music,
; palettes, sprites, the floor's tiles and its map.
; HOW: After a battle the direct page kept at $0A00 comes back, dark but fading in. Otherwise the
; field's variables are put aside and the place in tiles at $1F60 becomes a place in dots. The
; kind of view is 4. The music is one of two at EE:8397, by bit 0 of $1EB7, unless bit 4 of $1EB9
; says that the running song stays. The layers' maps and tiles in video memory are cleared, the
; packed data is unpacked to $7E:E000 (palettes), $2000, $2800 and $4800 (sprites), $6F50 (tiles)
; and $7F:0000 (map), and the first piece of the map is drawn. Goes on into the main loop.
; WAITS: as the main loop does.
; Entry: the map asked for in $1F64, the place in $1F60. Exit: as the main loop.
    %at($EE8D48, $EE8D42)
WorldSeaFloorSetUp:
    sep #$20
    rep #$10
    lda.b #$80
    sta.w INIDISP
    jsr.w WorldClearRegisters
    lda.w world_flags
    bit.b #$02
    beq .L1
    jsr.w WorldDirectPageBack
    stz.b world_brightness
    lda.b #$0F
    sta.b world_brightness_wanted
    bra .L2
.L1:
    jsr.w WorldKeepFieldState
    rep #$20
    lda.w world_party_place
    lsr a
    lsr a
    lsr a
    lsr a
    and.w #$0FF0
    sta.b world_place_y
    lda.w world_party_place
    asl a
    asl a
    asl a
    asl a
    and.w #$0FF0
    sta.b world_place_x
    sep #$20
    lda.b #$80
    sta.b world_centre_screen_x
    lda.b #$D0
    sta.b world_centre_screen_y
.L2:
    lda.b #$04
    sta.b world_picture_routines
    lda.b #$04
    sta.b world_view_mode
    lda.w event_flags+57
    bit.b #$10
    bne .L4
    ldx.w #$0000
    lda.b #$10
    sta.w sound_command
    lda.w event_flags+55
    bit.b #$01
    beq .L3
    inx
.L3:
    lda.l sea_floor_songs,x
    sta.w song_now
    sta.w sound_operand_1
    lda.b #$FF
    sta.w sound_operand_2
    jsl SoundDoorRequest
.L4:
    lda.b #$A3
    sta.w CGADSUB
    sep #$20
    tdc
    sta.l tunnel_pictures
    sta.l tunnel_pictures+1
    lda.b #$80
    sta.w VMAIN
    ldx.w #$5000
    stx.w VMADDL
    ldx.w #$1809
    stx.w DMAP0
    ldx.w #$2000
    stx.w A1T0L
    lda.b #$7E
    sta.w A1B0
    ldx.w #$4000
    stx.w DAS0L
    lda.b #$01
    sta.w MDMAEN
    lda.b #$80
    sta.w VMAIN
    ldx.w #$4400
    stx.w VMADDL
    ldx.w #$1809
    stx.w DMAP0
    ldx.w #$2000
    stx.w A1T0L
    lda.b #$7E
    sta.w A1B0
    ldx.w #$1000
    stx.w DAS0L
    lda.b #$01
    sta.w MDMAEN
    ldx.w #$E6BA
    stx.b world_unpack_from
    lda.b #$D8
    sta.b world_unpack_from+2
    ldx.w #$E000
    stx.b world_unpack_to
    lda.b #$7E
    sta.b world_unpack_to+2
    jsr.w WorldUnpack
    lda.l world_common_sprites
    sta.b world_unpack_from
    lda.l world_common_sprites+1
    sta.b world_unpack_from+1
    lda.l world_common_sprites+2
    sta.b world_unpack_from+2
    ldx.w #$2000
    stx.b world_unpack_to
    lda.b #$7E
    sta.b world_unpack_to+2
    jsr.w WorldUnpack
    lda.l world_party_sprites_1
    sta.b world_unpack_from
    lda.l world_party_sprites_1+1
    sta.b world_unpack_from+1
    lda.l world_party_sprites_1+2
    sta.b world_unpack_from+2
    ldx.w #$2800
    stx.b world_unpack_to
    lda.b #$7E
    sta.b world_unpack_to+2
    jsr.w WorldUnpack
    lda.l world_more_sprites
    sta.b world_unpack_from
    lda.l world_more_sprites+1
    sta.b world_unpack_from+1
    lda.l world_more_sprites+2
    sta.b world_unpack_from+2
    ldx.w #$4800
    stx.b world_unpack_to
    lda.b #$7E
    sta.b world_unpack_to+2
    jsr.w WorldUnpack
    jsr.w WorldSendSpriteGraphics
    lda.l sea_floor_tiles_pointer
    sta.b world_unpack_from
    lda.l sea_floor_tiles_pointer+1
    sta.b world_unpack_from+1
    lda.l sea_floor_tiles_pointer+2
    sta.b world_unpack_from+2
    ldx.w #$6F50
    stx.b world_unpack_to
    lda.b #$7E
    sta.b world_unpack_to+2
    jsr.w WorldUnpack
    jsr.w WorldGroundTilesSend
    lda.l sea_floor_map_pointer
    sta.b world_unpack_from
    lda.l sea_floor_map_pointer+1
    sta.b world_unpack_from+1
    lda.l sea_floor_map_pointer+2
    sta.b world_unpack_from+2
    ldx.w #$0000
    stx.b world_unpack_to
    lda.b #$7F
    sta.b world_unpack_to+2
    jsr.w WorldUnpack
    jsr.w WorldGroundLaySmall
    jmp.w WorldStartRide

; @routine EE:8ED4 WorldSceneSecondSetUp
; WHAT IT DOES: Loads the palettes and sprites for the second of the two scenes that events can
; have the world program play, and starts it.
; HOW: Sprite palettes 0 to 7 come from D2:EF00, the background's from the place EEB254 points
; to, with the first colour black. Palette 6 is copied over palette 2, and then palette 0 over
; palette 1. The sprites are unpacked to $7E:2800 and $4800 and sent to video memory. The jump at
; $1500 is set to this scene's own vertical blank routine; its screen timer is not used.
; WAITS: as the scene does.
; Entry: nothing. Exit: nothing.
    %at($EE8ED4, $EE8ECE)
WorldSceneSecondSetUp:
    sep #$20
    rep #$10
    jsl MenuDoorD57F
    tdc
    pha
    plb
    lda.b #$80
    sta.w INIDISP
    jsr.w WorldClearRegisters
    jsr.w WorldKeepFieldState
    sep #$20
    lda.b #$80
    sta.b world_centre_screen_x
    lda.b #$D0
    sta.b world_centre_screen_y
    lda.b #$7E
    pha
    plb
    rep #$20
    ldx.w #$0300
    ldy.w #$0000
.L1:
    lda.l world_color_sets,x
    sta.w world_sprite_colors,y
    iny
    iny
    inx
    inx
    cpy.w #$0100
    bne .L1
    ldx.w #$0000
.L2:
    lda.w world_sprite_colors+192,x
    sta.w world_sprite_colors+64,x
    inx
    inx
    cpx.w #$0020
    bne .L2
    sep #$20
    lda.l far_flight_colours_pointer
    sta.b world_unpack_from
    lda.l far_flight_colours_pointer+1
    sta.b world_unpack_from+1
    lda.l far_flight_colours_pointer+2
    sta.b world_unpack_from+2
    rep #$20
    ldy.w #$0000
.L3:
    lda.b [world_unpack_from],y
    sta.w world_colours,y
    iny
    iny
    cpy.w #$0100
    bne .L3
    stz.w world_colours
    ldx.w #$0000
.L4:
    lda.w world_sprite_colors,x
    sta.w world_sprite_colors+32,x
    inx
    inx
    cpx.w #$0020
    bne .L4
    sep #$20
    tdc
    pha
    plb
    lda.l world_party_sprites_2
    sta.b world_unpack_from
    lda.l world_party_sprites_2+1
    sta.b world_unpack_from+1
    lda.l world_party_sprites_2+2
    sta.b world_unpack_from+2
    ldx.w #$2800
    stx.b world_unpack_to
    lda.b #$7E
    sta.b world_unpack_to+2
    jsr.w WorldUnpack
    lda.l world_more_sprites
    sta.b world_unpack_from
    lda.l world_more_sprites+1
    sta.b world_unpack_from+1
    lda.l world_more_sprites+2
    sta.b world_unpack_from+2
    ldx.w #$4800
    stx.b world_unpack_to
    lda.b #$7E
    sta.b world_unpack_to+2
    jsr.w WorldUnpack
    jsr.w WorldSendSpriteGraphics
    lda.b #$5C
    sta.w interrupt_jump_vblank
    ldx.w #lo16(WorldPlainVblank)
    stx.w interrupt_jump_vblank+1
    lda.b #$EE
    sta.w interrupt_jump_vblank+3
    jmp.w WorldSceneFarFlight
