; The steps a battle menu goes through. The interrupt runs one step a frame, the first of
; a short list at $7BC2. What takes longer, such as drawing and opening a window, is a job
; at $7BF0 for the main loop, and step 1 waits until the jobs are done.

; @routine C1:5521 BattleGfxMenuRunStep
; WHAT IT DOES: Runs the battle menu's present step, once a frame.
; HOW: The step's number at $7BC2, doubled, picks one of 66 routines.
; WAITS: no.
; Entry: the high byte of A, always 0, goes into the index.
; Exit: what the step hands back.
    %at($C15521, $C15508)
BattleGfxMenuRunStep:
    lda.w menu_steps
    asl a
    tax
    jmp.w (BattleGfxMenuStepTable,x)

; @routine C1:55AD BattleGfxStepOpenTargetNames
; WHAT IT DOES: Menu step $3F: opens the window of names for the choice of a target.
; HOW: Job $2B, then the list of steps that ends in the choice of a target.
; WAITS: no.
; Entry: the high byte of A, always 0. Exit: carry set.
    %at($C155AD, $C15594)
BattleGfxStepOpenTargetNames:
    lda.b #$2B
    sta.w menu_jobs
    lda.b #$12
    jmp.w BattleGfxMenuSetSteps

; @routine C1:55B7 BattleGfxStepCloseTargetNames
; WHAT IT DOES: Menu step $40: closes the window of target names and goes back to the
; list it was opened from.
; HOW: $ECBA is 0 for the items and 1 for the spells, whose lists of steps are 2 and 4.
; WAITS: no.
; Entry: the high byte of A, always 0. Exit: carry set.
    %at($C155B7, $C1559E)
BattleGfxStepCloseTargetNames:
    lda.b #$2C
    sta.w menu_jobs
    lda.w target_list_behind
    asl a
    clc
    adc.b #$02
    jmp.w BattleGfxMenuSetSteps

; @routine C1:55C6 BattleGfxStepSetUpSlots
; WHAT IT DOES: Menu step $32: gets the display ready for the slot machine.
; HOW: Fills three groups of four table entries with $4C, asks for new tables for HDMA
; channels 3 and 6, sets the opening's size to $80, which means not begun, and clears the
; nine bytes from $7B8C on that the reels run by. Then it goes on to the next step.
; WAITS: no.
; Entry: nothing. Exit: what taking the next step hands back; carry set.
    %at($C155C6, $C155AD)
BattleGfxStepSetUpSlots:
    tdc
    tax
    lda.b #$4C
.L1:
    sta.w column_scroll_table+80,x
if !JP == 0
    sta.w column_scroll_table+90,x
else
    sta.w jp_column_scroll_table+90,x
endif
    sta.w column_scroll_table+100,x
    inx
    inx
    cpx.w #$0008
    bne .L1
    lda.b #$01
    sta.w hdma3_asked
    sta.w hdma6_asked
    sta.w slots_display_on
    sta.w menu_sub_layers
    lda.b #$80
    sta.w colour_fade_taken
    lda.w scroll_table_choice+2
    and.b #$7F
    sta.w scroll_table_choice+2
    lda.b #$0C
    sta.w layer3_scroll_table_add
    stz.w slot_reel_stopped
    stz.w slot_reel_stopped+1
    stz.w slot_reel_stopped+2
    stz.w slot_reel_place
    stz.w slot_reel_place+1
    stz.w slot_reel_place+2
    stz.w slot_reel_asked
    stz.w slot_reel_asked+1
    stz.w slot_reel_asked+2
    jmp.w BattleGfxStepNext

; @routine C1:5618 BattleGfxStepOpenSwdTech
; WHAT IT DOES: Menu step $35, and the command SwdTech: opens the gauge that counts up
; through the eight techniques.
; HOW: Starts the gauge, $7B82, at 0; job $25, then the steps of the gauge.
; WAITS: no.
; Entry: the high byte of A, always 0. Exit: carry set.
    %at($C15618, $C155FF)
BattleGfxStepOpenSwdTech:
    stz.w swordtech_bar
    lda.b #$25
    sta.w menu_jobs
    lda.b #$10
    jmp.w BattleGfxMenuSetSteps

; @routine C1:5625 BattleGfxStepCloseSwdTech
; WHAT IT DOES: Menu step $36: closes the SwdTech gauge and goes back to the commands.
; HOW: Job $26, then the command menu's steps.
; WAITS: no.
; Entry: nothing. Exit: the last step of the list, carry set.
    %at($C15625, $C1560C)
BattleGfxStepCloseSwdTech:
    lda.b #$26
    sta.w menu_jobs
    tdc
    jmp.w BattleGfxMenuSetSteps

; @routine C1:562E BattleGfxStepOpenRow
; WHAT IT DOES: Menu step $22, and the command to change rows: opens its small window.
; HOW: Job $17, then the steps that look for a button.
; WAITS: no.
; Entry: the high byte of A, always 0. Exit: carry set.
    %at($C1562E, $C15615)
BattleGfxStepOpenRow:
    lda.b #$17
    sta.w menu_jobs
    lda.b #$0B
    jmp.w BattleGfxMenuSetSteps

; @routine C1:5638 BattleGfxStepOpenDefend
; WHAT IT DOES: Menu step $25, and the command to defend: opens its small window.
; HOW: Job $19, then the steps that look for a button.
; WAITS: no.
; Entry: the high byte of A, always 0. Exit: carry set.
    %at($C15638, $C1561F)
BattleGfxStepOpenDefend:
    lda.b #$19
    sta.w menu_jobs
    lda.b #$0C
    jmp.w BattleGfxMenuSetSteps

; @routine C1:5642 BattleGfxStepOpenHands
; WHAT IT DOES: Menu step $0B: opens the window with what the member holds in both hands,
; over the list of items.
; HOW: Writes the row of text, has it sent to $7E40 of video memory, then job 9 and the
; steps of that window.
; WAITS: no.
; Entry: nothing. Exit: the last step of the list, carry set.
    %at($C15642, $C15629)
BattleGfxStepOpenHands:
    jsr.w BattleGfxDrawHandsRow
    ldx.w #$7E40
    stx.w list_row_vram
    inc.w list_row_send
    lda.b #$09
    sta.w menu_jobs
    lda.b #$03
    jmp.w BattleGfxMenuSetSteps

; @routine C1:5658 BattleGfxStepMenuDone
; WHAT IT DOES: Menu step $10, after the command menu has closed: tidies up.
; HOW: Drops the wish to close the menu, gives job $22 and waits for it with step 1.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C15658, $C1563F)
BattleGfxStepMenuDone:
    stz.w menu_close_asked
    lda.b #$22
    sta.w menu_jobs
    lda.b #$01
    sta.w menu_steps
    rts

; @routine C1:5666 BattleGfxStepCloseHands
; WHAT IT DOES: Menu step $13: closes the window of the two hands and goes back to the
; list of items.
; HOW: Job $0A, then the item list's steps.
; WAITS: no.
; Entry: the high byte of A, always 0. Exit: carry set.
    %at($C15666, $C1564D)
BattleGfxStepCloseHands:
    lda.b #$0A
    sta.w menu_jobs
    lda.b #$08
    jmp.w BattleGfxMenuSetSteps

; @routine C1:5670 BattleGfxStepCloseDefend
; WHAT IT DOES: Menu step $26: closes the window for defending and goes back to the
; commands.
; HOW: Job $1A, then the command menu's steps.
; WAITS: no.
; Entry: nothing. Exit: the last step of the list, carry set.
    %at($C15670, $C15657)
BattleGfxStepCloseDefend:
    lda.b #$1A
    sta.w menu_jobs
    tdc
    jmp.w BattleGfxMenuSetSteps

; @routine C1:5679 BattleGfxStepCloseRow
; WHAT IT DOES: Menu step $23: closes the window for changing rows and goes back to the
; commands.
; HOW: Job $18, then the command menu's steps.
; WAITS: no.
; Entry: nothing. Exit: the last step of the list, carry set.
    %at($C15679, $C15660)
BattleGfxStepCloseRow:
    lda.b #$18
    sta.w menu_jobs
    tdc
    jmp.w BattleGfxMenuSetSteps

; @routine C1:5682 BattleGfxStepCloseCommands
; WHAT IT DOES: Menu step $0F: closes the command menu itself.
; HOW: Clears $632F, gives jobs 5 and $2A one after the other, then the step that tidies
; up.
; WAITS: no.
; Entry: the high byte of A, always 0. Exit: carry set.
    %at($C15682, $C15669)
BattleGfxStepCloseCommands:
    stz.w menu_arrow_on
    lda.b #$05
    sta.w menu_jobs
    lda.b #$2A
    sta.w menu_jobs+1
    lda.b #$05
    jmp.w BattleGfxMenuSetSteps

; @routine C1:5694 BattleGfxStepCloseTools
; WHAT IT DOES: Menu step $2F: closes the list of tools and goes back to the commands.
; HOW: Job $21, then the command menu's steps.
; WAITS: no.
; Entry: nothing. Exit: the last step of the list, carry set.
    %at($C15694, $C1567B)
BattleGfxStepCloseTools:
    lda.b #$21
    sta.w menu_jobs
    tdc
    jmp.w BattleGfxMenuSetSteps

; @routine C1:569D BattleGfxStepShutSlots
; WHAT IT DOES: Menu step 7: starts putting the slot machine away.
; HOW: Three steps: $3A shuts the picture bit by bit, 1 waits for the jobs, $34 clears up.
; $7B83 at $80 tells step $3A that it has not begun.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C1569D, $C15684)
BattleGfxStepShutSlots:
    lda.b #$80
    sta.w colour_fade_taken
    lda.b #$3A
    sta.w menu_steps
    lda.b #$01
    sta.w menu_steps+1
    lda.b #$34
    sta.w menu_steps+2
    rts

; @routine C1:56B2 BattleGfxStepClearSlots
; WHAT IT DOES: Menu step $34: takes the slot machine off the display, before its window
; closes.
; HOW: Puts back the 24 bytes of colours, clears 16 more, asks for the usual tables for
; HDMA channels 3 and 6 with the value 2, and goes on to step $33.
; WAITS: no.
; Entry: nothing. Exit: the new value of $800E in A; carry set.
    %at($C156B2, $C15699)
BattleGfxStepClearSlots:
    jsr.w BattleGfxLoadTextColours
    jsr.w BattleGfxBlackGreys
    lda.b #$33
    sta.w menu_steps
    lda.b #$02
    sta.w hdma3_asked
    sta.w hdma6_asked
    stz.w slots_display_on
    lda.w scroll_table_choice+2
    and.b #$7F
    sta.w scroll_table_choice+2
    stz.w layer3_scroll_table_add
    rts

; @routine C1:56D4 BattleGfxStepCloseSlots
; WHAT IT DOES: Menu step $33: closes the slot machine's window and goes back to the
; commands.
; HOW: Job 6, then the command menu's steps.
; WAITS: no.
; Entry: nothing. Exit: the last step of the list, carry set.
    %at($C156D4, $C156BB)
BattleGfxStepCloseSlots:
    lda.b #$06
    sta.w menu_jobs
    tdc
    jmp.w BattleGfxMenuSetSteps

; @routine C1:56DD BattleGfxStepCloseThrow
; WHAT IT DOES: Menu step $2C: closes the list of things to throw and goes back to the
; commands.
; HOW: Job $1E, then the command menu's steps.
; WAITS: no.
; Entry: nothing. Exit: the last step of the list, carry set.
    %at($C156DD, $C156C4)
BattleGfxStepCloseThrow:
    lda.b #$1E
    sta.w menu_jobs
    tdc
    jmp.w BattleGfxMenuSetSteps

; @routine C1:56E6 BattleGfxStepCloseSpells
; WHAT IT DOES: Menu step $14: closes the list of spells and goes back to the commands.
; HOW: Job $0C, then the command menu's steps.
; WAITS: no.
; Entry: nothing. Exit: the last step of the list, carry set.
    %at($C156E6, $C156CD)
BattleGfxStepCloseSpells:
    lda.b #$0C
    sta.w menu_jobs
    tdc
    jmp.w BattleGfxMenuSetSteps

; @routine C1:56EF BattleGfxStepCloseItems
; WHAT IT DOES: Menu step $12: closes the list of items and goes back to the commands.
; HOW: Job 8, then the command menu's steps.
; WAITS: no.
; Entry: nothing. Exit: the last step of the list, carry set.
    %at($C156EF, $C156D6)
BattleGfxStepCloseItems:
    lda.b #$08
    sta.w menu_jobs
    tdc
    jmp.w BattleGfxMenuSetSteps

; @routine C1:56F8 BattleGfxStepCloseLore
; WHAT IT DOES: Menu step $1A: closes the list of lores and goes back to the commands.
; HOW: Job $12, then the command menu's steps.
; WAITS: no.
; Entry: nothing. Exit: the last step of the list, carry set.
    %at($C156F8, $C156DF)
BattleGfxStepCloseLore:
    lda.b #$12
    sta.w menu_jobs
    tdc
    jmp.w BattleGfxMenuSetSteps

; @routine C1:5701 BattleGfxStepCloseRage
; WHAT IT DOES: Menu step $1D: closes the list of rages and goes back to the commands.
; HOW: Job $14, then the command menu's steps.
; WAITS: no.
; Entry: nothing. Exit: the last step of the list, carry set.
    %at($C15701, $C156E8)
BattleGfxStepCloseRage:
    lda.b #$14
    sta.w menu_jobs
    tdc
    jmp.w BattleGfxMenuSetSteps

; @routine C1:570A BattleGfxStepCloseDance
; WHAT IT DOES: Menu step $20: closes the list of dances and goes back to the commands.
; HOW: Job $16, then the command menu's steps.
; WAITS: no.
; Entry: nothing. Exit: the last step of the list, carry set.
    %at($C1570A, $C156F1)
BattleGfxStepCloseDance:
    lda.b #$16
    sta.w menu_jobs
    tdc
    jmp.w BattleGfxMenuSetSteps

; @routine C1:5713 BattleGfxStepCloseMagitek
; WHAT IT DOES: Menu step $29: closes the list of Magitek attacks and goes back to the
; commands.
; HOW: Job $1C, then the command menu's steps.
; WAITS: no.
; Entry: nothing. Exit: the last step of the list, carry set.
    %at($C15713, $C156FA)
BattleGfxStepCloseMagitek:
    lda.b #$1C
    sta.w menu_jobs
    tdc
    jmp.w BattleGfxMenuSetSteps

; @routine C1:571C BattleGfxStepCloseEsper
; WHAT IT DOES: Menu step $15: closes the esper's window and goes back to the list of
; spells.
; HOW: Job $0E, then the spell list's steps.
; WAITS: no.
; Entry: the high byte of A, always 0. Exit: carry set.
    %at($C1571C, $C15703)
BattleGfxStepCloseEsper:
    lda.b #$0E
    sta.w menu_jobs
    lda.b #$04
    jmp.w BattleGfxMenuSetSteps

; @routine C1:5752 BattleGfxStepRunJob27
; WHAT IT DOES: Menu step $3B: opens an empty window at the start of a scene that has text
; in the place of the menu.
; HOW: Job $27, which keeps the table of the menu's rows, then no further step.
; WAITS: no.
; Entry: the high byte of A, always 0. Exit: carry set.
    %at($C15752, $C15739)
BattleGfxStepRunJob27:
    lda.b #$27
    sta.w menu_jobs
    lda.b #$11
    jmp.w BattleGfxMenuSetSteps

; @routine C1:575C BattleGfxStepRunJob28
; WHAT IT DOES: Menu step $3C: closes the window that step $3B opened.
; HOW: Job $28, which puts the table of the menu's rows back, then no further step.
; WAITS: no.
; Entry: the high byte of A, always 0. Exit: carry set.
    %at($C1575C, $C15743)
BattleGfxStepRunJob28:
    lda.b #$28
    sta.w menu_jobs
    lda.b #$11
    jmp.w BattleGfxMenuSetSteps

; @routine C1:59D3 BattleGfxStepOpenCommands
; WHAT IT DOES: Menu step 4: opens the command menu for the member whose turn it is.
; HOW: Unless the player's settings ask to keep the cursors ($1D4E bit 6), all the lists'
; cursors are cleared, 92 bytes from $890F on. Then three jobs, $29, 3 and $1F, and the
; command menu's steps.
; WAITS: no.
; Entry: nothing. Exit: the last step of the list, carry set.
    %at($C159D3, $C159BA)
BattleGfxStepOpenCommands:
    lda.l bank0(config_display)
    and.b #$40
    bne .L2
    tdc
    tax
.L1:
    stz.w command_cursor,x
    inx
    cpx.w #$005C
    bne .L1
.L2:
    lda.b #$01
    sta.w menu_arrow_on
    lda.b #$29
    sta.w menu_jobs
    lda.b #$03
    sta.w menu_jobs+1
    lda.b #$1F
    sta.w menu_jobs+2
    tdc
    jmp.w BattleGfxMenuSetSteps

; @routine C1:59FE BattleGfxOpenEsper
; WHAT IT DOES: Opens the window of the member's esper, above the list of spells.
; HOW: Writes the row of text, has it sent to $7B80 of video memory, then job $0D and the
; steps of that window.
; WAITS: no.
; Entry: nothing. Exit: the last step of the list, carry set.
    %at($C159FE, $C159E5)
BattleGfxOpenEsper:
    jsr.w BattleGfxDrawEsperRow
    ldx.w #$7B80
    stx.w list_row_vram
    inc.w list_row_send
    lda.b #$0D
    sta.w menu_jobs
    lda.b #$06
    jmp.w BattleGfxMenuSetSteps

; @routine C1:5A29 BattleGfxMenuSetSteps
; WHAT IT DOES: Sets the menu's next four steps.
; HOW: Copies one list of four from the table at C2:E348 to $7BC2.
; WAITS: no.
; Entry: which list; the high byte of A, always 0, goes into the index.
; Exit: true.
    %at($C15A29, $C15A10)
BattleGfxMenuSetSteps:
    asl a
    asl a
    tax
    ldy.b zero_word
.L1:
    lda.l menu_step_lists,x
    sta.w menu_steps,y
    inx
    iny
    cpy.w #$0004
    bne .L1
    rts

; @routine C1:5A3D BattleGfxStepNothing
; WHAT IT DOES: Menu steps 0, 3 and $11: nothing.
; HOW: Returns at once.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C15A3D, $C15A24)
BattleGfxStepNothing:
    rts

; @routine C1:5A3E BattleGfxStepWaitJobs
; WHAT IT DOES: Menu step 1: stays until the main loop has done its jobs, then goes on to
; the next step.
; HOW: Looks at the first job, $7BF0, which is 0 when none is left.
; WAITS: not itself; it is run again every frame.
; Entry: the high byte of A and the carry, handed back while a job is left.
; Exit: the job, or what taking the next step hands back.
    %at($C15A3E, $C15A25)
BattleGfxStepWaitJobs:
    lda.w menu_jobs
    bne .L1
    jmp.w BattleGfxStepNext
.L1:
    rts

; @routine C1:5A47 BattleGfxStepNext
; WHAT IT DOES: Menu step 2: drops the present step, so that the next one runs from the
; coming frame on.
; HOW: Moves the list at $7BC2 one place down and puts a 0 in at its end.
; WAITS: no.
; Entry: nothing. Exit: the step moved last, which is that 0; carry set.
    %at($C15A47, $C15A2E)
BattleGfxStepNext:
    tdc
    tax
    sta.w menu_steps+7
.L1:
    lda.w menu_steps+1,x
    sta.w menu_steps,x
    inx
    cpx.w #$0007
    bne .L1
    rts

; The jump table of BattleGfxMenuRunStep.
    %at($C15529, $C15510)
BattleGfxMenuStepTable:
    dw lo16(BattleGfxStepNothing)
    dw lo16(BattleGfxStepWaitJobs)
    dw lo16(BattleGfxStepNext)
    dw lo16(BattleGfxStepNothing)
    dw lo16(BattleGfxStepOpenCommands)
    dw lo16(BattleGfxCommandMenu)
    dw lo16(BattleGfxListSlots)
    dw lo16(BattleGfxStepShutSlots)
    dw lo16(BattleGfxSlotReels)
    dw lo16(BattleGfxListItems)
    dw lo16(BattleGfxItemMenu)
    dw lo16(BattleGfxStepOpenHands)
    dw lo16(BattleGfxHandMenu)
    dw lo16(BattleGfxListSpells)
    dw lo16(BattleGfxSpellList)
    dw lo16(BattleGfxStepCloseCommands)
    dw lo16(BattleGfxStepMenuDone)
    dw lo16(BattleGfxStepNothing)
    dw lo16(BattleGfxStepCloseItems)
    dw lo16(BattleGfxStepCloseHands)
    dw lo16(BattleGfxStepCloseSpells)
    dw lo16(BattleGfxStepCloseEsper)
    dw lo16(BattleGfxEsperWindow)
    dw lo16(BattleGfxSlideListDown)
    dw lo16(BattleGfxSlideListUp)
    dw lo16(BattleGfxListLore)
    dw lo16(BattleGfxStepCloseLore)
    dw lo16(BattleGfxLoreList)
    dw lo16(BattleGfxListRage)
    dw lo16(BattleGfxStepCloseRage)
    dw lo16(BattleGfxRageList)
    dw lo16(BattleGfxListDance)
    dw lo16(BattleGfxStepCloseDance)
    dw lo16(BattleGfxDanceList)
    dw lo16(BattleGfxStepOpenRow)
    dw lo16(BattleGfxStepCloseRow)
    dw lo16(BattleGfxRowWindow)
    dw lo16(BattleGfxStepOpenDefend)
    dw lo16(BattleGfxStepCloseDefend)
    dw lo16(BattleGfxDefendWindow)
    dw lo16(BattleGfxListMagitek)
    dw lo16(BattleGfxStepCloseMagitek)
    dw lo16(BattleGfxMagitekList)
    dw lo16(BattleGfxListThrow)
    dw lo16(BattleGfxStepCloseThrow)
    dw lo16(BattleGfxThrowList)
    dw lo16(BattleGfxListTools)
    dw lo16(BattleGfxStepCloseTools)
    dw lo16(BattleGfxToolList)
    dw lo16(BattleGfxItemListRedrawLine)
    dw lo16(BattleGfxStepSetUpSlots)
    dw lo16(BattleGfxStepCloseSlots)
    dw lo16(BattleGfxStepClearSlots)
    dw lo16(BattleGfxStepOpenSwdTech)
    dw lo16(BattleGfxStepCloseSwdTech)
    dw lo16(BattleGfxSwordTechBar)
    dw lo16(BattleGfxStepChooseTarget)
    dw lo16(BattleGfxFadeInColours)
    dw lo16(BattleGfxFadeOutColours)
    dw lo16(BattleGfxStepRunJob27)
    dw lo16(BattleGfxStepRunJob28)
    dw lo16(BattleGfxStepEnterBlitz)
    dw lo16(BattleGfxSlideText)
    dw lo16(BattleGfxStepOpenTargetNames)
    dw lo16(BattleGfxStepCloseTargetNames)
    dw lo16(BattleGfxMenuStep41)
