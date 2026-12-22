; A scene of the world map's scripts: four beams of light swing to and fro over the ground.

; @routine EE:07C3 WorldSceneSwingingBeams
; WHAT IT DOES: A scene of the world map's scripts: the view goes forward over the ground while
; four beams of light swing from the top of the picture, and at the end it goes dark.
; HOW: Loads the scene's colours and two packed sets of pictures, and builds a table of added
; colour that glows below the horizon. The picture is told to run for $980 frames. The screen
; timer goes to the scene's own handler, which changes to the turned layer at line $4E. Each
; frame lifts the sky's layer until it stands at $30, moves the ground, and redraws one of the
; four beams as two slanting edges of a window: beams 0 and 2 have the first window, 1 and 3 the
; second, so two are seen at a time and all four flicker. The beam's top then swings by the sine
; table, 31 dots to either side at most. In the last 128 frames the brightness follows the count
; down.
; WAITS: for the vertical blank before the picture is switched on, and once a frame for $24.
; Entry: the world map's memory. Exit: nothing.
    %at($EE07C3, $EE07C3)
WorldSceneSwingingBeams:
    sep #$20
    lda.b #$8F
    sta.w INIDISP
    stz.w NMITIMEN
    stz.w HDMAEN
    sei
    lda.b #$7E
    pha
    plb
    lda.l beam_scene_colours_pointer
    sta.b world_unpack_from
    lda.l beam_scene_colours_pointer+1
    sta.b world_unpack_from+1
    lda.l beam_scene_colours_pointer+2
    sta.b world_unpack_from+2
    ldy.w #$0000
    rep #$20
.L1:
    lda.b [world_unpack_from],y
    sta.w world_colours+224,y
    iny
    iny
    cpy.w #$0020
    bne .L1
    sep #$20
    tdc
    pha
    plb
    ldx.w #$DFB8
    stx.b world_unpack_from
    lda.b #$D8
    sta.b world_unpack_from+2
    ldx.w #$2000
    stx.b world_unpack_to
    lda.b #$7E
    sta.b world_unpack_to+2
    jsr.w WorldUnpack
    jsr.w WorldSendLayerGraphics
    ldx.w #$E5BF
    stx.b world_unpack_from
    lda.b #$D8
    sta.b world_unpack_from+2
    ldx.w #$2000
    stx.b world_unpack_to
    lda.b #$7E
    sta.b world_unpack_to+2
    jsr.w WorldUnpack
    jsr.w WorldSendLayerMaps
    lda.b #$80
    sta.w VMAIN
    ldx.w #$4800
    stx.w VMADDL
    ldy.w #$0400
    ldx.w #$0000
.L2:
    stx.w VMDATAL
    dey
    bne .L2
    lda.b #$7E
    pha
    plb
    jsr.w WorldSpriteRowsHide
    rep #$20
    ldx.w #$0000
.L3:
    sep #$20
    tdc
    sta.l world_shade_colors,x
    sta.l world_shade_colors+1,x
    rep #$20
    inx
    inx
    cpx.w #$009C
    bne .L3
    lda.w #$0700
    sta.b world_scratch_1
    lda.w #$0A00
    sta.b world_scratch_2
.L4:
    lda.b world_scratch_1
    sec
    sbc.w #$0007
    sta.b world_scratch_1
    lda.b world_scratch_2
    sec
    sbc.w #$000A
    sta.b world_scratch_2
    sep #$20
    lda.b world_scratch_1+1
    ora.b #$20
    sta.l world_shade_colors,x
    lda.b world_scratch_2+1
    ora.b #$C0
    sta.l world_shade_colors+1,x
    rep #$20
    inx
    inx
    cpx.w #$01C0
    bne .L4
    lda.w #$0092
    sta.b world_ground_lines_level
    lda.w #$00B4
    sta.b world_heading
    lda.w #$3000
    sta.b world_scale
    sta.b world_scale_copy
    lda.w #$1800
    sta.b world_distance_first
    lda.w #$FEFF
    sta.b world_distance_last
    lda.w #$3300
    sta.b world_height
    lda.w #$0980
    sta.l beam_scene_frames_left
    lda.w #$F000
    sta.b world_scratch_7
    stz.b world_pad_before
    lda.w #$0000
    sta.l world_picture_records
    lda.w #$0064
    sta.l world_picture_records+2
    lda.w #$0003
    sta.l world_picture_records+4
    lda.w #$0007
    sta.l world_picture_records+6
    lda.w #$001E
    sta.l world_picture_records+8
    lda.w #$008C
    sta.l world_picture_records+10
    lda.w #$0002
    sta.l world_picture_records+12
    lda.w #$0007
    sta.l world_picture_records+14
    lda.w #$0028
    sta.l world_picture_records+16
    lda.w #$00A0
    sta.l world_picture_records+18
    lda.w #$0004
    sta.l world_picture_records+20
    lda.w #$0004
    sta.l world_picture_records+22
    lda.w #$0019
    sta.l world_picture_records+24
    lda.w #$006E
    sta.l world_picture_records+26
    lda.w #$0002
    sta.l world_picture_records+28
    lda.w #$0003
    sta.l world_picture_records+30
    sep #$20
    tdc
    sta.l tunnel_pictures+19215
    sta.l tunnel_pictures+19219
    sta.l tunnel_pictures+19223
    sta.l tunnel_pictures+19227
    sta.l tunnel_pictures+19231
    sta.l tunnel_pictures+19235
    sta.l tunnel_pictures+19239
    sta.l tunnel_pictures+19243
    lda.b #$4E
    sta.l tunnel_pictures+19217
    sta.l tunnel_pictures+19221
    sta.l tunnel_pictures+19225
    sta.l tunnel_pictures+19229
    sta.l tunnel_pictures+19233
    sta.l tunnel_pictures+19237
    sta.l tunnel_pictures+19241
    sta.l tunnel_pictures+19245
    lda.b #$65
    sta.l tunnel_pictures+19216
    lda.b #$67
    sta.l tunnel_pictures+19220
    lda.b #$8A
    sta.l tunnel_pictures+19224
    lda.b #$8C
    sta.l tunnel_pictures+19228
    lda.b #$9A
    sta.l tunnel_pictures+19232
    lda.b #$9B
    sta.l tunnel_pictures+19236
    lda.b #$70
    sta.l tunnel_pictures+19240
    lda.b #$71
    sta.l tunnel_pictures+19244
    lda.b world_scene_flags
    ora.b #$03
    sta.b world_scene_flags
    tdc
    pha
    plb
    stz.w W12SEL
    stz.w W34SEL
    lda.b #$A0
    sta.w WOBJSEL
    lda.b #$02
    sta.w TS
    stz.w TSW
.L5:
    cmp.w RDNMI
    lda.w HVBJOY
    bit.b #$80
    beq .L5
    lda.b #$B1
    sta.w NMITIMEN
    ldx.w #lo16(WorldLineWithColourSums)
    stx.w interrupt_jump_timer+1
    lda.b #$EE
    sta.w interrupt_jump_timer+3
    cli
.L6:
    lda.b world_frames_passed
    beq .L6
    stz.b world_frames_passed
.L7:
    sep #$20
    ldx.w #$004E
    stx.w VTIMEL
    ldx.w #$00C8
    stx.w HTIMEL
    lda.b #$12
    sta.w CGWSEL
    lda.b #$01
    sta.w BGMODE
    lda.b #$03
    sta.w CGADSUB
    lda.b world_scratch_7+1
    sta.w BG2VOFS
    stz.w BG2VOFS
    rep #$21
    lda.b world_scratch_7
    adc.w #$0007
    cmp.w #$3000
    bpl .L8
    sta.b world_scratch_7
.L8:
    lda.b world_ground_lines_level
    sta.b world_ground_lines
    lda.b world_place_y_fraction
    clc
    adc.w #$0060
    sta.b world_place_y_fraction
    lda.b world_place_y+1
    adc.w #$0000
    sta.b world_place_y+1
    lda.b world_place_y
    and.w #$0FFF
    sta.b world_place_y
    lda.b world_gone_y
    clc
    adc.w #$0060
    sta.b world_gone_y
    jsr.w WorldGroundPerspective
    jsr.w WorldPictureRoutinesRun
    jsr.w WorldPicturesDrawMap
    jsr.w WorldGroundScrollLarge
    rep #$20
    lda.b world_pad_before
    inc a
    and.w #$0003
    sta.b world_pad_before
    asl a
    asl a
    asl a
    tax
    lda.l tunnel_pictures+19214,x
    sta.b world_scratch_1
    lda.l tunnel_pictures+19216,x
    sta.b world_scratch_2
    lda.b world_pad_before
    asl a
    and.w #$0002
    sta.b world_scratch_5
    phx
    jsr.w WorldWindowLineDraw
    plx
    rep #$20
    lda.l tunnel_pictures+19218,x
    sta.b world_scratch_1
    lda.l tunnel_pictures+19220,x
    sta.b world_scratch_2
    lda.b world_pad_before
    asl a
    and.w #$0002
    inc a
    sta.b world_scratch_5
    jsr.w WorldWindowLineDraw
    rep #$20
    lda.b world_pad_before
    asl a
    asl a
    asl a
    tax
    stz.b world_scratch_5
    lda.l world_picture_records,x
    clc
    adc.l world_picture_records+4,x
    cmp.w #$0168
    bcc .L9
    sbc.w #$0168
.L9:
    sta.l world_picture_records,x
    cmp.w #$00B4
    bcc .L10
    sbc.w #$00B4
    dec.b world_scratch_5
.L10:
    phx
    tax
    sep #$20
    lda.l world_sine_table,x
    plx
    lsr a
    lsr a
    lsr a
    sta.b world_scratch_3
    lda.b world_scratch_5
    bpl .L11
    lda.b world_scratch_3
    eor.b #$FF
    inc a
    sta.b world_scratch_3
.L11:
    lda.l world_picture_records+2,x
    clc
    adc.b world_scratch_3
    sta.b world_scratch_3+1
    clc
    adc.l world_picture_records+6,x
    sta.l tunnel_pictures+19218,x
    lda.b world_scratch_3+1
    sbc.l world_picture_records+6,x
    sta.l tunnel_pictures+19214,x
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
    sta.b world_brightness
    cmp.b #$00
    bne .L15
    lda.b #$80
.L15:
    sta.w INIDISP
    rep #$20
    lda.l beam_scene_frames_left
    dec a
    sta.l beam_scene_frames_left
    beq .L17
    cmp.w #$0080
    bcs .L16
    lsr a
    lsr a
    lsr a
    lsr a
    sep #$20
    sta.b world_brightness_wanted
.L16:
    jmp.w .L7
.L17:
    sep #$20
    lda.b #$8F
    sta.w INIDISP
    stz.w HDMAEN
    rts
