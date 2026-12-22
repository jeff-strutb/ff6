; Acts waiting to be carried out: taking them from the menus and putting them into lines.

; @routine C2:4D1F BattleCommandsFromMenus
; WHAT IT DOES: Takes over every command the player has chosen since the last time.
; HOW: The menus leave them in a ring of four places of eight bytes at menu_commands: who, the
; command, what of it, and at whom. menu_commands_place is the place to read next, $FF says that it is
; free. The character no longer waits for a command, and the command goes into his line. A
; double spell brings its second one, three bytes further on, and has two entries made.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C24D1F, $C24D07)
BattleCommandsFromMenus:
    ldy.w menu_commands_place
    lda.w menu_commands,y
    bmi .L1
    asl a
    tax
    jsr.w BattleQueueGetReady
    lda.b #$7B
    jsr.w BattleFlagsKeep
    lda.b #$FF
    sta.w menu_commands,y
    tya
    adc.b #$08
    and.b #$18
    sta.w menu_commands_place
    jsr.w BattleCommandTargets
    lda.w menu_commands+2,y
    xba
    lda.w menu_commands+1,y
    jsr.w BattleCommandToAttack
    jsr.w BattleCommandKeep
    jsr.w BattleActTurn
    lda.w menu_commands+1,y
    cmp.b #$17
    bne BattleCommandsFromMenus
    iny
    iny
    iny
    jsr.w BattleCommandTargets
    lda.w menu_commands+2,y
    xba
    lda.b #$17
    jsr.w BattleCommandKeep
    jsr.w BattleActTurn
    bra BattleCommandsFromMenus
.L1:
    rts

; @routine C2:4D6D BattleCommandTargets
; WHAT IT DOES: Takes over at whom a chosen command is aimed.
; HOW: The word goes from the menus' ring to act_targets.
; WAITS: no.
; Entry: the place in the ring. Exit: nothing.
    %at($C24D6D, $C24D55)
BattleCommandTargets:
    php
    rep #$20
    lda.w menu_commands+3,y
    sta.b act_targets
    plp
    rts

; @routine C2:4D77 BattleCommandKeep
; WHAT IT DOES: Sets the act that is about to go into a line.
; HOW: action_to_queue is the command, (action_to_queue + 1) what of it. Somebody zombied or muddled gets no targets,
; so that they are picked for him when the time comes.
; WAITS: no.
; Entry: the command, with what of it in the high byte; the battler's slot. Exit: nothing.
    %at($C24D77, $C24D5F)
BattleCommandKeep:
    php
    rep #$20
    sta.w action_to_queue
    lda.w fighter_states_1,x
    bit.w #$2002
    beq .L1
    stz.b act_targets
.L1:
    plp
    rts

; @routine C2:4D89 BattleCommandToAttack
; WHAT IT DOES: Turns what was chosen in a menu into the attack that comes of it: which esper,
; which dance step, which rage's act, which Blitz, what the slot reels gave.
; HOW: A double spell counts as a spell. A summoning without an esper named takes the one at
; member_esper and notes that the character has used it. Item and tool numbers are noted at
; battler_item_held. Dance and rage begin with their first step. A Blitz that is not known becomes $FF.
; Five commands (table at C2:4E3C) add the number of their first attack (C2:4E41), held at $EE
; when that passes 255. Commands with a bit in the table at C2:4E46 have no targets yet.
; WAITS: no.
; Entry: the command, with what of it in the high byte; the character's slot. Exit: the same
; pair as the act needs it.
    %at($C24D89, $C24D71)
BattleCommandToAttack:
    phx
    phy
    txy
    cmp.b #$17
    bne .L1
    lda.b #$02
.L1:
    cmp.b #$19
    bne .L3
    pha
    xba
    cmp.b #$FF
    bne .L2
    lda.w member_esper,y
.L2:
    xba
    lda.w battler_bit,y
    tsb.w summons_used
    pla
.L3:
    cmp.b #$01
    beq .L4
    cmp.b #$08
    bne .L5
.L4:
    xba
    sta.w battler_item_held,y
    xba
.L5:
    cmp.b #$0F
    bne .L8
    pha
    xba
    tax
    lda.l slots_attacks,x
    cpx.b #$02
    bcs .L6
    pha
    lda.l slots_targets,x
    sta.b act_targets,x
    lda.b act_targets
    eor.w party_as_enemies
    sta.b act_targets
    pla
.L6:
    cmp.b #$FF
    bne .L7
    jsr.w BattleRandomEsper
.L7:
    xba
    pla
.L8:
    cmp.b #$13
    bne .L9
    pha
    xba
    sta.w dance_chosen,y
    sta.w dance_picked
    jsr.w BattleDanceStepAtRandom
    xba
    pla
.L9:
    cmp.b #$10
    bne .L10
    pha
    xba
    sta.w rage_monster,y
    jsr.w BattleRageAttackAtRandom
    xba
    pla
.L10:
    cmp.b #$0A
    bne .L12
    pha
    xba
    pha
    bmi .L11
    tax
    jsr.w BattleBitOfNumber
    bit.w blitzes_known
    bne .L11
    lda.b #$FF
    sta.b 1,s
.L11:
    pla
    xba
    pla
.L12:
    ldx.b #$04
.L13:
    cmp.l numbered_commands,x
    bne .L15
    xba
    clc
    adc.l numbered_command_first,x
    bcc .L14
    lda.b #$EE
.L14:
    xba
.L15:
    dex
    bpl .L13
    pha
    clc
    jsr.w BattleBitInTable
    and.l command_without_targets,x
    beq .L16
    stz.b act_targets
    stz.b act_targets+1
.L16:
    pla
    ply
    plx
    rts

; @routine C2:4E54 BattleEntryNew
; WHAT IT DOES: Finds a free place among the 128 for waiting acts.
; HOW: action_next holds each place's follower in its line; the top bit says that the place is
; free. The last free one is taken and made its own follower, which is how a line ends. With none
; free place 0 is taken from whoever has it.
; WAITS: no.
; Entry: nothing. Exit: the place.
    %at($C24E54, $C24E3C)
BattleEntryNew:
    phx
    ldx.b #$7F
.L1:
    lda.w action_next,x
    bmi .L2
    dex
    bpl .L1
    inx
.L2:
    txa
    sta.w action_next,x
    plx
    rts

; @routine C2:4E66 BattleQueueGetReady
; WHAT IT DOES: Puts a battler into the line of those who make ready: the wait before the act.
; HOW: The ring at ready_list with ready_list_end as its end; then bit 0 of the battler's flags at
; fighter_marks_2 goes off.
; WAITS: no.
; Entry: the battler's slot. Exit: nothing.
    %at($C24E66, $C24E4E)
BattleQueueGetReady:
    txa
    phx
    ldx.w ready_list_end
    sta.w ready_list,x
    plx
    inc.w ready_list_end
    lda.b #$FE
    jmp.w BattleStateFlagsKeep

; @routine C2:4E77 BattleQueueTurn
; WHAT IT DOES: Puts a battler into the line of those whose turn has come.
; HOW: The ring at turn_list with turn_list_end as its end.
; WAITS: no.
; Entry: the battler's slot. Exit: nothing.
    %at($C24E77, $C24E5F)
BattleQueueTurn:
    txa
    phx
    ldx.w turn_list_end
    sta.w turn_list,x
    plx
    inc.w turn_list_end
    rts

; @routine C2:4E84 BattleQueueAnswer
; WHAT IT DOES: Puts a battler into the line of those who answer an act.
; HOW: The ring at counter_list with counter_list_end as its end.
; WAITS: no.
; Entry: the battler's slot. Exit: nothing.
    %at($C24E84, $C24E6C)
BattleQueueAnswer:
    txa
    phx
    ldx.w counter_list_end
    sta.w counter_list,x
    plx
    inc.w counter_list_end
    rts

; @routine C2:4E91 BattleActNow
; WHAT IT DOES: Has the battle itself do something before anybody's next turn: a scene, a
; message, a change of who is there.
; HOW: A new entry at the end of the line at forced_action, which begins with it if it was empty.
; WAITS: no.
; Entry: the command; what of it, or whose it is. Exit: the high byte of A, that of the
; targets.
    %at($C24E91, $C24E79)
BattleActNow:
    phy
    php
    sep #$20
    sta.w action_to_queue
    stx.w action_to_queue+1
    jsr.w BattleEntryNew
    pha
    lda.w forced_action
    cmp.b #$FF
    bne BattleEntryAppend
    lda.b 1,s
    sta.w forced_action
    bra BattleEntryAppend

; @routine C2:4EAD BattleActByOccasion
; WHAT IT DOES: Puts an act that a monster's script asks for where it belongs: among its answers
; when the script is answering, otherwise among its turns.
; HOW: Bit 0 of battle_marks says which. With a 16-bit A the byte after it is read too, to no
; effect.
; WAITS: no.
; Entry: the battler's slot; the act at action_to_queue. Exit: nothing.
    %at($C24EAD, $C24E95)
BattleActByOccasion:
    lda.b battle_marks
    lsr a
    bcc BattleActTurn

; @routine C2:4EB2 BattleActAnswer
; WHAT IT DOES: Puts an act at the end of a battler's line of answers.
; HOW: The line begins at counter_queue. If it was empty the battler joins those who answer.
; WAITS: no.
; Entry: the battler's slot; the act at action_to_queue. Exit: the high byte of A, that of the
; targets.
    %at($C24EB2, $C24E9A)
BattleActAnswer:
    phy
    php
    sep #$20
    jsr.w BattleEntryNew
    pha
    lda.w counter_queue,x
    cmp.b #$FF
    bne BattleEntryAppend
    jsr.w BattleQueueAnswer
    lda.b 1,s
    sta.w counter_queue,x
    bra BattleEntryAppend

; @routine C2:4ECB BattleActTurn
; WHAT IT DOES: Puts an act at the end of a battler's line of turns.
; HOW: The line begins at turn_queue.
; WAITS: no.
; Entry: the battler's slot; the act at action_to_queue. Exit: the high byte of A, that of the
; targets.
    %at($C24ECB, $C24EB3)
BattleActTurn:
    phy
    php
    sep #$20
    jsr.w BattleEntryNew
    pha
    lda.w turn_queue,x
    cmp.b #$FF
    bne BattleEntryAppend
    lda.b 1,s
    sta.w turn_queue,x

; @routine C2:4EDF BattleEntryAppend
; WHAT IT DOES: Hangs a new entry on the end of a line of acts and fills it in.
; HOW: Follows action_next to the entry that is its own follower and makes the new one its
; follower. The entry gets its cost in magic points (action_mp_cost), the command and what of it
; (action_command) and the targets (action_targets), each two bytes an entry.
; WAITS: no.
; Entry: the line's first entry; the battler's slot; the new entry; the Y that the
; original's jumpers had saved, unused. Exit: the targets in A.
    %at($C24EDF, $C24EC7)
BattleEntryAppend:
    tay
    cmp.w action_next,y
    beq .L1
    lda.w action_next,y
    bmi .L1
    bra BattleEntryAppend
.L1:
    pla
    sta.w action_next,y
    asl a
    tay
    jsr.w BattleActCost
    sta.w action_mp_cost,y
    rep #$20
    lda.w action_to_queue
    sta.w action_command,y
    lda.b act_targets
    sta.w action_targets,y
    plp
    ply
    rts

; @routine C2:4F08 BattleActCost
; WHAT IT DOES: What the act about to go into a line costs in magic points.
; HOW: Only for spells, double spells, lores and summonings, and not when bit $40 of battle_marks,
; which is used up, says it is free. A character pays what the spell costs in his own list, where
; relics have changed it (four bytes a spell, found through spell_place); a spell not in the list
; is free. A monster pays what the spell's data says, 14 bytes a spell.
; WAITS: no.
; Entry: the battler's slot. Exit: the cost.
    %at($C24F08, $C24EF0)
BattleActCost:
    phx
    php
    tdc
    lda.b #$40
    trb.b battle_marks
    bne .L3
    lda.w action_to_queue
    cmp.b #$19
    beq .L1
    cmp.b #$0C
    beq .L1
    cmp.b #$02
    beq .L1
    cmp.b #$17
    bne .L3
.L1:
    rep #$10
    lda.w action_to_queue+1
    cpx.w #$0008
    bcs .L2
    phx
    tax
    lda.w spell_place,x
    plx
    cmp.b #$FF
    beq .L3
    rep #$20
    asl a
    asl a
    adc.w member_spell_list,x
    tax
    sep #$20
    lda.w battle_work_ram+3,x
    bra .L4
.L2:
    xba
    lda.b #$0E
    jsr.w BattleMultiplyBytes
    tax
    lda.l attack_cost,x
    xba
.L3:
    xba
.L4:
    plp
    plx
    rts
