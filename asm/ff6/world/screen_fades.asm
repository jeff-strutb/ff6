; How the world map's screen goes dark: for a battle, for leaving, and the coarse pixels of a step's harm.

; @routine EE:1864 WorldMosaicEase
; WHAT IT DOES: Lets the coarse pixels shown when a step hurts the party grow fine again.
; HOW: Takes 8 off $FF as long as it is not 0; its high four bits are the size of the pixels, on
; the first layer.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($EE1864, $EE1864)
WorldMosaicEase:
    lda.b world_mosaic_left
    beq .L1
    sec
    sbc.b #$08
    sta.b world_mosaic_left
.L1:
    and.b #$F0
    ora.b #$01
    sta.w MOSAIC
    rts

; @routine EE:1875 WorldFlightBattleFade
; WHAT IT DOES: Goes over from flying to a battle: the battle's sound, and 40 frames in which the
; screen goes dark.
; HOW: The picture's settings are written again in every frame, as the flight itself does. The
; brightness loses one a frame until it is 0.
; WAITS: the interrupt's mark of each frame.
; Entry: nothing. Exit: nothing.
    %at($EE1875, $EE1875)
WorldFlightBattleFade:
    php
    sep #$20
    lda.b #$80
    sta.w APUIO2
    lda.b #$C1
    sta.w APUIO1
    lda.b #$18
    sta.w APUIO0
.L1:
    lda.b world_frames_passed
    beq .L1
    stz.b world_frames_passed
    lda.b #$28
    sta.b world_loop_count_1
.L2:
    sep #$20
    lda.b #$02
    sta.w BGMODE
    lda.w map_number_with_flags
    cmp.b #$02
    beq .L3
    lda.b #$03
    bra .L4
.L3:
    lda.b #$83
.L4:
    sta.w CGADSUB
    rep #$20
    lda.w #$00E0
    sec
    sbc.b world_ground_lines
    sta.w VTIMEL
    sep #$20
    lda.b world_brightness
    beq .L5
    dec a
.L5:
    sta.b world_brightness
.L6:
    lda.b world_frames_passed
    beq .L6
    stz.b world_frames_passed
    dec.b world_loop_count_1
    bne .L2
    lda.b world_request_flags
    and.b #$7F
    sta.b world_request_flags
    plp
    rts

; @routine EE:18CE WorldTrenchBattleMosaic
; WHAT IT DOES: Goes over from the trench under the sea to a battle: the battle's sound, and the
; picture's pixels grow coarse, fine and coarse again.
; HOW: Writes the bytes of the table at EE:1907 to the mosaic register, one a frame, up to and with
; the $FF that ends it. $66 counts the frames of a step, of which there is one.
; WAITS: for each step, that the interrupt has counted $FA up from 0.
; Entry: nothing. Exit: nothing.
    %at($EE18CE, $EE18CE)
WorldTrenchBattleMosaic:
    php
    sep #$20
    rep #$10
    lda.b #$80
    sta.w APUIO2
    lda.b #$C1
    sta.w APUIO1
    lda.b #$18
    sta.w APUIO0
    ldx.w #$0000
    lda.b #$01
    sta.b world_loop_count_1
.L1:
    dec.b world_loop_count_1
    bne .L2
    lda.b #$01
    sta.b world_loop_count_1
    lda.l trench_battle_mosaic,x
    inx
    sta.w MOSAIC
.L2:
    cmp.b #$FF
    beq .L4
.L3:
    lda.b world_vblank_word_1
    beq .L3
    stz.b world_vblank_word_1
    bra .L1
.L4:
    plp
    rts

; @routine EE:2208 WorldWalkBattleZoom
; WHAT IT DOES: Goes over from walking on the world map to a battle: the battle's sound, and the
; view draws near, back and near again while the screen goes dark.
; HOW: The table at EE:224E has two bytes for each of 34 frames: the high byte of the ground's
; scale, and the brightness.
; WAITS: the interrupt's mark of each frame.
; Entry: nothing. Exit: nothing.
    %at($EE2208, $EE2202)
WorldWalkBattleZoom:
    phb
    php
    sep #$20
    rep #$10
    lda.b #$80
    sta.w APUIO2
    lda.b #$C1
    sta.w APUIO1
    lda.b #$18
    sta.w APUIO0
    lda.b #$03
    sta.w TM
    stz.w TS
    ldx.w #$0000
.L1:
    lda.l walk_battle_zoom,x
    sta.b world_scale+1
    lda.l walk_battle_zoom+1,x
    sta.w INIDISP
    phx
    jsr.w WorldGroundMatrixLevel
    rep #$10
    plx
    sep #$20
.L2:
    lda.b world_frames_passed
    beq .L2
    stz.b world_frames_passed
    inx
    inx
    cpx.w #$0044
    bne .L1
    plp
    plb
    rts

; @routine EE:2292 WorldWalkFadeOut
; WHAT IT DOES: Fades the walking view out.
; HOW: Two steps of brightness a frame, until it is 0.
; WAITS: the interrupt's mark of each frame.
; Entry: nothing. Exit: nothing.
    %at($EE2292, $EE228C)
WorldWalkFadeOut:
    php
    phb
    sep #$20
    tdc
    pha
    plb
.L1:
    lda.b world_brightness
    beq .L2
    dec a
    beq .L2
    dec a
.L2:
    sta.b world_brightness
.L3:
    lda.b world_frames_passed
    beq .L3
    stz.b world_frames_passed
    lda.b world_brightness
    bne .L1
    lda.b world_request_flags
    and.b #$7F
    sta.b world_request_flags
    plb
    plp
    rts

; @routine EE:22B6 WorldWalkFadeOutSlow
; WHAT IT DOES: Fades the walking view out at half the speed.
; HOW: One step of brightness a frame, until it is 0.
; WAITS: the interrupt's mark of each frame.
; Entry: nothing. Exit: nothing.
    %at($EE22B6, $EE22B0)
WorldWalkFadeOutSlow:
    php
    phb
    sep #$20
    tdc
    pha
    plb
.L1:
    lda.b world_brightness
    beq .L2
    dec a
.L2:
    sta.b world_brightness
.L3:
    lda.b world_frames_passed
    beq .L3
    stz.b world_frames_passed
    lda.b world_brightness
    bne .L1
    lda.b world_request_flags
    and.b #$7F
    sta.b world_request_flags
    plb
    plp
    rts

; @routine EE:22D7 WorldFlightFadeOut
; WHAT IT DOES: Fades the flying view out.
; HOW: Two steps of brightness a frame, until it is 0; the picture's settings are written again
; each frame, as the flight itself does.
; WAITS: the interrupt's mark of each frame.
; Entry: nothing. Exit: nothing.
    %at($EE22D7, $EE22D1)
WorldFlightFadeOut:
    php
    phb
    sep #$20
    lda.b #$00
    pha
    plb
.L1:
    lda.b world_frames_passed
    beq .L1
    stz.b world_frames_passed
.L2:
    sep #$20
    lda.b #$02
    sta.w BGMODE
    lda.w map_number_with_flags
    cmp.b #$02
    beq .L3
    lda.b #$03
    bra .L4
.L3:
    lda.b #$83
.L4:
    sta.w CGADSUB
    rep #$20
    lda.w #$00E0
    sec
    sbc.b world_ground_lines
    sta.w VTIMEL
    sep #$20
    lda.b world_brightness
    beq .L5
    dec a
    beq .L5
    dec a
.L5:
    sta.b world_brightness
.L6:
    lda.b world_frames_passed
    beq .L6
    stz.b world_frames_passed
    lda.b world_brightness
    bne .L2
    lda.b world_request_flags
    and.b #$7F
    sta.b world_request_flags
    plb
    plp
    rts
