; Three scenes of the world map's scripts in which something flies over the tilted ground.

; @routine EE:0B30 WorldSceneShakenFlight
; WHAT IT DOES: A scene of the world map's scripts: the airship is shaken about while the ground
; comes nearer and nearer, until the picture goes dark.
; HOW: The ground's scale at the top of the picture starts at $8000 and shrinks by $42 a frame.
; On even frames the heading goes a degree either way or stays, picked by the ROM's own bytes
; from E0:0000 on; on odd ones it is shown a degree further on. The brightness is kept in
; 1/256 steps at $B66A and moves by $40 a frame; when the scale would fall below $0300 its goal
; becomes 0, and the scale shown is 0 from then on.
; WAITS: for the vertical blank at the start, and once a frame for $24.
; Entry: the airship as the first thing that moves. Exit: nothing.
    %at($EE0B30, $EE0B30)
WorldSceneShakenFlight:
    sep #$20
    lda.b #$8F
    sta.w INIDISP
    stz.w NMITIMEN
    stz.w HDMAEN
    sei
    lda.b #$01
    sta.w TM
    sta.w TS
    rep #$20
    lda.w #$8000
    sta.l world_picture_records
    lda.w #$5000
    sta.l world_picture_records+2
    lda.w #$FEFF
    sta.b world_distance_last
    lda.w #$00E0
    sta.b world_ground_lines
    lda.w #$0000
    sta.l world_picture_records+4
    lda.w #$0000
    sta.l world_picture_records+6
    lda.w #$0002
    sta.l world_picture_records+8
    lda.w #$0100
    sta.l world_picture_records+10
    lda.w #$0F00
    sta.l world_picture_records+12
    lda.w #$0100
    sta.b world_centre_screen_y
    sep #$20
.L1:
    cmp.w RDNMI
    lda.w HVBJOY
    bit.b #$80
    beq .L1
    lda.b #$B1
    sta.w NMITIMEN
    lda.b #$07
    sta.w BGMODE
.L2:
    lda.b world_frames_passed
    beq .L2
    stz.b world_frames_passed
.L3:
    rep #$20
    lda.w #$0380
    sta.b world_speed
    rep #$31
    lda.l world_picture_records
    sbc.w #$0041
    cmp.w #$0300
    bcs .L4
    tdc
    sta.l world_picture_records+12
    bra .L5
.L4:
    sta.l world_picture_records
.L5:
    sta.l bank0(world_scale)
    lda.l world_picture_records+2
    sta.l bank0(world_distance_first)
    lda.l world_picture_records+6
    tax
    and.w #$0001
    beq .L6
    sta.b world_scratch_1
    lda.l world_picture_records+4
    bra .L10
.L6:
    stz.b world_scratch_1
    lda.l flight_shake_noise,x
    and.w #$0003
    cmp.w #$0003
    bne .L7
    lda.w #$0002
.L7:
    sec
    sbc.w #$0001
    clc
    adc.l world_picture_records+4
    bmi .L8
    cmp.w #$0168
    bcc .L9
    sec
    sbc.w #$0168
    bra .L9
.L8:
    clc
    adc.w #$0168
.L9:
    sta.l world_picture_records+4
.L10:
    clc
    adc.b world_scratch_1
    cmp.w #$0168
    bcc .L11
    sbc.w #$0168
.L11:
    sta.b world_heading
    inx
    txa
    sta.l world_picture_records+6
    php
    jsr.w WorldGroundPerspective
    jsr.w WorldGroundScrollLarge
    jsr.w WorldMoveAhead
    plp
    jsr.w WorldMoveSea
    sep #$20
.L12:
    lda.b world_frames_passed
    beq .L12
    stz.b world_frames_passed
    rep #$20
    lda.l world_picture_records+10
    cmp.l world_picture_records+12
    beq .L14
    bcs .L13
    adc.w #$0040
    bra .L14
.L13:
    sbc.w #$0040
.L14:
    sta.l world_picture_records+10
    sep #$20
    xba
    cmp.b #$00
    bne .L15
    lda.b #$80
.L15:
    sta.w INIDISP
    cmp.b #$80
    beq .L16
    jmp.w .L3
.L16:
    stz.w HDMAEN
    lda.b #$0F
    sta.b world_brightness_wanted
    stz.b world_brightness
    rts

; @routine EE:0C71 WorldSceneFlightCrosses
; WHAT IT DOES: A scene of the world map's scripts: the moving thing number $0E crosses the
; picture over the ground, seen from high up; then it goes dark.
; HOW: Two of the sprites' palettes are put where the thing looks for them. The view is set once
; and does not change. Each frame moves the thing, the sprites, the ground under it and the next
; strip of map. When its place across, in $B651, is below $60 the brightness goes down to 0.
; WAITS: for the vertical blank at the start, and once a frame for $24.
; Entry: the world map's memory. Exit: nothing.
    %at($EE0C71, $EE0C71)
WorldSceneFlightCrosses:
    sep #$20
    lda.b #$8F
    sta.w INIDISP
    stz.w NMITIMEN
    stz.w HDMAEN
    sei
    jsr.w WorldSpriteRowsHide
    rep #$20
    ldx.w #$0000
.L1:
    lda.l world_sprite_colors+192,x
    sta.l world_sprite_colors+64,x
    inx
    inx
    cpx.w #$0020
    bne .L1
    ldx.w #$0000
.L2:
    lda.l world_sprite_colors,x
    sta.l world_sprite_colors+32,x
    lda.l world_sprite_colors+2,x
    sta.l world_sprite_colors+34,x
    inx
    inx
    inx
    inx
    cpx.w #$0020
    bne .L2
    lda.w #$00E0
    sta.b world_ground_lines_level
    sta.b world_ground_lines
    lda.w #$5370
    sta.b world_scale
    lda.w #$22CD
    sta.b world_distance_first
    lda.w #$FEFF
    sta.b world_distance_last
    jsr.w WorldGroundPerspective
    lda.w #$0400
    sta.b world_speed
    sep #$20
    rep #$10
    stz.w TS
    stz.w TSW
    stz.w CGWSEL
    lda.b #$30
    sta.w BG2VOFS
    stz.w BG2VOFS
    lda.b #$0E
    sta.b world_picture_routines
    lda.b #$07
    sta.w BGMODE
    lda.b world_flight_off
    ora.b #$20
    sta.b world_flight_off
.L3:
    cmp.w RDNMI
    lda.w HVBJOY
    bit.b #$80
    beq .L3
    lda.b #$81
    sta.w NMITIMEN
    cli
.L4:
    lda.b world_frames_passed
    beq .L4
    stz.b world_frames_passed
.L5:
    sep #$20
    ldx.w #$0040
    stx.w VTIMEL
    ldx.w #$00DC
    stx.w HTIMEL
    jsr.w WorldPictureRoutinesRun
    jsr.w WorldPicturesDrawCut
    jsr.w WorldMoveSea
    jsr.w WorldMoveAhead
    jsr.w WorldGroundScrollLarge
    rep #$20
    lda.l world_picture_work
    cmp.w #$6000
    bcs .L6
    sep #$20
    lda.b #$00
    sta.b world_brightness_wanted
.L6:
    sep #$20
.L7:
    lda.b world_frames_passed
    beq .L7
    stz.b world_frames_passed
    lda.b world_brightness
    cmp.b world_brightness_wanted
    beq .L9
    bcs .L8
    inc a
    bra .L9
.L8:
    dec a
.L9:
    sta.b world_brightness
    lda.b world_brightness
    beq .L10
    jmp.w .L5
.L10:
    sep #$20
    stz.w HDMAEN
    sei
    rts

; @routine EE:0DBC WorldSceneFarFlight
; WHAT IT DOES: The flight seen from afar, asked for by an event or by a world script: the moving
; thing number $17 crosses the picture over the ground; then it goes dark.
; HOW: Sets everything up by itself, channels, sprites, view and a shade that fades downwards,
; as nothing of the world map need be running. The ground has its own heading of $64 degrees at
; $75, which bit 5 of $1E chooses. When the thing's place across, in $B651, is below $38 the
; brightness goes down to 0. At the end the low work RAM of the field comes back.
; WAITS: for the vertical blank at the start, and once a frame for $24.
; Entry: the scene's map and pictures loaded. Exit: nothing.
    %at($EE0DBC, $EE0DBC)
WorldSceneFarFlight:
    sep #$20
    lda.b #$8F
    sta.w INIDISP
    stz.w NMITIMEN
    stz.w HDMAEN
    sei
    jsr.w WorldSetUpChannelsRide
    jsr.w WorldSpritesInit
    jsr.w WorldSpriteSizesFlight
    jsr.w WorldSpritePicturesLoad
    jsr.w WorldPicturesClear
    rep #$20
    lda.w #$8000
    sta.b world_row_to_send
    sta.b world_column_to_send
    stz.b world_heading
    lda.w #$00E0
    sta.b world_ground_lines_level
    sta.b world_ground_lines
    lda.w #$5370
    sta.b world_scale
    lda.w #$22CD
    sta.b world_distance_first
    lda.w #$FEFF
    sta.b world_distance_last
    jsr.w WorldGroundPerspective
    rep #$10
    lda.w #$0064
    sta.b world_ground_heading
    lda.w #$0400
    sta.b world_speed
    jsr.w WorldShadeTableBuild
    lda.b world_scene_flags
    ora.w #$0001
    sta.b world_scene_flags
    sep #$20
    lda.b #$0F
    sta.b world_brightness_wanted
    stz.b world_brightness
    stz.w W12SEL
    stz.w TS
    stz.w TSW
    stz.w CGWSEL
    lda.b #$30
    sta.w BG2VOFS
    stz.w BG2VOFS
    lda.b #$17
    sta.b world_picture_routines
    lda.b #$07
    sta.w BGMODE
    lda.b world_flight_off
    ora.b #$20
    sta.b world_flight_off
.L1:
    cmp.w RDNMI
    lda.w HVBJOY
    bit.b #$80
    beq .L1
    lda.b #$81
    sta.w NMITIMEN
    sei
.L2:
    lda.b world_frames_passed
    beq .L2
    stz.b world_frames_passed
.L3:
    sep #$20
    ldx.w #$0040
    stx.w VTIMEL
    ldx.w #$00DC
    stx.w HTIMEL
    jsr.w WorldPictureRoutinesRun
    jsr.w WorldPicturesDrawCut
    jsr.w WorldMoveAhead
    rep #$20
    lda.l world_picture_work
    cmp.w #$3800
    bcs .L4
    sep #$20
    lda.b #$00
    sta.b world_brightness_wanted
.L4:
    sep #$20
.L5:
    lda.b world_frames_passed
    beq .L5
    stz.b world_frames_passed
    lda.b world_brightness
    cmp.b world_brightness_wanted
    beq .L7
    bcs .L6
    inc a
    bra .L7
.L6:
    dec a
.L7:
    sta.b world_brightness
    lda.b world_brightness
    beq .L8
    jmp.w .L3
.L8:
    sep #$20
    lda.b #$8F
    sta.w INIDISP
    stz.w NMITIMEN
    stz.w HDMAEN
    sei
    jsr.w WorldFieldStateBack
    rtl
