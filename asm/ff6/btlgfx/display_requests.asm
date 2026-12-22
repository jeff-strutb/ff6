; What the battle program asks of the battle display: one numbered request each.

; @routine C1:0000 BattleGfxRequest
; WHAT IT DOES: The door through which the battle program asks the display for something.
; HOW: The request's number picks one of fourteen routines from the table at C1:0008.
; WAITS: as the request does.
; Entry: the request's number. Exit: what the request hands back.
    %at($C10000, $C10000)
BattleGfxRequest:
    pha
    tdc
    pla
    asl a
    tax
    jmp.w (BattleGfxRequestTable,x)

; @routine C1:0024 BattleGfxRequestReadMenuQueue
; WHAT IT DOES: Request 13: tells what stands at one of the four places of the queue of
; party members waiting for their command menu.
; HOW: Reads $4001 at the place $0010 names.
; WAITS: no.
; Entry: the high byte of A, always 0, goes into the index; $0010 the place.
; Exit: nothing; the value read (a member, $FF for an empty place) goes unused.
    %at($C10024, $C10024)
BattleGfxRequestReadMenuQueue:
    lda.b display_scratch_1
    and.b #$03
    tax
    lda.w menu_queue_place,x
    rtl

; @routine C1:002D BattleGfxRequestClearScene
; WHAT IT DOES: Request 12: empties the battle scene. The menus are closed, the party
; is taken off, the scene is faded and the sprite records are cleared.
; HOW: With background $35 on screen the song is faded out first. $6285 at $80 starts
; the screen's shaking (the frame interrupt reads it), the raised flags keep new menus
; and pauses away, and 190 bytes from $6178 on are zeroed at the end.
; WAITS: until the menus are closed, and for the frames the fade takes.
; Entry: the high byte of A is passed on. Exit: 0.
    %at($C1002D, $C1002D)
BattleGfxRequestClearScene:
    lda.w battle_background_shown
    cmp.b #$35
    bne .L1
    inc.w sound_command_busy
    lda.b #$81
    sta.w sound_command
    lda.b #$80
    sta.w sound_operand_1
    stz.w sound_operand_2
    jsl SoundDoorRequest
    stz.w sound_command_busy
.L1:
    lda.b #$80
    sta.w screen_shake
    inc.w battle_held
    inc.w pause_held_off
    inc.w running_forbidden
    jsr.w BattleGfxCloseMenus
    jsl BattleGfxSaveCursors
    jsr.w BattleGfxAddLayer2ToFigures
    tdc
    jsr.w BattleGfxSetPartyPriority
    jsr.w BattleGfxPartyToBlack
    tdc
    tax
.L2:
    stz.w cost_shown,x
    inx
    cpx.w #$00BE
    bne .L2
    rtl

; @routine C1:00AB BattleGfxRequestTakeQueuedItem
; WHAT IT DOES: Request 10: puts the item changes that wait in the queue at $602D into
; the battle inventory.
; HOW: A door to C1:4442, which does the work.
; WAITS: no.
; Entry: A is passed on. Exit: what C1:4442 hands back.
    %at($C100AB, $C100AB)
BattleGfxRequestTakeQueuedItem:
    jsr.w BattleGfxTakeItemChanges
    rtl

; @routine C1:00AF BattleGfxRequestShutDown
; WHAT IT DOES: Request 9: ends the battle display. The song is faded, the screen goes
; dark step by step, and interrupts and DMA are switched off.
; HOW: The song is left alone when the battle is one that keeps it (bit 7 of $2F4B or
; bit 3 of $11E4) and no tune was started after the fighting ($6284). The brightness at
; $E9F9 goes down one step a frame.
; WAITS: one frame for each step of brightness.
; Entry: the high byte of A is passed on. Exit: $6B, the last value stored.
    %at($C100AF, $C100AF)
BattleGfxRequestShutDown:
    lda.w battle_song_options
    bmi .L1
    lda.w battle_request_flags
    and.b #$08
    beq .L2
.L1:
    lda.w win_tune_started
    beq .L3
.L2:
    inc.w sound_command_busy
    lda.b #$81
    sta.w sound_command
    lda.b #$10
    sta.w sound_operand_1
    stz.w sound_operand_2
    jsl SoundDoorRequest
    stz.w sound_command_busy
.L3:
    lda.w battle_brightness
    beq .L5
.L4:
    lda.b #$01
    jsr.w BattleGfxWaitFrames
    dec.w battle_brightness
    bne .L4
.L5:
    jsl BattleGfxSaveCursors
    tdc
    pha
    plb
    stz.w NMITIMEN
    stz.w MDMAEN
    stz.w HDMAEN
    lda.b #$80
    sta.w INIDISP
    lda.b #$6B
    sta.w vblank_jump
    sta.w timer_jump
    sei
    rtl

; @routine C1:0105 BattleGfxCloseMenus
; WHAT IT DOES: Empties the queue of members waiting for a command menu and lets frames
; go by until the menu that is open has closed.
; HOW: Frame after frame until $7BCA is 0; the queue is emptied again each time.
; WAITS: for the open menu to close, at least one frame.
; Entry: A is passed on. Exit: nothing.
    %at($C10105, $C10105)
BattleGfxCloseMenus:
    ldx.w #$FFFF
    stx.w menu_queue_place
    stx.w menu_queue_place+2
    jsr.w BattleGfxFrameStep
    lda.w menu_open
    bne BattleGfxCloseMenus
    rts

; @routine C1:0117 BattleGfxRequestAfterWin
; WHAT IT DOES: Request 8: the display's part once a battle is won: menus closed, the
; enemy window brought up to date, the tune started and a short display script run.
; HOW: Bit 1 of $2F49 leaves the tune and script out. Bit 3 of $11E4 leaves out the
; tune alone. The script is the five bytes at C1:016B.
; WAITS: until the menus are closed, two frames, and the script's run.
; Entry: A is passed on. Exit: what the script's runner hands back, or 2 without it.
    %at($C10117, $C10117)
BattleGfxRequestAfterWin:
    inc.w pause_held_off
    inc.w running_forbidden
    jsr.w BattleGfxCloseMenus
    jsl BattleGfxRequestUpdateEnemyWindow
    lda.w battle_options
    and.b #$02
    bne .L3
    tdc
    tax
.L1:
    lda.l script_after_win,x
    sta.w display_script,x
    inx
    cpx.w #$0005
    bne .L1
    jsr.w BattleGfxFrameStep
    jsr.w BattleGfxFrameStep
    lda.w battle_request_flags
    and.b #$08
    bne .L2
    inc.w sound_command_busy
    inc.w win_tune_started
    lda.b #$10
    sta.w sound_command
    lda.b #$2F
    sta.w sound_operand_1
    lda.b #$FF
    sta.w sound_operand_2
    jsl SoundDoorRequest
    stz.w sound_command_busy
.L2:
    inc.w after_win_begun
    jsl BattleGfxRunDisplayScript
.L3:
    rtl

; @routine C1:0170 BattleGfxRequestNothing
; WHAT IT DOES: Request 7: nothing.
; HOW: Returns at once.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C10170, $C10170)
BattleGfxRequestNothing:
    rtl

; @routine C1:0171 BattleGfxRequestRedrawMenu
; WHAT IT DOES: Request 11: draws the command menu again if it is open for the member
; the battle program names.
; HOW: Compares $0010 with the member whose menu is open, draws, and asks for the
; window's transfer ($7BBB).
; WAITS: no.
; Entry: the high byte of A is passed on; $0010 the member.
; Exit: what the last thing done left in A.
    %at($C10171, $C10171)
BattleGfxRequestRedrawMenu:
    lda.w menu_open
    beq .L1
    lda.b display_scratch_1
    cmp.w menu_member
    bne .L1
    jsr.w BattleGfxLayoutPartyMap
    jsr.w BattleGfxDrawCommandWindow
    inc.w window_send_asked
.L1:
    rtl

; @routine C1:0187 BattleGfxRedrawEnemyWindow
; WHAT IT DOES: Draws the enemy window again and shows it.
; HOW: Draws, asks for the transfer, lets a frame go by and remembers the lists drawn.
; WAITS: one frame.
; Entry: nothing. Exit: the last byte remembered.
    %at($C10187, $C10187)
BattleGfxRedrawEnemyWindow:
    jsr.w BattleGfxDrawEnemyNames
    jsr.w BattleGfxLayoutPartyMap
    inc.w window_send_asked
    jsr.w BattleGfxFrameStep
    jsr.w BattleGfxRememberEnemyWindow
    rtl

; @routine C1:0197 BattleGfxRequestUpdateEnemyWindow
; WHAT IT DOES: Request 6: draws the enemy window again if its lists have changed since
; it was last drawn.
; HOW: Compares the 16 bytes at $200D with the copy at $EBFF. While a command menu is
; open nothing is drawn; the difference stays, so a later call does it.
; WAITS: one frame if it draws.
; Entry: nothing. Exit: the last byte looked at.
    %at($C10197, $C10197)
BattleGfxRequestUpdateEnemyWindow:
    tdc
    tax
.L1:
    lda.w enemy_window_monsters,x
    cmp.w enemy_window_drawn,x
    bne .L2
    inx
    cpx.w #$0010
    bne .L1
    rtl
.L2:
    lda.w menu_open
    bne .L3
    jsr.w BattleGfxDrawEnemyNames
    jsr.w BattleGfxLayoutPartyMap
    inc.w window_send_asked
    jsr.w BattleGfxFrameStep
    jsr.w BattleGfxRememberEnemyWindow
.L3:
    rtl

; @routine C1:01BD BattleGfxRememberEnemyWindow
; WHAT IT DOES: Remembers what the enemy window was drawn from.
; HOW: Copies the 16 bytes at $200D to $EBFF.
; WAITS: no.
; Entry: nothing. Exit: the last byte copied.
    %at($C101BD, $C101BD)
BattleGfxRememberEnemyWindow:
    tdc
    tax
.L1:
    lda.w enemy_window_monsters,x
    sta.w enemy_window_drawn,x
    inx
    cpx.w #$0010
    bne .L1
    rts

; @routine C1:01CC BattleGfxRequestQueueItem
; WHAT IT DOES: Request 5: puts one item change, a five byte inventory entry, into the
; queue the menus take them from.
; HOW: The entry at $2E72 goes to $602D, a ring of 16; $64DA counts the entries put in.
; WAITS: no.
; Entry: the high byte of A, always 0, goes into the index. Exit: the entry's last byte.
    %at($C101CC, $C101CC)
BattleGfxRequestQueueItem:
    lda.w item_queue_put
    and.b #$0F
    sta.b display_scratch_1
    asl a
    asl a
    clc
    adc.b display_scratch_1
    tax
    tdc
    tay
.L1:
    lda.w item_change_entry,y
    sta.w item_change_queue,x
    inx
    iny
    cpy.w #$0005
    bne .L1
    inc.w item_queue_put
    rtl

; @routine C1:01EC BattleGfxRequestStart
; WHAT IT DOES: Request 0: sets up the whole battle display and shows the first frame.
; HOW: Screen registers, then everything the display keeps, one frame step, and the
; table of places the target cursor goes by.
; WAITS: for the opening of the scene and one frame.
; Entry: nothing. Exit: what C1:9579 hands back.
    %at($C101EC, $C101EC)
BattleGfxRequestStart:
    jsl BattleGfxStartDisplay
    jsr.w BattleGfxSetUpBattle
    jsl BattleGfxFrameStepFull
    jsr.w BattleGfxOrderByDepth
    rtl

; The jump table of BattleGfxRequest.
    %at($C10008, $C10008)
BattleGfxRequestTable:
    dw lo16(BattleGfxRequestStart)
    dw lo16(BattleGfxFrameStepFull)
    dw lo16(BattleGfxRequestQueueMenu)
    dw lo16(BattleGfxRequestDropMenu)
    dw lo16(BattleGfxRunDisplayScript)
    dw lo16(BattleGfxRequestQueueItem)
    dw lo16(BattleGfxRequestUpdateEnemyWindow)
    dw lo16(BattleGfxRequestNothing)
    dw lo16(BattleGfxRequestAfterWin)
    dw lo16(BattleGfxRequestShutDown)
    dw lo16(BattleGfxRequestTakeQueuedItem)
    dw lo16(BattleGfxRequestRedrawMenu)
    dw lo16(BattleGfxRequestClearScene)
    dw lo16(BattleGfxRequestReadMenuQueue)
