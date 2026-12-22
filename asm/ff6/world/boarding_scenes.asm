; The short scenes of the airship leaving the ground and coming down, and of getting off a chocobo.

; @routine EE:94D4 WorldAirshipLiftOff
; WHAT IT DOES: The party on foot has gone on board: the airship starts its propellers, rises
; straight up out of the picture, and the picture fades out.
; HOW: Sets the sprite step at $CA and its numbers at $7E:B660 and on, then runs frames that move
; and draw only the sprites. Once the airship's speed at $B662 has come to $03C0 the brightness is
; to go to 0; the scene ends when it is there. The Japanese version leaves out the call that keeps
; the water moving, so its sea stands still here.
; WAITS: once a frame for $24.
; Entry: the walking view on the screen. Exit: nothing.
    %at($EE94D4, $EE94CE)
WorldAirshipLiftOff:
    php
    phb
    rep #$30
    lda.w #$0006
    sta.l bank0(world_picture_routines)
    lda.w #$0078
    sta.l world_picture_records
    lda.w #$0100
    sta.l world_picture_records+2
    lda.w #$0001
    sta.l world_picture_records+4
    lda.w #$000A
    sta.l world_picture_records+8
    tdc
    sta.l world_picture_records+6
    sta.l world_picture_list+8
.L1:
    jsr.w WorldPictureRoutinesRun
    jsr.w WorldPicturesDrawCut
if !JP == 0
    jsr.w WorldMoveSea
endif
    rep #$20
    lda.l world_picture_records+2
    cmp.w #$03C0
    bne .L2
    sep #$20
    tdc
    sta.b world_brightness_wanted
.L2:
    sep #$20
.L3:
    lda.b world_frames_passed
    beq .L3
    stz.b world_frames_passed
    lda.b world_brightness
    cmp.b world_brightness_wanted
    beq .L5
    bcs .L4
    inc a
    bra .L5
.L4:
    dec a
.L5:
    sta.b world_brightness
    cmp.b #$00
    bne .L6
    lda.b #$80
.L6:
    sta.w INIDISP
    lda.b world_brightness
    bne .L1
    plb
    plp
    rts

; @routine EE:9543 WorldAirshipClimb
; WHAT IT DOES: The start of a flight after the airship has lifted off: the view climbs from the
; ground into the air while the airship, seen from behind, comes down into its place.
; HOW: Starts with the view from the ground and goes through the 32 rows of the table at EE:98F1,
; one a frame, taking each row's steps off the three numbers of the view at $8B, $8D and $8F and
; off the ground's lines at $62; the last step also goes to $7D. The rows are small at both ends
; and large in the middle, so the movement eases in and out.
; WAITS: once a frame for $24.
; Entry: the flight set up, picture dark. Exit: nothing; bit 4 of $11F6 cleared.
    %at($EE9543, $EE953A)
WorldAirshipClimb:
    php
    phb
    rep #$30
    lda.w #$9000
    sta.b world_scale
    lda.w #$8FFF
    sta.b world_distance_first
    lda.w #$FFFF
    sta.b world_distance_last
    lda.w #$00F2
    sta.b world_scratch_6
    lda.w #$0070
    sta.b world_centre_screen_y
    lda.w #$00E0
    sta.b world_ground_lines_level
    sta.b world_ground_lines
    lda.w #$0007
    sta.l bank0(world_picture_routines)
    lda.w #$0640
    sta.l world_picture_records+2
    lda.w #$0001
    sta.l world_picture_records+4
    sep #$20
.L1:
    lda.b world_frames_passed
    beq .L1
    stz.b world_frames_passed
    ldx.w #$0000
.L2:
    phx
    sep #$20
    lda.b world_scratch_6
    cmp.b #$E0
    bcs .L3
    lda.b #$E0
    sec
    sbc.b world_ground_lines
    sta.w VTIMEL
    lda.b #$02
    bra .L4
.L3:
    lda.b #$01
    sta.w VTIMEL
    lda.b #$07
.L4:
    sta.w BGMODE
    lda.b #$23
    sta.w CGADSUB
    jsr.w WorldSkyLeanColumns
    jsr.w WorldSkyLeanLines
    rep #$20
    lda.b world_ground_lines_level
    sta.b world_ground_lines
    jsr.w WorldHorizonLeanSprites
    jsr.w WorldGroundPerspective
    jsr.w WorldPictureRoutinesRun
    jsr.w WorldPicturesDrawMap
    jsr.w WorldMoveSea
    plx
    lda.l boarding_view_steps,x
    sta.b world_scratch_1
    lda.b world_scale
    sec
    sbc.b world_scratch_1
    sta.b world_scale
    lda.l boarding_view_steps+2,x
    sta.b world_scratch_1
    lda.b world_distance_first
    sec
    sbc.b world_scratch_1
    sta.b world_distance_first
    lda.l boarding_view_steps+4,x
    and.w #$00FF
    sta.b world_scratch_1
    lda.b world_distance_last
    sec
    sbc.b world_scratch_1
    sta.b world_distance_last
    lda.l boarding_view_steps+5,x
    and.w #$00FF
    sta.b world_scratch_1
    lda.b world_scratch_6
    sec
    sbc.b world_scratch_1
    sta.b world_scratch_6
    cmp.w #$00E0
    bcc .L5
    lda.w #$00E0
.L5:
    sta.b world_ground_lines_level
    lda.l boarding_view_steps+5,x
    and.w #$00FF
    sta.b world_scratch_1
    lda.b world_centre_screen_y
    clc
    adc.b world_scratch_1
    sta.b world_centre_screen_y
    txa
    clc
    adc.w #$0007
    tax
    sep #$20
.L6:
    lda.b world_frames_passed
    beq .L6
    stz.b world_frames_passed
    lda.b world_brightness
    cmp.b world_brightness_wanted
    beq .L8
    bcs .L7
    inc a
    bra .L8
.L7:
    dec a
.L8:
    sta.b world_brightness
    cmp.b #$00
    bne .L9
    lda.b #$80
.L9:
    sta.w INIDISP
    cpx.w #$00E0
    beq .L10
    jmp.w .L2
.L10:
    lda.w world_flags
    and.b #$EF
    sta.w world_flags
    plb
    plp
    rts

; @routine EE:9653 WorldAirshipDescend
; WHAT IT DOES: The end of a flight: the view sinks to the ground, the airship rises out of the
; picture, and the picture fades out.
; HOW: The table of WorldAirshipClimb read from its last row to its first, its steps added; here
; the step for $7D is the row's last byte. After the first row the view stays, and the offset
; stands at $FFF9. The brightness is told to go to 0 when row 15 comes up, and the scene ends when
; the picture is dark. Two sprites are put below the screen first. Bit 4 of $11F6 stays for the
; walking view's half of the scene.
; WAITS: once a frame for $24.
; Entry: the flight's view on the screen. Exit: nothing.
    %at($EE9653, $EE964A)
WorldAirshipDescend:
    php
    phb
    jsr.w WorldSmallMapHide
    jsr.w WorldSmallMapMarksHide
    rep #$30
    lda.w #$3000
    sta.b world_scale
    lda.w #$1800
    sta.b world_distance_first
    lda.w #$FEFF
    sta.b world_distance_last
    lda.w #$0092
    sta.b world_scratch_6
    lda.w #$00D0
    sta.b world_centre_screen_y
    lda.w #$0092
    sta.b world_ground_lines_level
    sta.b world_ground_lines
    lda.w #$0008
    sta.l bank0(world_picture_routines)
    lda.w #$0080
    sta.l world_picture_records
    lda.w #$0100
    sta.l world_picture_records+2
    lda.w #$00E0
    sta.l world_sprites+9
    sta.l world_sprites+13
.L1:
    lda.b world_frames_passed
    beq .L1
    stz.b world_frames_passed
    ldx.w #$00D9
.L2:
    phx
    sep #$20
    lda.b world_scratch_6
    cmp.b #$E0
    bcs .L3
    lda.b #$E0
    sec
    sbc.b world_ground_lines
    sta.w VTIMEL
    lda.b #$02
    bra .L4
.L3:
    lda.b #$01
    sta.w VTIMEL
    lda.b #$07
.L4:
    sta.w BGMODE
    lda.b #$23
    sta.w CGADSUB
    jsr.w WorldSkyLeanColumns
    jsr.w WorldSkyLeanLines
    rep #$20
    lda.b world_ground_lines_level
    sta.b world_ground_lines
    jsr.w WorldHorizonLeanSprites
    jsr.w WorldGroundPerspective
    jsr.w WorldPictureRoutinesRun
    jsr.w WorldPicturesDrawMap
    jsr.w WorldMoveSea
    plx
    bmi .L6
    lda.l boarding_view_steps,x
    sta.b world_scratch_1
    lda.b world_scale
    clc
    adc.b world_scratch_1
    sta.b world_scale
    lda.l boarding_view_steps+2,x
    sta.b world_scratch_1
    lda.b world_distance_first
    clc
    adc.b world_scratch_1
    sta.b world_distance_first
    lda.l boarding_view_steps+4,x
    and.w #$00FF
    sta.b world_scratch_1
    lda.b world_distance_last
    clc
    adc.b world_scratch_1
    sta.b world_distance_last
    lda.l boarding_view_steps+5,x
    and.w #$00FF
    sta.b world_scratch_1
    lda.b world_scratch_6
    clc
    adc.b world_scratch_1
    sta.b world_scratch_6
    cmp.w #$00E0
    bcc .L5
    lda.w #$00E0
.L5:
    sta.b world_ground_lines_level
    lda.l boarding_view_steps+6,x
    and.w #$00FF
    sta.b world_scratch_1
    lda.b world_centre_screen_y
    sec
    sbc.b world_scratch_1
    sta.b world_centre_screen_y
    txa
    sec
    sbc.w #$0007
    tax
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
    cmp.b #$00
    bne .L10
    lda.b #$80
.L10:
    sta.w INIDISP
    nop
    nop
    nop
    nop
    cpx.w #$0069
    bne .L11
    stz.b world_brightness_wanted
.L11:
    lda.b world_brightness
    beq .L12
    jmp.w .L2
.L12:
    plb
    plp
    rts

; @routine EE:9776 WorldAirshipTouchDown
; WHAT IT DOES: The start of walking after a flight: the airship comes down from above onto the
; map, and the party is on foot.
; HOW: The view from the ground, full brightness as the goal, and frames that work out the level
; ground and move the sprites until the sprite step at $CA has made itself the walking one, 3.
; WAITS: once a frame for $24.
; Entry: the walking view set up, picture dark. Exit: nothing; bit 4 of $11F6 cleared.
    %at($EE9776, $EE976D)
WorldAirshipTouchDown:
    php
    phb
    rep #$30
    lda.w #$9000
    sta.b world_scale
    lda.w #$8FFF
    sta.b world_distance_first
    lda.w #$FFFF
    sta.b world_distance_last
    lda.w #$00F2
    sta.b world_scratch_6
    lda.w #$0070
    sta.b world_centre_screen_y
    lda.w #$00E0
    sta.b world_ground_lines_level
    sta.b world_ground_lines
    lda.w #$0009
    sta.l bank0(world_picture_routines)
    lda.w #$FDA0
    sta.l world_picture_records
    lda.w #$02C8
    sta.l world_picture_records+2
    lda.w #$0001
    sta.l world_picture_records+4
    sep #$20
    lda.b #$0F
    sta.b world_brightness_wanted
.L1:
    lda.b world_frames_passed
    beq .L1
    stz.b world_frames_passed
.L2:
    jsr.w WorldGroundMatrixLevel
    jsr.w WorldPictureRoutinesRun
    jsr.w WorldPicturesDrawCut
    jsr.w WorldMoveSea
    sep #$20
.L3:
    lda.b world_frames_passed
    beq .L3
    stz.b world_frames_passed
    lda.b world_brightness
    cmp.b world_brightness_wanted
    beq .L5
    bcs .L4
    inc a
    bra .L5
.L4:
    dec a
.L5:
    sta.b world_brightness
    cmp.b #$00
    bne .L6
    lda.b #$80
.L6:
    sta.w INIDISP
    lda.b world_picture_routines
    cmp.b #$03
    bne .L2
    lda.w world_flags
    and.b #$EF
    sta.w world_flags
    plb
    plp
    rts

; @routine EE:97FE WorldChocoboLeaves
; WHAT IT DOES: The party gets off its chocobo: the leader jumps down to the left, and the chocobo
; runs away out of the picture.
; HOW: The view from the air stays as it is; the sprite step at $CA moves leader and chocobo by the
; numbers set here at $7E:B660 to $B66F and counts its frames at $B66C. At frame $3C the
; brightness is told to go to 0. The scene ends when the step has made itself 11, whether the
; picture is dark or not.
; WAITS: once a frame for $24.
; Entry: the chocobo's view on the screen. Exit: nothing; bit 4 of $11F6 cleared.
    %at($EE97FE, $EE97F5)
WorldChocoboLeaves:
    php
    phb
    rep #$30
    lda.w #$3000
    sta.b world_scale
    lda.w #$1800
    sta.b world_distance_first
    lda.w #$FEFF
    sta.b world_distance_last
    lda.w #$0092
    sta.b world_scratch_6
    lda.w #$00D0
    sta.b world_centre_screen_y
    lda.w #$0092
    sta.b world_ground_lines_level
    sta.b world_ground_lines
    lda.w #$000A
    sta.l bank0(world_picture_routines)
    lda.w #$00B8
    sta.l world_picture_records
    lda.w #$8000
    sta.l world_picture_records+14
    lda.w #$0000
    sta.l world_picture_records+2
    lda.w #$0001
    sta.l world_picture_records+4
    lda.w #$FFFD
    sta.l world_picture_records+6
    lda.w #$00A8
    sta.l world_picture_records+8
    lda.w #$0078
    sta.l world_picture_records+10
    lda.w #$0000
    sta.l world_picture_records+12
    lda.w #$00E0
    sta.l world_sprites+9
    sta.l world_sprites+13
.L1:
    lda.b world_frames_passed
    beq .L1
    stz.b world_frames_passed
.L2:
    sep #$20
    lda.b world_scratch_6
    cmp.b #$E0
    bcs .L3
    lda.b #$E0
    sec
    sbc.b world_ground_lines
    sta.w VTIMEL
    lda.b #$02
    bra .L4
.L3:
    lda.b #$01
    sta.w VTIMEL
    lda.b #$07
.L4:
    sta.w BGMODE
    lda.b #$23
    sta.w CGADSUB
    jsr.w WorldSkyLeanColumns
    jsr.w WorldSkyLeanLines
    rep #$20
    lda.b world_ground_lines_level
    sta.b world_ground_lines
    jsr.w WorldHorizonLeanSprites
    jsr.w WorldGroundPerspective
    jsr.w WorldPictureRoutinesRun
    jsr.w WorldPicturesDrawMap
    jsr.w WorldMoveSea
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
    cmp.b #$00
    bne .L8
    lda.b #$80
.L8:
    sta.w INIDISP
    nop
    nop
    nop
    nop
    lda.l world_picture_records+12
    cmp.b #$3C
    bne .L9
    stz.b world_brightness_wanted
.L9:
    lda.b world_picture_routines
    cmp.b #$0B
    beq .L10
    jmp.w .L2
.L10:
    lda.w world_flags
    and.b #$EF
    sta.w world_flags
    plb
    plp
    rts
