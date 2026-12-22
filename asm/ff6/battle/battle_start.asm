; The start of a battle: work RAM, the people in it, their gauges and the first message.

; @routine C2:23ED BattleOpen
; WHAT IT DOES: Sets everything up for a battle: clears the battle's work RAM, picks the formation, brings
; in the party and the monsters, fills the first gauges and queues the opening message.
; HOW: $3A20 to $3ED3 become 0, $2000 to $341F become $FF. The table of one bit per fighter and the four
; pointers to the members' menu data are copied from ROM to $3018. The random counter $BE starts at four
; times the play clock's frame count. The battle speed option n gives $3A90 = 255 - 24 * n. The last
; battle, $1D7, clears $3EE0, so that its later tiers know the line up order. A member whose bit is in
; $3F2C starts with an empty gauge and command $16 queued. When $3EE1 is not $FF it goes to the display
; program as message $12, and that program is asked for service 4 instead of 0.
; WAITS: no; the display program it calls may.
; Entry: the battle's number in $11E0. Exit: what filling the display's gauges left in Y.
    %at($C223ED, $C223E8)
BattleOpen:
    php
    rep #$30
    ldx.w #$0258
.L1:
    stz.w member_character_bit,x
    stz.w lasting_states+14,x
    dex
    dex
    bpl .L1
    tdc
    dec a
    ldx.w #$0A0E
.L2:
    sta.w formation_layout,x
    sta.w battle_items+906,x
    dex
    dex
    bpl .L2
    stz.w monsters_not_drawn
    stz.w battlers_going
    stz.w battlers_coming
    stz.w battlers_turned_round
    stz.b battle_start_marks
    stz.b act_switches
    ldx.w #ver($2602,$25FD)
    ldy.w #$3018
    lda.w #$001B
    mvn $7E,$C2
    lda.w battle_number
    cmp.w #$01D7
    sep #$30
    bne .L3
    stz.w not_last_battle
.L3:
    ldx.b #$13
.L4:
    lda.w battle_flags,x
    sta.w script_variables+4,x
    dex
    bpl .L4
    lda.w play_time_frames
    asl a
    asl a
    sta.b battle_random_place
    jsr.w BattleLoadFormation
    jsr.w BattleLineUpParty
    lda.b #$80
    trb.w script_variables+11
    lda.b #$91
    trb.w script_variables+12
    ldx.b #$12
.L5:
    jsr.w BattleRandomByte
    sta.w battler_clock_step,x
    lda.b #$BC
    cpx.w morphed_battler
    bne .L6
    ora.b #$02
.L6:
    sta.w battler_requests,x
    dex
    dex
    bpl .L5
    jsr.w BattleLoadParty
    lda.w config_battle
    bmi .L7
    stz.w command_menu_short
.L7:
    bit.b #$08
    beq .L8
    inc.w clock_stops_for_menu
.L8:
    and.b #$07
    asl a
    asl a
    asl a
    sta.b battle_scratch_1
    asl a
    adc.b battle_scratch_1
    eor.b #$FF
    sta.w monster_gauge_speed
    lda.w config_display
    bpl .L9
    stz.w gauges_on
.L9:
    stz.w battle_menu_open
    jsr.w BattleItemListBuild
    jsr.w BattleLearnedListsSetup
    jsr.w BattleLoadFormationMonsters
    jsr.w BattleSettleStates
    jsr.w BattleAfflictionsSettle
    lda.b #$14
    sta.w attack_level
    jsr.w BattleSettleAll
    jsr.w BattleCountStanding
    jsr.w BattleChooseFormation
    jsr.w BattleSetAllPairedGuards
    jsr.w BattleApplyFormation
    jsr.w BattleStartGauges
    ldx.b #$00
    lda.w battle_song_options
    bit.b #$04
    bne .L13
    lda.w sides_stand
    cmp.b #$01
    bne .L10
    ldx.b #$23
    bra .L13
.L10:
    cmp.b #$02
    bne .L11
    ldx.b #$25
    bra .L13
.L11:
    cmp.b #$03
    bne .L12
    ldx.b #$24
.L12:
    lda.b battle_start_marks
    asl a
    bpl .L13
    ldx.b #$22
.L13:
    txy
    beq .L14
    lda.b #$25
    jsr.w BattleActNow
.L14:
    jsr.w BattleMonsterListMake
    jsr.w BattlePanelGauges
    stz.b act_targets
    stz.b act_targets+1
    ldx.b #$06
.L15:
    lda.w battler_bit,x
    bit.w battlers_off_ground
    beq .L16
    lda.w fighter_marks,x
    ora.b #$28
    sta.w fighter_marks,x
    stz.w fighter_gauge,x
    jsr.w BattleQueueTurn
    lda.b #$16
    sta.w action_to_queue
    jsr.w BattleActTurn
.L16:
    dex
    dex
    bpl .L15
    lda.w stage_change_way
    inc a
    beq .L17
    dec a
    sta.w display_script+1
    lda.b #$12
    sta.w display_script
    lda.w monsters_able
    sta.w display_script+3
    lda.b #$FF
    sta.w display_script+2
    sta.w display_script+4
    lda.b #$04
.L17:
    jsr.w BattleDisplayCall
    plp
    rts

; @routine C2:2544 BattleLoadParty
; WHAT IT DOES: Works out the battle figures of everyone in the party.
; HOW: The bag's lists first. Then for each member from the last place to the first: where he stands goes
; into the table by character at $3000 (numbers under $10), his bit into $3A8D, and his gear, stats, hit
; points, magic list and commands are worked out by the routines that do so. A place whose number has the
; top bit is empty.
; WAITS: no.
; Entry: the line up in $3ED8. Exit: nothing.
    %at($C22544, $C2253F)
BattleLoadParty:
    jsr.w BattleSpellListsSetUp
    ldx.b #$06
.L1:
    lda.w battler_character,x
    bmi .L3
    cmp.b #$10
    bcs .L2
    tay
    txa
    sta.w slot_of_character,y
.L2:
    lda.w battler_bit,x
    tsb.w members_all
    lda.w place_record,x
    jsl BattleEquipmentSum
    jsr.w BattleCopyMemberFigures
    jsr.w BattleLoadMemberRecord
    jsr.w BattleSpellListBuild
    jsr.w BattleMenuCommandsSetUp
.L3:
    dex
    dex
    bpl .L1
    rts

; @routine C2:2575 BattleStartGauges
; WHAT IT DOES: Gives every fighter the gauge he starts the battle with.
; HOW: Each draws a number from 0 to 9, never the same twice; eight times that is his head start. As a
; rule the gauge is speed + a random part of speed + the head start + 16 for every empty place, 255 at
; most, and one more. The party keeps a full gauge after a first blow ($B0 bit 6) or in formation 3, and
; has only the head start in formations 1 and 2; its enemies, and members who fight for the other side
; ($3A40), start at 2 after a first blow or in formation 3. A gauge that is not $FF any more, or a battle
; with $3EE1 set, is left alone, but the numbers are drawn all the same.
; WAITS: no.
; Entry: the gauges at $3219 all $FF. Exit: nothing.
    %at($C22575, $C22570)
BattleStartGauges:
    php
    stz.b battle_scratch_3+1
    ldy.b #$12
.L1:
    lda.w fighter_marks,y
    lsr a
    bcs .L2
    clc
    lda.b #$10
    adc.b battle_scratch_3+1
    sta.b battle_scratch_3+1
.L2:
    dey
    dey
    bpl .L1
    rep #$20
    lda.w #$03FF
    sta.b battle_scratch_2
    ldy.b #$12
.L3:
    lda.b battle_scratch_2
    jsr.w BattlePickOneBit
    trb.b battle_scratch_2
    jsr.w BattleHighestBit
    sep #$20
    txa
    asl a
    asl a
    asl a
    sta.b battle_scratch_3
    lda.w fighter_gauge,y
    inc a
    bne .L10
    lda.w stage_change_way
    inc a
    bne .L10
    ldx.w sides_stand
    lda.w battler_bit,y
    bit.w party_as_enemies
    bne .L4
    cpy.b #$08
    bcs .L4
    lda.b battle_start_marks
    asl a
    bmi .L10
    dex
    bmi .L6
    dex
    dex
    beq .L10
    lda.b battle_scratch_3
    bra .L8
.L4:
    lda.b battle_start_marks
    asl a
    bmi .L5
    cpx.b #$03
    bne .L6
.L5:
    lda.b #$01
    bra .L8
.L6:
    lda.w fighter_speed,y
    jsr.w BattleRandomBelow
    adc.w fighter_speed,y
    bcs .L7
    adc.b battle_scratch_3
    bcs .L7
    adc.b battle_scratch_3+1
    bcc .L8
.L7:
    lda.b #$FF
.L8:
    inc a
    bne .L9
    dec a
.L9:
    sta.w fighter_gauge,y
.L10:
    rep #$20
    dey
    dey
    bpl .L3
    plp
    rts

; @routine C2:261E BattleClearLastingState
; WHAT IT DOES: Clears what lasts through a chain of battles: the fighters' states and the line up.
; HOW: $3EE4 to $3F43 become 0, $3ED4 to $3EE3 become $FF, and the two commands remembered at $3F24 and
; $3F28 become $12, which stands for none.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C2261E, $C22619)
BattleClearLastingState:
    tdc
    ldx.b #$5F
.L1:
    sta.w fighter_states_1,x
    dex
    bpl .L1
    dec a
    ldx.b #$0F
.L2:
    sta.w first_battle,x
    dex
    bpl .L2
    lda.b #$12
    sta.w mimic_jump_command
    sta.w mimic_second_action
    rts

; @routine C2:2639 BattleClearAction
; WHAT IT DOES: Puts the counters of one action back: display messages queued, strikes to come, targets.
; HOW: Zero into $3A72, $3A70, $3A32, $3A34, $3A30 and $3A4E.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C22639, $C22634)
BattleClearAction:
    php
    stz.w display_orders_end
    stz.w strikes_left
    rep #$20
    stz.w act_records_end
    stz.w number_set_count
    stz.w targets_kept
    stz.w targets_spare
    plp
    rts
