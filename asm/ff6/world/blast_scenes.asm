; Two scenes of the world map's scripts with light that is cut out by the windows: a ray that
; strikes the ground, and discs that grow.

; @routine EE:0EAB WorldSceneRayAndBlasts
; WHAT IT DOES: A scene of the world map's scripts: a ray of light strikes down on the ground,
; and then a row of nine blasts grows from far to near. It never comes back.
; HOW: The ray is the space between two slanting edges of a window, drawn line by line into the
; table of the window channel. It sweeps from the right to the left while its far end rises,
; narrows at the foot and then widens at the far end. For the blasts nine records of six words
; come from ROM: middle across and down, radius, its growth, its limit, and the frames to wait
; first. Each frame draws every blast that has begun as a disc, in turn into the first and the
; second window, so that a later one covers an earlier one's lines. Two tables take turns: one is
; shown while the other is drawn. In the Japanese version lines 28 to 39 are not cleared in
; between, so old edges stay there.
; WAITS: for the vertical blank at the start, once a frame for $24, and for two frames a turn
; while the blasts grow, for ever.
; Entry: the world map's memory. Exit: none; the loop has no end.
    %at($EE0EAB, $EE0EAB)
WorldSceneRayAndBlasts:
    sep #$20
    lda.b #$8F
    sta.w INIDISP
    stz.w NMITIMEN
    stz.w HDMAEN
    sei
    jsr.w WorldSpriteRowsHide
    rep #$30
    lda.w #$0000
    ldx.w #$0000
.L1:
    sta.l world_window_edges,x
    inx
    inx
    cpx.w #$0700
    bne .L1
    lda.w #$00E0
    sta.b world_ground_lines_level
    sta.b world_ground_lines
    lda.w #$7000
    sta.b world_scale
    lda.w #$3000
    sta.b world_distance_first
    lda.w #$FFFF
    sta.b world_distance_last
    lda.w #$FF00
    sta.l world_picture_records
    lda.w #$C000
    sta.l world_picture_records+2
    lda.w #$F800
    sta.l world_picture_records+4
    lda.w #$0400
    sta.l world_picture_records+6
    lda.w #$0000
    sta.l world_picture_records+8
    sep #$20
    rep #$10
    lda.b #$07
    sta.w BGMODE
    stz.w W12SEL
    stz.w W34SEL
    lda.b #$A0
    sta.w WOBJSEL
    stz.w TS
    stz.w TSW
    lda.b #$10
    sta.w CGWSEL
    lda.b #$F0
    sta.w COLDATA
    lda.b world_scene_flags
    ora.b #$02
    sta.b world_scene_flags
.L2:
    cmp.w RDNMI
    lda.w HVBJOY
    bit.b #$80
    beq .L2
    lda.b #$81
    sta.w NMITIMEN
    sei
.L3:
    lda.b world_frames_passed
    beq .L3
    stz.b world_frames_passed
    jsr.w WorldGroundPerspective
.L4:
    rep #$30
    lda.l world_picture_records
    sec
    sbc.w #$0FF0
    cmp.w #$2000
    bcc .L5
    sta.l world_picture_records
    lda.l world_picture_records+2
    sec
    sbc.w #$0A00
    cmp.w #$2000
    sta.l world_picture_records+2
    lda.l world_picture_records+4
    sec
    sbc.w #$0C80
    sta.l world_picture_records+4
.L5:
    tdc
    sta.b world_scratch_5
    sep #$20
    lda.l world_picture_records+1
    sta.b world_scratch_1
    lda.l world_picture_records+3
    sta.b world_scratch_1+1
    lda.l world_picture_records+5
    sta.b world_scratch_2
    lda.b #$DF
    sta.b world_scratch_2+1
    jsr.w WorldWindowLineDraw
    sep #$20
    lda.l world_picture_records+1
    sta.b world_scratch_1
    lda.l world_picture_records+3
    clc
    adc.l world_picture_records+9
    sta.b world_scratch_1+1
    lda.l world_picture_records+5
    clc
    adc.l world_picture_records+7
    sta.b world_scratch_2
    lda.b #$DF
    sta.b world_scratch_2+1
    lda.b #$01
    sta.b world_scratch_5
    jsr.w WorldWindowLineDraw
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
    rep #$20
    lda.l world_picture_records
    cmp.w #$8800
    bcs .L11
    lda.l world_picture_records+6
    bne .L10
    lda.l world_picture_records+8
    clc
    adc.w #$0200
    sta.l world_picture_records+8
    cmp.w #$4000
    beq .L12
    bra .L11
.L10:
    sec
    sbc.w #$0020
    sta.l world_picture_records+6
.L11:
    jmp.w .L4
    %at($EE107A, $EE107A)
.L12:
    rep #$20
    ldx.w #$0000
.L13:
    lda.l blast_records,x
    sta.l world_picture_records,x
    inx
    inx
    cpx.w #$006C
    bne .L13
    tdc
    sta.l world_picture_work
    sep #$20
    lda.b #$3F
    sta.w COLDATA
    lda.b #$50
    sta.w COLDATA
    lda.b #$80
    sta.w COLDATA
.L14:
    phb
    sep #$20
    lda.b #$7E
    pha
    plb
    rep #$30
    lda.l world_picture_work
    inc a
    sta.l world_picture_work
    bit.w #$0001
    bne .L15
    lda.w #$620E
    sta.l world_window_table+1
    lda.w #$63FE
    sta.l world_window_table+4
    bra .L16
.L15:
    lda.w #$658E
    sta.l world_window_table+1
    lda.w #$677E
    sta.l world_window_table+4
.L16:
    lda.l world_picture_work
    bit.w #$0001
    beq .L17
    ldx.w #$0000
    bra .L18
.L17:
    ldx.w #$0380
.L18:
    stx.b world_scratch_7
    ldy.w #$0038
    lda.w #$0000
.L19:
    sta.w world_window_edges,x
    sta.w world_window_edges+112,x
    sta.w world_window_edges+224,x
    sta.w world_window_edges+336,x
    sta.w world_window_edges+448,x
    sta.w world_window_edges+560,x
    sta.w world_window_edges+672,x
    sta.w world_window_edges+784,x
    inx
    inx
    dey
    bne .L19
    tdc
    sta.w world_picture_work+2
    ldx.w #$0000
.L20:
    lda.w world_picture_records+10,x
    beq .L21
    dec a
    sta.w world_picture_records+10,x
    bra .L25
.L21:
    lda.w world_picture_records+4,x
    clc
    adc.w world_picture_records+6,x
    cmp.w world_picture_records+8,x
    bcs .L22
    sta.w world_picture_records+4,x
.L22:
    lda.w world_picture_records+4,x
    sta.b world_scratch_1
    phx
    jsr.w WorldCircleWidths
    plx
    lda.w world_picture_records,x
    sta.b world_scratch_1
    lda.w world_picture_records+2,x
    sta.b world_scratch_2
    lda.w world_picture_work+2
    bit.w #$0001
    bne .L23
    lda.w #$0000
    bra .L24
.L23:
    lda.w #$0002
.L24:
    clc
    adc.b world_scratch_7
    sta.b world_scratch_3
    lda.w world_picture_records+5,x
    and.w #$00FF
    sta.b world_scratch_4
    phx
    jsr.w WorldCircleWindow
    plx
.L25:
    lda.w world_picture_work+2
    inc a
    sta.w world_picture_work+2
    txa
    clc
    adc.w #$000C
    tax
    cpx.w #$006C
    bne .L20
    plb
    sep #$20
.L26:
    lda.b world_frames_passed
    cmp.b #$02
    bcc .L26
    stz.b world_frames_passed
    jmp.w .L14

; @routine EE:1186 WorldSceneTwoBlasts
; WHAT IT DOES: A scene of the world map's scripts: two discs of light grow at once, with a sound
; as they begin, while the picture's colours lose strength; then it goes dark.
; HOW: The colours are taken apart into their three parts beforehand, so that each turn can mix
; them anew with the strength at $B658, which falls from $F0 by $0C and is used while it is $90
; or more. The discs stand at ($30, $90) and ($A0, $60), one for each window, with one radius at
; $B650 that grows by two dots a turn; a turn draws the radius of the turn before. Nothing
; happens for the first 16 turns. When the radius is $E0 or more the brightness' goal goes down
; with what is left up to $FF. Window tables take turns as in WorldSceneRayAndBlasts, with the
; same fault in the Japanese version.
; WAITS: for the vertical blank at the start, once for $24, then for two frames a turn.
; Entry: the world map's memory. Exit: nothing.
    %at($EE1186, $EE1186)
WorldSceneTwoBlasts:
    sep #$20
    lda.b #$8F
    sta.w INIDISP
    stz.w NMITIMEN
    stz.w HDMAEN
    sei
    lda.b #$7E
    pha
    plb
    jsr.w WorldSpriteRowsHide
    rep #$30
    lda.w #$00FF
    ldx.w #$0000
.L1:
    sta.l world_window_edges,x
    inx
    inx
    cpx.w #$0700
    bne .L1
    sep #$20
    tdc
    pha
    plb
    rep #$30
    tdc
    sta.l world_picture_work
    sta.l world_picture_work+2
    sta.l world_picture_work+4
    lda.w #$00F0
    sta.l world_picture_work+8
    lda.w #$0010
    sta.l world_picture_work+10
    lda.w #$00E0
    sta.b world_ground_lines_level
    sta.b world_ground_lines
    lda.w #$7000
    sta.b world_scale
    lda.w #$3000
    sta.b world_distance_first
    lda.w #$FFFF
    sta.b world_distance_last
    jsr.w WorldGroundPerspective
    sep #$20
    rep #$10
    lda.b #$07
    sta.w BGMODE
    stz.w W12SEL
    stz.w W34SEL
    lda.b #$A0
    sta.w WOBJSEL
    stz.w TS
    stz.w TSW
    lda.b #$10
    sta.w CGWSEL
    lda.b #$3F
    sta.w COLDATA
    lda.b #$D4
    sta.w COLDATA
    lda.b world_scene_flags
    ora.b #$02
    sta.b world_scene_flags
    lda.b #$03
    sta.b world_brightness
    jsr.w WorldPaletteSplit
.L2:
    cmp.w RDNMI
    lda.w HVBJOY
    bit.b #$80
    beq .L2
    lda.b #$81
    sta.w NMITIMEN
    sei
.L3:
    lda.b world_frames_passed
    beq .L3
    stz.b world_frames_passed
.L4:
    sep #$20
    lda.l world_picture_work+10
    beq .L6
    dec a
    bne .L5
    lda.b #$80
    sta.w APUIO2
    lda.b #$74
    sta.w APUIO1
    lda.b #$18
    sta.w APUIO0
    tdc
.L5:
    sta.l world_picture_work+10
    jmp.w .L16
.L6:
    phb
    lda.b #$7E
    pha
    plb
    rep #$30
    lda.l world_picture_work+8
    sec
    sbc.w #$000C
    cmp.w #$0080
    bcc .L7
    sta.l world_picture_work+8
.L7:
    lda.l world_picture_work+8
    cmp.w #$0090
    bcc .L8
    sta.b world_scratch_1
    jsr.w WorldPaletteDim
.L8:
    lda.l world_picture_work+4
    inc a
    sta.l world_picture_work+4
    bit.w #$0001
    bne .L9
    lda.w #$620E
    sta.l world_window_table+1
    lda.w #$63FE
    sta.l world_window_table+4
    bra .L10
.L9:
    lda.w #$658E
    sta.l world_window_table+1
    lda.w #$677E
    sta.l world_window_table+4
.L10:
    lda.l world_picture_work+4
    bit.w #$0001
    beq .L11
    ldx.w #$0000
    bra .L12
.L11:
    ldx.w #$0380
.L12:
    ldy.w #$0038
    lda.w #$00FF
.L13:
    sta.w world_window_edges,x
    sta.w world_window_edges+112,x
    sta.w world_window_edges+224,x
    sta.w world_window_edges+336,x
    sta.w world_window_edges+448,x
    sta.w world_window_edges+560,x
    sta.w world_window_edges+672,x
    sta.w world_window_edges+784,x
    inx
    inx
    dey
    bne .L13
    plb
    lda.l world_picture_work+4
    bit.w #$0001
    bne .L14
    lda.w #$0380
    bra .L15
.L14:
    tdc
.L15:
    sta.b world_scratch_7
    lda.w #$0030
    sta.b world_scratch_1
    lda.w #$0090
    sta.b world_scratch_2
    lda.w #$0000
    clc
    adc.b world_scratch_7
    sta.b world_scratch_3
    lda.l world_picture_work+1
    sta.b world_scratch_4
    jsr.w WorldCircleWindow
    lda.w #$00A0
    sta.b world_scratch_1
    lda.w #$0060
    sta.b world_scratch_2
    lda.w #$0002
    clc
    adc.b world_scratch_7
    sta.b world_scratch_3
    lda.l world_picture_work+1
    sta.b world_scratch_4
    jsr.w WorldCircleWindow
    rep #$20
    lda.l world_picture_work
    clc
    adc.w #$0200
    sta.l world_picture_work
    sta.b world_scratch_1
    jsr.w WorldCircleWidths
    sep #$20
.L16:
    lda.b world_frames_passed
    cmp.b #$02
    bcc .L16
    stz.b world_frames_passed
    lda.b world_brightness
    cmp.b world_brightness_wanted
    beq .L18
    bcs .L17
    inc a
    bra .L18
.L17:
    dec a
.L18:
    sta.b world_brightness
    cmp.b #$00
    bne .L19
    lda.b #$80
.L19:
    sta.w INIDISP
    lda.l world_picture_work+1
    cmp.b #$E0
    bcc .L20
    lda.b #$FF
    sbc.l world_picture_work+1
    lsr a
    sta.b world_brightness_wanted
.L20:
    lda.b world_brightness
    beq .L21
    jmp.w .L4
.L21:
    sep #$20
    stz.w HDMAEN
    sei
    rts
