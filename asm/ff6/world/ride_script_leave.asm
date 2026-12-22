; The world map's script for a vehicle: leaving the world map for a battle or another map.

; @routine EE:72EA WorldRideScriptBattle
; WHAT IT DOES: Commands CA to CF: asks for a battle.
; HOW: The first byte after the command is an entry of the table at CF:5000, four bytes with two
; formations; the second one is taken when the play time's frame count is 45 or more, one time in
; four. The byte after it is the background. Bit 1 of $11F6 is the request.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($EE72EA, $EE72E4)
WorldRideScriptBattle:
    sep #$20
    tdc
    ldy.b world_script_place
    lda.b [world_script_pointer],y
    rep #$20
    asl a
    asl a
    tax
    sep #$20
    lda.w play_time_frames
    cmp.b #$2D
    bcc .L1
    inx
    inx
.L1:
    lda.l event_battle_groups,x
    sta.l bank0(battle_formation)
    lda.l event_battle_groups+1,x
    sta.l bank0(battle_formation)+1
    iny
    lda.b [world_script_pointer],y
    sta.l bank0(battle_background)
    iny
    sty.b world_script_place
    tdc
    sta.l bank0(battle_background)+1
    sta.l bank0(battle_request_flags)
    lda.w world_flags
    ora.b #$02
    sta.w world_flags
    jmp.w WorldRideScriptRest

; @routine EE:7345 WorldRideScriptLoadMap
; WHAT IT DOES: Command D2: leaves the world map for another map.
; HOW: Five bytes: the map with its flags to $F4, the place on it to $1C, the way of opening it to
; $F1 (a word is read, the last byte belongs to the next command). With bit 9 of the map's word the
; present map and tile are kept at $1F69 and $1F6B as the place to come back to. $19 is counted down,
; which tells the main loop to leave. The script's pointer goes on behind the command, so that the
; script can be taken up again; the offset at $ED is left as it is.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($EE7345, $EE733F)
WorldRideScriptLoadMap:
    rep #$20
    ldy.b world_script_place
    lda.b [world_script_pointer],y
    sta.b world_map_number
    bit.w #$0200
    beq .L1
    lda.l bank0(map_number_with_flags)
    and.w #$01FF
    sta.l bank0(parent_map)
    lda.b world_place_x
    lsr a
    lsr a
    lsr a
    lsr a
    and.w #$00FF
    sta.b world_scratch_1
    lda.b world_place_y
    asl a
    asl a
    asl a
    asl a
    and.w #$FF00
    clc
    adc.b world_scratch_1
    sta.l bank0(parent_map_place)
.L1:
    iny
    iny
    lda.b [world_script_pointer],y
    sta.b world_next_map_place
    iny
    iny
    lda.b [world_script_pointer],y
    sta.b world_next_map_flags
    iny
    sty.b world_script_place
    dec.w world_leave_asked
    sep #$20
    lda.b world_script_pointer
    clc
    adc.b world_script_place
    sta.b world_script_pointer
    lda.b world_script_pointer+1
    adc.b world_script_place+1
    sta.b world_script_pointer+1
    lda.b world_script_pointer+2
    adc.b #$00
    sta.b world_script_pointer+2
    jmp.w WorldRideScriptRest

; @routine EE:73A2 WorldRideScriptLoadMapDark
; WHAT IT DOES: Command D3: leaves the world map for another map, which opens in the dark.
; HOW: As the command before it, with bit 6 set in the way of opening the map: no fade in.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($EE73A2, $EE739C)
WorldRideScriptLoadMapDark:
    rep #$20
    ldy.b world_script_place
    lda.b [world_script_pointer],y
    sta.b world_map_number
    bit.w #$0200
    beq .L1
    lda.l bank0(map_number_with_flags)
    and.w #$01FF
    sta.l bank0(parent_map)
    lda.b world_place_x
    lsr a
    lsr a
    lsr a
    lsr a
    and.w #$00FF
    sta.b world_scratch_1
    lda.b world_place_y
    asl a
    asl a
    asl a
    asl a
    and.w #$FF00
    clc
    adc.b world_scratch_1
    sta.l bank0(parent_map_place)
.L1:
    iny
    iny
    lda.b [world_script_pointer],y
    sta.b world_next_map_place
    iny
    iny
    lda.b [world_script_pointer],y
    ora.w #$0040
    sta.b world_next_map_flags
    iny
    sty.b world_script_place
    dec.w world_leave_asked
    sep #$20
    lda.b world_script_pointer
    clc
    adc.b world_script_place
    sta.b world_script_pointer
    lda.b world_script_pointer+1
    adc.b world_script_place+1
    sta.b world_script_pointer+1
    lda.b world_script_pointer+2
    adc.b #$00
    sta.b world_script_pointer+2
    jmp.w WorldRideScriptRest
