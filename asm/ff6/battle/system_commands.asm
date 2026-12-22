; Commands $20 to $2D: what the battle does of itself or for a monster's script.

; @routine C2:4F57 BattleCommandScene
; WHAT IT DOES: Command $23: plays a scene in the middle of the battle.
; HOW: A line in the display script; the display does the rest.
; WAITS: no.
; Entry: the scene at act_shown_number. Exit: nothing.
    %at($C24F57, $C24F3F)
BattleCommandScene:
    lda.b act_shown_number
    xba
    lda.b #$0F
    jmp.w BattleOrderAddWord

; @routine C2:4F5F BattleCommandAimedSpell
; WHAT IT DOES: Command $26: casts a spell on one battler for the battle itself, such as the
; doom that falls when a count runs out.
; HOW: The operand at act_shown_number is the battler and the first target byte the spell; they change
; places. Doom (number 13) also puts bit $10 on the battler's list of things to put right and is
; dropped when no monster stands. The act costs nothing, is not reflected or evaded, and is
; aimed at the battler alone.
; WAITS: no.
; Entry: y. Exit: the battler's slot; y.
    %at($C24F5F, $C24F47)
BattleCommandAimedSpell:
    lda.b act_targets
    ldx.b act_shown_number
    sta.b act_shown_number
    cmp.b #$0D
    bne .L1
    lda.w battler_requests,x
    ora.b #$10
    sta.w battler_requests,x
    lda.w foes_able_count
    beq BattleCommandNothing
    lda.b #$0D
.L1:
    xba
    lda.b #$02
    sta.b act_shown_kind
    jsr.w BattleLoadCommand
    jsr.w BattleTakeAttackerStrength
    lda.b #$10
    trb.b battle_start_marks
    lda.b #$02
    sta.w attack_flags_2
    lda.b #$20
    tsb.w attack_flags_3
    stz.w attack_mp_cost
    jmp.w BattleStrikeSelf

; @routine C2:4F97 BattleCommandMonstersComeGo
; WHAT IT DOES: Command $24: monsters come or go as a script asks.
; HOW: The first target byte says which way (table at C2:51E4), the second which monsters; those
; that are not in this formation (formation_monsters) are left out. (display_order + 2) and (display_order + 3) collect who goes
; and who comes for the display, which shows it in the manner given at act_shown_number.
; WAITS: no.
; Entry: nothing. Exit: the table's index; the slot after the last one looked at, 6.
    %at($C24F97, $C24F7F)
BattleCommandMonstersComeGo:
    stz.w display_order+2
    stz.w display_order+3
    lda.w formation_monsters
    eor.b #$FF
    trb.b act_targets+1
    lda.b act_targets
    asl a
    tax
    ldy.b #$12
.L1:
    lda.w battler_bit+1,y
    bit.b act_targets+1
    beq .L2
    jsr.w (BattleMonsterComeGoTable,x)
.L2:
    dey
    dey
    cpy.b #$08
    bcs .L1
    lda.b act_shown_number
    xba
    lda.b #$13
    jmp.w BattleOrderAddWord

; @routine C2:4FC2 BattleMonsterGoesBattleStays
; WHAT IT DOES: A monster goes, and the battle is not over even if it was the last.
; HOW: end_held_off holds the end off.
; WAITS: no.
; Entry: the monster's bit; its slot. Exit: nothing.
    %at($C24FC2, $C24FAA)
BattleMonsterGoesBattleStays:
    pha
    lda.b #$FF
    sta.w end_held_off
    pla
    bra BattleMonsterHides

; @routine C2:4FCB BattleMonsterLeaves
; WHAT IT DOES: A monster leaves the battle.
; HOW: It joins those going (battlers_going + 1) and is then hidden.
; WAITS: no.
; Entry: the monster's bit; its slot. Exit: nothing.
    %at($C24FCB, $C24FB3)
BattleMonsterLeaves:
    tsb.w battlers_going+1

; @routine C2:4FCE BattleMonsterHides
; WHAT IT DOES: A monster is hidden: neither hit nor seen.
; HOW: Its bit goes off among those who can be aimed at and those standing, on among those the
; display takes away, and it gets the status of being hidden.
; WAITS: no.
; Entry: the monster's bit; its slot. Exit: nothing.
    %at($C24FCE, $C24FB6)
BattleMonsterHides:
    trb.w battlers_in_play+1
    trb.w enemies_left
    tsb.w display_order+2
    lda.w fighter_states_2+1,y
    ora.b #$20
    sta.w fighter_states_2+1,y

; @routine C2:4FDF BattleCommandNothing
; WHAT IT DOES: Nothing; the return of commands that come to nothing.
; HOW: A bare return.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C24FDF, $C24FC7)
BattleCommandNothing:
    rts

; @routine C2:4FE0 BattleMonsterComesWhole
; WHAT IT DOES: A monster comes with all its hit points.
; HOW: The most it can have becomes what it has.
; WAITS: no.
; Entry: the monster's bit; its slot. Exit: nothing.
    %at($C24FE0, $C24FC8)
BattleMonsterComesWhole:
    pha
    rep #$20
    lda.w fighter_hp_most,y
    sta.w fighter_hp,y
    sep #$20
    pla

; @routine C2:4FEC BattleMonsterComes
; WHAT IT DOES: A monster comes into the battle.
; HOW: No longer fallen, standing, among those the display brings in and those coming, and one
; that can be aimed at. The end of the battle is not held off any more.
; WAITS: no.
; Entry: the monster's bit. Exit: nothing.
    %at($C24FEC, $C24FD4)
BattleMonsterComes:
    trb.w monsters_fallen
    tsb.w enemies_left
    tsb.w display_order+3
    tsb.w battlers_coming+1
    tsb.w battlers_in_play+1
    stz.w end_held_off
    rts

; @routine C2:4FFF BattleMonsterFalls
; WHAT IT DOES: A monster goes and counts as killed.
; HOW: Hidden, and wounded.
; WAITS: no.
; Entry: the monster's bit; its slot. Exit: nothing.
    %at($C24FFF, $C24FE7)
BattleMonsterFalls:
    jsr.w BattleMonsterHides
    lda.w fighter_states_1,y
    ora.b #$80
    sta.w fighter_states_1,y
    rts

; @routine C2:500B BattleCommandSlowDamage
; WHAT IT DOES: Command $22: poison, seizure and the like take a little of a battler's hit
; points, regen gives a little.
; HOW: Dropped when no monster stands or the battler's bit $10 at fighter_marks is set. The amount
; is the most hit points it can have, times its stamina, over 1024, and 2, no more than 255.
; Bit 1 of act_shown_number makes it healing. Bit 2 is poison: the damage is multiplied by the count
; at poison_strength, which rises by 2 each time up to 14, and is of the element poison.
; WAITS: no.
; Entry: a, whose high byte goes on; x, handed back when it is dropped; the battler's slot.
; Exit: x, the slot once the damage is done; y.
    %at($C2500B, $C24FF3)
BattleCommandSlowDamage:
    lda.w foes_able_count
    beq BattleCommandNothing
    lda.w fighter_marks_2,y
    and.b #$EF
    sta.w fighter_marks_2,y
    lda.w fighter_marks,y
    bit.b #$10
    bne BattleCommandNothing
    jsr.w BattleLoadBareCommand
    lda.b #$90
    trb.b act_switches_2
    lda.b #$12
    sta.b act_shown_kind
    lda.b #$68
    sta.w attack_flags_1
    lsr.w attack_flags_3
    lda.b act_shown_number
    lsr a
    lsr a
    rol.w attack_flags_3
    lsr a
    bcc .L2
    lda.w poison_strength,y
    sta.b strength_steps+1
    inc a
    inc a
    cmp.b #$0F
    bcc .L1
    lda.b #$0E
.L1:
    sta.w poison_strength,y
    lda.b #$08
    sta.w attack_element
.L2:
    lda.w fighter_stamina,y
    sta.b scaled_product
    rep #$20
    lda.w fighter_hp_most,y
    jsr.w BattleScaleBy256th
    lsr a
    lsr a
    cmp.w #$00FE
    sep #$20
    bcc .L3
    lda.b #$FC
.L3:
    adc.b #$02
    sta.w attack_power
    tyx
    jmp.w BattleStrikeSelf

; @routine C2:5072 BattleCommandNewFormation
; WHAT IT DOES: Command $20: other monsters take the place of those there.
; HOW: The formation comes in the two target bytes; the top bit of the second is turned over and
; kept as the top bit of (aim_exceptions + 1). The formation's data is read, the six monsters' places are
; emptied, and the new ones are set up as at the start of a battle, with statuses settled, damage
; cleared and the way they stand chosen anew.
; WAITS: no.
; Entry: nothing. Exit: X and Y as the setting up leaves them.
    %at($C25072, $C2505A)
BattleCommandNewFormation:
    lda.b act_targets
    sta.w battle_number
    asl.w aim_exceptions+1
    lda.b act_targets+1
    eor.b #$80
    asl a
    ror.w aim_exceptions+1
    lsr a
    sta.w battle_number+1
    jsr.w BattleLoadFormation
    rep #$20
    ldx.b #$0A
.L1:
    stz.w fighter_marks_2+7,x
    stz.w battler_act_marks+8,x
    tdc
    dec a
    sta.w monster_number,x
    lda.w #$FFBC
    sta.w battler_requests+8,x
    dex
    dex
    bpl .L1
    sep #$20
    jsr.w BattleLoadFormationMonsters
    jsr.w BattleSettleStates
    jsr.w BattleAfflictionsSettle
    jsr.w BattleSettleAll
    jsr.w BattleCountStanding
    jsr.w BattleSetAllPairedGuards
    jsr.w BattleChooseFormation
    lda.w monsters_able
    sta.w display_order+3
    lda.w enemies_in_battle
    sta.w display_order+2
    lda.b act_shown_number
    xba
    lda.b #$12
    jmp.w BattleOrderAddWord

; @routine C2:50CD BattleCommandShowTwo
; WHAT IT DOES: Command $25: has the display carry out request 2, a line of battle dialogue.
; HOW: Shares the next routine but one.
; WAITS: no.
; Entry: the operand at act_shown_number. Exit: nothing.
    %at($C250CD, $C250B5)
BattleCommandShowTwo:
    lda.b #$02
    bra BattleCommandShow

; @routine C2:50D1 BattleCommandShowMessage
; WHAT IT DOES: Command $21: has the display carry out request $10, the short text of a
; monster's script.
; HOW: Shares the next routine.
; WAITS: no.
; Entry: the operand at act_shown_number. Exit: nothing.
    %at($C250D1, $C250B9)
BattleCommandShowMessage:
    lda.b #$10

; @routine C2:50D3 BattleCommandShow
; WHAT IT DOES: Asks the display for something that has one operand.
; HOW: The request in the low byte, the operand from act_shown_number in the high one, 0 for the third.
; WAITS: no.
; Entry: the request. Exit: nothing.
    %at($C250D3, $C250BB)
BattleCommandShow:
    xba
    lda.b act_shown_number
    xba
    stz.w display_order+2
    jmp.w BattleOrderAddWord

; @routine C2:50DD BattleCommandScan
; WHAT IT DOES: Command $27: shows what Scan found out: level, hit points, magic points if
; there are any, and one line for each element the target is weak against.
; HOW: Each line is message request 2 at display_script with its text at (display_script + 1) and its numbers at
; message_values (what there is) and (message_values + 3) (the most there can be), shown at once by display
; request 4. The texts of the eight elements follow each other from $15. An element that the
; target also absorbs, ignores or halves is not named.
; WAITS: as each message does.
; Entry: the target's slot at act_shown_number. Exit: the slot.
    %at($C250DD, $C250C5)
BattleCommandScan:
    ldx.b act_shown_number
    lda.b #$FF
    sta.w display_script+4
    lda.b #$02
    sta.w display_script
    stz.w message_values+1
    stz.w message_values+2
    stz.w message_values+5
    lda.w fighter_level,x
    sta.w message_values
    lda.b #$34
    sta.w display_script+1
    lda.b #$04
    jsr.w BattleDisplayCall
    rep #$20
    lda.w fighter_hp,x
    sta.w message_values
    lda.w fighter_hp_most,x
    sta.w message_values+3
    sep #$20
    lda.b #$30
    sta.w display_script+1
    lda.b #$04
    jsr.w BattleDisplayCall
    rep #$20
    lda.w fighter_mp,x
    sta.w message_values
    lda.w fighter_mp_most,x
    sta.w message_values+3
    sep #$20
    beq .L1
    lda.b #$31
    sta.w display_script+1
    lda.b #$04
    jsr.w BattleDisplayCall
.L1:
    lda.b #$15
    sta.w display_script+1
    lda.w elements_doubled,x
    sta.b battle_scratch_1
    lda.w elements_halved,x
    ora.w elements_absorbed,x
    ora.w elements_without_effect,x
    trb.b battle_scratch_1
    lda.b #$01
.L2:
    bit.b battle_scratch_1
    beq .L3
    pha
    lda.b #$04
    jsr.w BattleDisplayCall
    pla
.L3:
    inc.w display_script+1
    asl a
    bcc .L2
    rts

; @routine C2:5161 BattleCommandStatusRunsOut
; WHAT IT DOES: Command $29: statuses whose time is up end: stop, reflect, frozen and sleep.
; HOW: The four low bits of act_targets say which; an act is made up that takes them away and done to
; the battler at (command_given + 1). Sleep only if it is there still, and then the act shows as number
; $78.
; WAITS: no.
; Entry: a, whose high byte goes on; y. Exit: the battler's slot; y.
    %at($C25161, $C25149)
BattleCommandStatusRunsOut:
    ldx.w command_given+1
    jsr.w BattleLoadBareCommand
    lda.b #$12
    sta.b act_shown_kind
    lda.b #$10
    trb.b battle_start_marks
    lsr.b act_targets
    bcc .L1
    lda.b #$10
    tsb.w hand_attack
.L1:
    lsr.b act_targets
    bcc .L2
    lda.b #$80
    tsb.w hand_attack
.L2:
    lsr.b act_targets
    bcc .L3
    lda.b #$02
    tsb.w hand_attack+1
.L3:
    lsr.b act_targets
    bcc .L4
    lda.b #$80
    and.w fighter_states_1+1,x
    beq .L4
    tsb.w attack_states+1
    lda.b #$02
    sta.b act_shown_kind
    lda.b #$78
    sta.b act_shown_number
.L4:
    lda.b #$04
    tsb.w attack_flags_3
    jmp.w BattleStrikeSelf

; @routine C2:51A8 BattleCommandShowBattler
; WHAT IT DOES: Command $2C: a line for the display about one battler, sent among others when a
; character's waiting act is broken off.
; HOW: Request $0E with half the slot, so the battler's number.
; WAITS: no.
; Entry: the slot at (command_given + 1). Exit: nothing.
    %at($C251A8, $C25190)
BattleCommandShowBattler:
    lda.w command_given+1
    lsr a
    xba
    lda.b #$0E
    jmp.w BattleOrderAddWord

; @routine C2:51B2 BattleCommandDrainHeld
; WHAT IT DOES: Command $2D: a battler that holds another draws hit points from it.
; HOW: An act is made up of strength 16 and power 16 that takes hit points and gives them to the
; one who acts. Bit $02 of aim_exceptions has the loop follow it up, and bit $80 of act_switches goes off.
; WAITS: no.
; Entry: a, whose high byte goes on; the battler's slot. Exit: the slot; y.
    %at($C251B2, $C2519A)
BattleCommandDrainHeld:
    lda.w fighter_marks_2,y
    and.b #$EF
    sta.w fighter_marks_2,y
    tyx
    jsr.w BattleLoadBareCommand
    stz.w attack_stat
    lda.b #$10
    sta.w attack_level
    sta.w attack_power
    lda.b #$28
    sta.w attack_flags_1
    lda.b #$02
    sta.w attack_flags_2
    tsb.w attack_flags_3
    tsb.w aim_exceptions
    lda.b #$80
    trb.b act_switches
    lda.b #$12
    sta.b act_shown_kind
    jmp.w BattleCarryOutAttack

; The jump table of BattleCommandMonstersComeGo.
    %at($C251E4, $C251CC)
BattleMonsterComeGoTable:
    dw lo16(BattleMonsterComesWhole)
    dw lo16(BattleMonsterLeaves)
    dw lo16(BattleMonsterComes)
    dw lo16(BattleMonsterHides)
    dw lo16(BattleMonsterGoesBattleStays)
    dw lo16(BattleMonsterFalls)
