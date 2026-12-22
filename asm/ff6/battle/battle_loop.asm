; The battle's doors from the other programs, and the loop that runs a battle from beginning to end.

; @routine C2:0000 BattleDoorFight
; WHAT IT DOES: Door to a whole battle, for the field and world programs.
; HOW: A jump, so that the caller's address does not depend on what follows.
; WAITS: as the battle does.
; Entry: nothing. Exit: nothing, when the battle is over.
    %at($C20000, $C20000)
BattleDoorFight:
    jmp.w BattleStart

; @routine C2:0003 BattleDoorTimePasses
; WHAT IT DOES: Door to the step that lets battle time pass, for the battle's display program.
; HOW: A jump.
; WAITS: no.
; Entry: nothing. Exit: A as the step leaves it.
    %at($C20003, $C20003)
BattleDoorTimePasses:
    jmp.w BattleClockTick

; @routine C2:0006 BattleDoorEquipmentStats
; WHAT IT DOES: Door to the sum of a character's own values and his equipment, for the menu and
; the field.
; HOW: A jump. X and Y are 16 bits wide here; the sum saves both and puts them back.
; WAITS: no.
; Entry: A the character's number. Exit: nothing.
    %at($C20006, $C20006)
BattleDoorEquipmentStats:
    jmp.w BattleEquipmentSum

; @routine C2:0009 BattleDoorMenuDamage
; WHAT IT DOES: Door to the battle's reckoning of a cure or of damage outside a battle, for the menu.
; HOW: A jump.
; WAITS: no.
; Entry: A what is used, X which of the reckonings. Exit: nothing.
    %at($C20009, $C20009)
BattleDoorMenuDamage:
    jmp.w BattleMenuWorkOutDamage

; @routine C2:000C BattleStart
; WHAT IT DOES: Runs a battle: puts the statuses and the remembered commands in order, then sets
; the battle up and plays it.
; HOW: Sets bytes to 8 bits wide and the data bank to $7E, wipes what the setup expects to be
; clean, and runs on into the setup.
; WAITS: as the battle does.
; Entry: nothing. Exit: nothing, when the battle is over.
    %at($C2000C, $C2000C)
BattleStart:
    php
    sep #$30
    lda.b #$7E
    pha
    plb
    jsr.w BattleClearLastingState

; @routine C2:0016 BattleSetUpAndRun
; WHAT IT DOES: Sets a battle up from its formation and plays it. The arena and battles that
; follow one upon another come back here for the next one.
; HOW: The setup, then the loop.
; WAITS: as the battle does.
; Entry: nothing. Exit: A and Y as the battle's end leaves them.
    %at($C20016, $C20016)
BattleSetUpAndRun:
    jsr.w BattleOpen

; @routine C2:0019 BattleLoop
; WHAT IT DOES: The battle's heart. Each time round it lets the display run a frame, puts the
; party's gear in order, and then does the first of these that there is to do: an action that must
; come at once, a counterattack, the end of the battle, a battler whose gauge has filled and who
; gets ready, or a battler whose turn has come.
; HOW: Three lists of waiting battlers go round 256 places each: $3920 for counterattacks, $3720
; for full gauges, $3820 for turns. $3407 and $3406 hold a battler whose own queue still has more
; in it, who goes before the list. The jobs jump out and come back to the loop's beginning by
; themselves. The random number place moves on by one each time round. The count at $3402 that has
; reached 0 becomes $FF. Flag 4 of $3A46 empties the party's queues, new dead ($3A3A) are taken
; off the list of those standing, and flag $20 of $B0 has the enemies' names written again.
; WAITS: a frame each time round, in the display program.
; Entry: Y, only carried from job to job. Exit: only when the battle is over, seen by the check for
; its end, which drops the loop's own frame.
    %at($C20019, $C20019)
BattleLoop:
    inc.b battle_random_place
    lda.w quick_turns
    bne .L1
    dec.w quick_turns
.L1:
    lda.b #$01
    jsr.w BattleDisplayCall
    jsr.w BattleApplyNewEquipment
    lda.w menus_to_refresh
    beq .L2
    jsr.w BattleRefreshMemberMenus
.L2:
    lda.w forced_action
    cmp.b #$FF
    beq .L3
    jmp.w BattleTakeForcedCommand
.L3:
    lda.b #$04
    trb.w aim_exceptions
    beq .L4
    jsr.w BattlePartyQueuesEmpty
    bra BattleLoop
.L4:
    ldx.w answer_battler
    bpl .L6
.L5:
    ldx.w counter_list_first
    cpx.w counter_list_end
    beq .L7
    inc.w counter_list_first
    lda.w counter_list,x
    bmi .L5
    tax
.L6:
    jmp.w BattleAnswerTake
.L7:
    lda.w monsters_fallen
    and.w enemies_left
    beq .L8
    trb.w enemies_left
    bra BattleLoop
.L8:
    lda.b #$20
    trb.b battle_start_marks
    beq .L9
    jsr.w BattleMonsterListMake
    lda.b #$06
    jsr.w BattleDisplayCall
.L9:
    lda.b #$04
    trb.b battle_start_marks
    jsr.w BattleCheckEnd
    lda.b #$FF
    ldx.b #$03
.L10:
    sta.w answer_scripts_left,x
    dex
    bpl .L10
    lda.b #$01
    trb.b battle_marks
.L11:
    ldx.w ready_list_first
    cpx.w ready_list_end
    beq .L12
    inc.w ready_list_first
    lda.w ready_list,x
    bmi .L11
    tax
    jmp.w BattleStartWait
.L12:
    ldx.w turn_battler
    bpl .L15
.L13:
    ldx.w turn_list_first
    cpx.w turn_list_end
    bne .L14
    stz.w end_held_off
    jmp.w BattleLoop
.L14:
    inc.w turn_list_first
    lda.w turn_list,x
    bmi .L13
    tax
.L15:
    jmp.w BattleTurnTake

; @routine C2:00C5 BattleCloseDisplay
; WHAT IT DOES: The last step of a battle: has the display program close the battle.
; HOW: Request 9. The flags saved when the battle began are pulled here and the return is the
; battle's own.
; WAITS: as the display's request does.
; Entry: nothing. Exit: A as the display request leaves it.
    %at($C200C5, $C200C5)
BattleCloseDisplay:
    lda.b #$09
    jsr.w BattleDisplayCall
    plp
    rtl

; @routine C2:00CC BattleRefreshMemberMenus
; WHAT IT DOES: Has the display draw the command menu again for each party member whose bit is set
; at $3A58, and takes the bit out.
; HOW: From the fourth member to the first; the member's number goes to $10 for request $0B.
; WAITS: as the display's requests do.
; Entry: A's high byte is only carried through. Exit: A as the last step left it, X $FE.
    %at($C200CC, $C200CC)
BattleRefreshMemberMenus:
    ldx.b #$06
.L1:
    lda.w battler_bit,x
    trb.w menus_to_refresh
    beq .L2
    stx.b display_call_member
    lsr.b display_call_member
    lda.b #$0B
    jsr.w BattleDisplayCall
.L2:
    dex
    dex
    bpl .L1
    rts
