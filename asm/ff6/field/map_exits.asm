; Leaving a map by walking on an exit, single tiles and long strips.

; @routine C0:18A3 MapCheckExits
; WHAT IT DOES: Looks whether the party has just come to stand on an exit and
; leaves the map if so.
; HOW: Nothing is done while a map change is already asked for, a menu, a battle
; or a fresh arrival is pending, the party is between two tiles, an event is
; running (its pointer is not CA:0000), or the party is on a bridge tile on
; any level but the upper. Then the long exits are tried and after them the
; single tiles, even if a long one was taken.
; WAITS: no.
; Entry: the high half of a is kept. Exit: the value that stopped the check, or
; what the single tile check hands back.
    %at($C018A3, $C018A3)
MapCheckExits:
    lda.b map_wanted
    bne .L2
    lda.b field_menu_wanted
    bne .L2
    lda.b arrival_step_pending
    bne .L2
    lda.b battle_wanted
    bne .L2
    ldy.w leader_object
    lda.w object_x,y
    and.b #$0F
    bne .L2
    lda.w object_y,y
    and.b #$0F
    bne .L2
    ldx.b event_pointer
    cpx.w #$0000
    bne .L2
    lda.b event_pointer+2
    cmp.b #$CA
    bne .L2
    lda.b leader_tile_floors
    and.b #$04
    beq .L1
    lda.b party_level
    cmp.b #$01
    bne .L2
.L1:
    jsr.w MapCheckLongExits
    jsr.w MapCheckTileExits
.L2:
    rts

; @routine C0:18E4 MapCheckLongExits
; WHAT IT DOES: Takes the party off the map if it stands on one of the long exits.
; HOW: The map's long exits are a run of seven-byte entries: x, y, length (top
; bit: downwards), the destination word and the place to arrive at. The first
; one the party is on is taken. A world map gets the place at $1F60, a field map
; at $1FC0 with the facing, name and level; both ask for the change at $84, save
; the objects' places and fade out. Map $1FF goes back to the parent map, one
; tile from where it was left.
; Original bugs: going back to a parent that is a field map, the name flag is read
; from the exit table at the parent's number instead of at the exit, no change is
; asked for at $84, and the place is not passed on. An exit that notes the way
; back leaves the processor in 8-bit mode, and the instructions after it are
; misread (see store_destination). No long exit in the game's data has that flag.
; WAITS: no.
; Entry: the map at $82, the party's tile at $AF and $B0. Exit: nothing.
    %at($C018E4, $C018E4)
MapCheckLongExits:
    rep #$20
    lda.b map_number
    asl a
    tax
    lda.l long_exits_offsets+2,x
    sta.b field_scratch_3
    lda.l long_exits_offsets,x
    tax
    cmp.b field_scratch_3
    bne .L1
    jmp.w .L10
.L1:
    tdc
    sep #$20
.L2:
    stz.b field_scratch_7
    stz.b field_scratch_8
    lda.l long_exits_offsets+2,x
    bmi .L3
    sta.b field_scratch_1
    lda.l long_exits_offsets+1,x
    cmp.b leader_tile_y
    bne .L4
    lda.b leader_tile_x
    sec
    sbc.l long_exits_offsets,x
    bcc .L4
    sta.b field_scratch_7
    lda.l long_exits_offsets,x
    clc
    adc.b field_scratch_1
    cmp.b leader_tile_x
    bcs .L5
    bra .L4
.L3:
    and.b #$7F
    sta.b field_scratch_1
    lda.l long_exits_offsets,x
    cmp.b leader_tile_x
    bne .L4
    lda.b leader_tile_y
    sec
    sbc.l long_exits_offsets+1,x
    bcc .L4
    sta.b field_scratch_8
    lda.l long_exits_offsets+1,x
    clc
    adc.b field_scratch_1
    cmp.b leader_tile_y
    bcs .L5
.L4:
    rep #$21
    txa
    adc.w #$0007
    tax
    tdc
    sep #$20
    cpx.b field_scratch_3
    bne .L2
    rts
.L5:
    lda.b #$01
    sta.w tile_event_started
    rep #$20
    lda.l long_exits_offsets+3,x
    and.w #$0200
    beq .L6
    jsr.w MapNoteParent
.L6:
    lda.l long_exits_offsets+3,x
    and.b #$FF
    ora.b (dialog_script,x)
    sbc.l misread_exit_byte,x
    lda.l long_exits_offsets+3,x
    sta.w map_next
    and.b #$FF
    ora.b (dialog_script,x)
    ora.b 0,s
    bcs .L7
    lda.l long_exits_offsets+5,x
    sta.w world_party_place
    tdc
    sep #$20
    lda.b #$01
    sta.b map_wanted
    jsr.w ObjectSavePlaces
    jsr.w FieldFadeOut
    rts
.L7:
    lda.l long_exits_offsets+5,x
    sta.w arrival_tile_x
    tdc
    sep #$20
    lda.l long_exits_offsets+4,x
    and.b #$30
    lsr a
    lsr a
    lsr a
    lsr a
    sta.w arrival_facing
    lda.l long_exits_offsets+4,x
    and.b #$08
    sta.w map_name_wanted
    lda.b #$01
    sta.w arrival_level
    lda.l long_exits_offsets+4,x
    and.b #$04
    beq .L8
    lsr a
    sta.w arrival_level
.L8:
    lda.b #$01
    sta.b map_wanted
    jsr.w ObjectSavePlaces
    jsr.w FieldFadeOut
    lda.b #$80
    sta.w map_open_flags
    rts
    jsr.w MapStepFromParentPlace
    rep #$20
    lda.l long_exits_offsets+3,x
    and.w #$FE00
    ora.w parent_map
    sta.w map_next
    tdc
    sep #$20
    ldx.w parent_map
    cpx.w #$0003
    bcs .L9
    ldy.w parent_map_place
    sty.w world_party_place
    lda.b #$01
    sta.b map_wanted
    jsr.w ObjectSavePlaces
    jsr.w FieldFadeOut
    rts
.L9:
    lda.w return_facing
    sta.w arrival_facing
    lda.l long_exits_offsets+4,x
    and.b #$08
    sta.w map_name_wanted
    jsr.w FieldFadeOut
    lda.b #$80
    sta.w map_open_flags
    rts
.L10:
    tdc
    sep #$20
    rts

; @routine C0:1A2A MapNoteParent
; WHAT IT DOES: Remembers this map and place as the way back out of the next ones.
; HOW: Keeps the map's number at $1F69, the party's tile at $1F6B and the
; direction byte of the party's object at $1FD2.
; WAITS: no.
; Entry: nothing. Exit: nothing; the processor is left with 8-bit A, which its
; callers do not expect.
    %at($C01A2A, $C01A2A)
MapNoteParent:
    rep #$20
    lda.b map_number
    and.w #$01FF
    sta.w parent_map
    lda.b leader_tile_x
    sta.w parent_map_place
    tdc
    sep #$20
    ldy.w leader_object
    lda.w object_direction,y
    sta.w parent_map_facing
    rts

; @routine C0:1A46 MapStepFromParentPlace
; WHAT IT DOES: Works out which way the party faces when it comes back to the
; parent map, and moves the place one tile that way.
; HOW: The direction kept at $1FD2 is turned round by half a turn (0 up, 1 right,
; 2 down, 3 left), kept at $1F68 with the top bit set, and used to pick
; a step for x and y from two small tables.
; WAITS: no.
; Entry: nothing. Exit: nothing; the place at $1F6B is changed for good.
    %at($C01A46, $C01A46)
MapStepFromParentPlace:
    phx
    tdc
    sep #$20
    lda.w parent_map_facing
    and.b #$03
    eor.b #$02
    tax
    eor.b #$80
    sta.w return_facing
    lda.w parent_map_place
    clc
    adc.l facing_step_x,x
    sta.w parent_map_place
    lda.w parent_map_place+1
    clc
    adc.l facing_step_y,x
    sta.w parent_map_place+1
    plx
    rts

; @routine C0:1A77 MapCheckTileExits
; WHAT IT DOES: Takes the party off the map if it stands on one of the single
; tile exits.
; HOW: The map's exits are a run of six-byte entries: x, y, the destination word
; and the place to arrive at. The first one on the party's tile is taken, as in
; MapCheckLongExits.
; Original bugs: as there. Going back to a world map the objects' places are not
; saved. Going back to a field map the name flag is read from the exit table at
; the parent's number instead of at the exit, and the place goes to the
; camera's $1F66 and not to $1FC0. The only exits that note the way back are on
; the two world maps, which do not come through here.
; WAITS: no.
; Entry: the map at $82, the party's tile at $AF and $B0. Exit: zero, or $F0 when
; the fade out was the last thing done.
    %at($C01A77, $C01A77)
MapCheckTileExits:
    rep #$20
    lda.b map_number
    asl a
    tax
    lda.l tile_exits_offsets+2,x
    sta.b field_scratch_3
    lda.l tile_exits_offsets,x
    tax
    cmp.b field_scratch_3
    bne .L1
    jmp.w .L7
.L1:
    lda.l tile_exits_offsets,x
    cmp.b leader_tile_x
    beq .L2
    txa
    clc
    adc.w #$0006
    tax
    cpx.b field_scratch_3
    bne .L1
    jmp.w .L7
.L2:
    lda.w #$0001
    sta.w tile_event_started
    lda.l tile_exits_offsets+2,x
    and.w #$0200
    beq .L3
    jsr.w MapNoteParent
.L3:
    lda.l tile_exits_offsets+2,x
    and.b #$FF
    ora.b (dialog_script,x)
    sbc.l misread_exit_byte,x
    lda.l tile_exits_offsets+2,x
    sta.w map_next
    and.b #$FF
    ora.b (dialog_script,x)
    ora.b 0,s
    bcs .L4
    lda.l tile_exits_offsets+4,x
    sta.w world_party_place
    tdc
    sep #$20
    lda.b #$01
    sta.b map_wanted
    jsr.w ObjectSavePlaces
    jsr.w FieldFadeOut
    rts
.L4:
    lda.l tile_exits_offsets+4,x
    sta.w arrival_tile_x
    tdc
    sep #$20
    lda.l tile_exits_offsets+3,x
    lsr a
    lsr a
    lsr a
    lsr a
    and.b #$03
    sta.w arrival_facing
    lda.l tile_exits_offsets+3,x
    and.b #$08
    sta.w map_name_wanted
    lda.b #$01
    sta.w arrival_level
    lda.l tile_exits_offsets+3,x
    and.b #$04
    beq .L5
    lsr a
    sta.w arrival_level
.L5:
    jsr.w FieldFadeOut
    lda.b #$80
    sta.w map_open_flags
    lda.b #$01
    sta.b map_wanted
    jsr.w ObjectSavePlaces
    rts
    jsr.w MapStepFromParentPlace
    rep #$20
    lda.l tile_exits_offsets+2,x
    and.w #$FE00
    ora.w parent_map
    sta.w map_next
    tdc
    sep #$20
    ldx.w parent_map
    cpx.w #$0003
    bcs .L6
    ldy.w parent_map_place
    sty.w world_party_place
    lda.b #$01
    sta.b map_wanted
    jsr.w FieldFadeOut
    rts
.L6:
    lda.w return_facing
    sta.w arrival_facing
    ldy.w parent_map_place
    sty.w camera_start_x
    lda.l tile_exits_offsets+3,x
    and.b #$08
    sta.w map_name_wanted
    lda.b #$80
    sta.w map_open_flags
    lda.b #$01
    sta.b map_wanted
    jsr.w FieldFadeOut
    jsr.w ObjectSavePlaces
    rts
.L7:
    tdc
    sep #$20
    rts
