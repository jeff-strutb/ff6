; The scene of a beam of light that sweeps over the world: window lines, colors and the camera's flight.

; @routine EE:1378 WorldBeamScene
; WHAT IT DOES: Plays the scene in which a flickering beam of light sweeps over the world while
; the view flies along, and fades it out at the end. It runs for 128 frames.
; HOW: The beam is the color window. Its two edges are two lines drawn into the window table at
; $7E:620E, four bytes to a screen line; the beam's upper end is at the high bytes of $B650 and
; $B652, the lower one at those of $B654 and $B656, and a random width of 0 to 2 is taken off on
; one side and added on the other (the lower end one more). Bit 3 of $E9 picks one of two sweeps,
; each with a direction of flight of its own. The fixed color's red and green flicker by the random
; table. In the last eight frames the wanted brightness goes down from 14 to 0, and the brightness
; follows by up to two steps a frame. The width is kept in the high byte of the frame counter
; $B658, which the count clears again.
; WAITS: one vertical blank by the status register, then the interrupt's mark of each frame.
; Entry: bit 3 of $E9, which sweep. Exit: the screen dark, interrupts and tables off.
    %at($EE1378, $EE1378)
WorldBeamScene:
    sep #$20
    lda.b #$8F
    sta.w INIDISP
    stz.w NMITIMEN
    stz.w HDMAEN
    sei
    lda.b #$40
    sta.w field_random_index
    jsr.w WorldSpriteRowsHide
    rep #$30
    lda.w #$0001
    ldx.w #$0000
.L1:
    sta.l world_window_edges,x
    inx
    inx
    cpx.w #$0700
    bne .L1
    ldx.w #$0000
.L2:
    lda.l world_sprite_colors+214,x
    sta.l world_sprite_colors+66,x
    inx
    inx
    cpx.w #$000A
    bne .L2
    lda.w #$00E0
    sta.b world_ground_lines_level
    sta.b world_ground_lines
    lda.w #$7370
    sta.b world_scale
    lda.w #$3000
    sta.b world_distance_first
    lda.w #$FFFF
    sta.b world_distance_last
    jsr.w WorldGroundPerspective
    lda.w #$0400
    sta.b world_speed
    lda.b world_scene_flags
    bit.w #$0008
    bne .L3
    lda.w #$0136
    sta.b world_ground_heading
    lda.w #$2000
    sta.l world_picture_work
    lda.w #$A000
    sta.l world_picture_work+2
    lda.w #$2000
    sta.l world_picture_work+4
    lda.w #$E000
    sta.l world_picture_work+6
    bra .L4
.L3:
    lda.w #$003C
    sta.b world_ground_heading
    lda.w #$D000
    sta.l world_picture_work
    lda.w #$7000
    sta.l world_picture_work+2
    lda.w #$F000
    sta.l world_picture_work+4
    lda.w #$E000
    sta.l world_picture_work+6
.L4:
    tdc
    sta.l world_picture_work+8
    lda.w #$0080
    sta.l world_picture_work+10
    sep #$20
    rep #$10
    stz.w W12SEL
    stz.w W34SEL
    lda.b #$30
    sta.w WOBJSEL
    stz.w TS
    stz.w TMW
    stz.w TSW
    lda.b #$20
    sta.w CGWSEL
    lda.b #$03
    sta.w CGADSUB
    lda.b #$68
    sta.w COLDATA
    lda.b #$8F
    sta.w COLDATA
    lda.b #$30
    sta.w BG2VOFS
    stz.w BG2VOFS
    lda.b #$15
    sta.b world_picture_routines
    lda.b #$07
    sta.w BGMODE
    lda.b #$80
    sta.w APUIO2
    lda.b #$51
    sta.w APUIO1
    lda.b #$18
    sta.w APUIO0
    lda.b world_flight_off
    ora.b #$20
    sta.b world_flight_off
    lda.b world_scene_flags
    ora.b #$02
    sta.b world_scene_flags
.L5:
    cmp.w RDNMI
    lda.w HVBJOY
    bit.b #$80
    beq .L5
    lda.b #$81
    sta.w NMITIMEN
    sei
.L6:
    lda.b world_frames_passed
    beq .L6
    stz.b world_frames_passed
.L7:
    sep #$20
    tdc
    lda.w field_random_index
    tax
    lda.l random_table,x
    and.b #$0F
    ora.b #$60
    sta.w COLDATA
    rep #$20
    lda.b world_scene_flags
    bit.w #$0008
    bne .L8
    lda.l world_picture_work
    clc
    adc.w #$0180
    sta.l world_picture_work
    lda.l world_picture_work+2
    sec
    sbc.w #$0100
    sta.l world_picture_work+2
    lda.l world_picture_work+4
    clc
    adc.w #$00E0
    sta.l world_picture_work+4
    bra .L9
.L8:
    lda.l world_picture_work
    sec
    sbc.w #$0180
    sta.l world_picture_work
    lda.l world_picture_work+2
    sec
    sbc.w #$0060
    sta.l world_picture_work+2
    lda.l world_picture_work+4
    sec
    sbc.w #$0120
    sta.l world_picture_work+4
.L9:
    tdc
    sta.b world_scratch_5
    lda.l world_picture_work+8
    inc a
    and.w #$00FF
    sta.l world_picture_work+8
    tax
    sep #$20
    lda.l random_table,x
    and.b #$03
    cmp.b #$03
    bne .L10
    tdc
.L10:
    sta.l world_picture_work+9
    lda.l world_picture_work+1
    sec
    sbc.l world_picture_work+9
    sta.b world_scratch_1
    lda.l world_picture_work+3
    sta.b world_scratch_1+1
    lda.l world_picture_work+5
    clc
    sbc.l world_picture_work+9
    sta.b world_scratch_2
    lda.l world_picture_work+7
    sta.b world_scratch_2+1
    jsr.w WorldWindowLineDraw
    sep #$20
    lda.l world_picture_work+1
    clc
    adc.l world_picture_work+9
    sta.b world_scratch_1
    lda.l world_picture_work+3
    sta.b world_scratch_1+1
    lda.l world_picture_work+5
    sec
    adc.l world_picture_work+9
    sta.b world_scratch_2
    lda.l world_picture_work+7
    sta.b world_scratch_2+1
    lda.b #$01
    sta.b world_scratch_5
    jsr.w WorldWindowLineDraw
    sep #$20
    jsr.w WorldPictureRoutinesRun
    jsr.w WorldPicturesDrawCut
    jsr.w WorldMoveSea
    jsr.w WorldMoveAhead
    jsr.w WorldGroundScrollLarge
    rep #$20
    lda.l world_picture_work+10
    dec a
    sta.l world_picture_work+10
    cmp.w #$0008
    bcs .L11
    sep #$20
    asl a
    sta.b world_brightness_wanted
.L11:
    sep #$20
.L12:
    lda.b world_frames_passed
    beq .L12
    stz.b world_frames_passed
    lda.b world_brightness
    cmp.b world_brightness_wanted
    beq .L14
    bcs .L13
    inc a
    bra .L14
.L13:
    dec a
.L14:
    cmp.b world_brightness_wanted
    beq .L16
    bcs .L15
    inc a
    bra .L16
.L15:
    dec a
.L16:
    sta.b world_brightness
    lda.l world_picture_work+10
    beq .L17
    jmp.w .L7
.L17:
    sep #$20
    lda.b #$80
    sta.w INIDISP
    stz.w HDMAEN
    sei
    rts

; @routine EE:165F WorldWindowLineDraw
; WHAT IT DOES: Draws one edge of a window: a straight line from an upper point to a lower one,
; as one position for each screen line. Above and below the line the window is shut.
; HOW: Bresenham's line. The table at $7E:620E has four bytes to a screen line; $60 is 0 to draw
; a left edge (first byte) and 1 for a right edge (second byte). When the line is wider than high
; a position is written each time it comes down a screen line, else at every step. Then the lines
; above the upper point and those after the lower one get $FF in a left edge and 0 in a right
; edge, which is an empty window. Two ends at the very same point would count down from 0 and
; go round 65536 times; the beam, always higher than nothing, never does.
; WAITS: no.
; Entry: upper point in $58 (across) and $59 (down), lower one in $5A and $5B, edge in $60.
; Exit: nothing.
    %at($EE165F, $EE165F)
WorldWindowLineDraw:
    sep #$20
    lda.b #$FF
    sta.b world_scratch_3
    lda.b world_scratch_1
    sec
    sbc.b world_scratch_2
    bcs .L1
    inc.b world_scratch_3
    inc.b world_scratch_3
    eor.b #$FF
    inc a
.L1:
    sta.b world_scratch_4
    lda.b #$FF
    sta.b world_scratch_3+1
    lda.b world_scratch_1+1
    sec
    sbc.b world_scratch_2+1
    bcs .L2
    inc.b world_scratch_3+1
    inc.b world_scratch_3+1
    eor.b #$FF
    inc a
.L2:
    sta.b world_scratch_4+1
    cmp.b world_scratch_4
    bcs .L5
    rep #$20
    lda.b world_scratch_4
    and.w #$00FF
    tay
    lda.b world_scratch_1+1
    and.w #$00FF
    asl a
    asl a
    clc
    adc.b world_scratch_5
    tax
    sep #$20
    lda.b world_scratch_1
    xba
    lda.b world_scratch_4
    lsr a
.L3:
    sec
    sbc.b world_scratch_4+1
    bcs .L4
    adc.b world_scratch_4
    xba
    sta.l world_window_edges,x
    xba
    inx
    inx
    inx
    inx
.L4:
    xba
    clc
    adc.b world_scratch_3
    xba
    dey
    bne .L3
    bra .L8
.L5:
    rep #$20
    and.w #$00FF
    tay
    lda.b world_scratch_1+1
    and.w #$00FF
    asl a
    asl a
    clc
    adc.b world_scratch_5
    tax
    sep #$20
    lda.b world_scratch_1
    xba
    lda.b world_scratch_4+1
    lsr a
.L6:
    sec
    sbc.b world_scratch_4
    bcs .L7
    adc.b world_scratch_4+1
    xba
    clc
    adc.b world_scratch_3
    xba
.L7:
    xba
    sta.l world_window_edges,x
    xba
    inx
    inx
    inx
    inx
    dey
    bne .L6
.L8:
    rep #$20
    lda.b world_scratch_1+1
    and.w #$00FF
    asl a
    asl a
    clc
    adc.b world_scratch_5
    sta.b world_scratch_6
    ldx.b world_scratch_5
    sep #$20
    lda.b world_scratch_5
    bit.b #$01
    bne .L9
    lda.b #$FF
    bra .L10
.L9:
    tdc
.L10:
    cpx.b world_scratch_6
    beq .L11
    sta.l world_window_edges,x
    inx
    inx
    inx
    inx
    bra .L10
.L11:
    rep #$20
    lda.b world_scratch_2+1
    inc a
    and.w #$00FF
    asl a
    asl a
    clc
    adc.b world_scratch_5
    tax
    clc
    adc.w #$037F
    sta.b world_scratch_6
    sep #$20
    lda.b world_scratch_5
    bit.b #$01
    bne .L12
    lda.b #$FF
    bra .L13
.L12:
    tdc
.L13:
    sta.l world_window_edges,x
    inx
    inx
    inx
    inx
    cpx.b world_scratch_6
    bcc .L13
    rts
