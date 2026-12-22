; The march through the snow under the credits: its preparation and its steps.

; @routine F0:5813 CutsceneMarchSetUp
; WHAT IT DOES: Prepares the march.
; HOW: Registers, the picture mode, the scene's song at full volume, the program's variables, empty video
; memory, empty task list, then the graphics.
; WAITS: as the sound request does.
; Entry: nothing. Exit: nothing.
    %cut_at($F05813, $F057C7)
CutsceneMarchSetUp:
    jsr.w CutsceneScreenSetup
    jsr.w CutsceneMarchPicture
    lda.b #$FF
    sta.l bank0(sound_operand_2)
    lda.b #$10
    sta.l bank0(sound_command)
    lda.b #$04
    sta.l bank0(sound_operand_1)
    jsl SoundDoorRequest
    jsr.w CutsceneVariablesClear
    jsr.w CutsceneVideoClear
    jsr.w CutsceneTasksClear
    jsr.w CutsceneGroundLoad
    rts

; @routine F0:583C CutsceneMarchPicture
; WHAT IT DOES: Sets the picture registers for the march.
; HOW: Mode 7 for the ground, and the places of maps and tiles for the lines in another mode above it,
; which the line by line transfers switch to.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %cut_at($F0583C, $F057F0)
CutsceneMarchPicture:
    phb
    lda.b #$00
    pha
    plb
    lda.b #$03
    sta.w OBSEL
    ldx.b zero_word
    stx.w OAMADDL
    lda.b #$07
    sta.w BGMODE
    lda.b #$78
    sta.w BG1SC
    lda.b #$7C
    sta.w BG2SC
    lda.b #$74
    sta.w BG3SC
    sta.w BG4SC
    lda.b #$22
    sta.w BG12NBA
    lda.b #$77
    sta.w BG34NBA
    tdc
    sta.w M7SEL
    plb
    rts

; @routine F0:58B5 CutsceneMarchStart
; WHAT IT DOES: First step of the march: ground, sky and the three walkers come up out of the dark.
; HOW: Sets the scene's variables and the line by line transfers, has the world map code in bank EE work out
; the ground's slant and copies that to the scene's own tables. Ten rows of colours go black and nine are
; faded in. Then the tasks: the walkers' bobbing, six sprite tasks for the pieces of each walker, the snow,
; the ground's motion and one per walker for its place. One frame passes at the lowest brightness before the
; full one.
; WAITS: for a vertical blank.
; Entry: nothing. Exit: nothing.
    %cut_at($F058B5, $F05869)
CutsceneMarchStart:
    jsr.w CutsceneMarchVariables
    jsr.w CutsceneMarchTransfers
    phb
    lda.b #$00
    pha
    plb
    jsl WorldDoorLowMemoryAside
    jsl WorldDoorGroundStraight
    plb
    jsr.w CutsceneMarchSlantTables
    jsr.w CutsceneTasksClear
    ldx.w #$3100
    ldy.w #ver($7465,$73F1)
    jsr.w CutscenePaletteCopy
    ldx.w #$3120
    ldy.w #ver($7465,$73F1)
    jsr.w CutscenePaletteCopy
    ldx.w #$3160
    ldy.w #ver($7465,$73F1)
    jsr.w CutscenePaletteCopy
    ldx.w #$3180
    ldy.w #ver($7465,$73F1)
    jsr.w CutscenePaletteCopy
    ldx.w #$31A0
    ldy.w #ver($7465,$73F1)
    jsr.w CutscenePaletteCopy
    ldx.w #$3000
    ldy.w #ver($7465,$73F1)
    jsr.w CutscenePaletteCopy
    ldx.w #$3020
    ldy.w #ver($7465,$73F1)
    jsr.w CutscenePaletteCopy
    ldx.w #$3040
    ldy.w #ver($7465,$73F1)
    jsr.w CutscenePaletteCopy
    ldx.w #$3060
    ldy.w #ver($7465,$73F1)
    jsr.w CutscenePaletteCopy
    ldx.w #$30E0
    ldy.w #ver($7465,$73F1)
    jsr.w CutscenePaletteCopy
    lda.b #$68
    sta.b march_walker_x
    lda.b #$48
    sta.b march_walker_x+1
    lda.b #$78
    sta.b march_walker_x+2
    lda.b #$C0
    sta.b march_walker_y
    lda.b #$80
    sta.b march_walker_y+1
    lda.b #$90
    sta.b march_walker_y+2
    stz.b cutscene_layer2_scroll_x
    stz.b cutscene_layer2_scroll_x+1
    ldy.w #$0038
    sty.b cutscene_layer2_scroll_y
    stz.b walkers_across
    stz.b walkers_down
    lda.b #$00
    ldy.w #lo16(CutsceneWalkerBobTask)
    jsr.w CutsceneTaskStart
    tdc
    jsr.w CutsceneWalkerPieces
    lda.b #$01
    jsr.w CutsceneWalkerPieces
    lda.b #$02
    jsr.w CutsceneWalkerPieces
    ldx.w #$3120
    ldy.w #ver($6490,$643B)
    lda.b #$01
    jsr.w CutsceneFadeStart
    ldx.w #$3160
    ldy.w #ver($6490,$643B)
    lda.b #$02
    jsr.w CutsceneFadeStart
    ldx.w #$3180
    ldy.w #ver($6490,$643B)
    lda.b #$04
    jsr.w CutsceneFadeStart
    ldx.w #$31A0
    ldy.w #ver($6490,$643B)
    lda.b #$06
    jsr.w CutsceneFadeStart
    ldx.w #$3100
    ldy.w #ver($6470,$641B)
    lda.b #$03
    jsr.w CutsceneFadeStart
    ldx.w #$3020
    ldy.w #ver($6410,$63BB)
    lda.b #$02
    jsr.w CutsceneFadeStart
    ldx.w #$3040
    ldy.w #ver($6430,$63DB)
    lda.b #$02
    jsr.w CutsceneFadeStart
    ldx.w #$3060
    ldy.w #ver($6450,$63FB)
    lda.b #$02
    jsr.w CutsceneFadeStart
    ldx.w #$30E0
    ldy.w #ver($7C43,$7C05)
    lda.b #$04
    jsr.w CutsceneFadeStart
    lda.b #$00
    ldy.w #lo16(CutsceneSnowTask)
    jsr.w CutsceneTaskStart
    lda.b #$00
    ldy.w #lo16(CutsceneGroundTask)
    jsr.w CutsceneTaskStart
    lda.b #$00
    ldy.w #lo16(CutsceneWalkerDriftTask)
    jsr.w CutsceneTaskStart
    tdc
    sta.w cutscene_task_work+1,x
    lda.b #$01
    sta.w cutscene_task_wait,x
    lda.b #$5A
    sta.w cutscene_task_work,x
    rep #$20
    lda.w #$FFA0
    sta.w cutscene_task_speed_y,x
    sep #$20
    lda.b #$00
    ldy.w #lo16(CutsceneWalkerDriftTask)
    jsr.w CutsceneTaskStart
    lda.b #$01
    sta.w cutscene_task_work+1,x
    lda.b #$0A
    sta.w cutscene_task_wait,x
    lda.b #$28
    sta.w cutscene_task_work,x
    rep #$20
    lda.w #$FF60
    sta.w cutscene_task_speed_y,x
    sep #$20
    lda.b #$00
    ldy.w #lo16(CutsceneWalkerDriftTask)
    jsr.w CutsceneTaskStart
    lda.b #$02
    sta.w cutscene_task_work+1,x
    lda.b #$07
    sta.w cutscene_task_wait,x
    lda.b #$2D
    sta.w cutscene_task_work,x
    rep #$20
    lda.w #$FF80
    sta.w cutscene_task_speed_y,x
    sep #$20
    inc.b cutscene_step
    lda.b #$01
    sta.b cutscene_brightness
    jsr.w CutsceneFrameWait
    ldy.w #ver($00CA,$0142)
    sty.b cutscene_countdown
    lda.b #$0F
    sta.b cutscene_brightness
    rts

; @routine F0:5A4C CutsceneMarchCredits
; WHAT IT DOES: Second step: starts the credits and the flicker of one row of colours, and holds the
; ground's centre each frame.
; HOW: Waits out the first step's countdown, then gives the credits 3300 frames, 3060 in the Japanese
; version.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %cut_at($F05A4C, $F05A00)
CutsceneMarchCredits:
    ldy.b cutscene_countdown
    bne .L1
    inc.b cutscene_step
    ldy.w #ver($0CE4,$0BF4)
    sty.b cutscene_countdown
    lda.b #$00
    ldy.w #lo16(CutsceneCreditsTask)
    jsr.w CutsceneTaskStart
    jsr.w CutsceneFlickerStart
.L1:
    jsr.w CutsceneMarchCentre
    rts

; @routine F0:5A66 CutsceneMarchWait
; WHAT IT DOES: Third step: waits until the credits are over, holding the ground's centre each frame.
; HOW: Goes to the last step when the countdown is 0.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %cut_at($F05A66, $F05A1A)
CutsceneMarchWait:
    ldy.b cutscene_countdown
    bne .L1
    inc.b cutscene_step
.L1:
    jsr.w CutsceneMarchCentre
    rts

; @routine F0:5A70 CutsceneMarchEnd
; WHAT IT DOES: Last step: ends the scene and notes that no button cut it short.
; HOW: $FF as the step ends the loop; $0200 becomes 0.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %cut_at($F05A70, $F05A24)
CutsceneMarchEnd:
    lda.b #$FF
    sta.b cutscene_step
    tdc
    sta.w menu_request
    rts

; @routine F0:5A79 CutsceneMarchCentre
; WHAT IT DOES: Gives the picture chip the centre the ground is slanted around.
; HOW: Each register takes its low byte, then its high one.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %cut_at($F05A79, $F05A2D)
CutsceneMarchCentre:
    lda.b mode7_centre_x
    sta.l M7X
    lda.b mode7_centre_x+1
    sta.l M7X
    lda.b mode7_centre_y
    sta.l M7Y
    lda.b mode7_centre_y+1
    sta.l M7Y
    rts

; @routine F0:5B5D CutsceneMarchTransfers
; WHAT IT DOES: Sets the march's layers and its six line by line transfers.
; HOW: Layers 1 to 3 and the sprites on the main screen, layer 2 on the second, no fixed colour. Channel 2
; drives the fixed colour, 3 the picture mode, 4 the colour mathematics, 5 the text layer's scroll across,
; 6 and 7 the four numbers of the ground's slant, through pointers. Their lists are in the program's own
; data. $31 turns the channels on at the next vertical blank.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %cut_at($F05B5D, $F05B11)
CutsceneMarchTransfers:
    phb
    lda.b #$00
    pha
    plb
    lda.b #$17
    sta.w TM
    lda.b #$02
    sta.w TS
    lda.b #$E0
    sta.w COLDATA
    stz.w DMAP2
    lda.b #$32
    sta.w BBAD2
    ldy.w #ver($5C23,$5BD7)
    sty.w A1T2L
    lda.b #$7E
    sta.w A1B2
    sta.w DASB2
    stz.w DMAP3
    lda.b #$05
    sta.w BBAD3
    ldy.w #ver($5C40,$5BF4)
    sty.w A1T3L
    lda.b #$7E
    sta.w A1B3
    sta.w DASB3
    lda.b #$01
    sta.w DMAP4
    lda.b #$30
    sta.w BBAD4
    ldy.w #ver($5C0E,$5BC2)
    sty.w A1T4L
    lda.b #$7E
    sta.w A1B4
    sta.w DASB4
    sta.w A1B5
    sta.w DASB5
    lda.b #$02
    sta.w DMAP5
    lda.b #$11
    sta.w BBAD5
    ldy.w #ver($5C01,$5BB5)
    sty.w A1T5L
    lda.b #$43
    sta.w DMAP6
    lda.b #$1B
    sta.w BBAD6
    ldy.w #ver($5C15,$5BC9)
    sty.w A1T6L
    lda.b #$7E
    sta.w A1B6
    sta.w DASB6
    lda.b #$43
    sta.w DMAP7
    lda.b #$1D
    sta.w BBAD7
    ldy.w #ver($5C1C,$5BD0)
    sty.w A1T7L
    lda.b #$7E
    sta.w A1B7
    sta.w DASB7
    lda.b #$FC
    tsb.b cutscene_line_channels
    plb
    rts

; @routine F0:5C45 CutsceneMarchSlantTables
; WHAT IT DOES: Puts the ground's slant, one set of numbers a line, in the order the transfers read it.
; HOW: The world map code leaves four tables of 224 words. The first two are laced into $3D00, the other two
; into $4080.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %cut_at($F05C45, $F05BF9)
CutsceneMarchSlantTables:
    tdc
    tax
    tay
    rep #$20
.L1:
    lda.w cutscene_sprites,x
    sta.w cutscene_layer1_lines,y
    lda.w world_matrix_c,x
    sta.w cutscene_layer2_lines,y
    iny
    iny
    lda.w cutscene_sprites+448,x
    sta.w cutscene_layer1_lines,y
    lda.w world_matrix_d,x
    sta.w cutscene_layer2_lines,y
    iny
    iny
    inx
    inx
    cpx.w #$01C0
    bne .L1
    sep #$20
    rts

; @routine F0:5C70 CutsceneMarchVariables
; WHAT IT DOES: Sets the march's starting numbers.
; HOW: The ground's centre at 256 across and 128 down, layer 1's scroll at 128 across; at $72 to $90 what the
; world map code in bank EE works out the slant from; the credits' map empty, and the vertical blank sends
; its 640 bytes to $7440 of video memory every frame.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %cut_at($F05C70, $F05C24)
CutsceneMarchVariables:
    ldy.w #$0100
    sty.b mode7_centre_x
    ldy.w #$0080
    sty.b mode7_centre_y
    sty.b cutscene_layer1_scroll_x
    tdc
    tay
    sty.b cutscene_layer1_scroll_y
    stz.b world_direction_fraction
    stz.b world_heading
    stz.b world_heading+1
    ldy.w #$00E0
    sty.b world_ground_lines
    ldy.w #$4000
    sty.b world_scale
    ldy.w #$0000
    sty.b world_distance_first
    ldy.w #$FFFF
    sty.b world_distance_last
    jsr.w CutsceneMarchClearText
    ldy.w #$7440
    sty.b cutscene_send_vram
    ldy.w #$4400
    sty.b cutscene_send_from
    lda.b #$7E
    sta.b cutscene_send_from+2
    ldy.w #$0280
    sty.b cutscene_send_size
    rts

; @routine F0:5CB1 CutsceneMarchClearText
; WHAT IT DOES: Empties the credits' map.
; HOW: 640 bytes of 0 at $4400: ten rows of 32 cells.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %cut_at($F05CB1, $F05C65)
CutsceneMarchClearText:
    tdc
    tax
.L1:
    stz.w cutscene_layer3_lines,x
    inx
    cpx.w #$0280
    bne .L1
    rts
