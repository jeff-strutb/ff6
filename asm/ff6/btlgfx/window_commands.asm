; The window commands that open and close the battle's menu windows.

; @routine C1:456E BattleGfxCloseConditionsWindow
; WHAT IT DOES: Window command $2C: closes the window with the party's conditions.
; HOW: What shows behind it is the item list or the magic list; $ECBA, 0 or 1, picks the
; scroll for that.
; WAITS: no.
; Entry: the high byte of A is 0. Exit: 0.
    %at($C1456E, $C14549)
BattleGfxCloseConditionsWindow:
    inc.b display_scratch_1
    lda.b #$1A
    clc
    adc.w target_list_behind
    jsr.w BattleGfxPlanScrollMotion
    lda.b #$0A
    jsr.w BattleGfxPlanOutlineMotion
    jsr.w BattleGfxStartClosing
    jmp.w BattleGfxResetSideMap

; @routine C1:45FB BattleGfxOpenConditionsWindow
; WHAT IT DOES: Window command $2B: opens the window with the party's conditions, for
; choosing whom an item or a spell is for.
; HOW: Clears the text's place (text $22), draws the conditions, places the frame's
; blocks, names and hit points and gauges and sends the map to $7A00. The motion is the
; same whichever window lies behind.
; WAITS: until the map before it has been sent.
; Entry: the high byte of A is 0. Exit: 1.
    %at($C145FB, $C145B6)
BattleGfxOpenConditionsWindow:
    lda.b #$22
    jsr.w BattleGfxLoadText
    jsr.w BattleGfxDrawWindowText
    jsr.w BattleGfxDrawConditions
    lda.b #$11
    jsr.w BattleGfxPlaceTextBlock
    inc a
    jsr.w BattleGfxPlaceTextBlock
    lda.b #$02
    jsr.w BattleGfxPlaceTextBlock
    inc a
    jsr.w BattleGfxPlaceTextBlock
    lda.b #$02
    ldy.w #ver($8D53,$8D23)
    jsr.w BattleGfxSendWindowMap
    lda.b #$01
    sta.w window_motion_fast
    stz.b display_scratch_1
    lda.b #$19
    jsr.w BattleGfxPlanScrollMotion
    lda.b #$0A
    jsr.w BattleGfxPlanOutlineMotion
    jmp.w BattleGfxStartOpening

; @routine C1:4634 BattleGfxOpenCommandWindow
; WHAT IT DOES: Window command 3: opens the command window of the member whose turn it is.
; HOW: Plans the motion, a lower one for the short command setting, draws the window and
; starts it at double speed. $0093 asks for the menu's sound.
; WAITS: until the map before it has been sent.
; Entry: the high byte of A is 0. Exit: 1.
    %at($C14634, $C145EF)
BattleGfxOpenCommandWindow:
    ldx.w menu_member
    lda.w menu_kind,x
    bne .L1
    lda.w command_menu_short
    beq .L1
    lda.b #$16
    bra .L2
.L1:
    lda.b #$01
.L2:
    jsr.w BattleGfxPlanScrollMotion
    tdc
    jsr.w BattleGfxPlanOutlineMotion
    jsr.w BattleGfxDrawCommandWindow
    jsr.w BattleGfxStartOpening
    inc.w window_send_asked
    lda.b #$01
    sta.w menu_jobs
    sta.w window_motion_fast
    inc.w window_outline_moving
    inc.w window_scroll_moving
    inc.b sound_menu_opens_asked
    rts

; @routine C1:4668 BattleGfxCloseCommandWindow
; WHAT IT DOES: Window command 5: closes the command window.
; HOW: Turns the member's name white again and starts the motion; the outline waits one
; step.
; WAITS: no.
; Entry: nothing. Exit: 2.
    %at($C14668, $C14623)
BattleGfxCloseCommandWindow:
    inc.b display_scratch_1
    tdc
    jsr.w BattleGfxPlanScrollMotion
    jsr.w BattleGfxFindActingLine
    lda.b #$21
    jsr.w BattleGfxMarkActingName
    tdc
    jsr.w BattleGfxPlanOutlineMotion
    inc.w outline_wait_step
    lda.b #$02
    sta.w menu_jobs
    stz.w window_motion_fast
    inc.w window_outline_moving
    inc.w window_scroll_moving
    rts

; @routine C1:4E9C BattleGfxPlanSideWindow
; WHAT IT DOES: Plans the opening of the small Row or Def. window.
; HOW: It stands level with the command the cursor is on, so there are four motions; with
; the short command setting there is one.
; WAITS: no.
; Entry: the high byte of A is 0. Exit: A as the outline's plan left it.
    %at($C14E9C, $C14E83)
BattleGfxPlanSideWindow:
    lda.w command_menu_short
    beq .L1
    lda.b #$17
    jsr.w BattleGfxPlanScrollMotion
    lda.b #$05
    jmp.w BattleGfxPlanOutlineMotion
.L1:
    ldx.w menu_member
    lda.w command_cursor,x
    pha
    clc
    adc.b #$0A
    jsr.w BattleGfxPlanScrollMotion
    pla
    clc
    adc.b #$05
    jmp.w BattleGfxPlanOutlineMotion

; @routine C1:4ED7 BattleGfxOpenTechWindow
; WHAT IT DOES: Window command $25: opens the SwdTech window with its rising scale.
; HOW: Plans the motion for the first layer ($7BDB), draws the window and starts it.
; WAITS: until the map before it has been sent.
; Entry: the high byte of A is 0. Exit: 1.
    %at($C14ED7, $C14EBE)
BattleGfxOpenTechWindow:
    lda.b #$83
    jsr.w BattleGfxSetMenuColorMath
    lda.b #$12
    jsr.w BattleGfxPlanScrollMotion
    lda.b #$09
    jsr.w BattleGfxPlanOutlineMotion
    inc.w window_scroll_table
    jsr.w BattleGfxLayoutTechWindow
    jmp.w BattleGfxStartOpening

; @routine C1:4EEF BattleGfxCloseTechWindow
; WHAT IT DOES: Window command $26: closes the SwdTech window.
; HOW: Plans and starts the motion and makes the side windows' map like the main one.
; WAITS: no.
; Entry: the high byte of A is 0. Exit: 0.
    %at($C14EEF, $C14ED6)
BattleGfxCloseTechWindow:
    inc.b display_scratch_1
    lda.b #$13
    jsr.w BattleGfxPlanScrollMotion
    inc.w window_scroll_table
    lda.b #$09
    jsr.w BattleGfxPlanOutlineMotion
    jsr.w BattleGfxStartClosing
    jmp.w BattleGfxResetSideMap

; @routine C1:4F04 BattleGfxOpenRowWindow
; WHAT IT DOES: Window command $17: opens the small Row window beside the commands.
; HOW: Plans the motion, draws the window and starts it.
; WAITS: until the map before it has been sent.
; Entry: the high byte of A is 0. Exit: 1.
    %at($C14F04, $C14EEB)
BattleGfxOpenRowWindow:
    lda.b #$83
    jsr.w BattleGfxSetMenuColorMath
    jsr.w BattleGfxPlanSideWindow
    jsr.w BattleGfxLayoutRowWindow
    inc.w window_scroll_table
    jmp.w BattleGfxStartOpening

; @routine C1:4F15 BattleGfxOpenDefendWindow
; WHAT IT DOES: Window command $19: opens the small Def. window on the commands' other side.
; HOW: As the Row window, but the layer is scrolled 48 dots further to the right, or 96
; with the short command setting.
; WAITS: until the map before it has been sent.
; Entry: the high byte of A is 0. Exit: 1.
    %at($C14F15, $C14EFC)
BattleGfxOpenDefendWindow:
    lda.b #$83
    jsr.w BattleGfxSetMenuColorMath
    jsr.w BattleGfxPlanSideWindow
    jsr.w BattleGfxLayoutDefendWindow
    lda.w command_menu_short
    beq .L1
    lda.b #$60
    bra .L2
.L1:
    lda.b #$30
.L2:
    sta.b display_scratch_1
    stz.b display_scratch_1+1
    rep #$20
    lda.w window_scroll_x
    sec
    sbc.b display_scratch_1
    sta.w window_scroll_x
    tdc
    sep #$20
    inc.w window_scroll_table
    jmp.w BattleGfxStartOpening

; @routine C1:4F43 BattleGfxCloseSideWindow
; WHAT IT DOES: Window commands $18 and $1A: closes the small Row or Def. window.
; HOW: The motion goes by the cursor's row, or is a single one with the short command
; setting. An outline motion planned first is planned over.
; WAITS: no.
; Entry: the high byte of A is 0. Exit: 0.
    %at($C14F43, $C14F2A)
BattleGfxCloseSideWindow:
    inc.b display_scratch_1
    lda.b #$01
    jsr.w BattleGfxPlanOutlineMotion
    lda.w command_menu_short
    beq .L1
    lda.b #$18
    jsr.w BattleGfxPlanScrollMotion
    tdc
    bra .L2
.L1:
    ldx.w menu_member
    lda.w command_cursor,x
    pha
    clc
    adc.b #$0E
    jsr.w BattleGfxPlanScrollMotion
    pla
.L2:
    clc
    adc.b #$05
    jsr.w BattleGfxPlanOutlineMotion
    inc.w window_scroll_table
    jsr.w BattleGfxStartClosing
    jmp.w BattleGfxResetSideMap

; @routine C1:4F98 BattleGfxOpenCostWindow
; WHAT IT DOES: Window command $0D: opens the window with an esper's name and cost over
; the magic list.
; HOW: Plans and starts the motion.
; WAITS: no.
; Entry: the high byte of A is 0. Exit: 1.
    %at($C14F98, $C14F7F)
BattleGfxOpenCostWindow:
    lda.b #$08
    jsr.w BattleGfxPlanScrollMotion
    lda.b #$03
    jsr.w BattleGfxPlanOutlineMotion
    jmp.w BattleGfxStartOpeningNow

; @routine C1:4FA5 BattleGfxCloseCostWindow
; WHAT IT DOES: Window command $0E: closes the esper's window.
; HOW: Plans and starts the motion.
; WAITS: no.
; Entry: the high byte of A is 0. Exit: 2.
    %at($C14FA5, $C14F8C)
BattleGfxCloseCostWindow:
    inc.b display_scratch_1
    lda.b #$09
    jsr.w BattleGfxPlanScrollMotion
    lda.b #$03
    jsr.w BattleGfxPlanOutlineMotion
    jmp.w BattleGfxStartClosing

; @routine C1:4FB4 BattleGfxOpenHandsWindow
; WHAT IT DOES: Window command 9: opens the window with what the member has in his hands.
; HOW: Plans and starts the motion.
; WAITS: no.
; Entry: the high byte of A is 0. Exit: 1.
    %at($C14FB4, $C14F9B)
BattleGfxOpenHandsWindow:
    lda.b #$05
    jsr.w BattleGfxPlanScrollMotion
    lda.b #$04
    jsr.w BattleGfxPlanOutlineMotion
    jmp.w BattleGfxStartOpeningNow

; @routine C1:4FC1 BattleGfxCloseHandsWindow
; WHAT IT DOES: Window command $0A: closes the window with the member's hands.
; HOW: Plans and starts the motion.
; WAITS: no.
; Entry: the high byte of A is 0. Exit: 2.
    %at($C14FC1, $C14FA8)
BattleGfxCloseHandsWindow:
    inc.b display_scratch_1
    lda.b #$07
    jsr.w BattleGfxPlanScrollMotion
    lda.b #$04
    jsr.w BattleGfxPlanOutlineMotion
    jmp.w BattleGfxStartClosing

; @routine C1:4FF0 BattleGfxOpenSlotWindow
; WHAT IT DOES: Window command 4: opens the window with the three Slot reels.
; HOW: Scrolls the first layer to its second page, 76 dots down, where the reels'
; background is, and starts the motion of a list window.
; WAITS: no.
; Entry: nothing. Exit: 1.
    %at($C14FF0, $C14FD7)
BattleGfxOpenSlotWindow:
    jsr.w BattleGfxCopyMenuScroll
    ldy.w #$004C
    ldx.w #$0100
    jsr.w BattleGfxSetMenuScroll
    lda.b #$02
    jsr.w BattleGfxPlanScrollMotion
    lda.b #$02
    jsr.w BattleGfxPlanOutlineMotion
    jmp.w BattleGfxStartOpeningNow

; @routine C1:503B BattleGfxOpenDialogueWindow
; WHAT IT DOES: Window command $27: opens the dialogue window of a battle.
; HOW: Puts the scroll table at $4D61 aside at $52D5, sets the dialogue's scroll and starts
; the motion of a list window.
; WAITS: no.
; Entry: nothing. Exit: 1.
    %at($C1503B, $C15022)
BattleGfxOpenDialogueWindow:
    tdc
    tax
    rep #$20
.L1:
    lda.w scroll_table_c+620,x
    sta.w list_scroll_kept,x
    inx
    inx
    cpx.w #$0100
    bne .L1
    tdc
    sep #$20
    jsr.w BattleGfxResetMenuScroll
    lda.b #$14
    jsr.w BattleGfxPlanScrollMotion
    lda.b #$02
    jsr.w BattleGfxPlanOutlineMotion
    jmp.w BattleGfxStartOpeningNow

; @routine C1:505F BattleGfxCloseDialogueWindow
; WHAT IT DOES: Window command $28: closes the dialogue window of a battle.
; HOW: Puts the scroll table kept at $52D5 where the closing window takes it from, $51D5,
; and starts the motion; the outline waits one step.
; WAITS: no.
; Entry: the high byte of A is 0. Exit: 2.
    %at($C1505F, $C15046)
BattleGfxCloseDialogueWindow:
    inc.b display_scratch_1
    lda.b #$15
    jsr.w BattleGfxPlanScrollMotion
    tdc
    tax
    rep #$20
.L1:
    lda.w list_scroll_kept,x
    sta.w list_scroll_table,x
    inx
    inx
    cpx.w #$0100
    bne .L1
    tdc
    sep #$20
    lda.b #$02
    jsr.w BattleGfxPlanOutlineMotion
    inc.w outline_wait_step
    jmp.w BattleGfxStartClosing

; @routine C1:5085 BattleGfxOpenListWindow
; WHAT IT DOES: Window commands 7, $13, $15, $1B, $1D and $20: opens the window of a list,
; such as the items, the rages, the dances or the tools.
; HOW: Puts the list's scroll at the start and starts the motion.
; WAITS: no.
; Entry: nothing. Exit: 1.
    %at($C15085, $C1506C)
BattleGfxOpenListWindow:
    jsr.w BattleGfxCopyMenuScroll
    lda.b #$03
    jsr.w BattleGfxPlanScrollMotion
    lda.b #$02
    jsr.w BattleGfxPlanOutlineMotion
    jmp.w BattleGfxStartOpeningNow

; @routine C1:5095 BattleGfxOpenMagicWindow
; WHAT IT DOES: Window commands $0B and $11: opens the window of the magic or the lore
; list, which has the cost beside it.
; HOW: As the other lists, with another scroll and color arithmetic off the first layer.
; WAITS: no.
; Entry: nothing. Exit: 1.
    %at($C15095, $C1507C)
BattleGfxOpenMagicWindow:
    lda.b #$82
    jsr.w BattleGfxSetMenuColorMath
    jsr.w BattleGfxCopyMenuScroll
    lda.b #$04
    jsr.w BattleGfxPlanScrollMotion
    lda.b #$02
    jsr.w BattleGfxPlanOutlineMotion
    jmp.w BattleGfxStartOpeningNow

; @routine C1:50AA BattleGfxCloseSlotWindow
; WHAT IT DOES: Window command 6: closes the window with the Slot reels.
; HOW: Scrolls the first layer back, clears $8992, which the reels had set, and goes on as
; for any list.
; WAITS: no.
; Entry: nothing. Exit: 2.
    %at($C150AA, $C15091)
BattleGfxCloseSlotWindow:
    tdc
    tax
    tay
    jsr.w BattleGfxSetMenuScroll
    stz.w menu_sub_layers

; @routine C1:50B3 BattleGfxCloseListWindow
; WHAT IT DOES: Window commands 8, $0C, $12, $14, $16, $1C, $1E and $21: closes the window
; of a list.
; HOW: Plans and starts the motion; the outline waits one step.
; WAITS: no.
; Entry: the high byte of A is 0. Exit: 2.
    %at($C150B3, $C1509A)
BattleGfxCloseListWindow:
    inc.b display_scratch_1
    lda.b #$06
    jsr.w BattleGfxPlanScrollMotion
    lda.b #$02
    jsr.w BattleGfxPlanOutlineMotion
    inc.w outline_wait_step
    jmp.w BattleGfxStartClosing
