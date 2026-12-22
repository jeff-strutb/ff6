; The battle's vertical blank interrupt and what hangs on it.

; @routine C1:050C BattleGfxDrawNameAndNumber
; WHAT IT DOES: Writes the tiles of one party member's name and of the number at $6178,
; which the interrupt shows next frame.
; HOW: The name is the one of the member whose menu is open, copied from the drawn party
; window; its letters move to another copy of the font by a fixed step, and $15 is an
; empty tile. The number is split by taking off 100 and 10. The US version leaves a
; zero in front out, and a zero ten even after a hundred; the Japanese one writes all
; three figures.
; WAITS: no.
; Entry: nothing. Exit: the last value used.
    %at($C1050C, $C1050C)
BattleGfxDrawNameAndNumber:
    tdc
    tax
    lda.w menu_member
.L1:
    cmp.w party_window_order,x
    beq .L2
    inx
    cpx.w #$0004
    bne .L1
    tdc
    tax
.L2:
    lda.l name_rows,x
    tax
    tdc
    tay
.L3:
    lda.w drawn_party_both_hp,x
    cmp.b #$15
    beq .L4
    clc
if !JP == 0
    adc.b #$54
else
    adc.b #$B5
endif
.L4:
    sta.w name_line_tiles,y
    iny
    iny
    inx
    inx
    cpy.w #$000E
    bne .L3
    stz.b battle_nmi_scratch_11
    stz.b battle_nmi_scratch_11+1
    lda.w cost_shown
.L5:
    sec
    sbc.b #$64
    bcc .L6
    inc.b battle_nmi_scratch_11
    bra .L5
.L6:
    clc
    adc.b #$64
.L7:
    sec
    sbc.b #$0A
    bcc .L8
    inc.b battle_nmi_scratch_11+1
    bra .L7
.L8:
    clc
    adc.b #$12
    sta.w number_line_tiles+4
if !JP == 0
    lda.b #$02
    sta.w number_line_tiles+5
    sta.w number_line_tiles+3
    sta.w number_line_tiles+1
endif
    lda.b battle_nmi_scratch_11+1
    clc
    adc.b #$08
    sta.w number_line_tiles+2
    lda.b battle_nmi_scratch_11
    clc
    adc.b #$08
    sta.w number_line_tiles
if !JP == 0
    cmp.b #$08
    bne .L9
    lda.b #$FF
else
    lda.b #$02
endif
if !JP == 0
    sta.w number_line_tiles
else
    sta.w number_line_tiles+5
endif
if !JP == 0
    stz.w number_line_tiles+1
.L9:
    lda.b battle_nmi_scratch_11+1
    bne .L10
    lda.b #$FF
    sta.w number_line_tiles+2
else
    sta.w number_line_tiles+3
endif
if !JP == 0
    stz.w number_line_tiles+3
else
    sta.w number_line_tiles+1
endif
.L10:
    rts

; @routine C1:0996 BattleGfxPauseByStart
; WHAT IT DOES: Pauses the battle and lets it go on when Start is pressed.
; HOW: $62AB is the pause; the sound program is told with command $F5, 1 to hold and 0
; to go on. A new pause is refused while a sound command is under way or while $EC0F
; (or, in the US version, $628A) is set.
; WAITS: no.
; Entry: nothing. Exit: true if the interrupt is to leave the battle's picture alone.
    %at($C10996, $C1097E)
BattleGfxPauseByStart:
    lda.w battle_paused
    beq .L1
    lda.w sound_command_busy
    bne .L2
    lda.b battle_pad_new+1
    cmp.b #$10
    bne .L2
    stz.w battle_paused
    tdc
    sta.l APUIO1
    lda.b #$F5
    sta.l APUIO0
    bra .L2
if !JP == 0
.L1:
    lda.w pause_forbidden
else
.L1:
    lda.w sound_command_busy
endif
    bne .L3
if !JP == 0
    lda.w sound_command_busy
else
    lda.w pause_held_off
endif
    bne .L3
if !JP == 0
    lda.w pause_held_off
    bne .L3
endif
    lda.b battle_pad_new+1
    cmp.b #$10
    bne .L3
    lda.b #$01
    sta.w battle_paused
    sta.l APUIO1
    lda.b #$F5
    sta.l APUIO0
.L2:
    sec
    rts
.L3:
    clc
    rts

; @routine C1:0B73 BattleGfxCountFrame
; WHAT IT DOES: The small work of every frame: whether the party tries to run, the frame
; count, and the word to the waiting program that the frame has passed.
; HOW: $2F45 is 1 while L and R are both held, unless this battle forbids it or the
; display holds the battle still. Clearing $0047 lets the frame step go on.
; WAITS: no.
; Entry: carry, which the opening effect's routine gets. Exit: nothing.
    %at($C10B73, $C10B56)
BattleGfxCountFrame:
    stz.w party_runs
    jsl BattleGfxOpenPictureStep
    lda.w battle_song_options
    and.b #$01
    ora.w running_forbidden
    ora.w battle_held
    bne .L1
    lda.b battle_pad_bare
    and.b #$30
    cmp.b #$30
    bne .L1
    inc.w party_runs
.L1:
    ldx.b battle_clock
    inx
    stx.b battle_clock
    jsl BattleGfxDrawTimer
    stz.b battle_frame_wait
    lda.w battle_paused
    bne .L2
    jsl FieldDoorTimers
.L2:
    rts

; @routine C1:0BA7 BattleGfxFrameInterrupt
; WHAT IT DOES: The battle's vertical blank interrupt: sends the finished frame to the
; picture hardware, then builds the next one.
; HOW: Transfers, HDMA, mode 7 and brightness come first, in the blank. Then, unless
; the battle is paused, the sprites, positions, menus, sound and frame count. The
; shaking and the colours come last, paused or not. $0046 keeps it from running inside
; itself when a frame's work takes longer than a frame. All registers are saved, and the
; direct page and data bank are set for the battle.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C10BA7, $C10B8A)
BattleGfxFrameInterrupt:
    php
    rep #$30
    pha
    phx
    phy
    phb
    phd
    ldx.w #$0000
    phx
    pld
    tdc
    sep #$20
    lda.l RDNMI
    lda.b battle_nmi_busy
    beq .L1
    jmp.w .L12
.L1:
    inc.b battle_nmi_busy
    jsr.w BattleGfxSendFrame
    lda.b #$7E
    pha
    plb
    jsr.w BattleGfxSendScreenRows
    jsr.w BattleGfxSendWindowRows
    jsr.w BattleGfxSendListRow
    jsr.w BattleGfxSendAnimationPicture
    jsr.w BattleGfxSendTileStrip
    jsr.w BattleGfxSendWaitingPiece
    jsl BattleGfxSendCrumblePart
    lda.w battle_timer_flags
    and.b #$40
    beq .L2
    rep #$20
    lda.w #$78E4
    sta.l VMADDL
    lda.w battle_timer_tiles
    sta.l VMDATAL
    lda.w battle_timer_tiles+2
    sta.l VMDATAL
    lda.w battle_timer_tiles+4
    sta.l VMDATAL
    lda.w battle_timer_tiles+6
    sta.l VMDATAL
    lda.w battle_timer_tiles+8
    sta.l VMDATAL
    tdc
    sep #$20
.L2:
    jsr.w BattleGfxLoadHdma3And5
    jsr.w BattleGfxLoadHdma6
    jsr.w BattleGfxLoadHdma7
    jsr.w BattleGfxPickScrollTables
    lda.w mode7_values
    sta.l M7A
    lda.w mode7_values+1
    sta.l M7A
    lda.w mode7_values+2
    sta.l M7B
    lda.w mode7_values+3
    sta.l M7B
    lda.w mode7_values+4
    sta.l M7C
    lda.w mode7_values+5
    sta.l M7C
    lda.w mode7_values+6
    sta.l M7D
    lda.w mode7_values+7
    sta.l M7D
    lda.w mode7_values+8
    sta.l M7X
    lda.w mode7_values+9
    sta.l M7X
    lda.w mode7_values+10
    sta.l M7Y
    lda.w mode7_values+11
    sta.l M7Y
    rep #$20
    lda.w #$F708
    sta.l WH0
    lda.w #$00FF
    sta.l WH2
    tdc
    sep #$20
    lda.w battle_paused
    beq .L3
    lda.w battle_brightness
    lsr a
    bra .L4
.L3:
    lda.w battle_brightness
.L4:
    bne .L5
    ora.b #$80
.L5:
    sta.l INIDISP
    jsr.w BattleGfxUpdateScrollTables
    jsr.w BattleGfxPauseByStart
    bcs .L9
    lda.w menu_open
    beq .L6
    ldx.w menu_member
    lda.w menu_queue_place,x
    cmp.b #$FF
    bne .L6
    lda.b #$01
    sta.w menu_close_asked
.L6:
    jsr.w BattleGfxClearSprites
    lda.b #$08
    sta.b battle_sprite_next
    jsr.w BattleGfxRunRoulette
    jsr.w BattleGfxDrawFigures
    jsr.w BattleGfxUpdatePlaces
    jsr.w BattleGfxDrawHands
    jsr.w BattleGfxUpdatePoses
    jsr.w BattleGfxDrawNameAndNumber
    lda.w party_figures_off
    bne .L7
    jsr.w BattleGfxShowStatusColours
.L7:
    jsr.w BattleGfxWindowScrollStep
    jsr.w BattleGfxWindowMoveLines
    lda.w window_motion_fast
    beq .L8
    jsr.w BattleGfxWindowScrollStep
    jsr.w BattleGfxWindowMoveLines
    jsr.w BattleGfxWindowScrollStep
    jsr.w BattleGfxWindowMoveLines
.L8:
    jsr.w BattleGfxMenuRunStep
    jsr.w BattleGfxSendSound
    jsr.w BattleGfxCountFrame
    phb
    jsl MenuDoorPlayTime
    plb
.L9:
    tdc
    rep #$20
    lda.w battle_clock
    and.w #$000F
    tax
    lda.w screen_shake
    and.w #$00FF
    beq .L11
    cmp.w #$0080
    beq .L10
    lda.l shake_steps+1,x
    and.w #$00FF
    ora.w #$FF00
    sta.w shake_down
.L10:
    lda.l shake_steps,x
    and.w #$00FF
    ora.w #$FF00
    sta.w shake_across
.L11:
    jsl BattleGfxBackgroundFrame
    tdc
    sep #$20
    jsr.w BattleGfxReadPad
    inc.b battle_frame_count
    stz.b battle_nmi_busy
.L12:
    rep #$30
    pld
    plb
    ply
    plx
    pla
    plp
    rti
