; The two main loops of the world map: in the air or on a mount, and on foot.

; @routine EE:0018 WorldRideLoop
; WHAT IT DOES: The world map while the party flies, rides, or drifts along the sea floor: sets
; the view up and runs it frame by frame, until a battle, a landing or an event ends it.
; HOW: Builds the table channels, the slope table, the sprites and the empty layers. Unless the
; party comes straight back from a battle, sets heading, height, view and brightness, and takes
; over a script an event has left. Then switches the interrupts on and, if $11F6 asks, plays the
; change from one way of travelling to the other. Each frame: buttons, sky, horizon, movement,
; the ground's tables, sprites, small map, the next strip of map. Bit 1 of $11F6 means a battle:
; direct page aside, battle, then either the way out for bit 0 of $1DD1 or the world map set up
; again, with the event at EE:B27B if one is due. Bits in $19 end the ride: $FF for an event,
; bit 0 while the airship sinks, bit 2 when it is down. View number 4 at $20 is the sea floor,
; whose map is smaller and has its own strip routine.
; WAITS: for the vertical blank before the picture is switched on, and once a frame for $24.
; Entry: the world's map and pictures loaded, $20 the kind of view. Exit: nothing.
    %at($EE0018, $EE0018)
WorldRideLoop:
    jsr.w WorldSetUpChannelsRide
    jsr.w WorldBuildSlopeTable
    jsr.w WorldClearColumnShifts
    jsr.w WorldSpritesInit
    jsr.w WorldSpriteSizesMapBoot
    jsr.w WorldClearSkyLayer
    jsr.w WorldSpritePicturesLoad
    jsr.w WorldPicturesClear
    rep #$20
    lda.w #$8000
    sta.b world_row_to_send
    sta.b world_column_to_send
    lda.w world_flags
    bit.w #$0040
    bne .L1
    bit.w #$0002
    beq .L2
    jmp.w .L11
.L1:
    and.w #$FFBF
    sta.w world_flags
.L2:
    lda.w #$0020
    sta.b world_unread_setting
    lda.w world_start_heading
    bpl .L3
    and.w #$7FFF
    sta.b world_heading
    stz.w world_start_heading
    lda.w world_start_height
    sta.b world_height
    bra .L4
.L3:
    lda.w #$0000
    sta.b world_heading
.L4:
    lda.w #$A000
    sta.b world_scale
    sta.b world_scale_copy
    stz.b world_distance_first
    lda.w #$FF00
    sta.b world_distance_last
    lda.w #$000F
    sta.b world_brightness_wanted
    stz.b world_brightness
    lda.b world_lean
    bpl .L5
    eor.w #$FFFF
.L5:
    lsr a
    clc
    adc.b world_ground_lines_level
    sta.b world_ground_lines
    sep #$20
    ldy.w #$0000
    lda.l bank0(map_change_event)
    beq .L6
    iny
.L6:
    sta.b world_script_pointer
    lda.l bank0(map_change_event)+1
    beq .L7
    iny
.L7:
    sta.b world_script_pointer+1
    lda.l bank0(map_change_event)+2
    beq .L8
    iny
.L8:
    sta.b world_script_pointer+2
    cpy.w #$0000
    beq .L11
    stz.b world_script_place
    stz.b world_script_place+1
    bit.b #$80
    bne .L9
    ora.b #$80
    sta.b world_script_pointer+2
    lda.b world_party_state
    ora.b #$41
    bra .L10
.L9:
    lda.b world_party_state
    ora.b #$01
    and.b #$BF
.L10:
    sta.b world_party_state
.L11:
    sep #$20
    lda.b #$C8
    sta.w HTIMEL
    sep #$20
    cli
    lda.b #$80
    sta.w INIDISP
.L12:
    cmp.w RDNMI
    lda.w HVBJOY
    bit.b #$80
    beq .L12
    lda.b #$B1
    sta.w NMITIMEN
.L13:
    lda.b world_frames_passed
    beq .L13
    stz.b world_frames_passed
    lda.w world_flags
    bit.b #$10
    beq .L14
    jsr.w WorldAirshipClimb
.L14:
    sep #$20
    lda.w world_flags
    and.b #$FD
    sta.w world_flags
    bit.b #$01
    bne .L15
    jsr.w WorldSmallMapShow
.L15:
    cmp.w RDNMI
    lda.w HVBJOY
    bit.b #$80
    beq .L15
    lda.b #$02
    sta.w BGMODE
.L16:
    lda.b world_frames_passed
    beq .L16
    stz.b world_frames_passed
.L17:
    sep #$20
    lda.b #$02
    sta.w BGMODE
    lda.w map_number_with_flags
    cmp.b #$02
    beq .L18
    lda.b #$03
    bra .L19
.L18:
    lda.b #$83
.L19:
    sta.w CGADSUB
    jsl MenuDoorButtonsRead
    lda.b world_backdrop_x
    sta.w BG2HOFS
    lda.b world_backdrop_x+1
    sta.w BG2HOFS
    jsr.w WorldSkyLeanColumns
    jsr.w WorldSkyLeanLines
    rep #$20
    lda.w #$00E0
    sec
    sbc.b world_ground_lines
    sta.w VTIMEL
    jsr.w WorldFlightStep
    lda.w world_flags
    bit.w #$0002
    beq .L23
    jsr.w WorldFlightBattleFade
    sep #$20
    jsr.w WorldKeepDirectPage
    lda.b #$80
    sta.w INIDISP
    stz.w NMITIMEN
    stz.w HDMAEN
    sei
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
    lda.w battle_flags+8
    bit.b #$01
    beq .L20
    jmp.w WorldLeaveAfterDefeat
.L20:
    lda.w world_flags
    bit.b #$20
    beq .L22
    lda.w battle_flags+9
    bit.b #$01
    beq .L21
    lda.l world_script_flight_battle
    sta.l bank0(map_change_event)
    lda.l world_script_flight_battle+1
    sta.l bank0(map_change_event)+1
    lda.l world_script_flight_battle+2
    clc
    adc.b #$4A
    sta.l bank0(map_change_event)+2
.L21:
    lda.w world_flags
    and.b #$DF
    ora.b #$40
    sta.w world_flags
.L22:
    jmp.w WorldEnterAgain
.L23:
    rep #$20
    lda.b world_lean
    bpl .L24
    eor.w #$FFFF
.L24:
    lsr a
    clc
    adc.b world_ground_lines_level
    sta.b world_ground_lines
    jsr.w WorldHorizonLeanSprites
    jsr.w WorldGroundPerspective
    jsr.w WorldPictureRoutinesRun
    jsr.w WorldPicturesDrawMap
    lda.w world_flags
    bit.w #$0001
    bne .L25
    jsr.w WorldSmallMapMarks
.L25:
    lda.b world_view_mode
    cmp.w #$0004
    beq .L26
    jsr.w WorldGroundScrollLarge
    jsr.w WorldMoveSea
    bra .L27
.L26:
    jsr.w WorldGroundScrollSmall
.L27:
    sep #$20
    lda.b world_leave_asked
    cmp.b #$FF
    bne .L28
    jsr.w WorldFlightFadeOut
    jmp.w WorldRideLeave
.L28:
    lda.b world_leave_asked
    beq .L31
    bit.b #$01
    beq .L29
    jsr.w WorldAirshipSink
.L29:
    lda.b world_leave_asked
    and.b #$04
    cmp.b #$04
    bne .L31
    lda.w world_flags
    ora.b #$1C
    sta.w world_flags
    lda.b world_view_mode
    cmp.b #$02
    beq .L30
    jsr.w WorldAirshipDescend
.L30:
    jmp.w WorldRideLeave
.L31:
    lda.w world_frames_passed
    beq .L31
    stz.w world_frames_passed
    lda.b world_brightness
    cmp.b world_brightness_wanted
    beq .L33
    bcs .L32
    inc a
    bra .L33
.L32:
    dec a
.L33:
    sta.b world_brightness
    jmp.w .L17

; @routine EE:0251 WorldWalkLoop
; WHAT IT DOES: The world map while the party is on foot: sets the view up and runs it frame by
; frame, until the menu, a battle, the airship, a way in or an event ends it.
; HOW: Builds the table channels, clears sprites and layers, sets a view that does not turn and
; takes over a script an event has left; the menu may have answered 2, which starts the script
; at EE:B26C instead. The leader is the character of the party in play with the lowest place;
; his picture and palette go to $11FB and $11FC. If nobody is found $5A keeps what it had. Then
; the interrupts go on and each frame reads the buttons, moves the party, and looks at $E8:
; bit 0 opens the menu unless bit 4 of $E9 forbids it, bit 6 goes on board the airship, bit 4
; comes after a battle, with its two ways out in $1DD1 bits 0 and 7. Otherwise the ground,
; sprites, small map and the next strip of map are done; $19 not 0 is the way out, by way of the
; faster or the slower fade.
; WAITS: for the vertical blank before the picture is switched on, and once a frame for $24.
; Entry: the world's map and pictures loaded, $20 the kind of view. Exit: nothing.
    %at($EE0251, $EE0251)
WorldWalkLoop:
    jsr.w WorldSetUpChannelsWalk
    jsr.w WorldSpritesHide
    jsr.w WorldSpriteSizesFlight
    jsr.w WorldClearSkyLayer
    jsr.w WorldSpritePicturesLoad
    jsr.w WorldPicturesClear
    rep #$20
    lda.w #$8000
    sta.b world_row_to_send
    sta.b world_column_to_send
    lda.w #$0020
    sta.b world_unread_setting
    lda.w #$0000
    sta.b world_heading
    lda.w #$9000
    sta.b world_scale
    sta.b world_scale_copy
    lda.w #$8FFF
    sta.b world_distance_first
    lda.w #$FFFF
    sta.b world_distance_last
    lda.w #$000F
    sta.b world_brightness_wanted
    stz.b world_brightness
    lda.b world_lean
    bpl .L1
    eor.w #$FFFF
    inc a
.L1:
    lsr a
    clc
    adc.b world_ground_lines_level
    sta.b world_ground_lines
    sep #$20
    ldy.w #$0000
    lda.l bank0(map_change_event)
    beq .L2
    iny
.L2:
    sta.b world_script_pointer
    lda.l bank0(map_change_event)+1
    beq .L3
    iny
.L3:
    sta.b world_script_pointer+1
    lda.l bank0(map_change_event)+2
    beq .L4
    iny
.L4:
    sta.b world_script_pointer+2
    cpy.w #$0000
    beq .L7
    stz.b world_script_place
    stz.b world_script_place+1
    bit.b #$80
    bne .L5
    ora.b #$80
    sta.b world_script_pointer+2
    lda.b world_party_state
    ora.b #$41
    bra .L6
.L5:
    lda.b world_party_state
    ora.b #$01
    and.b #$BF
.L6:
    sta.b world_party_state
.L7:
    lda.w menu_answer
    cmp.b #$02
    bne .L8
    lda.l world_script_after_menu
    sta.b world_script_pointer
    lda.l world_script_after_menu+1
    sta.b world_script_pointer+1
    lda.l world_script_after_menu+2
    clc
    adc.b #$CA
    sta.b world_script_pointer+2
    stz.b world_script_place
    stz.b world_script_place+1
    lda.b world_party_state
    ora.b #$41
    sta.b world_party_state
    stz.w menu_answer
.L8:
    lda.b #$04
    sta.b world_scratch_1
    ldy.w #$0000
.L9:
    lda.w character_flags,y
    bit.b #$40
    beq .L10
    and.b #$07
    cmp.w party_number
    bne .L10
    lda.w character_flags,y
    lsr a
    lsr a
    lsr a
    and.b #$03
    cmp.b world_scratch_1
    bcs .L10
    sta.b world_scratch_1
    sty.b world_scratch_2
.L10:
    iny
    cpy.w #$0010
    bne .L9
    lda.b world_scratch_2
    sta.w WRMPYA
    lda.b #$25
    sta.w WRMPYB
    nop
    nop
    nop
    ldx.w RDMPYL
    lda.w character_sprite,x
    sta.w world_leader_pictures
    ldx.b world_scratch_2
    lda.w saved_palettes,x
    lsr a
    sta.w world_leader_colors
    sep #$20
    lda.b #$C8
    sta.w HTIMEL
    stz.w HTIMEH
    lda.b #$90
    sta.w VTIMEL
    stz.w VTIMEH
    sep #$20
.L11:
    cmp.w RDNMI
    lda.w HVBJOY
    bit.b #$80
    beq .L11
    cli
    lda.b #$80
    sta.w INIDISP
    lda.b #$B1
    sta.w NMITIMEN
.L12:
    lda.w world_frames_passed
    beq .L12
    stz.w world_frames_passed
    lda.w world_flags
    bit.b #$10
    beq .L13
    jsr.w WorldAirshipTouchDown
.L13:
    lda.w world_flags
    bit.b #$01
    bne .L14
    jsr.w WorldSmallMapShow
.L14:
    rep #$20
.L15:
    sep #$20
    lda.b world_view_mode
    cmp.b #$04
    bne .L16
    lda.b #$A3
    bra .L17
.L16:
    lda.b #$63
.L17:
    sta.w CGADSUB
    jsl MenuDoorButtonsRead
    jsr.w WorldWalkFrame
    lda.b world_scene_flags
    bit.b #$10
    bne .L18
    lda.b world_request_flags
    bit.b #$01
    beq .L18
    jsr.w WorldWalkFadeOut
    lda.b #$8F
    sta.w INIDISP
    sei
    stz.w HDMAEN
    stz.w menu_request
    lda.b #$80
    sta.w menu_operand
    stz.w NMITIMEN
    stz.w map_change_event
    stz.w map_change_event+1
    stz.w map_change_event+2
    lda.b world_party_place_x+1
    sta.w world_party_place
    lda.b world_party_place_y+1
    sta.w world_party_place+1
    lda.b world_party_facing
    sta.w return_facing
    jsr.w WorldFieldStateBack
    jsl MenuDoorOpen
    jmp.w WorldEnterAgain
.L18:
    lda.b world_scene_flags
    and.b #$EF
    sta.b world_scene_flags
    lda.b world_request_flags
    bit.b #$40
    beq .L19
    lda.w world_flags
    ora.b #$10
    sta.w world_flags
    jsr.w WorldAirshipLiftOff
    lda.b #$8F
    sta.w INIDISP
    sei
    stz.w HDMAEN
    stz.w map_change_event
    stz.w map_change_event+1
    stz.w map_change_event+2
    lda.b world_party_place_x+1
    sta.w world_party_place
    lda.b world_party_place_y+1
    sta.w world_party_place+1
    jsr.w WorldFieldStateBack
    jmp.w WorldLoadAirship
.L19:
    sep #$20
    lda.b world_request_flags
    bit.b #$10
    beq .L22
    lda.w battle_flags+8
    bit.b #$01
    beq .L20
    jmp.w WorldLeaveAfterDefeat
.L20:
    bit.b #$80
    beq .L21
    lda.l world_script_walk_battle
    sta.l bank0(map_change_event)
    lda.l world_script_walk_battle+1
    sta.l bank0(map_change_event)+1
    lda.l world_script_walk_battle+2
    clc
    adc.b #$4A
    sta.l bank0(map_change_event)+2
.L21:
    jmp.w WorldEnterAgain
.L22:
    rep #$30
    lda.w #$00E0
    sta.b world_ground_lines
    jsr.w WorldGroundMatrixLevel
    lda.b world_scene_flags
    ora.w #$0004
    sta.b world_scene_flags
    jsr.w WorldPictureRoutinesRun
    jsr.w WorldPicturesDrawCut
    lda.w world_flags
    bit.w #$0001
    bne .L23
    jsr.w WorldSmallMapMarks
.L23:
    jsr.w WorldGroundScrollLarge
    jsr.w WorldMoveSea
    sep #$20
    lda.b world_leave_asked
    beq .L26
    bmi .L24
    jsr.w WorldWalkFadeOut
    bra .L25
.L24:
    jsr.w WorldWalkFadeOutSlow
.L25:
    jmp.w WorldWalkLeave
.L26:
    lda.b world_frames_passed
    beq .L26
    stz.b world_frames_passed
    lda.b world_brightness
    cmp.b world_brightness_wanted
    beq .L28
    bcs .L27
    inc a
    bra .L28
.L27:
    dec a
.L28:
    sta.b world_brightness
    jmp.w .L15
