; A cutscene's frame: the wait for the vertical blank, the pads, the interrupts and what they send.

; @routine F0:71FD CutsceneFrameWait
; WHAT IT DOES: Waits for the vertical blank in which the frame just built is sent, then takes the
; brightness and the line channels over and reads the pads.
; HOW: $17 is set as the sign that a frame is ready; the interrupt clears it. Interrupts by line
; are let through only during the wait.
; WAITS: for the vertical blank interrupt.
; Entry: nothing. Exit: nothing.
    %cut_at($F071FD, $F07189)
CutsceneFrameWait:
    lda.b #$81
    sta.l NMITIMEN
    sta.b cutscene_frame_ready
    cli
.L1:
    lda.b cutscene_frame_ready
    bne .L1
    sei
    lda.b cutscene_brightness
    sta.l INIDISP
    lda.b cutscene_line_channels
    sta.l HDMAEN
    jsr.w CutscenePadRead
    rts

; @routine F0:721B CutscenePadRead
; WHAT IT DOES: Notes the first pad's buttons: held ($04), held a frame ago ($08) and newly pressed ($06).
; HOW: New ones are found from the two readings before this one, so they come a frame late.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %cut_at($F0721B, $F071A7)
CutscenePadRead:
    rep #$20
    lda.b cutscene_pad_before
    eor.w #$FFFF
    and.b cutscene_pad_held
    sta.b cutscene_pad_pressed
    ldy.b cutscene_pad_held
    sty.b cutscene_pad_before
    lda.l JOY1L
    sta.b cutscene_pad_held
    sep #$20
    rts

; @routine F0:7233 CutsceneVblankInterrupt
; WHAT IT DOES: The cutscenes' vertical blank interrupt: sends a finished frame and counts time.
; HOW: Saves and restores every register. Only if $17 says that a frame is ready is it sent, the
; wait timer at $15 counted down to 0 and the frame counter at $18 counted up. The interrupt's
; mark is read at $4210 before the data bank is set, so with work RAM as the data bank it is $7E:4210
; that is read; the hardware clears its mark itself.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %cut_at($F07233, $F071BF)
CutsceneVblankInterrupt:
    php
    rep #$30
    pha
    phx
    phy
    phb
    phd
    sep #$20
    lda.w cutscene_layer2_lines+400
    lda.b #$00
    pha
    plb
    ldx.w #$0000
    phx
    pld
    lda.b cutscene_frame_ready
    beq .L2
    jsr.w CutsceneFrameSend
    ldy.b cutscene_countdown
    beq .L1
    dey
    sty.b cutscene_countdown
.L1:
    inc.b cutscene_frame_count
.L2:
    stz.b cutscene_frame_ready
    rep #$30
    pld
    plb
    ply
    plx
    pla
    plp
    rti

; @routine F0:7264 CutsceneEmptyInterrupt
; WHAT IT DOES: The cutscenes' other interrupt, which does nothing.
; HOW: A bare return.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %cut_at($F07264, $F071F0)
CutsceneEmptyInterrupt:
    rti

; @routine F0:7265 CutsceneFrameSend
; WHAT IT DOES: Sends a frame: the scroll of three layers, the sprites, the colours and a block of tiles.
; HOW: The channels are stopped first.
; WAITS: no.
; Entry: in the vertical blank. Exit: nothing.
    %cut_at($F07265, $F071F1)
CutsceneFrameSend:
    stz.w HDMAEN
    stz.w MDMAEN
    lda.b cutscene_layer1_scroll_x
    sta.w BG1HOFS
    lda.b cutscene_layer1_scroll_x+1
    sta.w BG1HOFS
    lda.b cutscene_layer1_scroll_y
    sta.w BG1VOFS
    lda.b cutscene_layer1_scroll_y+1
    sta.w BG1VOFS
    lda.b cutscene_layer2_scroll_x
    sta.w BG2HOFS
    lda.b cutscene_layer2_scroll_x+1
    sta.w BG2HOFS
    lda.b cutscene_layer2_scroll_y
    sta.w BG2VOFS
    lda.b cutscene_layer2_scroll_y+1
    sta.w BG2VOFS
    lda.b cutscene_layer3_scroll_x
    sta.w BG3HOFS
    lda.b cutscene_layer3_scroll_x+1
    sta.w BG3HOFS
    lda.b cutscene_layer3_scroll_y
    sta.w BG3VOFS
    lda.b cutscene_layer3_scroll_y+1
    sta.w BG3VOFS
    jsr.w CutsceneSpritesSend
    jsr.w CutsceneColoursSend
    jmp.w CutsceneTilesSend

; @routine F0:72B0 CutsceneSpritesSend
; WHAT IT DOES: Sends the sprite list at $0300 to the sprite memory.
; HOW: Channel 0, $220 bytes; bank 0 comes from the zero word at $00.
; WAITS: no.
; Entry: in the vertical blank. Exit: nothing.
    %cut_at($F072B0, $F0723C)
CutsceneSpritesSend:
    ldx.b zero_word
    stx.w OAMADDL
    txa
    sta.w A1B0
    lda.b #$02
    sta.w DMAP0
    lda.b #$04
    sta.w BBAD0
    ldy.w #$0300
    sty.w A1T0L
    ldy.w #$0220
    sty.w DAS0L
    lda.b #$01
    sta.w MDMAEN
    rts

; @routine F0:72D5 CutsceneTilesSend
; WHAT IT DOES: Sends the block that is waiting, if there is one, to video memory.
; HOW: Its place in video memory at $10, $FFFF for none; its address at $12 (three bytes); its size at
; $0E. The order stays, so the block goes again each frame until it is changed.
; WAITS: no.
; Entry: in the vertical blank. Exit: nothing.
    %cut_at($F072D5, $F07261)
CutsceneTilesSend:
    ldy.b cutscene_send_vram
    cpy.w #$FFFF
    beq .L1
    sty.w VMADDL
    lda.b #$01
    sta.w DMAP0
    lda.b #$18
    sta.w BBAD0
    ldy.b cutscene_send_from
    sty.w A1T0L
    lda.b cutscene_send_from+2
    sta.w A1B0
    ldy.b cutscene_send_size
    sty.w DAS0L
    lda.b #$01
    sta.w MDMAEN
.L1:
    rts

; @routine F0:72FE CutsceneColoursSend
; WHAT IT DOES: Sends all 256 colours from $7E:3000.
; HOW: Channel 0, $200 bytes.
; WAITS: no.
; Entry: in the vertical blank. Exit: nothing.
    %cut_at($F072FE, $F0728A)
CutsceneColoursSend:
    lda.b zero_word
    sta.w CGADD
    lda.b #$02
    sta.w DMAP0
    lda.b #$22
    sta.w BBAD0
    ldy.w #$3000
    sty.w A1T0L
    lda.b #$7E
    sta.w A1B0
    ldy.w #$0200
    sty.w DAS0L
    lda.b #$01
    sta.w MDMAEN
    rts
