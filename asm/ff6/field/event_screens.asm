; Event commands that leave the map for another screen: menus, scenes, the world's own shows, the end.

; @routine C0:B00F EventNameCharacter
; WHAT IT DOES: Event command $98: opens the menu where a character is given a name.
; HOW: The menu program is told where the character's 37 bytes are. The map is loaded
; again afterwards ($84), with $E0 in $11FA for how.
; WAITS: as the menu does.
; Entry: acc goes to the character finder; the character in $EB.
; Exit: the accumulator; the event stops for this frame.
    %at($C0B00F, $C0AF44)
EventNameCharacter:
    jsr.w EventCharacterOffset
    rep #$20
    tya
    clc
    adc.w #$1600
    sta.w menu_operand
    tdc
    sep #$20
    lda.b #$01
    sta.w menu_request
    jsr.w FieldCallMenu
    lda.b #$01
    sta.b map_wanted
    lda.b #$E0
    sta.w map_open_flags
    lda.b #$02
    jmp.w EventPassCommand

; @routine C0:B035 EventChooseParties
; WHAT IT DOES: Event command $99: opens the menu where the parties are put together.
; HOW: The object shown now is noted as the party's first, and the other three places are
; emptied. The menu gets the number of parties and a word with one bit for each
; character. Afterwards the list of objects and the party's leader are worked out anew.
; WAITS: as the menu does.
; Entry: the number of parties in $EB, the characters in $EC.
; Exit: the accumulator; the event stops for this frame.
    %at($C0B035, $C0AF6A)
EventChooseParties:
    ldy.w leader_object
    sty.w party_objects
    ldy.w #$07D9
    sty.w party_objects+2
    sty.w party_objects+4
    sty.w party_objects+6
    lda.b event_parameters
    sta.w menu_operand
    ldx.b event_parameters+1
    stx.w menu_operand_second
    lda.b #$04
    sta.w menu_request
    jsr.w FieldCallMenu
    jsr.w ObjectBuildOrder
    jsr.w FieldGatherParty
    lda.b #$01
    sta.b map_wanted
    lda.b #$C0
    sta.w map_open_flags
    lda.b #$04
    jmp.w EventPassCommand

; @routine C0:B06D EventOpenShop
; WHAT IT DOES: Event command $9B: opens a shop.
; HOW: The menu gets the shop's number and which character is shown on the map.
; WAITS: as the menu does.
; Entry: the shop in $EB. Exit: the accumulator; the event stops for this frame.
    %at($C0B06D, $C0AFA2)
EventOpenShop:
    lda.b event_parameters
    sta.w menu_operand
    ldy.w leader_object
    lda.w object_picture_set,y
    sta.w menu_operand_second
    lda.b #$03
    sta.w menu_request
    jsr.w FieldCallMenu
    lda.b #$01
    sta.b map_wanted
    lda.b #$02
    jmp.w EventPassCommand

; @routine C0:B08C EventEquipCharacter
; WHAT IT DOES: Event command $9C: has the menu program see to a character's equipment,
; with no screen shown.
; HOW: Goes through the menu program's door for it, then adds up again what the party's
; equipment does on the map.
; WAITS: no.
; Entry: the character in $EB. Exit: what the event loop hands back.
    %at($C0B08C, $C0AFC1)
EventEquipCharacter:
    lda.b event_parameters
    sta.w menu_operand
    jsr.w FieldCallMenuExtra
    jsr.w FieldGatherWornEffects
    lda.b #$02
    jmp.w EventNextCommand

; @routine C0:B09C EventLastBattleOrder
; WHAT IT DOES: Event command $9D: opens the menu where the order of the fighters in the
; last battle is set.
; HOW: Menu 8; the map is loaded again afterwards.
; WAITS: as the menu does.
; Entry: nothing. Exit: the accumulator; the event stops for this frame.
    %at($C0B09C, $C0AFD1)
EventLastBattleOrder:
    lda.b #$08
    sta.w menu_request
    jsr.w FieldCallMenu
    lda.b #$01
    sta.b map_wanted
    lda.b #$E0
    sta.w map_open_flags
    lda.b #$01
    jmp.w EventPassCommand

; @routine C0:B0B2 EventColosseumMenu
; WHAT IT DOES: Event command $9A: opens the menu where something is staked at the colosseum.
; HOW: The menu's answer is at $0205, $FF if nothing was chosen. Event flag $1EE (bit 6
; of $1EBD) is set if something was, and cleared if not.
; WAITS: as the menu does.
; Entry: nothing. Exit: the accumulator; the event stops for this frame.
    %at($C0B0B2, $C0AFE7)
EventColosseumMenu:
    lda.b #$07
    sta.w menu_request
    jsr.w FieldCallMenu
    lda.w menu_answer
    cmp.b #$FF
    beq .L1
    lda.b #$40
    bra .L2
.L1:
    tdc
.L2:
    sta.b field_scratch_1
    lda.w event_flags+61
    and.b #$BF
    ora.b field_scratch_1
    sta.w event_flags+61
    lda.b #$C0
    sta.w map_open_flags
    lda.b #$01
    sta.b map_wanted
    lda.b #$01
    jmp.w EventPassCommand

; @routine C0:B91B EventLoadMenu
; WHAT IT DOES: Event command $AB: opens the menu where a saved game is chosen.
; HOW: The random numbers start from a byte that cartridge RAM keeps and that moves on by
; 13 each time, so that no two starts are alike. Event flag $2FF takes the top bit of the
; menu's answer at $0205.
; WAITS: as the menu does, and then for a vertical blank.
; Entry: nothing. Exit: what the event loop hands back.
    %at($C0B91B, $C0B850)
EventLoadMenu:
    lda.b #$02
    sta.w menu_request
    jsr.w FieldCallMenu
    lda.l saved_random_start
    clc
    adc.b #$0D
    sta.l saved_random_start
    sta.w field_random_index
    sta.w danger_random_index
    sta.w formation_random_index
    sta.w danger_random_shift
    sta.w formation_random_shift
    sta.w formations_met_index
    lda.w menu_answer
    and.b #$80
    sta.b field_scratch_1
    lda.w event_roster_second+1
    and.b #$7F
    ora.b field_scratch_1
    sta.w event_roster_second+1
    stz.b field_same_map
    jsr.w FieldGatherWornEffects
    jsr.w FieldScreenOn
    lda.b #$01
    jmp.w EventNextCommand

; @routine C0:B95E EventStartLoadedGame
; WHAT IT DOES: Event command $AC: puts the characters of a loaded game on the map.
; HOW: One call, to the routine that sets the objects up from the character records.
; WAITS: no.
; Entry: nothing. Exit: what the event loop hands back.
    %at($C0B95E, $C0B893)
EventStartLoadedGame:
    jsr.w FieldRestorePartyObjects
    lda.b #$01
    jmp.w EventNextCommand

; @routine C0:B966 EventCutsceneFirst
; WHAT IT DOES: Event command $A9: runs the cutscene program from its first entry.
; HOW: Event flag $2FF takes the top bit of what the program leaves at $0200.
; WAITS: as the cutscene does, and then for a vertical blank.
; Entry: acc, whose high byte goes on. Exit: what the event loop hands back.
    %at($C0B966, $C0B89B)
EventCutsceneFirst:
    jsr.w FieldSaveDirectPage
    jsr.w FieldScreenOff
    jsl CutsceneDoorFirst
    jsr.w FieldRestoreDirectPage
    jsr.w FieldScreenOff
    jsr.w FieldSetInterrupts
    lda.w menu_request
    and.b #$80
    sta.b field_scratch_1
    lda.w event_roster_second+1
    and.b #$7F
    ora.b field_scratch_1
    sta.w event_roster_second+1
    jsr.w FieldScreenOn
    lda.b #$01
    jmp.w EventNextCommand

; @routine C0:B992 EventCutsceneSecond
; WHAT IT DOES: Event command $AA: runs the cutscene program from its second entry.
; HOW: Event flag $2FF takes the top bit of what the program leaves at $0200.
; WAITS: as the cutscene does, and then for a vertical blank.
; Entry: acc, whose high byte goes on. Exit: what the event loop hands back.
    %at($C0B992, $C0B8C7)
EventCutsceneSecond:
    jsr.w FieldSaveDirectPage
    jsr.w FieldScreenOff
    jsl CutsceneDoorSecond
    jsr.w FieldRestoreDirectPage
    jsr.w FieldScreenOff
    jsr.w FieldSetInterrupts
    lda.w menu_request
    and.b #$80
    sta.b field_scratch_1
    lda.w event_roster_second+1
    and.b #$7F
    ora.b field_scratch_1
    sta.w event_roster_second+1
    jsr.w FieldScreenOn
    lda.b #$01
    jmp.w EventNextCommand

; @routine C0:B9BE EventTheEnd
; WHAT IT DOES: Event command $BB: goes to the program of bank E5 that ends the game.
; HOW: Turns the screen and interrupts off and jumps; nothing comes back.
; WAITS: for ever.
; Entry: nothing. Exit: none.
    %at($C0B9BE, $C0B8F3)
EventTheEnd:
    jsr.w FieldScreenOff
    jml EndingTheEnd

; @routine C0:B9C5 EventWorldSceneFirst
; WHAT IT DOES: Event command $AE: runs the first of the two scenes the world program has
; for the map's events.
; HOW: Leaves the map, goes through the world program's door at EE:0012, comes back.
; WAITS: as the scene does, and then for a vertical blank.
; Entry: nothing. Exit: what the event loop hands back.
    %at($C0B9C5, $C0B8FA)
EventWorldSceneFirst:
    jsr.w FieldSaveDirectPage
    jsr.w FieldScreenOff
    phd
    phb
    php
    jsl WorldDoorTunnelRide
    plp
    plb
    pld
    tdc
    jsr.w FieldRestoreDirectPage
    jsr.w FieldScreenOff
    jsr.w FieldSetInterrupts
    jsr.w FieldScreenOn
    lda.b #$01
    jmp.w EventNextCommand

; @routine C0:B9E7 EventWorldSceneSecond
; WHAT IT DOES: Event command $BF: runs the second of the two scenes the world program has
; for the map's events.
; HOW: Leaves the map, goes through the world program's door at EE:0015, comes back.
; WAITS: as the scene does, and then for a vertical blank.
; Entry: nothing. Exit: what the event loop hands back.
    %at($C0B9E7, $C0B91C)
EventWorldSceneSecond:
    jsr.w FieldSaveDirectPage
    jsr.w FieldScreenOff
    phd
    phb
    php
    jsl WorldDoorFarFlight
    plp
    plb
    pld
    tdc
    jsr.w FieldRestoreDirectPage
    jsr.w FieldScreenOff
    jsr.w FieldSetInterrupts
    jsr.w FieldScreenOn
    lda.b #$01
    jmp.w EventNextCommand

; @routine C0:BA31 EventEndingScene
; WHAT IT DOES: Event command $BA: shows one of the scenes the menu program holds for the ending.
; HOW: The scene's number goes to $0201, and the menu program is entered at C3:0012.
; WAITS: as the scene does, and then for a vertical blank.
; Entry: acc, whose high byte goes on; the scene in $EB. Exit: what the event loop hands back.
    %at($C0BA31, $C0B966)
EventEndingScene:
    lda.b event_parameters
    sta.w menu_operand
    jsr.w FieldSaveDirectPage
    jsr.w FieldScreenOff
    jsl MenuDoorC51C
    jsr.w FieldRestoreDirectPage
    jsr.w FieldScreenOff
    jsr.w FieldSetInterrupts
    jsr.w FieldScreenOn
    lda.b #$02
    jmp.w EventNextCommand

; @routine C0:BA51 EventCutsceneThird
; WHAT IT DOES: Event command $A8: runs the cutscene program from its third entry.
; HOW: The screen and interrupts are left off afterwards.
; WAITS: as the cutscene does.
; Entry: acc, whose high byte goes on. Exit: what the event loop hands back.
    %at($C0BA51, $C0B986)
EventCutsceneThird:
    jsr.w FieldSaveDirectPage
    jsr.w FieldScreenOff
    jsl CutsceneDoorThird
    jsr.w FieldRestoreDirectPage
    jsr.w FieldScreenOff
    jsr.w FieldSetInterrupts
    lda.b #$01
    jmp.w EventNextCommand

; @routine C0:BA69 EventCutsceneFourth
; WHAT IT DOES: Event command $AD: runs the cutscene program from its fourth entry.
; HOW: The screen and interrupts are left off afterwards.
; WAITS: as the cutscene does.
; Entry: acc, whose high byte goes on. Exit: what the event loop hands back.
    %at($C0BA69, $C0B99E)
EventCutsceneFourth:
    jsr.w FieldSaveDirectPage
    jsr.w FieldScreenOff
    jsl CutsceneDoorFourth
    jsr.w FieldRestoreDirectPage
    jsr.w FieldScreenOff
    jsr.w FieldSetInterrupts
    lda.b #$01
    jmp.w EventNextCommand
