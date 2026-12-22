; Coming into the menu program, the menus it can open, and the loop that runs one.

; @routine C3:0000 MenuDoorOpen
; WHAT IT DOES: Door to the menu: opens the one that $0200 asks for.
; HOW: A jump, so that the caller's address does not depend on what follows.
; WAITS: until the player leaves the menu.
; Entry: nothing. Exit: nothing; the menu's answer is at $0205.
    %at($C30000, $C30000)
MenuDoorOpen:
    jmp.w MenuOpen

; @routine C3:0003 MenuDoorButtonsMember
; WHAT IT DOES: Door to the reading of the buttons for one party member, who may have the second pad.
; HOW: A jump.
; WAITS: no.
; Entry: the member at $0201. Exit: nothing.
    %at($C30003, $C30003)
MenuDoorButtonsMember:
    jmp.w MenuPadsReadMember

; @routine C3:0006 MenuDoorButtonsSetup
; WHAT IT DOES: Door to the setting up of the button reading: repeat times and the player's button layout.
; HOW: A jump.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C30006, $C30006)
MenuDoorButtonsSetup:
    jmp.w MenuPadsSetup

; @routine C3:0009 MenuDoorButtonsRead
; WHAT IT DOES: Door to the reading of the first pad's buttons.
; HOW: A jump.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C30009, $C30009)
MenuDoorButtonsRead:
    jmp.w MenuPadsReadPlain

; @routine C3:000C MenuDoorPlayTime
; WHAT IT DOES: Door to the play time clock, which goes on by one frame.
; HOW: A jump.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3000C, $C3000C)
MenuDoorPlayTime:
    jmp.w MenuPlayTimeFrame

; @routine C3:000F MenuDoorReload
; WHAT IT DOES: Door to the bringing back of the last game that was saved or loaded, after a defeat.
; HOW: A jump. $0205 tells afterwards if there was one.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3000F, $C3000F)
MenuDoorReload:
    jmp.w MenuReloadLastSave

; @routine C3:0012 MenuDoorC51C
; WHAT IT DOES: Door to the scene program at C3:C51C, which the field code asks for.
; HOW: A jump.
; WAITS: as that program does.
; Entry: nothing. Exit: nothing.
    %at($C30012, $C30012)
MenuDoorC51C:
    jmp.w EndingSceneRun

; @routine C3:0015 MenuDoorEquipMember
; WHAT IT DOES: Door to C3:96D2, which finds one party member and works on what he wears.
; HOW: A jump.
; WAITS: no.
; Entry: the member at $0201. Exit: nothing.
    %at($C30015, $C30015)
MenuDoorEquipMember:
    jmp.w MenuEquipBestFor

; @routine C3:0018 MenuDoorD57F
; WHAT IT DOES: Door to C3:D57F, which the world map code calls.
; HOW: A jump.
; WAITS: as that routine does.
; Entry: nothing. Exit: nothing.
    %at($C30018, $C30018)
MenuDoorD57F:
    jmp.w EndingGroundForWorld

; @routine C3:001B MenuOpen
; WHAT IT DOES: Opens the menu that $0200 asks for, runs it until it is left, and puts the
; screen out. When the main menu was left with a request for another menu ($0205 has its top
; bit set), that menu is run and the main menu then opens again.
; HOW: Sets up the direct page's zero word, the interrupt jumps, the screen and the tasks, then
; jumps by mode. After a game is loaded with the sound option at $1D4E bit 5 set, order $F3 goes
; to the sound program. Answer $FE runs the naming menu on the character at $0206 and $0207, any
; other runs mode 6 on the byte at $0206; $0201 is kept at $020F meanwhile.
; WAITS: until the player leaves the menu.
; Entry: mode at $0200, operands from $0201. Exit: nothing; the answer is at $0205.
    %at($C3001B, $C3001B)
MenuOpen:
    rep #$10
    sep #$20
    lda.b #$00
    pha
    plb
    ldx.w #$0000
    phx
    pld
    ldx.w #$0000
    stx.b zero_word
    lda.b #$7E
    sta.w WMADDH
    jsr.w MenuSetInterruptJumps
    lda.w menu_request
    cmp.b #$02
    bne .L1
    jsr.w MenuStartingValues
.L1:
    jsr.w MenuSetup
    jsr.w MenuRunMode
    jsl MenuPadsSetup
    lda.b #$8F
    sta.w INIDISP
    stz.w NMITIMEN
    stz.w MDMAEN
    stz.w HDMAEN
    lda.w menu_request
    cmp.b #$02
    bne .L2
    lda.w menu_answer
    bpl .L2
    lda.w config_display
    and.b #$20
    beq .L2
    lda.b #$FF
    jsr.w MenuSoundStereoOrMono
.L2:
    lda.w menu_request
    bne .L4
    lda.w menu_answer
    bpl .L4
    cmp.b #$FE
    bne .L3
    lda.b #$01
    sta.w menu_request
    lda.w menu_operand
    sta.w menu_operand_kept
    ldy.w menu_next_operand
    sty.w menu_operand
    jsl MenuDoorOpen
    lda.w menu_operand_kept
    sta.w menu_operand
    stz.w menu_request
    jmp.w MenuOpen
.L3:
    lda.b #$06
    sta.w menu_request
    lda.w menu_operand
    sta.w menu_operand_kept
    lda.w menu_next_operand
    sta.w menu_operand
    jsl MenuDoorOpen
    lda.w menu_operand_kept
    sta.w menu_operand
    stz.w menu_request
    jmp.w MenuOpen
.L4:
    rtl

; @routine C3:00C0 MenuSetInterruptJumps
; WHAT IT DOES: Points the game's two interrupt jumps in work RAM at the menu program.
; HOW: Writes a far jump (opcode $5C) at $1500, taken at the vertical blank, and one at $1504.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C300C0, $C300C0)
MenuSetInterruptJumps:
    lda.b #$5C
    sta.w vblank_jump
    sta.w timer_jump
    ldx.w #lo16(MenuVblankInterrupt)
    stx.w vblank_jump+1
    ldx.w #lo16(MenuEmptyInterrupt)
    stx.w timer_jump+1
    lda.b #$C3
    sta.w vblank_jump+3
    sta.w timer_jump+3
    rts

; @routine C3:00DD MenuRunMode
; WHAT IT DOES: Runs the menu that $0200 asks for.
; HOW: Jump table of nine modes.
; WAITS: until the menu is left.
; Entry: nothing. Exit: nothing.
    %at($C300DD, $C300DD)
MenuRunMode:
    tdc
    lda.w menu_request
    asl a
    tax
    jmp.w (MenuModeTable,x)

; @routine C3:00F8 MenuSetup
; WHAT IT DOES: Gets everything ready that all menus share.
; HOW: Clears the menu's variables, lists the party, keeps the party's order, sets the screen
; registers, the buttons and the line by line effects, clears the tasks, does what the mode
; itself needs and builds the window tiles.
; WAITS: no.
; Entry: mode at $0200. Exit: nothing.
    %at($C300F8, $C300F8)
MenuSetup:
    jsr.w MenuClearVariables
    jsr.w MenuListParty
    jsr.w MenuRememberParty
    jsl MenuScreenRegisters
    jsl MenuPadsSetup
    tdc
    jsl MenuWindowShading
    jsr.w MenuWindowMaskStart
    jsr.w MenuTasksClear
    jsr.w MenuLoadForMode
    jmp.w MenuWindowDesignSet

; @routine C3:011A MenuModeMain
; WHAT IT DOES: Mode 0: the main menu.
; HOW: Starts the menu loop at its first step.
; WAITS: until the menu is left.
; Entry: nothing. Exit: nothing.
    %at($C3011A, $C3011A)
MenuModeMain:
    lda.b #$04
    sta.b menu_step
    jmp.w MenuLoop

; @routine C3:0121 MenuModeShop
; WHAT IT DOES: Mode 3: a shop.
; HOW: Puts the player's text colour in place and starts the menu loop at the shop's first step.
; WAITS: until the shop is left.
; Entry: the shop at $0201. Exit: nothing.
    %at($C30121, $C30121)
MenuModeShop:
    jsr.w MenuLetterColourSet
    lda.b #$24
    sta.b menu_step
    jmp.w MenuLoop

; @routine C3:012B MenuModeParty
; WHAT IT DOES: Mode 4: the menu where parties are put together.
; HOW: Text colour, the remembered place of the hand cleared, then the menu loop.
; WAITS: until the menu is left.
; Entry: nothing. Exit: nothing.
    %at($C3012B, $C3012B)
MenuModeParty:
    jsr.w MenuLetterColourSet
    jsr.w MenuForgetHandPlace
    lda.b #$2C
    sta.b menu_step
    jmp.w MenuLoop

; @routine C3:0138 MenuForgetHandPlace
; WHAT IT DOES: Forgets where the hand last stood: the word at $8E becomes 0.
; HOW: One store.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C30138, $C30138)
MenuForgetHandPlace:
    tdc
    tay
    sty.b menu_list_place_kept
    rts

; @routine C3:013D MenuModeFive
; WHAT IT DOES: Mode 5: a menu whose first step, $2F, shows one character's portrait.
; HOW: Text colour, the remembered place of the hand cleared, then the menu loop.
; WAITS: until the menu is left.
; Entry: nothing. Exit: nothing.
    %at($C3013D, $C3013D)
MenuModeFive:
    jsr.w MenuLetterColourSet
    jsr.w MenuForgetHandPlace
    lda.b #$2F
    sta.b menu_step
    bra MenuLoop

; @routine C3:0149 MenuModeSix
; WHAT IT DOES: Mode 6: a menu the main menu can ask for, which begins at step $3F.
; HOW: Text colour, then the menu loop. Only the Japanese version has a screen at that step;
; the US version's step $3F clears a work table and nothing more.
; WAITS: until the menu is left.
; Entry: its operand at $0201. Exit: nothing.
    %at($C30149, $C30149)
MenuModeSix:
    jsr.w MenuLetterColourSet
    lda.b #$3F
    sta.b menu_step
    bra MenuLoop

; @routine C3:0152 MenuModeColosseum
; WHAT IT DOES: Mode 7: the colosseum's menu.
; HOW: Text colour, the places at $79 to $7B cleared, the answer set to $FF until something is
; staked, then the menu loop.
; WAITS: until the menu is left.
; Entry: nothing. Exit: nothing.
    %at($C30152, $C30152)
MenuModeColosseum:
    jsr.w MenuLetterColourSet
    stz.b skill_kind_attributes
    stz.b skill_kind_attributes+1
    stz.b skill_kind_attributes+2
    lda.b #$FF
    sta.w menu_answer
    lda.b #$71
    sta.b menu_step
    bra MenuLoop

; @routine C3:0166 MenuModeLastBattle
; WHAT IT DOES: Mode 8: the order of the fighters in the last battle.
; HOW: Text colour, then the menu loop.
; WAITS: until the menu is left.
; Entry: nothing. Exit: nothing.
    %at($C30166, $C30166)
MenuModeLastBattle:
    jsr.w MenuLetterColourSet
    lda.b #$73
    sta.b menu_step
    bra MenuLoop

; @routine C3:016F MenuModeLoad
; WHAT IT DOES: Mode 2: the choice of a saved game. With no saved game on the cartridge the
; menu is left at once and a new game begins.
; HOW: Counts the visit at $30:7FF1, which stirs the chances. If the cartridge RAM carries the
; game's mark, song 1 is started and the menu begins; if not, the saved games have just been
; cleared, the starting values are written, and the loop is given the leaving step.
; WAITS: until the menu is left.
; Entry: nothing. Exit: nothing.
    %at($C3016F, $C3016F)
MenuModeLoad:
    lda.l saved_random_start
    inc a
    sta.l saved_random_start
    jsl MenuPadsSetup
    jsr.w MenuCheckSaveMemory
    bcc .L1
    lda.b #$01
    sta.w sound_operand_1
    lda.b #$10
    sta.w sound_command
    lda.b #$80
    sta.w sound_operand_2
    jsl SoundDoorRequest
    lda.b #$FF
    sta.w menu_answer
    lda.b #$20
    sta.b menu_step
    bra MenuLoop
.L1:
    jsr.w MenuPlayTimeClear
    lda.b #$01
    sta.w save_cursor_place
    stz.w last_saved_place
    lda.b #$FF
    sta.b menu_step
    stz.w menu_answer
    bra MenuLoop

; @routine C3:01B3 MenuModeName
; WHAT IT DOES: Mode 1: a character is given a name.
; HOW: Text colour, then the menu loop.
; WAITS: until the menu is left.
; Entry: the character at $0201. Exit: nothing.
    %at($C301B3, $C301B3)
MenuModeName:
    jsr.w MenuLetterColourSet
    lda.b #$5D
    sta.b menu_step

; @routine C3:01BA MenuLoop
; WHAT IT DOES: The menu program's loop: once a frame, the step at $26, all tasks (hands,
; portraits, arrows), the wait for the vertical blank with the buttons read, and the timer.
; HOW: The step number is an index into a table of routines; each step sets the next one.
; Step $FF leaves, with the line by line effects off.
; WAITS: one vertical blank each time round, until a step asks to leave.
; Entry: the first step at $26. Exit: nothing.
    %at($C301BA, $C301BA)
MenuLoop:
    jsr.w MenuVblankSend
.L1:
    tdc
    lda.b menu_step
    cmp.b #$FF
    beq .L2
    rep #$20
    asl a
    tax
    sep #$20
    jsr.w (MenuStepTable,x)
    jsr.w MenuTasksRun
    jsr.w MenuFrameEnd
    jsr.w MenuLeaveWhenTimeIsUp
    bra .L1
.L2:
    stz.b menu_table_channels
    rts

; @routine C3:02DB MenuLeaveWhenTimeIsUp
; WHAT IT DOES: Leaves the menu when an event's timer that may do so has run out.
; HOW: Needs bit 5 of the timer's flags at $1188 and its count at $1189 to be 0. The next step
; is the fade out ($26 = 0) with leaving after it ($27 = $FF), the answer is 5, and $B4 keeps
; this from being done twice.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C302DB, $C302DB)
MenuLeaveWhenTimeIsUp:
    lda.b menu_shared_flag_2
    bne .L1
    lda.w timer_1_flags
    bit.b #$20
    beq .L1
    ldy.w timer_1_frames
    bne .L1
    lda.b #$FF
    sta.b menu_step_next
    stz.b menu_step
    lda.b #$05
    sta.w menu_answer
    sta.b menu_shared_flag_2
.L1:
    rts

; The jump table of MenuRunMode.
    %at($C300E6, $C300E6)
MenuModeTable:
    dw lo16(MenuModeMain)
    dw lo16(MenuModeName)
    dw lo16(MenuModeLoad)
    dw lo16(MenuModeShop)
    dw lo16(MenuModeParty)
    dw lo16(MenuModeFive)
    dw lo16(MenuModeSix)
    dw lo16(MenuModeColosseum)
    dw lo16(MenuModeLastBattle)

; The jump table of MenuLoop.
    %at($C301DB, $C301DB)
MenuStepTable:
if !JP
    dw lo16(MenuStepFadeOut)
    dw lo16(MenuStepFadeIn)
    dw lo16(MenuStepFadeWait)
    dw lo16(MenuStepMainAgain)
    dw lo16(MenuStepMainOpen)
    dw lo16(MenuStepMain)
    dw lo16(MenuStepMemberChoose)
    dw lo16(MenuStepItemOpen)
    dw lo16(MenuStepItem)
    dw lo16(MenuStepSkillsOpen)
    dw lo16(MenuStepSkills)
    dw lo16(MenuStepStatusOpen)
    dw lo16(MenuStepStatus)
    dw lo16(MenuStepConfigOpen)
    dw lo16(MenuStepSettings)
    dw lo16(MenuStepOrderFirst)
    dw lo16(MenuStepOrderSecond)
    dw lo16(MenuStepOrderSwap)
    dw lo16(MenuStepOrderRow)
    dw lo16(MenuStepSaveOpen)
    dw lo16(MenuStepSaveChoose)
    dw lo16(MenuStepSaveAskOpen)
    dw lo16(MenuStepSaveAsk)
    dw lo16(MenuStepBagOptions)
    dw lo16(MenuStepRareList)
    dw lo16(MenuStepBagSecond)
    dw lo16(MenuStepMagicList)
    dw lo16(MenuStepLoreList)
    dw lo16(MenuStepDanceList)
    dw lo16(MenuStepRageList)
    dw lo16(MenuStepEsperList)
    dw lo16(MenuStepSaveAsk)
    dw lo16(MenuStepLoadOpen)
    dw lo16(MenuStepLoadChoose)
    dw lo16(MenuStepLoadAskOpen)
    dw lo16(MenuStepLoadAsk)
    dw lo16(MenuShopOpen)
    dw lo16(MenuStepShopChoice)
    dw lo16(MenuStepShopBuyList)
    dw lo16(MenuStepShopBuyAmount)
    dw lo16(ShopStepBought)
    dw lo16(ShopStepSellChoose)
    dw lo16(ShopStepSellNumber)
    dw lo16(ShopStepSold)
    dw lo16(MenuStepGroupsOpen)
    dw lo16(MenuStepGroupsFirst)
    dw lo16(MenuStepGroupsSecond)
    dw lo16(MenuGroupsPortraitStart)
    dw lo16(MenuGroupOrder)
    dw lo16(MenuGroupOrder)
    dw lo16(MenuGroupOrder)
    dw lo16(MenuStepBlitzList)
    dw lo16(MenuStepEsperRefused)
    dw lo16(MenuStepEquipOpen)
    dw lo16(MenuStepEquipOptions)
    dw lo16(MenuStepMembersAll)
    dw lo16(MenuStepPartyGearOpen)
    dw lo16(MenuStepGearOfAllLeave)
    dw lo16(MenuStepMagicOnMember)
    dw lo16(MenuStepSpellOnOne)
    dw lo16(MenuStepMagicBack)
    dw lo16(MenuStepSpellOnAll)
    dw lo16(MenuStepSwdTechList)
    dw lo16(MenuStepSwordNameOpen)
    dw lo16(MenuStepSwordNamePlace)
    dw lo16(MenuStepSwordNameLetter)
    dw lo16(MenuStepLookOpen)
    dw lo16(MenuStepLook)
    dw lo16(MenuItemListLayout)
    dw lo16(MenuItemListLayout)
    dw lo16(MenuItemListLayout)
    dw lo16(MenuStepArrangeOpen)
    dw lo16(MenuStepArrangeMember)
    dw lo16(MenuStepPadsOpen)
    dw lo16(MenuStepButtons)
    dw lo16(MenuStepPadsOpenOwn)
    dw lo16(MenuStepPads)
    dw lo16(MenuStepEsperPage)
    dw lo16(MenuStepSwordNameScrollDown)
    dw lo16(MenuStepSwordNameScrollUp)
    dw lo16(MenuStepConfigScrollDown)
    dw lo16(MenuStepConfigScrollUp)
    dw lo16(MenuStepSavedFadeIn)
    dw lo16(MenuStepSavedFadeOut)
    dw lo16(MenuStepSavedFadeWait)
    dw lo16(MenuStepEquipSlot)
    dw lo16(MenuStepRemoveSlot)
    dw lo16(MenuStepEquipItem)
    dw lo16(MenuStepRelicOpen)
    dw lo16(MenuStepRelicChoices)
    dw lo16(MenuStepRelicSlot)
    dw lo16(MenuStepRelicItem)
    dw lo16(MenuStepRelicRemoveSlot)
    dw lo16(MenuStepNameOpen)
    dw lo16(MenuStepItemDetails)
    dw lo16(MenuStepNameTurning)
    dw lo16(MenuStepNamePageDown)
    dw lo16(MenuStepNamePageUp)
    dw lo16(MenuStepArrangeFirst)
    dw lo16(MenuStepArrangeSecond)
    dw lo16(MenuStepItemUsers)
    dw lo16(MenuStepSlideAcross)
    dw lo16(MenuStepGroupsFadeIn)
    dw lo16(MenuStepGroupsFadeOut)
    dw lo16(MenuStepGroupsFadeWait)
    dw lo16(MenuStepGroupsMessage)
    dw lo16(MenuStepCommandChoice)
    dw lo16(MenuStepBackOnly)
    dw lo16(MenuStepRelicNotice)
    dw lo16(MenuStepEquipBestOpen)
    dw lo16(MenuStepEquipEmptyOpen)
    dw lo16(MenuStepItemUseOpen)
    dw lo16(MenuStepItemUse)
    dw lo16(MenuStepBetOpen)
    dw lo16(MenuStepBet)
    dw lo16(MenuStepLastOrderOpen)
    dw lo16(MenuStepLastOrder)
    dw lo16(MenuStepFighterOpen)
    dw lo16(MenuStepFighter)
    dw lo16(MenuStepItemReopen)
    skip 2
    dw lo16(MenuStepRelicSlotsOpen)
    dw lo16(MenuStepRelicRemoveOpen)
    skip 2
    skip 2
    dw lo16(MenuStepGroupsReopen)
    dw lo16(MenuStepEquipSlotsOpen)
    dw lo16(MenuStepRemoveSlotsOpen)
else
    dw lo16(MenuStepFadeOut)
    dw lo16(MenuStepFadeIn)
    dw lo16(MenuStepFadeWait)
    dw lo16(MenuStepMainAgain)
    dw lo16(MenuStepMainOpen)
    dw lo16(MenuStepMain)
    dw lo16(MenuStepMemberChoose)
    dw lo16(MenuStepItemOpen)
    dw lo16(MenuStepItem)
    dw lo16(MenuStepSkillsOpen)
    dw lo16(MenuStepSkills)
    dw lo16(MenuStepStatusOpen)
    dw lo16(MenuStepStatus)
    dw lo16(MenuStepConfigOpen)
    dw lo16(MenuStepSettings)
    dw lo16(MenuStepOrderFirst)
    dw lo16(MenuStepOrderSecond)
    dw lo16(MenuStepOrderSwap)
    dw lo16(MenuStepOrderRow)
    dw lo16(MenuStepSaveOpen)
    dw lo16(MenuStepSaveChoose)
    dw lo16(MenuStepSaveAskOpen)
    dw lo16(MenuStepSaveAsk)
    dw lo16(MenuStepBagOptions)
    dw lo16(MenuStepRareList)
    dw lo16(MenuStepBagSecond)
    dw lo16(MenuStepMagicList)
    dw lo16(MenuStepLoreList)
    dw lo16(MenuStepDanceList)
    dw lo16(MenuStepRageList)
    dw lo16(MenuStepEsperList)
    dw lo16(MenuStepSaveAsk)
    dw lo16(MenuStepLoadOpen)
    dw lo16(MenuStepLoadChoose)
    dw lo16(MenuStepLoadAskOpen)
    dw lo16(MenuStepLoadAsk)
    dw lo16(MenuStepShopOpen)
    dw lo16(MenuStepShopChoice)
    dw lo16(MenuStepShopBuyList)
    dw lo16(MenuStepShopBuyAmount)
    dw lo16(ShopStepBought)
    dw lo16(ShopStepSellChoose)
    dw lo16(ShopStepSellNumber)
    dw lo16(ShopStepSold)
    dw lo16(MenuStepGroupsOpen)
    dw lo16(MenuStepGroupsFirst)
    dw lo16(MenuStepGroupsSecond)
    dw lo16(MenuGroupsPortraitStart)
    dw lo16(MenuGroupOrder)
    dw lo16(MenuGroupOrder)
    dw lo16(MenuGroupOrder)
    dw lo16(MenuStepBlitzList)
    dw lo16(MenuStepEsperRefused)
    dw lo16(MenuStepEquipOpen)
    dw lo16(MenuStepEquipOptions)
    dw lo16(MenuStepMembersAll)
    dw lo16(MenuStepPartyGearOpen)
    dw lo16(MenuStepGearOfAllLeave)
    dw lo16(MenuStepMagicOnMember)
    dw lo16(MenuStepSpellOnOne)
    dw lo16(MenuStepMagicBack)
    dw lo16(MenuStepSpellOnAll)
    dw lo16(MenuStepSwdTechList)
    dw lo16(MenuLetterStripClear)
    dw lo16(MenuLetterStripClear)
    dw lo16(MenuLetterStripClear)
    dw lo16(MenuStepLookOpen)
    dw lo16(MenuStepLook)
    dw lo16(MenuItemListLayout)
    dw lo16(MenuItemListLayout)
    dw lo16(MenuItemListLayout)
    dw lo16(MenuStepArrangeOpen)
    dw lo16(MenuStepArrangeMember)
    dw lo16(MenuStepPadsOpen)
    dw lo16(MenuStepPadsOpen)
    dw lo16(MenuStepPadsOpen)
    dw lo16(MenuStepPads)
    dw lo16(MenuStepEsperPage)
    dw lo16(MenuLetterStripClear)
    dw lo16(MenuLetterStripClear)
    dw lo16(MenuStepConfigScrollDown)
    dw lo16(MenuStepConfigScrollUp)
    dw lo16(MenuStepSavedFadeIn)
    dw lo16(MenuStepSavedFadeOut)
    dw lo16(MenuStepSavedFadeWait)
    dw lo16(MenuStepEquipSlot)
    dw lo16(MenuStepRemoveSlot)
    dw lo16(MenuStepEquipItem)
    dw lo16(MenuStepRelicOpen)
    dw lo16(MenuStepRelicChoices)
    dw lo16(MenuStepRelicSlot)
    dw lo16(MenuStepRelicItem)
    dw lo16(MenuStepRelicRemoveSlot)
    dw lo16(MenuStepNameOpen)
    dw lo16(MenuStepItemDetails)
    dw lo16(MenuStepName)
    dw lo16(MenuNameEdit)
    dw lo16(MenuNameEdit)
    dw lo16(MenuStepArrangeFirst)
    dw lo16(MenuStepArrangeSecond)
    dw lo16(MenuStepItemUsers)
    dw lo16(MenuStepSlideAcross)
    dw lo16(MenuStepGroupsFadeIn)
    dw lo16(MenuStepGroupsFadeOut)
    dw lo16(MenuStepGroupsFadeWait)
    dw lo16(MenuStepGroupsMessage)
    dw lo16(MenuStepCommandChoice)
    dw lo16(MenuStepBackOnly)
    dw lo16(MenuStepRelicNotice)
    dw lo16(MenuStepEquipBestOpen)
    dw lo16(MenuStepEquipEmptyOpen)
    dw lo16(MenuStepItemUseOpen)
    dw lo16(MenuStepItemUse)
    dw lo16(MenuStepBetOpen)
    dw lo16(MenuStepBet)
    dw lo16(MenuStepLastOrderOpen)
    dw lo16(MenuStepLastOrder)
    dw lo16(MenuStepFighterOpen)
    dw lo16(MenuStepFighter)
    dw lo16(MenuStepItemReopen)
    skip 2
    dw lo16(MenuStepRelicSlotsOpen)
    dw lo16(MenuStepRelicRemoveOpen)
    skip 2
    skip 2
    dw lo16(MenuStepGroupsReopen)
    dw lo16(MenuStepEquipSlotsOpen)
    dw lo16(MenuStepRemoveSlotsOpen)
endif
