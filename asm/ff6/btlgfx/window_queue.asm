; The queue of window commands: one is at work each frame until it passes the turn on.

; @routine C1:43DF BattleGfxFinishCommandMenu
; WHAT IT DOES: Window command $22: the command menu is closed; settles whose turn at the
; menu is next.
; HOW: $7BCC says how the menu was left. 0: the member's order is given and he leaves the
; queue. 2: back to the member before, that is the last in the queue. Anything else: on to
; the next, the member goes to the end. Then the menu counts as closed and the enemy
; window is brought up to date.
; WAITS: a frame when the enemy window has changed.
; Entry: nothing. Exit: A as the enemy window's update left it.
    %at($C143DF, $C143BA)
BattleGfxFinishCommandMenu:
    ldx.w menu_member
    lda.w menu_left_how
    bne .L1
    lda.b #$FF
    bra .L7
.L1:
    cmp.b #$02
    bne .L6
    tdc
    tax
.L2:
    lda.w menu_queue_place,x
    cmp.b #$FF
    beq .L3
    inc.w menu_queue_place,x
.L3:
    inx
    cpx.w #$0004
    bne .L2
    tdc
    tax
    stz.b display_scratch_1
    stx.b display_scratch_2
.L4:
    lda.w menu_queue_place,x
    cmp.b #$FF
    beq .L5
    cmp.b display_scratch_1
    bcc .L5
    sta.b display_scratch_1
    stx.b display_scratch_2
.L5:
    inx
    cpx.w #$0004
    bne .L4
    ldx.b display_scratch_2
    tdc
    bra .L7
.L6:
    lda.b #$04
.L7:
    sta.b display_scratch_3
    lda.w menu_queue_place,x
    cmp.b #$FF
    beq .L8
    lda.b display_scratch_3
    sta.w menu_queue_place,x
.L8:
    stz.w battle_menu_open
    stz.w menu_open
    stz.w menu_left_how
    jsr.w BattleGfxNextWindowCommand
    jsl BattleGfxRequestUpdateEnemyWindow
    rts

; @routine C1:4501 BattleGfxWindowCommandStep
; WHAT IT DOES: Runs the present window command, once a frame.
; HOW: Nothing happens while a drawn window is on its way to video memory. Then the
; command at $7BF0 picks its routine from the table at C1:4514, with $0010 cleared, which
; means opening to the motion planners. A command goes on until it writes another over
; itself or closes up the queue.
; WAITS: as the command does.
; Entry: the high byte of A, always 0, goes into the index. Exit: A as the command left it.
    %at($C14501, $C144DC)
BattleGfxWindowCommandStep:
    lda.w window_send_asked
    bne .L1
    ldx.b zero_word
    stx.b display_scratch_1
    lda.w menu_jobs
    asl a
    tax
    jmp.w (BattleGfxWindowCommandTable,x)
.L1:
    rts

; @routine C1:4513 BattleGfxWindowCommandNone
; WHAT IT DOES: Window command 0, and three numbers without use: nothing.
; HOW: Returns.
; WAITS: no.
; Entry: nothing. Exit: nothing; A is kept.
    %at($C14513, $C144EE)
BattleGfxWindowCommandNone:
    rts

; @routine C1:50C5 BattleGfxWindowCommandResetMap
; WHAT IT DOES: Window command $1F: makes the side windows' map like the main one again.
; HOW: Copies it and goes on to the next command.
; WAITS: no.
; Entry: nothing. Exit: 0.
    %at($C150C5, $C150AC)
BattleGfxWindowCommandResetMap:
    jsr.w BattleGfxResetSideMap
    jmp.w BattleGfxNextWindowCommand

; @routine C1:50CB BattleGfxWaitWindowThenParty
; WHAT IT DOES: Window command 1: waits until the window stands open, then lets the party
; window be kept up to date again.
; HOW: Looks each frame at the two flags of the motion.
; WAITS: no; it is asked again each frame.
; Entry: the high byte of A is kept while it waits. Exit: the flags, or 0.
    %at($C150CB, $C150B2)
BattleGfxWaitWindowThenParty:
    lda.w window_scroll_moving
    ora.w window_outline_moving
    bne .L1
    stz.w party_window_held
    jsr.w BattleGfxNextWindowCommand
.L1:
    rts

; @routine C1:50DA BattleGfxWaitWindow
; WHAT IT DOES: Window command 2: waits until the window has stopped moving.
; HOW: Looks each frame at the two flags of the motion.
; WAITS: no; it is asked again each frame.
; Entry: the high byte of A is kept while it waits. Exit: the flags, or 0.
    %at($C150DA, $C150C1)
BattleGfxWaitWindow:
    lda.w window_scroll_moving
    ora.w window_outline_moving
    bne .L1
    jsr.w BattleGfxNextWindowCommand
.L1:
    rts

; @routine C1:50E6 BattleGfxNextWindowCommand
; WHAT IT DOES: Goes on to the next window command. As command $10 it just drops itself.
; HOW: Moves the 15 waiting commands one place up and puts 0 in at the end.
; WAITS: no.
; Entry: nothing. Exit: the last byte moved, 0.
    %at($C150E6, $C150CD)
BattleGfxNextWindowCommand:
    tdc
    tax
    sta.w menu_jobs+15
.L1:
    lda.w menu_jobs+1,x
    sta.w menu_jobs,x
    inx
    cpx.w #$000F
    bne .L1
    rts

; @routine C1:521D BattleGfxShowCommandFrame
; WHAT IT DOES: Window command $29: has the frame shown that the member's command window
; needs.
; HOW: Asks for one of three ready screen maps: 3 for the other kind of menu, 1 for the
; short command setting, 2 for the usual one.
; WAITS: no.
; Entry: nothing. Exit: 0.
    %at($C1521D, $C15204)
BattleGfxShowCommandFrame:
    ldx.w menu_member
    lda.w menu_kind,x
    bne BattleGfxShowOtherFrame
    lda.w command_menu_short
    beq BattleGfxShowUsualFrame
    lda.b #$01
    sta.w ready_map_asked
    jmp.w BattleGfxNextWindowCommand

; @routine C1:5232 BattleGfxShowUsualFrame
; WHAT IT DOES: Window command $2A: has the usual command window's frame shown.
; HOW: Asks for ready screen map 2.
; WAITS: no.
; Entry: nothing. Exit: 0.
    %at($C15232, $C15219)
BattleGfxShowUsualFrame:
    lda.b #$02
    sta.w ready_map_asked
    jmp.w BattleGfxNextWindowCommand

; @routine C1:523A BattleGfxShowOtherFrame
; WHAT IT DOES: Has the frame of the other kind of command window shown.
; HOW: Asks for ready screen map 3.
; WAITS: no.
; Entry: nothing. Exit: 0.
    %at($C1523A, $C15221)
BattleGfxShowOtherFrame:
    lda.b #$03
    sta.w ready_map_asked
    jmp.w BattleGfxNextWindowCommand

; The jump table of BattleGfxWindowCommandStep.
    %at($C14514, $C144EF)
BattleGfxWindowCommandTable:
    dw lo16(BattleGfxWindowCommandNone)
    dw lo16(BattleGfxWaitWindowThenParty)
    dw lo16(BattleGfxWaitWindow)
    dw lo16(BattleGfxOpenCommandWindow)
    dw lo16(BattleGfxOpenSlotWindow)
    dw lo16(BattleGfxCloseCommandWindow)
    dw lo16(BattleGfxCloseSlotWindow)
    dw lo16(BattleGfxOpenListWindow)
    dw lo16(BattleGfxCloseListWindow)
    dw lo16(BattleGfxOpenHandsWindow)
    dw lo16(BattleGfxCloseHandsWindow)
    dw lo16(BattleGfxOpenMagicWindow)
    dw lo16(BattleGfxCloseListWindow)
    dw lo16(BattleGfxOpenCostWindow)
    dw lo16(BattleGfxCloseCostWindow)
    dw lo16(BattleGfxWindowCommandNone)
    dw lo16(BattleGfxNextWindowCommand)
    dw lo16(BattleGfxOpenMagicWindow)
    dw lo16(BattleGfxCloseListWindow)
    dw lo16(BattleGfxOpenListWindow)
    dw lo16(BattleGfxCloseListWindow)
    dw lo16(BattleGfxOpenListWindow)
    dw lo16(BattleGfxCloseListWindow)
    dw lo16(BattleGfxOpenRowWindow)
    dw lo16(BattleGfxCloseSideWindow)
    dw lo16(BattleGfxOpenDefendWindow)
    dw lo16(BattleGfxCloseSideWindow)
    dw lo16(BattleGfxOpenListWindow)
    dw lo16(BattleGfxCloseListWindow)
    dw lo16(BattleGfxOpenListWindow)
    dw lo16(BattleGfxCloseListWindow)
    dw lo16(BattleGfxWindowCommandResetMap)
    dw lo16(BattleGfxOpenListWindow)
    dw lo16(BattleGfxCloseListWindow)
    dw lo16(BattleGfxFinishCommandMenu)
    dw lo16(BattleGfxWindowCommandNone)
    dw lo16(BattleGfxWindowCommandNone)
    dw lo16(BattleGfxOpenTechWindow)
    dw lo16(BattleGfxCloseTechWindow)
    dw lo16(BattleGfxOpenDialogueWindow)
    dw lo16(BattleGfxCloseDialogueWindow)
    dw lo16(BattleGfxShowCommandFrame)
    dw lo16(BattleGfxShowUsualFrame)
    dw lo16(BattleGfxOpenConditionsWindow)
    dw lo16(BattleGfxCloseConditionsWindow)
