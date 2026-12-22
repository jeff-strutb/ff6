; The ride through the tunnel: the loop that runs it.

; @routine EE:04B1 WorldTunnelRideLoop
; WHAT IT DOES: Runs the ride through the tunnel from start to end, with the battles on the way.
; HOW: The tunnel is a picture drawn anew by the program for each frame and shown on a turning
; layer. Sprites are cleared, the screen timer is set, only the first layer is shown, and the
; interrupts go on. Each turn reads the buttons, takes a step of the ride and draws the tunnel.
; Bit 1 of $11F6 means a battle: a mosaic, direct page aside, the battle, then either the way
; out for bit 0 of $1DD1 or the ride set up again, which goes on where it was. $19 not 0 is the
; end, once the picture is dark.
; WAITS: for the vertical blank before the picture is switched on; each turn until four frames
; have been counted at $FA.
; Entry: the tunnel's pictures loaded. Exit: nothing.
    %at($EE04B1, $EE04B1)
WorldTunnelRideLoop:
    sep #$20
    rep #$10
    jsr.w WorldSpritesHide
    jsr.w WorldSpriteSizesMap
    lda.b #$0F
    sta.b world_brightness_wanted
    stz.b world_brightness
    stz.b world_frames_passed
    lda.w world_flags
    and.b #$FD
    sta.w world_flags
    lda.b #$D0
    sta.w VTIMEL
    stz.w VTIMEH
    lda.b #$40
    sta.w HTIMEL
    stz.w HTIMEH
    cmp.w TIMEUP
    lda.b #$01
    sta.w TM
    stz.w TS
    sep #$20
.L1:
    cmp.w RDNMI
    lda.w HVBJOY
    bit.b #$80
    beq .L1
    lda.b #$00
    sta.w INIDISP
    lda.b #$B1
    sta.w NMITIMEN
    cli
.L2:
    sep #$20
    jsl MenuDoorButtonsRead
    jsr.w WorldTrenchStep
    jsr.w WorldTunnelDraw
    lda.w world_flags
    bit.b #$02
    beq .L4
    jsr.w WorldTrenchBattleMosaic
    sep #$20
    jsr.w WorldKeepDirectPage
    lda.b #$80
    sta.w INIDISP
    stz.w NMITIMEN
    stz.w HDMAEN
    sei
    php
    phb
    jsl BattleDoorFight
    plb
    plp
    lda.b #$80
    sta.w INIDISP
    stz.w NMITIMEN
    stz.w HDMAEN
    sei
    lda.w battle_flags+8
    bit.b #$01
    beq .L3
    jmp.w WorldLeaveAfterDefeat
.L3:
    jmp.w WorldTunnelRideSetUp
.L4:
    lda.b world_leave_asked
    beq .L5
    lda.b world_brightness
    bne .L5
    jmp.w WorldTunnelRideLeave
.L5:
    sep #$20
.L6:
    lda.b world_vblank_word_1
    cmp.b #$04
    bcc .L6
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
    jmp.w .L2
