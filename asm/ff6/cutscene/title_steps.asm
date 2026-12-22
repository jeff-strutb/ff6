; The title scene, step by step: the palettes, the countdowns and the tasks each step starts.

; @routine F0:507F CutsceneTitleSetUp
; WHAT IT DOES: Prepares the title scene.
; HOW: Registers, the scene's song at volume 0, the program's variables, empty video memory, empty task
; list, then the graphics.
; WAITS: as the sound request does.
; Entry: nothing. Exit: nothing.
    %cut_at($F0507F, $F0507C)
CutsceneTitleSetUp:
    jsr.w CutsceneScreenSetup
    tdc
    jsr.w CutsceneTitleSong
    jsr.w CutsceneVariablesClear
    jsr.w CutsceneVideoClear
    jsr.w CutsceneTasksClear
    jsr.w CutsceneTitleGraphics
    rts

; @routine F0:5093 CutsceneTitleSong
; WHAT IT DOES: Asks for the title's song at a volume.
; HOW: Command $10 to the sound program, song 2.
; WAITS: as the sound request does.
; Entry: the volume. Exit: nothing.
    %cut_at($F05093, $F05090)
CutsceneTitleSong:
    sta.l bank0(sound_operand_2)
    lda.b #$10
    sta.l bank0(sound_command)
    lda.b #$02
    sta.l bank0(sound_operand_1)
    jsl SoundDoorRequest
    rts

if !JP == 0
; @routine F0:5155 CutsceneNoticeStart
; WHAT IT DOES: First step of the US version's page before the title: two sprite texts come up out of
; the dark and stay for five seconds.
; HOW: Three rows of colours go black and are faded in; layer 1 is scrolled a screen aside. 300 frames.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %cut_at($F05155, $F05155)
CutsceneNoticeStart:
    jsr.w CutsceneTitleShowTexts
    ldx.w #$3000
    ldy.w #$7465
    jsr.w CutscenePaletteCopy
    ldx.w #$3020
    ldy.w #$7465
    jsr.w CutscenePaletteCopy
    ldx.w #$3120
    ldy.w #$7465
    jsr.w CutscenePaletteCopy
    ldx.w #$3120
    ldy.w #$7B43
    lda.b #$01
    jsr.w CutsceneFadeStart
    ldx.w #$3000
    ldy.w #$7445
    lda.b #$01
    jsr.w CutsceneFadeStart
    ldx.w #$3020
    ldy.w #$5135
    lda.b #$01
    jsr.w CutsceneFadeStart
    ldy.w #$0100
    sty.b cutscene_layer1_scroll_x
    ldy.w #$012C
    sty.b cutscene_countdown
    inc.b cutscene_step
    lda.b #$0F
    sta.b cutscene_brightness
    rts
endif

if !JP == 0
; @routine F0:51A5 CutsceneNoticeWait
; WHAT IT DOES: Last step of the page before the title: ends it when the time is up.
; HOW: $FF as the step ends the loop.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %cut_at($F051A5, $F051A5)
CutsceneNoticeWait:
    ldy.b cutscene_countdown
    bne .L1
    lda.b #$FF
    sta.b cutscene_step
.L1:
    rts
endif

; @routine F0:51AE CutsceneTitleClouds
; WHAT IT DOES: First step of the title: the clouds come up out of the dark, start to roll by and are lit
; by lightning.
; HOW: Sets the rows of colours, five of them black, and fades those five in, a shade every five frames.
; One task moves the clouds, three make the lightning, each on a row of its own. 60 frames.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %cut_at($F051AE, $F050F4)
CutsceneTitleClouds:
    ldx.w #ver($3120,$3100)
    ldy.w #ver($7B63,$73D1)
    jsr.w CutscenePaletteCopy
    ldx.w #ver($3140,$3120)
    ldy.w #ver($7B43,$7B25)
    jsr.w CutscenePaletteCopy
    ldx.w #ver($3000,$3140)
    ldy.w #ver($7465,$7B05)
    jsr.w CutscenePaletteCopy
if !JP
    ldx.w #$3000
    ldy.w #$73F1
    jsr.w CutscenePaletteCopy
endif
    ldx.w #$3020
    ldy.w #ver($7BC3,$7B85)
    jsr.w CutscenePaletteCopy
    ldx.w #$30C0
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
    ldx.w #$30A0
    ldy.w #ver($7465,$73F1)
    jsr.w CutscenePaletteCopy
    ldx.w #$30C0
    ldy.w #ver($7C03,$7BC5)
    lda.b #$04
    jsr.w CutsceneFadeStart
    ldx.w #$3040
    ldy.w #ver($7C23,$7BE5)
    lda.b #$04
    jsr.w CutsceneFadeStart
    ldx.w #$3060
    ldy.w #ver($7C23,$7BE5)
    lda.b #$04
    jsr.w CutsceneFadeStart
    ldx.w #$30E0
    ldy.w #ver($7C43,$7C05)
    lda.b #$04
    jsr.w CutsceneFadeStart
    ldx.w #$30A0
    ldy.w #ver($7BE3,$7BA5)
    lda.b #$04
    jsr.w CutsceneFadeStart
    lda.b #$01
    ldy.w #lo16(CutsceneCloudTask)
    jsr.w CutsceneTaskStart
    ldy.w #$003C
    sty.b cutscene_countdown
    inc.b cutscene_step
    lda.b #$0F
    sta.b cutscene_brightness
    lda.b #$01
    ldy.w #lo16(CutsceneLightningTask)
    jsr.w CutsceneTaskStart
    rep #$20
    lda.w #$3040
    sta.w cutscene_task_speed_x+1,x
    sep #$20
    lda.b #$01
    ldy.w #lo16(CutsceneLightningTask)
    jsr.w CutsceneTaskStart
    rep #$20
    lda.w #$3060
    sta.w cutscene_task_speed_x+1,x
    sep #$20
    lda.b #$01
    ldy.w #lo16(CutsceneLightningTask)
    jsr.w CutsceneTaskStart
    rep #$20
    lda.w #$30C0
    sta.w cutscene_task_speed_x+1,x
    sep #$20
    rts

; @routine F0:5280 CutsceneTitleMusic
; WHAT IT DOES: Second step: starts the music at full volume, then leaves the clouds alone for 18 seconds.
; HOW: The song playing is set to none first, or the request for the same song would do nothing. 1091
; frames.
; WAITS: as the sound request does.
; Entry: nothing. Exit: nothing.
    %cut_at($F05280, $F051CF)
CutsceneTitleMusic:
    ldy.b cutscene_countdown
    bne .L1
    inc.b cutscene_step
    ldy.w #$0443
    sty.b cutscene_countdown
    lda.b #$FF
    sta.l bank0(sound_playing_song)
    lda.b #$FF
    jsr.w CutsceneTitleSong
.L1:
    rts

; @routine F0:5297 CutsceneTitleWavesOn
; WHAT IT DOES: Third step: turns on the scrolling line by line for the logo and the two layers behind it.
; HOW: Sets up its three transfers, one for each layer. The Japanese version also starts a task that sends
; a piece of the map, a cell more each frame. 30 frames.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %cut_at($F05297, $F051E6)
CutsceneTitleWavesOn:
    ldy.b cutscene_countdown
    bne .L1
    jsr.w CutsceneLineScrollOn
if !JP
    lda.b #$00
    ldy.w #lo16(CutsceneWaveSideTask)
    jsr.w CutsceneTaskStart
endif
    ldy.w #$001E
    sty.b cutscene_countdown
    inc.b cutscene_step
.L1:
    rts

; @routine F0:52A6 CutsceneTitleLogo
; WHAT IT DOES: Fourth step: the logo grows up from its foot while the layers behind it wave.
; HOW: Starts the waves of layers 2 and 3 and the stretching of layer 1, and fades two rows of colours in.
; 330 frames.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %cut_at($F052A6, $F051FD)
CutsceneTitleLogo:
    ldy.b cutscene_countdown
    bne .L1
    lda.b #$00
if !JP == 0
    ldy.w #lo16(CutsceneWaveSideTask)
else
    ldy.w #lo16(CutsceneWaveSideTaskJp)
endif
    jsr.w CutsceneTaskStart
    lda.b #$00
    ldy.w #lo16(CutsceneWaveSlantTask)
    jsr.w CutsceneTaskStart
    lda.b #$00
    ldy.w #lo16(CutsceneLogoGrowTask)
    jsr.w CutsceneTaskStart
    ldx.w #$3000
    ldy.w #ver($7B83,$7B45)
    lda.b #$02
    jsr.w CutsceneFadeStart
    ldx.w #$3020
    ldy.w #ver($7BA3,$7B65)
    lda.b #$01
    jsr.w CutsceneFadeStart
    ldy.w #$014A
    sty.b cutscene_countdown
    inc.b cutscene_step
.L1:
    rts

; @routine F0:52E0 CutsceneTitleRest
; WHAT IT DOES: Fifth step: gives the finished logo four seconds. In the Japanese version the first sprite
; text comes up above it.
; HOW: 240 frames. The Japanese version has no return of its own: it runs on into the routine that shows
; the text, and its way out while waiting is that routine's return.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %cut_at($F052E0, $F05237)
CutsceneTitleRest:
    ldy.b cutscene_countdown
if !JP == 0
    bne .L1
else
    bne CutsceneTitleRestReturn
endif
    inc.b cutscene_step
    ldy.w #$00F0
    sty.b cutscene_countdown
if !JP == 0
.L1:
    rts
endif

if !JP == 0
; @routine F0:52EC CutsceneTitleTexts
; WHAT IT DOES: Sixth step of the US version: the two sprite texts come up below the logo.
; HOW: Starts them and fades their colours in, a shade every five frames. 960 frames.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %cut_at($F052EC, $F052EC)
CutsceneTitleTexts:
    ldy.b cutscene_countdown
    bne .L1
    inc.b cutscene_step
    ldy.w #$03C0
    sty.b cutscene_countdown
    jsr.w CutsceneTitleShowTexts
    ldx.w #$3120
    ldy.w #$7B43
    lda.b #$04
    jsr.w CutsceneFadeStart
.L1:
    rts
endif

; @routine F0:5306 CutsceneTitleShowTexts
; WHAT IT DOES: Shows sprite text on the title. The US version has two, side by side near the lower edge,
; and leaves their colours to the caller; the Japanese version has one near the upper edge and fades its
; colours in.
; HOW: A sprite task each, with its list of pictures and its place. The Japanese fade takes a shade every
; nine frames.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %cut_at($F05306, $F05242)
CutsceneTitleShowTexts:
    lda.b #$00
    ldy.w #lo16(CutscenePictureTask)
    jsr.w CutsceneTaskStart
    rep #$20
    lda.w #ver($7A5C,$79F6)
    sta.w cutscene_task_list,x
    sep #$20
if !JP == 0
    lda.b #$40
else
    lda.b #$38
endif
    sta.w cutscene_task_x+1,x
if !JP == 0
    lda.b #$A0
else
    lda.b #$1F
endif
    sta.w cutscene_task_y+1,x
if !JP == 0
    lda.b #$00
    ldy.w #lo16(CutscenePictureTask)
    jsr.w CutsceneTaskStart
    rep #$20
    lda.w #$7A5F
    sta.w cutscene_task_list,x
    sep #$20
    lda.b #$90
    sta.w cutscene_task_x+1,x
    lda.b #$A0
    sta.w cutscene_task_y+1,x
    rts
else
    ldx.w #$3100
    ldy.w #$7AE5
    lda.b #$08
    jsr.w CutsceneFadeStart
endif

if !JP
; @routine_jp F0:5269 CutsceneTitleRestReturn
; WHAT IT DOES: Nothing: the return at the end of the routine before it, which the fifth step uses too.
; HOW: A return alone.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %cut_at($F05269, $F05269)
CutsceneTitleRestReturn:
    rts
endif

if !JP
; @routine_jp F0:526A CutsceneTitleTextJp
; WHAT IT DOES: Sixth step of the Japanese version: the sprite text comes up below the logo.
; HOW: Starts it and fades its colours in, a shade every five frames. 960 frames.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %cut_at($F0526A, $F0526A)
CutsceneTitleTextJp:
    ldy.b cutscene_countdown
    bne .J1
    inc.b cutscene_step
    ldy.w #$03C0
    sty.b cutscene_countdown
    lda.b #$00
    ldy.w #lo16(CutscenePictureTask)
    jsr.w CutsceneTaskStart
    rep #$20
    lda.w #$79F9
    sta.w cutscene_task_list,x
    sep #$20
    lda.b #$48
    sta.w cutscene_task_x+1,x
    lda.b #$A8
    sta.w cutscene_task_y+1,x
    ldx.w #$3120
    ldy.w #$7B05
    lda.b #$04
    jsr.w CutsceneFadeStart
.J1:
    rts
endif

; @routine F0:533F CutsceneTitleFadeLogo
; WHAT IT DOES: Seventh step: the logo and the texts fade away.
; HOW: Fades their four rows to the dark colours, each at its own speed. 256 frames.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %cut_at($F0533F, $F0529D)
CutsceneTitleFadeLogo:
    ldy.b cutscene_countdown
    bne .L1
    inc.b cutscene_step
    ldy.w #$0100
    sty.b cutscene_countdown
    ldx.w #$3100
    ldy.w #ver($7B63,$7B25)
    lda.b #$02
    jsr.w CutsceneFadeStart
    ldx.w #$3120
    ldy.w #ver($7B63,$7B25)
    lda.b #$04
    jsr.w CutsceneFadeStart
    ldx.w #$3000
    ldy.w #ver($7B63,$7B25)
    lda.b #$08
    jsr.w CutsceneFadeStart
    ldx.w #$3020
    ldy.w #ver($7B63,$7B25)
    lda.b #$08
    jsr.w CutsceneFadeStart
.L1:
    rts

; @routine F0:5377 CutsceneTitleTextsOff
; WHAT IT DOES: Eighth step: takes the sprite texts away and makes one row of colours flicker.
; HOW: Bit 6 of $33 ends every sprite task that moves by itself. One frame.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %cut_at($F05377, $F052D5)
CutsceneTitleTextsOff:
    ldy.b cutscene_countdown
    bne .L1
    lda.b #$40
    tsb.b cutscene_task_signals
    inc.b cutscene_step
    ldy.w #$0001
    sty.b cutscene_countdown
    jsr.w CutsceneFlickerStart
.L1:
    rts

; @routine F0:538A CutsceneTitleWavesOff
; WHAT IT DOES: Ninth step: ends the waves, now that the logo has faded.
; HOW: Turns the line by line transfers off; $80 in $33 ends the two wave tasks. 928 frames.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %cut_at($F0538A, $F052E8)
CutsceneTitleWavesOff:
    ldy.b cutscene_countdown
    bne .L1
    inc.b cutscene_step
    stz.b cutscene_line_channels
    lda.b #$80
    sta.b cutscene_task_signals
    ldy.w #$03A0
    sty.b cutscene_countdown
.L1:
    rts

; @routine F0:539C CutsceneTitleScrollOn
; WHAT IT DOES: Tenth step: scrolls layer 1 on for as long as the countdown runs.
; HOW: A line every fourth frame. When the countdown is over the next step gets 480 frames.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %cut_at($F0539C, $F052FA)
CutsceneTitleScrollOn:
    ldy.b cutscene_countdown
    bne .L1
    ldy.w #$01E0
    sty.b cutscene_countdown
    inc.b cutscene_step
    rts
.L1:
    lda.b cutscene_frame_count
    and.b #$03
    bne .L2
    rep #$20
    inc.b cutscene_layer1_scroll_y
    sep #$20
.L2:
    rts

; @routine F0:53B5 CutsceneTitleLastWait
; WHAT IT DOES: Eleventh step: waits for the countdown.
; HOW: Goes to the last step when it is 0.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %cut_at($F053B5, $F05313)
CutsceneTitleLastWait:
    ldy.b cutscene_countdown
    bne .L1
    inc.b cutscene_step
.L1:
    rts

; @routine F0:53BC CutsceneTitleEnd
; WHAT IT DOES: Last step: ends the scene and notes that no button cut it short.
; HOW: $FF as the step ends the loop; $0200 becomes 0.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %cut_at($F053BC, $F0531A)
CutsceneTitleEnd:
    lda.b #$FF
    sta.b cutscene_step
    tdc
    sta.w menu_request
    rts
