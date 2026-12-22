; Overlay sprites: pieces of the map that are drawn over the leader, such as
; what stands in front of him. Each map tile can name one of 16 sprite
; pictures; up to four are shown on the tiles the leader touches.

; @routine C0:C723 MapLoadOverlay
; WHAT IT DOES: Makes the map's overlay ready: which tiles have one, and the pictures.
; HOW: Unpacks the map's list, then copies the 16 pictures it names to video memory.
; WAITS: no.
; Entry: the accumulator (high byte only). Exit: 0.
    %at($C0C723, $C0C655)
MapLoadOverlay:
    jsr.w MapUnpackOverlay
    jsr.w MapCopyOverlayPictures
    rts

; @routine C0:C72A MapCopyOverlayPictures
; WHAT IT DOES: Copies the map's 16 overlay pictures, 16 by 16 dots each, to the sprite tiles in
; video memory.
; HOW: Each byte of the list at $0633 chooses a picture, and a picture is four offsets into the
; 8 by 8 tiles at C0:E2A0. These hold one bit a dot: eight bytes go into the first plane, and the
; other three planes are filled with 0. The video addresses come from a table of 64 words
; right after the routine.
; WAITS: no; the screen must be off.
; Entry: the accumulator, whose high byte (0 in the game) goes into the first picture's
; offset. Exit: 0.
    %at($C0C72A, $C0C65C)
MapCopyOverlayPictures:
    lda.b #$80
    sta.w VMAIN
    ldx.w #ver($C800,$C732)
    stx.b field_scratch_pointer_2
    lda.b #$C0
    sta.b field_scratch_pointer_2+2
    ldy.b zero_word
.L1:
    phy
    lda.w map_overlay_pictures,y
    rep #$20
    asl a
    asl a
    asl a
    clc
    adc.w #$EEA0
    sta.b field_scratch_pointer
    tdc
    sep #$20
    lda.b #$C0
    sta.b field_scratch_pointer+2
    ldy.b zero_word
.L2:
    rep #$21
    lda.b [field_scratch_pointer_2]
    sta.w VMADDL
    lda.b [field_scratch_pointer],y
    tax
    tdc
    sep #$20
    lda.l overlay_tiles,x
    sta.w VMDATAL
    stz.w VMDATAH
    lda.l overlay_tiles+1,x
    sta.w VMDATAL
    stz.w VMDATAH
    lda.l overlay_tiles+2,x
    sta.w VMDATAL
    stz.w VMDATAH
    lda.l overlay_tiles+3,x
    sta.w VMDATAL
    stz.w VMDATAH
    lda.l overlay_tiles+4,x
    sta.w VMDATAL
    stz.w VMDATAH
    lda.l overlay_tiles+5,x
    sta.w VMDATAL
    stz.w VMDATAH
    lda.l overlay_tiles+6,x
    sta.w VMDATAL
    stz.w VMDATAH
    lda.l overlay_tiles+7,x
    sta.w VMDATAL
    stz.w VMDATAH
    stz.w VMDATAL
    stz.w VMDATAH
    stz.w VMDATAL
    stz.w VMDATAH
    stz.w VMDATAL
    stz.w VMDATAH
    stz.w VMDATAL
    stz.w VMDATAH
    stz.w VMDATAL
    stz.w VMDATAH
    stz.w VMDATAL
    stz.w VMDATAH
    stz.w VMDATAL
    stz.w VMDATAH
    stz.w VMDATAL
    stz.w VMDATAH
    rep #$21
    lda.b field_scratch_pointer_2
    adc.w #$0002
    sta.b field_scratch_pointer_2
    tdc
    sep #$20
    iny
    iny
    cpy.w #$0008
    beq .L3
    jmp.w .L2
.L3:
    ply
    iny
    cpy.w #$0010
    beq .L4
    jmp.w .L1
.L4:
    rts

; @routine C0:C880 MapUnpackOverlay
; WHAT IT DOES: Unpacks the map's overlay list to $0633: 16 picture numbers, then one byte for
; each of the 256 kinds of map tile.
; HOW: The number at $0531 chooses a word of the table at C0:F4A0, an offset from C0:F500. The
; unpacker is given its two 24-bit pointers at $F3 and $F6.
; WAITS: no.
; Entry: the accumulator, whose high byte (0 in the game) goes into the index. Exit: the
; accumulator from the unpacker.
    %at($C0C880, $C0C7B2)
MapUnpackOverlay:
    lda.w map_overlay_number
    asl a
    tax
    rep #$21
    lda.l overlay_list_offsets,x
    adc.w #$F500
    sta.b unpack_source
    tdc
    sep #$20
    lda.b #$C0
    sta.b unpack_source+2
    ldx.w #$0633
    stx.b unpack_target
    lda.b #$00
    sta.b unpack_target+2
    jsl FieldUnpack
    rts

; @routine C0:C8A5 MapPlaceOverlaySprites
; WHAT IT DOES: Chooses the overlay sprites for the tiles the leader touches and writes the
; four of them (across, down, picture, attributes) at $0763.
; HOW: Only while the leader is moved by the player. His place on the screen goes in $26 and
; $28. On stairs ($B8 bits 6 and 7) that have one level, standing still or moving in one of the
; diagonal ways, the three pieces come from the nine byte entries at C0:C9ED. Otherwise the
; four are: the tile he goes to, the one above it, and two more that depend on the way he moves
; ($087E), from the table at C0:CC7D; a list of tile numbers around him is at $A3.
; A tile with two levels (bit 2 of its properties) covers nobody on its upper level and
; lies behind somebody on its lower one; for the tiles above, the properties decide.
; An unused sprite has picture 0.
; WAITS: no.
; Entry: the accumulator (its high byte is handed back when there is nothing to do). Exit: the
; accumulator: the movement kind looked at, $EF from the stairs, or the last attributes.
    %at($C0C8A5, $C0C7D7)
MapPlaceOverlaySprites:
    ldy.w leader_object
    lda.w object_movement,y
    and.b #$0F
    cmp.b #$02
    beq .L1
    rts
.L1:
    rep #$20
    lda.w object_y,y
    clc
    sbc.b layer1_scroll_y
    sta.b field_scratch_8
    lda.w object_x,y
    sec
    sbc.b layer1_scroll_x
    clc
    adc.w #$0008
    sta.b field_scratch_7
    tdc
    sep #$20
    lda.b field_scratch_7+1
    lda.b field_scratch_8+1
    lda.b #$7E
    sta.w WMADDH
    ldx.w #$0763
    stx.w WMADDL
    lda.b leader_tile_floors
    and.b #$C0
    beq .L2
    lda.b leader_tile_floors
    and.b #$04
    beq .L3
    lda.b party_level
    cmp.b #$01
    beq .L2
.L2:
    jmp.w .L15
.L3:
    lda.w object_direction,y
    beq .L5
    cmp.b #$05
    bcs .L4
    jmp.w .L15
.L4:
    sec
    sbc.b #$04
.L5:
    sta.b field_scratch_1
    asl a
    asl a
    asl a
    clc
    adc.b field_scratch_1
    sta.b field_scratch_1
    tax
    lda.b field_scratch_7
    clc
    adc.l overlay_stair_pieces,x
    sta.w WMDATA
    lda.b field_scratch_8
    clc
    adc.l overlay_stair_pieces+1,x
    sta.w WMDATA
    lda.l overlay_stair_pieces+2,x
    tay
    phx
    lda.w tiles_round_leader,y
    tax
    tay
    lda.l tile_floors,x
    plx
    and.b #$04
    beq .L6
    lda.b party_level
    dec a
    beq .L7
.L6:
    lda.w map_overlay_tiles,y
    cmp.b #$FF
    beq .L7
    and.b #$3F
    clc
    adc.b #$C0
    bra .L8
.L7:
    tdc
.L8:
    sta.w WMDATA
    lda.w map_overlay_tiles,y
    and.b #$C0
    sta.w WMDATA
    lda.b field_scratch_7
    clc
    adc.l overlay_stair_pieces+3,x
    sta.w WMDATA
    lda.b field_scratch_8
    clc
    adc.l overlay_stair_pieces+4,x
    sta.w WMDATA
    lda.l overlay_stair_pieces+5,x
    tay
    phx
    lda.w tiles_round_leader,y
    tax
    tay
    lda.l tile_floors,x
    plx
    and.b #$04
    beq .L9
    lda.b party_level
    dec a
    beq .L10
.L9:
    lda.w map_overlay_tiles,y
    cmp.b #$FF
    beq .L10
    and.b #$3F
    clc
    adc.b #$C0
    bra .L11
.L10:
    tdc
.L11:
    sta.w WMDATA
    lda.w map_overlay_tiles,y
    and.b #$C0
    sta.w WMDATA
    lda.b field_scratch_7
    clc
    adc.l overlay_stair_pieces+6,x
    sta.w WMDATA
    lda.b field_scratch_8
    clc
    adc.l overlay_stair_pieces+7,x
    sta.w WMDATA
    lda.l overlay_stair_pieces+8,x
    tay
    phx
    lda.w tiles_round_leader,y
    tax
    tay
    lda.l tile_floors,x
    plx
    and.b #$04
    beq .L12
    lda.b party_level
    dec a
    beq .L13
.L12:
    lda.w map_overlay_tiles,y
    cmp.b #$FF
    beq .L13
    and.b #$3F
    clc
    adc.b #$C0
    bra .L14
.L13:
    tdc
.L14:
    sta.w WMDATA
    lda.w map_overlay_tiles,y
    and.b #$C0
    sta.w WMDATA
    lda.b #$EF
    sta.w WMDATA
    sta.w WMDATA
    sta.w WMDATA
    sta.w WMDATA
    rts
    %at($C0CA1A, $C0C94C)
.L15:
    lda.b leader_tile_floors
    and.b #$04
    beq .L16
    lda.b party_level
    dec a
    beq .L18
    bra .L17
.L16:
    lda.b tiles_round_leader+7
    tay
    lda.w map_overlay_tiles,y
    cmp.b #$FF
    beq .L18
    sta.b field_scratch_1
    and.b #$3F
    clc
    adc.b #$C0
    sta.b field_scratch_1+1
    lda.b field_scratch_1
    and.b #$C0
    sta.b field_scratch_1
    bra .L19
.L17:
    lda.b tiles_round_leader+7
    tay
    lda.w map_overlay_tiles,y
    cmp.b #$FF
    beq .L18
    sta.b field_scratch_1
    and.b #$3F
    clc
    adc.b #$C0
    sta.b field_scratch_1+1
    lda.b field_scratch_1
    and.b #$C0
    inc a
    sta.b field_scratch_1
    bra .L19
.L18:
    lda.b #$01
    sta.b field_scratch_1
    stz.b field_scratch_1+1
.L19:
    lda.w scroll_speed_1_x+1
    bpl .L20
    lda.b field_scratch_7
    clc
    adc.b #$10
    sta.b field_scratch_7
.L20:
    lda.b field_scratch_7
    sta.w WMDATA
    lda.w scroll_speed_1_y+1
    bpl .L21
    lda.b field_scratch_8
    clc
    adc.b #$10
    sta.b field_scratch_8
.L21:
    lda.b field_scratch_8
    sta.w WMDATA
    lda.b field_scratch_1+1
    sta.w WMDATA
    lda.b field_scratch_1
    sta.w WMDATA
    lda.b leader_tile_floors
    and.b #$04
    beq .L22
    lda.b party_level
    dec a
    beq .L27
    bra .L26
.L22:
    lda.b leader_tile_floors
    and.b #$03
    cmp.b #$02
    beq .L23
    cmp.b #$03
    beq .L24
    lda.b tile_above_leader_floors
    cmp.b #$F7
    beq .L25
    and.b #$07
    dec a
    beq .L25
    bra .L27
.L23:
    lda.b tile_above_leader_floors
    and.b #$07
    cmp.b #$01
    beq .L27
    bra .L25
.L24:
    lda.b tile_above_leader_floors
    cmp.b #$F7
    beq .L25
    and.b #$02
    bne .L25
    bra .L27
.L25:
    lda.b tiles_round_leader+4
    tay
    lda.w map_overlay_tiles,y
    cmp.b #$FF
    beq .L27
    sta.b field_scratch_1
    and.b #$3F
    clc
    adc.b #$C0
    sta.b field_scratch_1+1
    lda.b field_scratch_1
    and.b #$C0
    sta.b field_scratch_1
    bra .L28
.L26:
    lda.b tiles_round_leader+4
    tay
    lda.w map_overlay_tiles,y
    cmp.b #$FF
    beq .L27
    sta.b field_scratch_1
    and.b #$3F
    clc
    adc.b #$C0
    sta.b field_scratch_1+1
    lda.b field_scratch_1
    and.b #$C0
    inc a
    sta.b field_scratch_1
    bra .L28
.L27:
    lda.b #$01
    sta.b field_scratch_1
    stz.b field_scratch_1+1
.L28:
    lda.b field_scratch_7
    sta.w WMDATA
    lda.b field_scratch_8
    sec
    sbc.b #$10
    sta.w WMDATA
    lda.b field_scratch_1+1
    sta.w WMDATA
    lda.b field_scratch_1
    sta.w WMDATA
    ldy.w leader_object
    lda.w object_direction,y
    tax
    lda.l overlay_move_offsets,x
    tax
    stx.b field_scratch_pointer
    lda.w object_direction,y
    beq .L33
    lda.l overlay_move_pieces+2,x
    tax
    lda.b tiles_round_leader,x
    tax
    lda.l tile_floors,x
    sta.b field_scratch_3
    and.b #$04
    beq .L30
    lda.b leader_tile_floors
    and.b #$04
    beq .L29
    lda.b party_level
    dec a
    beq .L33
    bra .L32
.L29:
    lda.b leader_tile_floors
    and.b #$03
    dec a
    beq .L33
    bra .L32
.L30:
    lda.b leader_tile_floors
    and.b #$04
    bra .L31
    %at($C0CB63, $C0CA95)
.L31:
    lda.w map_overlay_tiles,x
    cmp.b #$FF
    beq .L33
    sta.b field_scratch_1
    and.b #$3F
    clc
    adc.b #$C0
    sta.b field_scratch_1+1
    lda.b field_scratch_1
    and.b #$C0
    sta.b field_scratch_1
    bra .L34
.L32:
    lda.w map_overlay_tiles,x
    cmp.b #$FF
    beq .L33
    sta.b field_scratch_1
    and.b #$3F
    clc
    adc.b #$C0
    sta.b field_scratch_1+1
    lda.b field_scratch_1
    and.b #$C0
    inc a
    sta.b field_scratch_1
    bra .L34
.L33:
    lda.b #$01
    sta.b field_scratch_1
    stz.b field_scratch_1+1
.L34:
    ldx.b field_scratch_pointer
    lda.b field_scratch_7
    clc
    adc.l overlay_move_pieces,x
    sta.w WMDATA
    lda.b field_scratch_8
    clc
    adc.l overlay_move_pieces+1,x
    sta.w WMDATA
    lda.b field_scratch_1+1
    sta.w WMDATA
    lda.b field_scratch_1
    sta.w WMDATA
    ldy.w leader_object
    lda.w object_direction,y
    bne .L35
    jmp.w .L41
.L35:
    lda.l overlay_move_pieces+5,x
    tax
    lda.b tiles_round_leader,x
    tax
    lda.b field_scratch_3
    and.b #$04
    beq .L36
    lda.b leader_tile_floors
    and.b #$07
    cmp.b #$01
    beq .L41
    cmp.b #$02
    beq .L40
    lda.b party_level
    dec a
    beq .L41
    bra .L40
.L36:
    lda.b field_scratch_3
    and.b #$03
    cmp.b #$02
    beq .L37
    cmp.b #$03
    beq .L38
    lda.l tile_floors,x
    cmp.b #$F7
    beq .L39
    and.b #$07
    dec a
    beq .L39
    bra .L41
.L37:
    lda.l tile_floors,x
    and.b #$07
    cmp.b #$01
    beq .L41
    bra .L39
.L38:
    lda.l tile_floors,x
    cmp.b #$F7
    beq .L39
    and.b #$02
    bne .L39
    bra .L41
.L39:
    lda.w map_overlay_tiles,x
    cmp.b #$FF
    beq .L41
    sta.b field_scratch_1
    and.b #$3F
    clc
    adc.b #$C0
    sta.b field_scratch_1+1
    lda.b field_scratch_1
    and.b #$C0
    sta.b field_scratch_1
    bra .L42
.L40:
    lda.w map_overlay_tiles,x
    cmp.b #$FF
    beq .L41
    sta.b field_scratch_1
    and.b #$3F
    clc
    adc.b #$C0
    sta.b field_scratch_1+1
    lda.b field_scratch_1
    and.b #$C0
    inc a
    sta.b field_scratch_1
    bra .L42
.L41:
    lda.b #$01
    sta.b field_scratch_1
    stz.b field_scratch_1+1
.L42:
    ldx.b field_scratch_pointer
    lda.b field_scratch_7
    clc
    adc.l overlay_move_pieces+3,x
    sta.w WMDATA
    lda.b field_scratch_8
    clc
    adc.l overlay_move_pieces+4,x
    sta.w WMDATA
    lda.b field_scratch_1+1
    sta.w WMDATA
    lda.b field_scratch_1
    sta.w WMDATA
    rts

; @routine C0:CC95 MapDrawOverlaySprites
; WHAT IT DOES: Puts the four overlay sprites in the sprite table, moved along with the scroll
; since they were chosen.
; HOW: Each has a slot in front of the characters ($03E0) and one behind ($04A0). Bit 0 of its
; attributes says which one is used; the other is moved off the screen. A sprite with picture 0
; is left out, and its two slots stay as they are.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C0CC95, $C0CBC7)
MapDrawOverlaySprites:
    ldx.b zero_word
    txy
.L1:
    lda.b scroll_speed_1_x+1
    beq .L2
    bmi .L2
    lda.b layer1_scroll_x
    dec a
    and.b #$0F
    inc a
    eor.b #$FF
    bra .L3
.L2:
    lda.b layer1_scroll_x
    and.b #$0F
    eor.b #$FF
.L3:
    sec
    adc.w overlay_sprites,x
    sta.b field_scratch_1
    lda.b scroll_speed_1_y+1
    beq .L4
    bmi .L4
    lda.b layer1_scroll_y
    dec a
    and.b #$0F
    inc a
    eor.b #$FF
    bra .L5
.L4:
    lda.b layer1_scroll_y
    and.b #$0F
    eor.b #$FF
.L5:
    sec
    adc.w overlay_sprites+1,x
    sec
    sbc.b shake_objects
    sta.b field_scratch_1+1
    lda.w overlay_sprites+2,x
    beq .L7
    lda.w overlay_sprites+3,x
    and.b #$01
    bne .L6
    lda.b field_scratch_1
    sta.w sprite_table+224,y
    lda.b field_scratch_1+1
    sta.w sprite_table+225,y
    lda.w overlay_sprites+2,x
    sta.w sprite_table+226,y
    lda.w overlay_sprites+3,x
    and.b #$CE
    sta.w sprite_table+227,y
    lda.b #$EF
    sta.w sprite_table+417,y
    bra .L7
.L6:
    lda.b field_scratch_1
    sta.w sprite_table+416,y
    lda.b field_scratch_1+1
    sta.w sprite_table+417,y
    lda.w overlay_sprites+2,x
    sta.w sprite_table+418,y
    lda.w overlay_sprites+3,x
    and.b #$CE
    sta.w sprite_table+419,y
    lda.b #$EF
    sta.w sprite_table+225,y
.L7:
    iny
    iny
    iny
    iny
    inx
    inx
    inx
    inx
    cpx.w #$0010
    beq .L8
    jmp.w .L1
.L8:
    rts

; @routine C0:CD2C MapHideOverlaySprites
; WHAT IT DOES: Switches the four overlay sprites off until they are next chosen.
; HOW: Sets each one's picture to 0.
; WAITS: no.
; Entry: nothing. Exit: 0.
    %at($C0CD2C, $C0CC5E)
MapHideOverlaySprites:
    tdc
    sta.w overlay_sprites+2
    sta.w overlay_sprites+6
    sta.w overlay_sprites+10
    sta.w overlay_sprites+14
    rts
