; Loading the two large world maps for the airship, the chocobo and the walking party.

; @routine EE:8422 WorldLoadAirship
; WHAT IT DOES: Loads the world map for flying over it and starts it.
; HOW: Darkens the screen and resets the picture unit. Coming back from a battle or the
; like (bit 1 of $11F6) the kept direct page is put back; otherwise the present one is put
; aside and the place is worked out from the party's tile. Then the song, the colors, the
; packed pictures, tiles and map, and four pairs of numbers from 0 to 63 at $0B00, taken
; from the random table: a pair begins with the byte the one before ended on. The
; special song can never play here, as its flag was cleared at the start.
; WAITS: as the world map does; it returns when the party leaves it.
; Entry: nothing. Exit: nothing.
    %at($EE8422, $EE841C)
WorldLoadAirship:
    sep #$20
    rep #$10
    lda.b #$80
    sta.w INIDISP
    jsr.w WorldClearRegisters
    lda.w event_flags+55
    and.b #$F7
    sta.w event_flags+55
    lda.w world_flags
    bit.b #$02
    beq .L1
    jsr.w WorldDirectPageBack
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
    lda.b #$01
    sta.b world_picture_routines
    lda.b #$01
    sta.b world_view_mode
    lda.b #$01
    sta.l world_picture_work+2
    lda.b #$10
    sta.w sound_command
    lda.b #$FF
    sta.w sound_operand_2
    lda.w event_flags+57
    bit.b #$10
    bne .L6
    lda.w event_flags+55
    bit.b #$08
    beq .L3
    lda.b #$19
    bra .L5
.L3:
    tdc
    xba
    lda.w map_number_with_flags
    and.b #$03
    asl a
    tax
    lda.w event_flags+55
    bit.b #$01
    beq .L4
    inx
.L4:
    lda.l world_songs_airship,x
.L5:
    sta.w song_now
    sta.w sound_operand_1
    bra .L7
.L6:
    lda.w song_now
    sta.w sound_operand_1
.L7:
    jsl SoundDoorRequest
    sep #$20
    phb
    lda.b #$7E
    pha
    plb
    lda.l bank0(map_number_with_flags)
    bne .L8
    ldx.w #$0000
    bra .L9
.L8:
    ldx.w #$0100
.L9:
    ldy.w #$0000
    rep #$20
.L10:
    lda.l world_color_sets,x
    sta.w world_colours,y
    iny
    iny
    inx
    inx
    cpy.w #$0100
    bne .L10
    sep #$20
    lda.l bank0(map_number_with_flags)
    bne .L11
    ldx.w #$0200
    bra .L12
.L11:
    ldx.w #$0300
.L12:
    ldy.w #$0000
    rep #$20
.L13:
    lda.l world_color_sets,x
    sta.w world_sprite_colors,y
    iny
    iny
    inx
    inx
    cpy.w #$0100
    bne .L13
    plb
    sep #$20
    lda.l backdrop_tiles_pointer
    sta.b world_unpack_from
    lda.l backdrop_tiles_pointer+1
    sta.b world_unpack_from+1
    lda.l backdrop_tiles_pointer+2
    sta.b world_unpack_from+2
    ldx.w #$2000
    stx.b world_unpack_to
    lda.b #$7E
    sta.b world_unpack_to+2
    jsr.w WorldUnpack
    jsr.w WorldSendLayerGraphics
    lda.l backdrop_map_pointer
    sta.b world_unpack_from
    lda.l backdrop_map_pointer+1
    sta.b world_unpack_from+1
    lda.l backdrop_map_pointer+2
    sta.b world_unpack_from+2
    ldx.w #$2000
    stx.b world_unpack_to
    lda.b #$7E
    sta.b world_unpack_to+2
    jsr.w WorldUnpack
    jsr.w WorldSendLayerMaps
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
    lda.l bank0(map_number_with_flags)
    bne .L14
    lda.l world_party_sprites_1
    sta.b world_unpack_from
    lda.l world_party_sprites_1+1
    sta.b world_unpack_from+1
    lda.l world_party_sprites_1+2
    sta.b world_unpack_from+2
    bra .L15
.L14:
    lda.l world_party_sprites_2
    sta.b world_unpack_from
    lda.l world_party_sprites_2+1
    sta.b world_unpack_from+1
    lda.l world_party_sprites_2+2
    sta.b world_unpack_from+2
.L15:
    ldx.w #$2800
    stx.b world_unpack_to
    lda.b #$7E
    sta.b world_unpack_to+2
    jsr.w WorldUnpack
    lda.l bank0(map_number_with_flags)
    bne .L16
    lda.l world_sprites_1
    sta.b world_unpack_from
    lda.l world_sprites_1+1
    sta.b world_unpack_from+1
    lda.l world_sprites_1+2
    sta.b world_unpack_from+2
    bra .L17
.L16:
    lda.l world_sprites_2
    sta.b world_unpack_from
    lda.l world_sprites_2+1
    sta.b world_unpack_from+1
    lda.l world_sprites_2+2
    sta.b world_unpack_from+2
.L17:
    ldx.w #$4000
    stx.b world_unpack_to
    lda.b #$7E
    sta.b world_unpack_to+2
    jsr.w WorldUnpack
    jsr.w WorldApplyColourChange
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
    lda.w world_flags
    bit.b #$08
    beq .L18
    and.b #$F7
    sta.w world_flags
    bra .L21
.L18:
    lda.l bank0(map_number_with_flags)
    bne .L19
    lda.l world_tiles_packed_1
    sta.b world_unpack_from
    lda.l world_tiles_packed_1+1
    sta.b world_unpack_from+1
    lda.l world_tiles_packed_1+2
    sta.b world_unpack_from+2
    bra .L20
.L19:
    lda.l world_tiles_packed_2
    sta.b world_unpack_from
    lda.l world_tiles_packed_2+1
    sta.b world_unpack_from+1
    lda.l world_tiles_packed_2+2
    sta.b world_unpack_from+2
.L20:
    ldx.w #$6F50
    stx.b world_unpack_to
    lda.b #$7E
    sta.b world_unpack_to+2
    jsr.w WorldUnpack
    jsr.w WorldGroundTilesSend
    jsr.w WorldFetchSea
.L21:
    lda.w world_flags
    bit.b #$04
    beq .L22
    and.b #$FB
    sta.w world_flags
    bra .L25
.L22:
    lda.l bank0(map_number_with_flags)
    bne .L23
    lda.l world_map_packed_1
    sta.b world_unpack_from
    lda.l world_map_packed_1+1
    sta.b world_unpack_from+1
    lda.l world_map_packed_1+2
    sta.b world_unpack_from+2
    bra .L24
.L23:
    lda.l world_map_packed_2
    sta.b world_unpack_from
    lda.l world_map_packed_2+1
    sta.b world_unpack_from+1
    lda.l world_map_packed_2+2
    sta.b world_unpack_from+2
.L24:
    ldx.w #$0000
    stx.b world_unpack_to
    lda.b #$7F
    sta.b world_unpack_to+2
    jsr.w WorldUnpack
    jsr.w WorldApplyMapChanges
.L25:
    jsr.w WorldGroundLayLarge
    sep #$30
    lda.w field_random_index
    inc a
    inc a
    inc a
    sta.w field_random_index
    tax
    ldy.b #$00
.L26:
    lda.l random_table,x
    and.b #$3F
    sta.w sky_enemy_places,y
    tdc
    sta.w sky_enemy_places+1,y
    inx
    lda.l random_table,x
    lsr a
    lsr a
    sta.w sky_enemy_places+2,y
    tdc
    sta.w sky_enemy_places+3,y
    iny
    iny
    iny
    iny
    cpy.b #$10
    bne .L26
    jmp.w WorldStartRide

; @routine EE:86CC WorldLoadChocobo
; WHAT IT DOES: Loads the world map for riding over it on a chocobo and starts it.
; HOW: Darkens the screen, puts the direct page aside and resets the picture unit. The
; heading, in degrees with the top bit set as a sign that it is new, is 90 times bits 13
; and 14 of the map's word taken as 0, 2, 4 or 6. The party stands in the middle of its tile.
; Then the song, the colors, the packed pictures, tiles and map, and the leader's own
; pictures and colors.
; WAITS: as the world map does; it returns when the party leaves it.
; Entry: nothing. Exit: nothing.
    %at($EE86CC, $EE86C6)
WorldLoadChocobo:
    sep #$20
    rep #$10
    lda.b #$80
    sta.w INIDISP
    jsr.w WorldKeepFieldState
    jsr.w WorldClearRegisters
    lda.b #$10
    sta.w sound_command
    lda.b #$FF
    sta.w sound_operand_2
    lda.w event_flags+57
    bit.b #$10
    bne .L4
    lda.w event_flags+55
    bit.b #$08
    beq .L1
    lda.b #$19
    bra .L3
.L1:
    tdc
    xba
    lda.w map_number_with_flags
    and.b #$03
    asl a
    tax
    lda.w event_flags+55
    bit.b #$01
    beq .L2
    inx
.L2:
    lda.l world_songs_chocobo,x
.L3:
    sta.w song_now
    sta.w sound_operand_1
    bra .L5
.L4:
    lda.w song_now
    sta.w sound_operand_1
.L5:
    jsl SoundDoorRequest
    rep #$20
    lda.w map_number_with_flags
    and.w #$6000
    xba
    lsr a
    lsr a
    lsr a
    lsr a
    sep #$20
    sta.w WRMPYA
    lda.b #$5A
    sta.w WRMPYB
    nop
    nop
    rep #$20
    lda.w RDMPYL
    ora.w #$8000
    sta.w world_start_heading
    stz.w world_start_height
    lda.l bank0(world_party_place)
    lsr a
    lsr a
    lsr a
    lsr a
    and.w #$0FF0
    clc
    adc.w #$0008
    sta.b world_place_y
    lda.l bank0(world_party_place)
    asl a
    asl a
    asl a
    asl a
    and.w #$0FF0
    clc
    adc.w #$0008
    sta.b world_place_x
    sep #$20
    phb
    lda.b #$7E
    pha
    plb
    lda.l bank0(map_number_with_flags)
    bne .L6
    ldx.w #$0000
    bra .L7
.L6:
    ldx.w #$0100
.L7:
    ldy.w #$0000
    rep #$20
.L8:
    lda.l world_color_sets,x
    sta.w world_colours,y
    iny
    iny
    inx
    inx
    cpy.w #$0100
    bne .L8
    sep #$20
    lda.l bank0(map_number_with_flags)
    bne .L9
    ldx.w #$0200
    bra .L10
.L9:
    ldx.w #$0300
.L10:
    ldy.w #$0000
    rep #$20
.L11:
    lda.l world_color_sets,x
    sta.w world_sprite_colors,y
    iny
    iny
    inx
    inx
    cpy.w #$0100
    bne .L11
    plb
    sep #$20
    lda.l backdrop_tiles_pointer
    sta.b world_unpack_from
    lda.l backdrop_tiles_pointer+1
    sta.b world_unpack_from+1
    lda.l backdrop_tiles_pointer+2
    sta.b world_unpack_from+2
    ldx.w #$2000
    stx.b world_unpack_to
    lda.b #$7E
    sta.b world_unpack_to+2
    jsr.w WorldUnpack
    jsr.w WorldSendLayerGraphics
    lda.l backdrop_map_pointer
    sta.b world_unpack_from
    lda.l backdrop_map_pointer+1
    sta.b world_unpack_from+1
    lda.l backdrop_map_pointer+2
    sta.b world_unpack_from+2
    ldx.w #$2000
    stx.b world_unpack_to
    lda.b #$7E
    sta.b world_unpack_to+2
    jsr.w WorldUnpack
    jsr.w WorldSendLayerMaps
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
    lda.l world_chocobo_sprites
    sta.b world_unpack_from
    lda.l world_chocobo_sprites+1
    sta.b world_unpack_from+1
    lda.l world_chocobo_sprites+2
    sta.b world_unpack_from+2
    ldx.w #$2800
    stx.b world_unpack_to
    lda.b #$7E
    sta.b world_unpack_to+2
    jsr.w WorldUnpack
    lda.l bank0(map_number_with_flags)
    bne .L12
    lda.l world_sprites_1
    sta.b world_unpack_from
    lda.l world_sprites_1+1
    sta.b world_unpack_from+1
    lda.l world_sprites_1+2
    sta.b world_unpack_from+2
    bra .L13
.L12:
    lda.l world_sprites_2
    sta.b world_unpack_from
    lda.l world_sprites_2+1
    sta.b world_unpack_from+1
    lda.l world_sprites_2+2
    sta.b world_unpack_from+2
.L13:
    ldx.w #$4000
    stx.b world_unpack_to
    lda.b #$7E
    sta.b world_unpack_to+2
    jsr.w WorldUnpack
    jsr.w WorldApplyColourChange
    lda.l world_more_chocobo_sprites
    sta.b world_unpack_from
    lda.l world_more_chocobo_sprites+1
    sta.b world_unpack_from+1
    lda.l world_more_chocobo_sprites+2
    sta.b world_unpack_from+2
    ldx.w #$4800
    stx.b world_unpack_to
    lda.b #$7E
    sta.b world_unpack_to+2
    jsr.w WorldUnpack
    jsr.w WorldSendSpriteGraphics
    lda.w world_flags
    bit.b #$08
    beq .L14
    and.b #$F7
    sta.w world_flags
    bra .L17
.L14:
    lda.l bank0(map_number_with_flags)
    bne .L15
    lda.l world_tiles_packed_1
    sta.b world_unpack_from
    lda.l world_tiles_packed_1+1
    sta.b world_unpack_from+1
    lda.l world_tiles_packed_1+2
    sta.b world_unpack_from+2
    bra .L16
.L15:
    lda.l world_tiles_packed_2
    sta.b world_unpack_from
    lda.l world_tiles_packed_2+1
    sta.b world_unpack_from+1
    lda.l world_tiles_packed_2+2
    sta.b world_unpack_from+2
.L16:
    ldx.w #$6F50
    stx.b world_unpack_to
    lda.b #$7E
    sta.b world_unpack_to+2
    jsr.w WorldUnpack
    jsr.w WorldGroundTilesSend
    jsr.w WorldFetchSea
.L17:
    lda.w world_flags
    bit.b #$04
    beq .L18
    and.b #$FB
    sta.w world_flags
    bra .L21
.L18:
    lda.l bank0(map_number_with_flags)
    bne .L19
    lda.l world_map_packed_1
    sta.b world_unpack_from
    lda.l world_map_packed_1+1
    sta.b world_unpack_from+1
    lda.l world_map_packed_1+2
    sta.b world_unpack_from+2
    bra .L20
.L19:
    lda.l world_map_packed_2
    sta.b world_unpack_from
    lda.l world_map_packed_2+1
    sta.b world_unpack_from+1
    lda.l world_map_packed_2+2
    sta.b world_unpack_from+2
.L20:
    ldx.w #$0000
    stx.b world_unpack_to
    lda.b #$7F
    sta.b world_unpack_to+2
    jsr.w WorldUnpack
    jsr.w WorldApplyMapChanges
.L21:
    jsr.w WorldGroundLayLarge
    sep #$20
    lda.b #$02
    sta.b world_picture_routines
    lda.b #$02
    sta.b world_view_mode
    lda.b #$80
    sta.b world_centre_screen_x
    lda.b #$D0
    sta.b world_centre_screen_y
    stz.b world_scratch_long_1
    stz.b world_scratch_long_1+1
    stz.b world_scratch_long_1+2
    lda.w world_leader_pictures
    sta.w WRMPYA
    lda.b #$A0
    sta.w WRMPYB
    nop
    nop
    nop
    ldx.w RDMPYL
    stx.b world_scratch_long_1
    lda.b #$16
    sta.w WRMPYB
    nop
    nop
    nop
    lda.w RDMPYL
    clc
    adc.b world_scratch_long_1+1
    sta.b world_scratch_long_1+1
    lda.w RDMPYH
    adc.b world_scratch_long_1+2
    sta.b world_scratch_long_1+2
    clc
    lda.b world_scratch_long_1
    adc.b #$80
    sta.b world_scratch_long_1
    lda.b world_scratch_long_1+1
    adc.b #$01
    sta.b world_scratch_long_1+1
    lda.b world_scratch_long_1+2
    adc.b #$D5
    sta.b world_scratch_long_1+2
    lda.b #$80
    sta.w VMAIN
    rep #$20
    lda.w #$6AC0
    sta.w VMADDL
    ldy.w #$0000
.L22:
    lda.b [world_scratch_long_1],y
    sta.w VMDATAL
    iny
    iny
    cpy.w #$0040
    bne .L22
    lda.w #$6BC0
    sta.w VMADDL
    ldy.w #$00C0
.L23:
    lda.b [world_scratch_long_1],y
    sta.w VMDATAL
    iny
    iny
    cpy.w #$0100
    bne .L23
    sep #$20
    phb
    lda.b #$E6
    pha
    plb
    lda.b #$00
    xba
    lda.l bank0(world_leader_colors)
    and.b #$07
    asl a
    asl a
    asl a
    asl a
    asl a
    tay
    ldx.w #$0000
    rep #$20
.L24:
    lda.w object_colour_sets,y
    sta.l world_sprite_colors+64,x
    iny
    iny
    inx
    inx
    cpx.w #$0020
    bne .L24
    plb
    jmp.w WorldStartRide

; @routine EE:89E0 WorldLoadWalking
; WHAT IT DOES: Loads the world map for walking on it and starts it.
; HOW: Like the other two without the layers above the horizon. The party's place is kept in
; 256ths of a tile in $DF and $E1, and in dots in $34 and $38. The first sixteen sprite
; colors are copied to the next sixteen by overlapping words; the last word reaches one byte
; further, so the low byte of color 32 becomes that of color 0. The leader stands
; facing the way in $1F68.
; WAITS: as the world map does; it returns when the party leaves it.
; Entry: nothing. Exit: nothing.
    %at($EE89E0, $EE89DA)
WorldLoadWalking:
    sep #$20
    rep #$10
    lda.b #$80
    sta.w INIDISP
    jsr.w WorldKeepFieldState
    jsr.w WorldClearRegisters
    lda.b #$10
    sta.w sound_command
    lda.b #$FF
    sta.w sound_operand_2
    lda.w event_flags+57
    bit.b #$10
    bne .L4
    lda.w event_flags+55
    bit.b #$08
    beq .L1
    lda.b #$19
    bra .L3
.L1:
    tdc
    xba
    lda.w map_number_with_flags
    and.b #$03
    asl a
    tax
    lda.w event_flags+55
    bit.b #$01
    beq .L2
    inx
.L2:
    lda.l world_songs_walking,x
.L3:
    sta.w song_now
    sta.w sound_operand_1
    bra .L5
.L4:
    lda.w song_now
    sta.w sound_operand_1
.L5:
    jsl SoundDoorRequest
    rep #$20
    stz.b world_buttons_new
    lda.l bank0(world_party_place)
    sep #$20
    sta.b world_party_place_x+1
    xba
    sta.b world_party_place_y+1
    rep #$20
    lda.b world_party_place_x
    lsr a
    lsr a
    lsr a
    lsr a
    sta.b world_place_x
    lda.b world_party_place_y
    lsr a
    lsr a
    lsr a
    lsr a
    sta.b world_place_y
    sep #$20
    phb
    lda.b #$7E
    pha
    plb
    lda.l bank0(map_number_with_flags)
    bne .L6
    ldx.w #$0000
    bra .L7
.L6:
    ldx.w #$0100
    sta.b world_unpack_from
.L7:
    ldy.w #$0000
    rep #$20
.L8:
    lda.l world_color_sets,x
    sta.w world_colours,y
    iny
    iny
    inx
    inx
    cpy.w #$0100
    bne .L8
    sep #$20
    lda.l bank0(map_number_with_flags)
    bne .L9
    ldx.w #$0200
    bra .L10
.L9:
    ldx.w #$0300
.L10:
    ldy.w #$0000
    rep #$20
.L11:
    lda.l world_color_sets,x
    sta.w world_sprite_colors,y
    iny
    iny
    inx
    inx
    cpy.w #$0100
    bne .L11
    plb
    sep #$20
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
    lda.l bank0(map_number_with_flags)
    bne .L12
    lda.l world_party_sprites_1
    sta.b world_unpack_from
    lda.l world_party_sprites_1+1
    sta.b world_unpack_from+1
    lda.l world_party_sprites_1+2
    sta.b world_unpack_from+2
    bra .L13
.L12:
    lda.l world_party_sprites_2
    sta.b world_unpack_from
    lda.l world_party_sprites_2+1
    sta.b world_unpack_from+1
    lda.l world_party_sprites_2+2
    sta.b world_unpack_from+2
.L13:
    ldx.w #$2800
    stx.b world_unpack_to
    lda.b #$7E
    sta.b world_unpack_to+2
    jsr.w WorldUnpack
    lda.l bank0(map_number_with_flags)
    bne .L14
    lda.l world_sprites_1
    sta.b world_unpack_from
    lda.l world_sprites_1+1
    sta.b world_unpack_from+1
    lda.l world_sprites_1+2
    sta.b world_unpack_from+2
    bra .L15
.L14:
    lda.l world_sprites_2
    sta.b world_unpack_from
    lda.l world_sprites_2+1
    sta.b world_unpack_from+1
    lda.l world_sprites_2+2
    sta.b world_unpack_from+2
.L15:
    ldx.w #$4000
    stx.b world_unpack_to
    lda.b #$7E
    sta.b world_unpack_to+2
    jsr.w WorldUnpack
    jsr.w WorldApplyColourChange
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
    lda.w world_flags
    bit.b #$08
    beq .L16
    and.b #$F7
    sta.w world_flags
    bra .L19
.L16:
    lda.l bank0(map_number_with_flags)
    bne .L17
    lda.l world_tiles_packed_1
    sta.b world_unpack_from
    lda.l world_tiles_packed_1+1
    sta.b world_unpack_from+1
    lda.l world_tiles_packed_1+2
    sta.b world_unpack_from+2
    bra .L18
.L17:
    lda.l world_tiles_packed_2
    sta.b world_unpack_from
    lda.l world_tiles_packed_2+1
    sta.b world_unpack_from+1
    lda.l world_tiles_packed_2+2
    sta.b world_unpack_from+2
.L18:
    ldx.w #$6F50
    stx.b world_unpack_to
    lda.b #$7E
    sta.b world_unpack_to+2
    jsr.w WorldUnpack
    jsr.w WorldGroundTilesSend
    jsr.w WorldFetchSea
.L19:
    lda.w world_flags
    bit.b #$04
    beq .L20
    and.b #$FB
    sta.w world_flags
    bra .L23
.L20:
    lda.l bank0(map_number_with_flags)
    bne .L21
    lda.l world_map_packed_1
    sta.b world_unpack_from
    lda.l world_map_packed_1+1
    sta.b world_unpack_from+1
    lda.l world_map_packed_1+2
    sta.b world_unpack_from+2
    bra .L22
.L21:
    lda.l world_map_packed_2
    sta.b world_unpack_from
    lda.l world_map_packed_2+1
    sta.b world_unpack_from+1
    lda.l world_map_packed_2+2
    sta.b world_unpack_from+2
.L22:
    ldx.w #$0000
    stx.b world_unpack_to
    lda.b #$7F
    sta.b world_unpack_to+2
    jsr.w WorldUnpack
    jsr.w WorldApplyMapChanges
.L23:
    jsr.w WorldGroundLayLarge
    ldx.w #$0000
.L24:
    lda.l world_sprite_colors,x
    sta.l world_sprite_colors+32,x
    lda.l world_sprite_colors+1,x
    sta.l world_sprite_colors+33,x
    lda.l world_sprite_colors+2,x
    sta.l world_sprite_colors+34,x
    lda.l world_sprite_colors+3,x
    sta.l world_sprite_colors+35,x
    inx
    inx
    inx
    inx
    cpx.w #$0020
    bne .L24
    lda.l bank0(map_number_with_flags)
    sta.b world_map_number
    sep #$20
    tdc
    xba
    lda.w return_facing
    sta.b world_party_facing
    asl a
    asl a
    tax
    lda.l world_walk_poses,x
    sta.b world_leader_pose
    lda.b #$03
    sta.b world_picture_routines
    lda.b #$03
    sta.b world_view_mode
    lda.b #$80
    sta.b world_centre_screen_x
    lda.b #$70
    sta.b world_centre_screen_y
    jmp.w WorldStartWalk
