; Event commands that ask for a battle, and the one that goes back to the saved game.

; @routine C0:A4F9 EventBattleAsSet
; WHAT IT DOES: Event command $4E: asks for a battle whose formation is already set.
; HOW: Counts the request at $56 up and clears the options at $078A.
; WAITS: no.
; Entry: nothing of its own. Exit: the script is left until the next pass.
    %at($C0A4F9, $C0A42E)
EventBattleAsSet:
    inc.b battle_wanted
    stz.w battle_enter_flags
    lda.b #$01
    jmp.w EventPassCommand

; @routine C0:A503 EventColosseumBattle
; WHAT IT DOES: Event command $AF: asks for a battle with formation 574 or 575 on background 28.
; HOW: $0201 chooses: not zero gives 574 and sets bit 3 of $1ED7, zero gives 575 and
; clears it. Bit 4 of $1ED7 goes to the battle as bit 3 of $11E4.
; WAITS: no.
; Entry: the choice in $0201. Exit: the script is left until the next pass.
    %at($C0A503, $C0A438)
EventColosseumBattle:
    lda.w menu_operand
    bne .L1
    ldx.w #$023F
    lda.w event_flags+87
    and.b #$F7
    sta.w event_flags+87
    bra .L2
.L1:
    ldx.w #$023E
    lda.w event_flags+87
    ora.b #$08
    sta.w event_flags+87
.L2:
    rep #$20
    txa
    sta.l bank0(battle_formation)
    lda.w #$001C
    sta.l bank0(battle_background)
    tdc
    sep #$20
    lda.b #$C0
    sta.w map_open_flags
    lda.w event_flags+87
    and.b #$10
    lsr a
    sta.l bank0(battle_request_flags)
    lda.b #$01
    sta.b battle_wanted
    lda.b #$C0
    sta.w battle_enter_flags
    lda.b #$01
    jmp.w EventPassCommand

; @routine C0:A54E EventTreasureBattle
; WHAT IT DOES: Event command $8E: asks for the battle that a treasure chest holds.
; HOW: The formation group is the one left in $0789 when the chest was opened, the
; background the map's own. The camera's and the party's tiles are saved to come back to.
; WAITS: no.
; Entry: the group in $0789. Exit: the script is left until the next pass.
    %at($C0A54E, $C0A483)
EventTreasureBattle:
    lda.w treasure_battle_group
    sta.b event_parameters
    lda.b #$3F
    sta.b event_parameters+1
    jsr.w EventPrepareBattle
    ldx.w camera_tile_x
    stx.w camera_start_x
    ldx.w leader_tile_x
    stx.w arrival_tile_x
    lda.b #$C0
    sta.w map_open_flags
    lda.b #$01
    jmp.w EventPassCommand

; @routine C0:A578 EventBattle
; WHAT IT DOES: Event command $4D: asks for a battle and comes back to the place as it is.
; HOW: Sets the formation and background, saves the camera's and the party's tiles, and
; marks the return with $E0.
; WAITS: no.
; Entry: the formation group, then background and options, after the command. Exit: the
; script is left until the next pass.
    %at($C0A578, $C0A4AD)
EventBattle:
    jsr.w EventPrepareBattle
    ldx.w camera_tile_x
    stx.w camera_start_x
    ldx.w leader_tile_x
    stx.w arrival_tile_x
    lda.b #$E0
    sta.w map_open_flags
    lda.b #$03
    jmp.w EventPassCommand

; @routine C0:A591 EventBattleReturnToCameraGoal
; WHAT IT DOES: Event command $4C: asks for a battle and comes back centred.
; HOW: As command $4D, but both the camera and the party come back to the tile in
; $0557, and the return is marked with $C0.
; WAITS: no.
; Entry: the formation group, then background and options, after the command. Exit: the
; script is left until the next pass.
    %at($C0A591, $C0A4C6)
EventBattleReturnToCameraGoal:
    jsr.w EventPrepareBattle
    ldx.w pan_target_x
    stx.w camera_start_x
    stx.w arrival_tile_x
    lda.b #$C0
    sta.w map_open_flags
    lda.b #$03
    jmp.w EventPassCommand

; @routine C0:A5A7 EventPrepareBattle
; WHAT IT DOES: Sets the formation, the background and the options for a battle the script asks for.
; HOW: A group at CF:5000 has two formations; a random number takes the first three
; times in four. Background 63 means the map's own. The top two bits go to $078A, and
; bit 4 of $1ED7 to the battle as bit 3 of $11E4.
; WAITS: no.
; Entry: the group in $EB, background and options in $EC. Exit: 1.
    %at($C0A5A7, $C0A4DC)
EventPrepareBattle:
    lda.b event_parameters
    rep #$20
    asl a
    asl a
    tax
    tdc
    sep #$20
    jsr.w FieldRandomFormation
    cmp.b #$C0
    bcc .L1
    inx
    inx
.L1:
    rep #$20
    lda.l event_battle_groups,x
    sta.l bank0(battle_formation)
    tdc
    sep #$20
    lda.b event_parameters+1
    and.b #$C0
    sta.w battle_enter_flags
    lda.b event_parameters+1
    and.b #$3F
    cmp.b #$3F
    bne .L2
    lda.w map_battle_background
    and.b #$7F
.L2:
    sta.l bank0(battle_background)
    tdc
    sta.l bank0(battle_background)+1
    lda.w event_flags+87
    and.b #$10
    lsr a
    sta.l bank0(battle_request_flags)
    lda.b #$01
    sta.b battle_wanted
    rts

; @routine C0:A5F3 EventReloadSavedGame
; WHAT IT DOES: Event command $4F: asks for the last saved game to be brought back.
; HOW: Sets the flag $11F1, which the field's main loop looks at.
; WAITS: no.
; Entry: nothing of its own. Exit: the script is left until the next pass.
    %at($C0A5F3, $C0A528)
EventReloadSavedGame:
    lda.b #$01
    sta.w reload_wanted
    lda.b #$01
    jmp.w EventPassCommand
