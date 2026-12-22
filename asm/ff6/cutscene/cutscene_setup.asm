; Putting the screen, the variables, video memory and the scroll tables in order for a cutscene.

; @routine F0:7711 CutsceneScreenSetup
; WHAT IT DOES: Clears the screen's and the processor's registers and makes the settings that all
; cutscenes begin with.
; HOW: Registers that take two bytes are written twice. Then mode 1 with the maps at $0000 (four
; screens), $1000 and $1800, tiles at $3000 and $2000, sprites at $6000; all layers and the sprites on
; the main screen, the third layer on the subscreen, which is added to the second at half strength.
; WAITS: no.
; Entry: the screen is off. Exit: nothing.
    %cut_at($F07711, $F0769D)
CutsceneScreenSetup:
    phb
    lda.b #$00
    pha
    plb
    tdc
    tay
    sty.w WMADDL
    sty.w OAMADDL
    sta.w OAMDATA
    sta.w OAMDATA
    sta.w MOSAIC
    sta.w HDMAEN
    sta.w MDMAEN
    sta.w BG1HOFS
    sta.w BG1HOFS
    sta.w BG1VOFS
    sta.w BG1VOFS
    sta.w BG2HOFS
    sta.w BG2HOFS
    sta.w BG2VOFS
    sta.w BG2VOFS
    sta.w BG3HOFS
    sta.w BG3HOFS
    sta.w BG3VOFS
    sta.w BG3VOFS
    sta.w BG4HOFS
    sta.w BG4HOFS
    sta.w BG4VOFS
    sta.w BG4VOFS
    sty.w VMADDL
    sty.w VMDATAL
    sta.w M7SEL
    sta.w CGADD
    sta.w CGDATA
    sta.w CGDATA
    sta.w W12SEL
    sta.w W34SEL
    sta.w WOBJSEL
    sta.w WH0
    sta.w WH2
    sta.w WH1
    sta.w WH3
    sta.w WBGLOG
    sta.w WOBJLOG
    sta.w TMW
    sta.w TSW
    sta.w SETINI
    sta.w NMITIMEN
    sta.w WRMPYA
    sta.w WRMPYB
    sta.w WRDIVL
    sta.w WRDIVL
    sta.w WRDIVH
    sta.w WRDIVB
    sta.w HTIMEL
    sta.w HTIMEL
    sta.w HTIMEH
    sta.w VTIMEL
    sta.w VTIMEL
    sta.w VTIMEH
    sta.w MDMAEN
    sta.w HDMAEN
    lda.b #$63
    sta.w OBSEL
    ldx.b zero_word
    stx.w OAMADDL
    lda.b #$01
    sta.w BGMODE
    lda.b #$03
    sta.w BG1SC
    lda.b #$11
    sta.w BG2SC
    lda.b #$19
    sta.w BG3SC
    sta.w BG4SC
    lda.b #$23
    sta.w BG12NBA
    lda.b #$22
    sta.w BG34NBA
    lda.b #$80
    sta.w VMAIN
    lda.b #$FF
    sta.w WRIO
    lda.b #$7E
    sta.w WMADDH
    lda.b #$1F
    sta.w TM
    lda.b #$04
    sta.w TS
    lda.b #$02
    sta.w CGWSEL
    lda.b #$42
    sta.w CGADSUB
    lda.b #$E0
    sta.w COLDATA
    plb
    rts

; @routine F0:7815 CutsceneVariablesClear
; WHAT IT DOES: Clears the cutscene program's variables and its scroll tables.
; HOW: Scroll, timer, pads, step, brightness and the rest go to 0; no block waits to be sent to video
; memory ($10 is $FFFF), and such a block's bank is $7E.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %cut_at($F07815, $F077A1)
CutsceneVariablesClear:
    tdc
    tay
    sty.b cutscene_layer1_scroll_x
    sty.b cutscene_layer1_scroll_y
    sty.b cutscene_layer2_scroll_x
    sty.b cutscene_layer2_scroll_y
    sty.b cutscene_layer3_scroll_x
    sty.b cutscene_layer3_scroll_y
    sty.b cutscene_countdown
    sty.b cutscene_pad_held
    sty.b cutscene_pad_pressed
    sty.b cutscene_pad_before
    sta.b cutscene_task_signals
    sta.b cutscene_frame_count
    sta.b cutscene_step
    sta.b cutscene_cleared_byte
    sta.b cutscene_frame_ready
    sta.b cutscene_line_channels
    sta.b cutscene_brightness
    sta.b title_flash_count
    sty.b cutscene_send_from
    sty.b cutscene_send_size
    lda.b #$7E
    sta.b cutscene_send_from+2
    ldy.w #$FFFF
    sty.b cutscene_send_vram
    jsr.w CutsceneLineTablesClear
    jsr.w CutsceneFirstLayerLines
    rts

; @routine F0:784F CutsceneVideoClear
; WHAT IT DOES: Fills all 64 KB of video memory with zeros.
; HOW: Word by word through the port.
; WAITS: no.
; Entry: the screen is off. Exit: nothing.
    %cut_at($F0784F, $F077DB)
CutsceneVideoClear:
    rep #$20
    tdc
    sta.l VMADDL
    tay
.L1:
    sta.l VMDATAL
    iny
    cpy.w #$8000
    bne .L1
    sep #$20
    rts

; @routine F0:7864 CutsceneLineTablesClear
; WHAT IT DOES: Clears the tables that hold each line's scroll for the three layers.
; HOW: Three tables of 224 lines, a word across and a word down for each, from $3D00 on.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %cut_at($F07864, $F077F0)
CutsceneLineTablesClear:
    tdc
    tax
.L1:
    stz.w cutscene_layer1_lines,x
    inx
    cpx.w #$0A80
    bne .L1
    rts

; @routine F0:7870 CutsceneFirstLayerLines
; WHAT IT DOES: Sets the first layer's scroll for each line: how far down for the whole picture, and
; a band of lines moved one screen across.
; HOW: $011F down for all 224 lines; $0100 across for 65 lines from line 63 on (49 in the Japanese
; version, which also has 8 lines from line 104 on with nothing down).
; WAITS: no.
; Entry: the tables are cleared. Exit: nothing.
    %cut_at($F07870, $F077FC)
CutsceneFirstLayerLines:
    rep #$20
    tdc
    tax
    lda.w #$011F
.L1:
    sta.w cutscene_layer1_lines+2,x
    inx
    inx
    inx
    inx
    cpx.w #$0380
    bne .L1
    tdc
    tax
if !JP
.J1:
    sta.w cutscene_layer1_lines+418,x
    inx
    inx
    inx
    inx
    cpx.w #$0020
    bne .J1
    tdc
    tax
endif
    lda.w #$0100
.L2:
    sta.w cutscene_layer1_lines+252,x
    inx
    inx
    inx
    inx
    cpx.w #ver($0104,$00C4)
    bne .L2
    sep #$20
    rts

; @routine F0:7897 CutsceneLineScrollOn
; WHAT IT DOES: Sets three channels up that scroll the three layers line by line.
; HOW: Channels 2 to 4 write a layer's two scroll registers, each twice, at every line, from the
; tables at $3D00, $4080 and $4400 by way of the short lists at F0:78E4. The channels are
; marked at $31 and start with the next frame.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %cut_at($F07897, $F07831)
CutsceneLineScrollOn:
    phb
    lda.b #$00
    pha
    plb
    lda.b #$43
    sta.w DMAP2
    sta.w DMAP3
    sta.w DMAP4
    lda.b #$7E
    sta.w A1B2
    sta.w A1B3
    sta.w A1B4
    lda.b #$7E
    sta.w DASB2
    sta.w DASB3
    sta.w DASB4
    lda.b #$0D
    sta.w BBAD2
    ldy.w #ver($78E4,$787E)
    sty.w A1T2L
    lda.b #$0F
    sta.w BBAD3
    ldy.w #ver($78EB,$7885)
    sty.w A1T3L
    lda.b #$11
    sta.w BBAD4
    ldy.w #ver($78F2,$788C)
    sty.w A1T4L
    lda.b #$1C
    tsb.b cutscene_line_channels
    plb
    rts
