; Menu steps that build a screen while the picture is off, and then let it fade in.

; @routine C3:1A8A MenuStepMainOpen
; WHAT IT DOES: Menu step $04: opens the main menu.
; HOW: Turns the screen off, takes the party in, draws the menu, starts the tasks of the menu's
; cursor and of the pointing hand, sets up two table channels, and asks for a fade in to step $05.
; WAITS: for a vertical blank, at the end.
; Entry: nothing. Exit: nothing.
    %at($C31A8A, $C31AF0)
MenuStepMainOpen:
    jsr.w MenuScreenOff
    jsr.w MenuPartyReady
    jsr.w MenuAskAlsoReset
    jsr.w MenuConfigMaskOff
    lda.b #$04
    tsb.b menu_table_channels
    jsr.w MenuAskAlsoReset
    jsr.w MenuClearScroll
    lda.b #$03
    sta.w BG1SC
    lda.b #$43
    sta.w BG3SC
    lda.b #$C0
    trb.b menu_table_channels
    lda.b #$02
    sta.b menu_hands_shown
    jsr.w MenuMainDraw
    lda.b #$00
    ldy.w #lo16(MenuMainHandTask)
    jsr.w MenuTaskStart
    jsr.w MenuHandTaskStart
    jsr.w MenuMainWindowEffect
    ldy.w #$0002
    sty.b menu_layer1_down
    jsr.w MenuMainLineSpacing
    lda.b #$05
    sta.b menu_step_next
    lda.b #$01
    sta.b menu_step
    jmp.w MenuScreenOn

; @routine C3:1AD6 MenuStepItemOpen
; WHAT IT DOES: Menu step $07: opens the item screen.
; HOW: The shared beginning, the cursor where it was left if the player wants that, and the
; shared end.
; WAITS: for a vertical blank, at the end.
; Entry: nothing. Exit: nothing.
    %at($C31AD6, $C31B3C)
MenuStepItemOpen:
    jsr.w MenuItemListReady
    jsr.w MenuItemListDraw
    jsr.w MenuItemListTasks
    jmp.w MenuItemListFinish

; @routine C3:1AE2 MenuItemListReady
; WHAT IT DOES: Begins an item list: screen off, scrolling at 0, the list's size known, its cursor data
; taken in.
; HOW: $5C is the last row that can stand at the top, $5A how many rows the window shows and $5B how
; many columns there are: one in the US version, two in the Japanese.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C31AE2, $C31B48)
MenuItemListReady:
    jsr.w MenuScreenOff
    jsr.w MenuDescriptionReady
    jsr.w MenuClearScroll
    stz.b menu_list_first_row
    stz.b menu_list_map_row
if !JP == 0
    lda.b #$F5
else
    lda.b #$76
endif
    sta.b menu_list_last_first_row
    lda.b #$0A
    sta.b menu_list_page_rows
if !JP == 0
    lda.b #$01
else
    lda.b #$02
endif
    sta.b menu_list_columns
    jmp.w MenuItemListLayout

; @routine C3:1AFE MenuItemListDraw
; WHAT IT DOES: Puts the cursor on the item list and draws it.
; HOW: With the cursor setting on "Memory" the place it had last time is taken first.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C31AFE, $C31B64)
MenuItemListDraw:
    lda.w config_display
    and.b #$40
    beq .L1
    jsr.w MenuHandRecallShared
.L1:
    jsr.w MenuItemListPlace
    jmp.w MenuItemScreenDraw

; @routine C3:1B0E MenuItemListTasks
; WHAT IT DOES: Starts the item list's cursor and scroll bar and asks for a fade in.
; HOW: The scroll bar's task gets how far it moves for a row, in 256ths of a line, and where it
; begins on the screen.
; WAITS: no.
; Entry: nothing. Exit: carry as the scroll bar's task leaves it.
    %at($C31B0E, $C31B74)
MenuItemListTasks:
    jsr.w MenuItemListEffects
    jsr.w MenuHandTaskStart
    jsr.w MenuListArrowStart
    rep #$20
    lda.w #ver($0070,$00EA)
    sta.l menu_task_bar_step,x
    lda.w #$0058
    sta.l menu_task_bar_begin,x
    sep #$20
    lda.b #$01
    sta.b menu_step
    rts

; @routine C3:1B2E MenuItemListFinish
; WHAT IT DOES: Has the item list's own step, $08, follow the fade in.
; HOW: Sets $27 and lets the picture come on.
; WAITS: for a vertical blank.
; Entry: nothing. Exit: nothing.
    %at($C31B2E, $C31B94)
MenuItemListFinish:
    lda.b #$08
    sta.b menu_step_next
    jmp.w MenuScreenOn

; @routine C3:1B35 MenuStepItemReopen
; WHAT IT DOES: Menu step $77: opens the item screen again with the cursor where it stood before.
; HOW: Column and row were kept at $8E and $8F and the list's top row at $90; the row on the
; screen is the one in the list less the top one.
; WAITS: for a vertical blank, at the end.
; Entry: nothing. Exit: nothing.
    %at($C31B35, $C31B9B)
MenuStepItemReopen:
    jsr.w MenuItemListReady
    lda.b menu_list_place_kept
    sta.b menu_hand_column
    ldy.b menu_list_place_kept
    sty.b menu_hand_list_column
    lda.b menu_list_first_row_kept
    sta.b menu_list_first_row
    lda.b menu_list_first_row
    sta.b menu_scratch_byte_1
    lda.b menu_hand_list_row
    sec
    sbc.b menu_scratch_byte_1
    sta.b menu_hand_row
    jsr.w MenuItemListPlace
    jsr.w MenuItemScreenDraw
    jsr.w MenuItemListTasks
    jmp.w MenuItemListFinish

; @routine C3:1B5B MenuStepSkillsOpen
; WHAT IT DOES: Menu step $09: opens the skills screen of the chosen member.
; HOW: Has the member's equipment worked out anew, draws the screen, puts the cursor where it was if the
; player wants that, and asks for a fade in to step $0A.
; WAITS: for a vertical blank, at the end.
; Entry: the member's place in the party at $28. Exit: nothing.
    %at($C31B5B, $C31BC1)
MenuStepSkillsOpen:
    jsr.w MenuScreenOff
    tdc
    lda.b menu_chosen_number
    tax
    lda.b menu_party_members,x
    jsl BattleDoorEquipmentStats
    jsr.w MenuPartyReady
    jsr.w MenuWindowMaskStop
    stz.b menu_list_first_row
    stz.b menu_list_map_row
    jsr.w MenuSkillsLineTables
    jsr.w MenuSkillsDraw
    jsr.w MenuSkillsHandLayout
    lda.w config_display
    and.b #$40
    beq .L1
    jsr.w MenuHandRecallMember
.L1:
    jsr.w MenuSkillsHandPlace
    jsr.w MenuHandTaskStart
    jsr.w MenuDescriptionReady
    lda.b #$01
    sta.b menu_step
    lda.b #$0A
    sta.b menu_step_next
    jmp.w MenuScreenOn

; @routine C3:1B99 MenuDescriptionReady
; WHAT IT DOES: Makes ready the line that tells what an item or a spell does.
; HOW: Clears its picture, sets it up, and starts the task that writes it letter by letter.
; WAITS: no.
; Entry: nothing. Exit: carry as the task list leaves it.
    %at($C31B99, $C31BFF)
MenuDescriptionReady:
    jsr.w MenuDescriptionWipe
    jsr.w MenuLetterStripAsk
    lda.b #$00
    ldy.w #lo16(MenuDescriptionTask)
    jsr.w MenuTaskStart
    rts

; @routine C3:1BA8 MenuPartyReady
; WHAT IT DOES: Takes the party in and readies its portraits and colours.
; HOW: Finds the members, loads what belongs to them, and sends all colours at once.
; WAITS: no; the screen is off.
; Entry: nothing. Exit: nothing.
    %at($C31BA8, $C31C0E)
MenuPartyReady:
    jsr.w MenuListParty
    jsr.w MenuSendPortraits
    jsr.w MenuPartyPortraitColours
    lda.b #$05
    tsb.b menu_mode_flags
    jmp.w MenuSendColours

; @routine C3:1BB8 MenuStepEquipOpen
; WHAT IT DOES: Menu step $35: opens the equipment screen of the chosen member.
; HOW: The shared beginning and the shared end.
; WAITS: for a vertical blank, at the end.
; Entry: nothing. Exit: nothing.
    %at($C31BB8, $C31C1E)
MenuStepEquipOpen:
    jsr.w MenuEquipReady
    bra MenuEquipFinish

; @routine C3:1BBD MenuEquipReady
; WHAT IT DOES: Begins an equipment screen: screen off, scrolling set up, the cursor on the row of choices.
; HOW: Bits 1 and 2 of $46 are set for it; the list's top row is 0.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C31BBD, $C31C23)
MenuEquipReady:
    jsr.w MenuScreenOff
    jsr.w MenuWindowMaskStop
    lda.b #$06
    tsb.b menu_hands_shown
    stz.b menu_list_first_row
    stz.b menu_list_map_row
    jsr.w MenuGearLineSpacing
    jsr.w MenuEquipOptionsHandLayout
    jsr.w MenuEquipOptionsHandPlace
    jmp.w MenuHandTaskStart

; @routine C3:1BD7 MenuEquipFinish
; WHAT IT DOES: Draws the equipment screen and lets it fade in, to step $36, where one of its choices is
; made.
; HOW: Draws, then sets the two steps.
; WAITS: for a vertical blank.
; Entry: nothing. Exit: nothing.
    %at($C31BD7, $C31C3D)
MenuEquipFinish:
    jsr.w MenuEquipScreenDraw
    lda.b #$01
    sta.b menu_step
    lda.b #$36
    sta.b menu_step_next
    jmp.w MenuScreenOn

; @routine C3:1BE5 MenuStepEquipSlotsOpen
; WHAT IT DOES: Menu step $7E: opens the equipment screen straight at the member's slots, under the
; heading "EQUIP".
; HOW: As the plain opening, but with the cursor on the slots and step $55 to follow.
; WAITS: for a vertical blank, at the end.
; Entry: nothing. Exit: nothing.
    %at($C31BE5, $C31C4B)
MenuStepEquipSlotsOpen:
    jsr.w MenuEquipSlotsReady
    jsr.w MenuTextEquip
    jsr.w MenuEquipSlotsCursor
    lda.b #$55
    jmp.w MenuFinishOpening

; @routine C3:1BF3 MenuStepRemoveSlotsOpen
; WHAT IT DOES: Menu step $7F: opens the equipment screen straight at the member's slots, under the
; heading "REMOVE".
; HOW: As step $7E, with step $56 to follow.
; WAITS: for a vertical blank, at the end.
; Entry: nothing. Exit: nothing.
    %at($C31BF3, $C31C59)
MenuStepRemoveSlotsOpen:
    jsr.w MenuEquipSlotsReady
    jsr.w MenuTextRemove
    jsr.w MenuEquipSlotsCursor
    lda.b #$56
    jmp.w MenuFinishOpening

; @routine C3:1C01 MenuEquipSlotsReady
; WHAT IT DOES: Draws the equipment screen for choosing a slot: the row of choices is out of sight.
; HOW: The plain beginning and drawing, then the change that hides the choices.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C31C01, $C31C67)
MenuEquipSlotsReady:
    jsr.w MenuEquipReady
    jsr.w MenuEquipScreenDraw
    jmp.w MenuGearScreenOther

; @routine C3:1C0A MenuEquipSlotsCursor
; WHAT IT DOES: Puts the cursor on the slots and asks for a fade in.
; HOW: Takes in the slots' cursor data and places the cursor by them.
; WAITS: no.
; Entry: nothing. Exit: carry as the cursor routine leaves it.
    %at($C31C0A, $C31C70)
MenuEquipSlotsCursor:
    jsr.w MenuEquipSlotsHandLayout
    jsr.w MenuEquipSlotsHandPlace
    lda.b #$01
    sta.b menu_step
    rts

; @routine C3:1C15 MenuFinishOpening
; WHAT IT DOES: Names the step that follows the fade in and lets the picture come on.
; HOW: Sets $27.
; WAITS: for a vertical blank.
; Entry: the step. Exit: nothing.
    %at($C31C15, $C31C7B)
MenuFinishOpening:
    sta.b menu_step_next
    jmp.w MenuScreenOn

; @routine C3:1C1A MenuStepEquipBestOpen
; WHAT IT DOES: Menu step $6D: gives the member the best equipment there is and opens the
; equipment screen.
; HOW: The choice at $25 becomes 2, equipment, as if it had been made in the main menu.
; WAITS: for a vertical blank, at the end.
; Entry: nothing. Exit: nothing.
    %at($C31C1A, $C31C80)
MenuStepEquipBestOpen:
    jsr.w MenuEquipReady
    jsr.w MenuEquipBest
    lda.b #$02
    sta.b menu_main_choice
    bra MenuEquipFinish

; @routine C3:1C26 MenuStepEquipEmptyOpen
; WHAT IT DOES: Menu step $6E: takes all the member wears off and opens the equipment screen.
; HOW: As step $6D, but the four slots are emptied into the bag.
; WAITS: for a vertical blank, at the end.
; Entry: nothing. Exit: nothing.
    %at($C31C26, $C31C8C)
MenuStepEquipEmptyOpen:
    jsr.w MenuEquipReady
    jsr.w MenuEquipTakeAllOff
    lda.b #$02
    sta.b menu_main_choice
    bra MenuEquipFinish

; @routine C3:1C32 MenuStepPartyGearOpen
; WHAT IT DOES: Menu step $38: opens the screen that shows what the whole party wears.
; HOW: Sets up its row scrolling, draws it, and asks for a fade in to step $39.
; WAITS: for a vertical blank, at the end.
; Entry: nothing. Exit: nothing.
    %at($C31C32, $C31C98)
MenuStepPartyGearOpen:
    jsr.w MenuScreenOff
    jsr.w MenuGearOfAllLineSpacing
    jsr.w MenuGearOfAllDraw
    lda.b #$01
    sta.b menu_step
    lda.b #$39
    sta.b menu_step_next
    jmp.w MenuScreenOn

; @routine C3:1C46 MenuStepStatusOpen
; WHAT IT DOES: Menu step $0B: opens the status screen of the chosen member.
; HOW: Sets up its row scrolling, draws it, readies the choice of commands for the one who
; has it, and asks for a fade in to step $0C.
; WAITS: for a vertical blank, at the end.
; Entry: nothing. Exit: nothing.
    %at($C31C46, $C31CAC)
MenuStepStatusOpen:
    jsr.w MenuScreenOff
    jsr.w MenuStatusLineEffect
    jsr.w MenuStatusDraw
    jsr.w MenuStatusCommandCursor
    lda.b #$01
    sta.b menu_step
    lda.b #$0C
    sta.b menu_step_next
    jmp.w MenuScreenOn

; @routine C3:1C5D MenuStatusCommandCursor
; WHAT IT DOES: On the status screen, puts a cursor on the battle commands if the member is Gogo, the
; only one who may choose them.
; HOW: Bits 1 and 2 of $46 say if there is a cursor. For anybody else they are cleared.
; WAITS: no.
; Entry: the member's place in the party at $28. Exit: for Gogo what the cursor's task leaves;
; else carry set if his number is above Gogo's.
    %at($C31C5D, $C31CC3)
MenuStatusCommandCursor:
    tdc
    lda.b menu_chosen_number
    asl a
    tax
    ldy.b menu_member_records,x
    lda.w zero_word,y
    cmp.b #$0C
    bne .L1
    jsr.w MenuGogoHandLayout
    jsr.w MenuGogoHandPlace
    lda.b #$06
    tsb.b menu_hands_shown
    jmp.w MenuHandTaskStart
.L1:
    lda.b #$06
    trb.b menu_hands_shown
    rts

; @routine C3:1C7D MenuStepConfigOpen
; WHAT IT DOES: Menu step $0D: opens the first page of the settings screen.
; HOW: The cursor goes to the row kept at $5F; a fade in to step $0E is asked for.
; WAITS: for a vertical blank, at the end.
; Entry: nothing. Exit: nothing.
    %at($C31C7D, $C31CE3)
MenuStepConfigOpen:
    jsr.w MenuScreenOff
    stz.b menu_list_first_row
    jsr.w MenuConfigMaskOn
    jsr.w MenuConfigDraw
    jsr.w MenuConfigHandLayout
    lda.b menu_row_kept
    sta.b menu_hand_row
    jsr.w MenuConfigHandPlace
    jsr.w MenuHandTaskStart
    lda.b #$01
    sta.b menu_step
    lda.b #$0E
    sta.b menu_step_next
    jmp.w MenuScreenOn

; @routine C3:1CA0 MenuStepSaveOpen
; WHAT IT DOES: Menu step $13: opens the screen for saving.
; HOW: The cursor goes to the place saved to last, if any place holds a good game. $66 names the
; chosen place, from 1, so that its figures are in colour from the first frame on. Then
; the saved games' own fade in and step $14.
; WAITS: for a vertical blank, at the end.
; Entry: nothing. Exit: nothing.
    %at($C31CA0, $C31D06)
MenuStepSaveOpen:
    jsr.w MenuScreenOff
    ldy.w #$0002
    sty.b menu_layer1_down
    jsr.w MenuMainLineSpacing
    lda.b #$E3
    trb.b menu_table_channels
    jsr.w MenuSaveScreenDraw
    jsr.w MenuLoadFigureColours
    jsr.w MenuLoadHandColours
    jsr.w MenuSaveCursorData
    ldy.b menu_saved_first_sum
    bne .L1
    ldy.b menu_saved_second_sum
    bne .L1
    ldy.b menu_saved_third_sum
    beq .L2
.L1:
    lda.w save_cursor_place
    dec a
    sta.b menu_hand_row
.L2:
    jsr.w MenuSaveCursorPlace
    jsr.w MenuHandTaskStart
    lda.b menu_hand_number
    inc a
    sta.b menu_saved_place
    lda.b #$52
    sta.b menu_step
    lda.b #$14
    sta.b menu_step_next
    jmp.w MenuScreenOn

; @routine C3:1CE3 MenuStepSaveAskOpen
; WHAT IT DOES: Menu step $15: opens the screen that shows the chosen saved game's party and asks if that
; place is to be written over.
; HOW: Takes that game's party in, draws, puts the cursor on the answers, and asks for a fade in to
; step $16.
; WAITS: for a vertical blank, at the end.
; Entry: nothing. Exit: nothing.
    %at($C31CE3, $C31D49)
MenuStepSaveAskOpen:
    jsr.w MenuScreenOff
    jsr.w MenuListParty
    jsr.w MenuSaveAskDraw
    jsr.w MenuSaveAskCursorData
    jsr.w MenuSaveAskCursorPlace
    jsr.w MenuHandTaskStart
    jsr.w MenuSaveAskScrollRows
    lda.b #$16
    sta.b menu_step_next
    lda.b #$01
    sta.b menu_step
    jmp.w MenuScreenOn

; @routine C3:1D03 MenuStepLoadOpen
; WHAT IT DOES: Menu step $20: opens the screen for loading, on which a new game can be begun as well.
; HOW: The cursor goes to the place that the cartridge RAM names as the last one, if any place holds a
; good game; choice 0 is the new game. Then the saved games' own fade in and step $21.
; WAITS: for a vertical blank, at the end.
; Entry: nothing. Exit: nothing.
    %at($C31D03, $C31D69)
MenuStepLoadOpen:
    jsr.w MenuScreenOff
    ldy.w #$0002
    sty.b menu_layer1_down
    jsr.w MenuMainLineSpacing
    lda.b #$E3
    trb.b menu_table_channels
    ldy.b zero_word
    sty.b menu_layer1_across
    sty.b menu_layer2_across
    sty.b menu_layer3_across
    lda.b #$02
    sta.b menu_hands_shown
    jsr.w MenuLoadScreenDraw
    jsr.w MenuLoadFigureColours
    jsr.w MenuLoadHandColours
    jsr.w MenuLoadCursorData
    ldy.b menu_saved_first_sum
    bne .L1
    ldy.b menu_saved_second_sum
    bne .L1
    ldy.b menu_saved_third_sum
    beq .L2
.L1:
    lda.l saved_last_place
    sta.b menu_hand_row
.L2:
    jsr.w MenuLoadCursorPlace
    jsr.w MenuHandTaskStart
    lda.b menu_hand_number
    sta.b menu_saved_place
    lda.b #$21
    sta.b menu_step_next
    lda.b #$52
    sta.b menu_step
    jmp.w MenuScreenOn

; @routine C3:1D51 MenuStepLoadAskOpen
; WHAT IT DOES: Menu step $22: opens the screen that shows the chosen saved game's party and asks if it
; is to be loaded.
; HOW: As step $15, with a text of its own and step $23 to follow.
; WAITS: for a vertical blank, at the end.
; Entry: nothing. Exit: nothing.
    %at($C31D51, $C31DB7)
MenuStepLoadAskOpen:
    jsr.w MenuScreenOff
    jsr.w MenuListParty
    jsr.w MenuLoadAskDraw
    jsr.w MenuSaveAskCursorData
    jsr.w MenuSaveAskCursorPlace
    jsr.w MenuHandTaskStart
    jsr.w MenuSaveAskScrollRows
    lda.b #$23
    sta.b menu_step_next
    lda.b #$01
    sta.b menu_step
    jmp.w MenuScreenOn
