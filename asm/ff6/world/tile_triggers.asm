; What lies in wait on the world map's tiles: entrances to other maps, and events.

; @routine EE:20DF WorldFindEntrance
; WHAT IT DOES: Looks whether the party stands on an entrance, and if so makes the change to the
; map behind it ready.
; HOW: A table of 16-bit offsets, one a map, tells where the map's entrances begin and end. Each
; has six bytes: the tile across and down, the new map with flags, and the place on it. With flag
; $0200 the present map, place and facing are kept as the way back. The script pointer at $EA is
; set to CA:0000 and the leave counter at $19 goes up. The number of the map in $F4 is replaced
; by the new one.
; WAITS: no.
; Entry: map in $F4, the party's tile in $E0 and $E2. Exit: nothing.
    %at($EE20DF, $EE20D9)
WorldFindEntrance:
    php
    rep #$20
    lda.b world_map_number
    and.w #$00FF
    asl a
    tax
    lda.l tile_exits_offsets,x
    sta.b world_scratch_1
    lda.l tile_exits_offsets+2,x
    sta.b world_scratch_2
    sec
    sbc.b world_scratch_1
    beq .L4
    ldx.b world_scratch_1
    sep #$20
.L1:
    lda.l tile_exits_offsets,x
    cmp.b world_party_place_x+1
    bne .L3
    lda.l tile_exits_offsets+1,x
    cmp.b world_party_place_y+1
    bne .L3
    rep #$20
    lda.l tile_exits_offsets+2,x
    sta.b world_map_number
    bit.w #$0200
    beq .L2
    lda.l bank0(map_number_with_flags)
    and.w #$01FF
    sta.l bank0(parent_map)
    sep #$20
    lda.b world_party_place_x+1
    sta.l bank0(parent_map_place)
    lda.b world_party_place_y+1
    sta.l bank0(parent_map_place)+1
    lda.b world_party_facing
    sta.l bank0(parent_map_facing)
    rep #$20
.L2:
    lda.l tile_exits_offsets+4,x
    sta.b world_next_map_place
    lda.w #$0080
    sta.b world_next_map_flags
    stz.b world_script_pointer
    lda.w #$CA00
    sta.b world_script_pointer+1
    inc.b world_leave_asked
    lda.b world_scene_flags
    ora.w #$0010
    sta.b world_scene_flags
    lda.b world_request_flags
    ora.w #$0008
    sta.b world_request_flags
    bra .L4
.L3:
    inx
    inx
    inx
    inx
    inx
    inx
    cpx.b world_scratch_2
    bne .L1
.L4:
    plp
    rts

; @routine EE:216C WorldFindEvent
; WHAT IT DOES: Looks whether the party stands on a tile that starts an event, and if so starts
; its script.
; HOW: A table of 16-bit offsets, one a map, tells where the map's event tiles begin and end. Each
; has five bytes: the tile across and down, and the script's address counted from CA:0000.
; WAITS: no.
; Entry: map in $F4, the party's tile in $E0 and $E2. Exit: nothing.
    %at($EE216C, $EE2166)
WorldFindEvent:
    php
    rep #$20
    lda.b world_map_number
    and.w #$00FF
    asl a
    tax
    lda.l map_trigger_lists,x
    sta.b world_scratch_1
    lda.l map_trigger_lists+2,x
    sta.b world_scratch_2
    sec
    sbc.b world_scratch_1
    beq .L3
    ldx.b world_scratch_1
    sep #$20
.L1:
    lda.l map_trigger_lists,x
    cmp.b world_party_place_x+1
    bne .L2
    lda.l map_trigger_lists+1,x
    cmp.b world_party_place_y+1
    bne .L2
    lda.l map_trigger_lists+2,x
    clc
    adc.b #$00
    sta.b world_script_pointer
    lda.l map_trigger_lists+3,x
    adc.b #$00
    sta.b world_script_pointer+1
    lda.l map_trigger_lists+4,x
    adc.b #$CA
    sta.b world_script_pointer+2
    lda.b world_party_state
    ora.b #$41
    sta.b world_party_state
    stz.b world_script_place
    stz.b world_script_place+1
    lda.b world_scene_flags
    ora.b #$10
    sta.b world_scene_flags
    lda.b world_request_flags
    ora.b #$08
    sta.b world_request_flags
    bra .L3
.L2:
    inx
    inx
    inx
    inx
    inx
    cpx.b world_scratch_2
    bne .L1
.L3:
    plp
    rts
