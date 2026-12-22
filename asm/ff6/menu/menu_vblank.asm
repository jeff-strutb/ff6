; The menu's vertical blank: waiting for it, and what is sent to the screen in it.

; @routine C3:134D MenuFrameEnd
; WHAT IT DOES: Ends a frame of the menu: waits for the vertical blank and reads the buttons.
; HOW: With bit 5 of $46 set C3:8105 has its turn too. While a wait at $20 runs, the
; buttons just read are thrown away, so that nothing can be pressed during a fade.
; WAITS: for the vertical blank.
; Entry: nothing. Exit: nothing.
    %at($C3134D, $C313B8)
MenuFrameEnd:
    jsr.w MenuWaitVblank
    lda.b menu_hands_shown
    bit.b #$20
    beq .L1
    jsr.w MenuListSlide
.L1:
    jsl MenuPadsRead
    lda.b menu_wait_frames
    beq .L2
    tdc
    tay
    sty.b menu_buttons_new
    sty.b menu_buttons_repeating
.L2:
    rts

; @routine C3:1368 MenuWaitVblank
; WHAT IT DOES: Waits for the vertical blank, in which the frame's work is sent, then sets the brightness,
; the table channels and the mosaic for the next picture.
; HOW: Turns the interrupt and the pads' own reading on and marks $24; the interrupt clears it
; when it is done. The processor's other interrupts are let in only while it waits.
; WAITS: for the vertical blank interrupt to clear $24.
; Entry: nothing. Exit: nothing.
    %at($C31368, $C313D3)
MenuWaitVblank:
    lda.b #$81
    sta.w NMITIMEN
    sta.b menu_frame_ready
    cli
.L1:
    lda.b menu_frame_ready
    bne .L1
    sei
    lda.b menu_brightness
    sta.w INIDISP
    lda.b menu_table_channels
    sta.w HDMAEN
    lda.b menu_mosaic
    sta.w MOSAIC
    stz.b menu_sound_this_frame
    rts

; @routine C3:1387 MenuVblankInterrupt
; WHAT IT DOES: The menu's vertical blank interrupt: sends the frame to the screen if one is ready, and
; lets the wait timer, the event timers and the play time run on.
; HOW: Saves and restores every register. $24 says that the main program waits, so that a frame
; is ready; without it nothing is sent and the wait at $20 stands still. The interrupt's
; acknowledge at $4210 is read before the data bank is set, so with work RAM as the data bank it
; reads $7E:4210 instead of the register; the hardware clears the mark itself at the picture's start.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C31387, $C313F2)
MenuVblankInterrupt:
    php
    rep #$30
    pha
    phx
    phy
    phb
    phd
    sep #$20
    lda.w menu_layer1_map+2503
    lda.b #$00
    pha
    plb
    ldx.w #$0000
    phx
    pld
    lda.b menu_frame_ready
    beq .L1
    jsr.w MenuVblankSend
    rep #$20
    inc.b ending_scene_frame
    sep #$20
    ldy.b menu_wait_frames
    beq .L1
    dey
    sty.b menu_wait_frames
.L1:
    jsl FieldDoorTimers
    jsl MenuPlayTimeFrame
    inc.b menu_blank_count
    tdc
    sta.b menu_frame_ready
    rep #$30
    pld
    plb
    ply
    plx
    pla
    plp
    rti

; @routine C3:13C7 MenuEmptyInterrupt
; WHAT IT DOES: The menu's other interrupt, which does nothing.
; HOW: A bare return.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C313C7, $C31432)
MenuEmptyInterrupt:
    rti

; @routine C3:13C8 MenuPlayTimeFrame
; WHAT IT DOES: Lets the play time go on by one frame; it stops at 99 hours 59 minutes.
; HOW: 60 frames make a second at $021E, then minutes and hours carry on up. At 99:59 the
; seconds are held at 0.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C313C8, $C31433)
MenuPlayTimeFrame:
    lda.w play_time_frames
    cmp.b #$3C
    beq .L1
    bra .L4
.L1:
    stz.w play_time_frames
    lda.w play_time_seconds
    cmp.b #$3B
    beq .L2
    inc.w play_time_seconds
    bra .L4
.L2:
    stz.w play_time_seconds
    lda.w play_time_minutes
    cmp.b #$3B
    beq .L3
    inc.w play_time_minutes
    bra .L4
.L3:
    stz.w play_time_minutes
    lda.w play_time_hours
    cmp.b #$63
    beq .L4
    inc.w play_time_hours
.L4:
    lda.w play_time_hours
    cmp.b #$63
    bne .L5
    lda.w play_time_minutes
    cmp.b #$3B
    bne .L5
    stz.w play_time_seconds
.L5:
    inc.w play_time_frames
    tdc
    rtl

; @routine C3:1412 MenuVblankSend
; WHAT IT DOES: Sends a whole frame to the screen: scrolling, sprites, colours and up to two blocks of
; video memory.
; HOW: Stops all transfers, then writes the three layers' places, each low byte first, and calls
; the senders one by one.
; WAITS: no; called with the screen off or in the vertical blank.
; Entry: nothing. Exit: nothing.
    %at($C31412, $C3147D)
MenuVblankSend:
    stz.w HDMAEN
    stz.w MDMAEN
    lda.b menu_layer1_across
    sta.w BG1HOFS
    lda.b menu_layer1_across+1
    sta.w BG1HOFS
    lda.b menu_layer1_down
    sta.w BG1VOFS
    lda.b menu_layer1_down+1
    sta.w BG1VOFS
    lda.b menu_layer2_across
    sta.w BG2HOFS
    lda.b menu_layer2_across+1
    sta.w BG2HOFS
    lda.b menu_layer2_down
    sta.w BG2VOFS
    lda.b menu_layer2_down+1
    sta.w BG2VOFS
    lda.b menu_layer3_across
    sta.w BG3HOFS
    lda.b menu_layer3_across+1
    sta.w BG3HOFS
    lda.b menu_layer3_down
    sta.w BG3VOFS
    lda.b menu_layer3_down+1
    sta.w BG3VOFS
    jsr.w EndingMatrixSend
    jsr.w MenuSendSprites
    jsr.w MenuSendColours
    jsr.w MenuSendVideoFirst
    jmp.w MenuSendVideoSecond

; @routine C3:1463 MenuSendSprites
; WHAT IT DOES: Sends the sprite list at $0300 to the screen.
; HOW: A transfer of all 544 bytes from the first sprite on.
; WAITS: no; called with the screen off or in the vertical blank.
; Entry: nothing. Exit: 0, the word at $00.
    %at($C31463, $C314CE)
MenuSendSprites:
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

; @routine C3:1488 MenuSendVideoFirst
; WHAT IT DOES: Sends the first block of video memory a frame asks for.
; HOW: $14 is where it goes in video memory, $16 to $18 where it is, $12 how many bytes. It
; is sent every frame, asked for anew or not.
; WAITS: no; called with the screen off or in the vertical blank.
; Entry: nothing. Exit: nothing.
    %at($C31488, $C314F3)
MenuSendVideoFirst:
    ldy.b menu_send_first_to
    sty.w VMADDL
    lda.b #$01
    sta.w DMAP0
    lda.b #$18
    sta.w BBAD0
    ldy.b menu_send_first_from
    sty.w A1T0L
    lda.b menu_send_first_from+2
    sta.w A1B0
    ldy.b menu_send_first_size
    sty.w DAS0L
    lda.b #$01
    sta.w MDMAEN
    rts

; @routine C3:14AC MenuSendVideoSecond
; WHAT IT DOES: Sends the second block of video memory, if there is one.
; HOW: As the first, with $1B, $1D to $1F and $19. A place of 0 means that there is none.
; WAITS: no; called with the screen off or in the vertical blank.
; Entry: nothing. Exit: nothing.
    %at($C314AC, $C31517)
MenuSendVideoSecond:
    ldy.b menu_send_second_to
    beq .L1
    sty.w VMADDL
    lda.b #$01
    sta.w DMAP0
    lda.b #$18
    sta.w BBAD0
    ldy.b menu_send_second_from
    sty.w A1T0L
    lda.b menu_send_second_from+2
    sta.w A1B0
    ldy.b menu_send_second_size
    sty.w DAS0L
    lda.b #$01
    sta.w MDMAEN
.L1:
    rts

; @routine C3:14D2 MenuSendColours
; WHAT IT DOES: Sends all 256 colours from $7E:3049, if bit 0 of $45 allows it.
; HOW: A transfer of 512 bytes from the first colour on.
; WAITS: no; called with the screen off or in the vertical blank.
; Entry: nothing. Exit: nothing.
    %at($C314D2, $C3153D)
MenuSendColours:
    lda.b menu_mode_flags
    bit.b #$01
    beq .L1
    lda.b zero_word
    sta.w CGADD
    lda.b #$02
    sta.w DMAP0
    lda.b #$22
    sta.w BBAD0
    ldy.w #$3049
    sty.w A1T0L
    lda.b #$7E
    sta.w A1B0
    ldy.w #$0200
    sty.w DAS0L
    lda.b #$01
    sta.w MDMAEN
.L1:
    rts
