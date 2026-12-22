; Carrying a chosen command out, and what is put right around it.

; @routine C2:13D3 BattleCarryOutCommand
; WHAT IT DOES: Carries out one battler's command from beginning to end.
; HOW: Clears what the last act left behind, sets every special case at 3410 to 341F to
; none, and calls the start routine that belongs to the command in B5 (table at C2:19C7).
; Then the list of display requests is closed with $FF and shown (request 4), and after it
; comes everything that follows from the act: wounds, flags, characters gone or come back,
; the lines of those who act, and the equipment changed.
; WAITS: as the display request does.
; Entry: a, its high byte goes on to the act; actor, the battler's slot. Exit: a and y as the last
; calls leave them.
    %at($C213D3, $C213CE)
BattleCarryOutCommand:
    phx
    php
    jsr.w BattleClearAction
    lda.b #$10
    tsb.b battle_start_marks
    lda.b #$06
    sta.b act_shown_order
    stz.b strength_steps+1
    stz.w blow_spell
    stz.w target_count
    stz.w jump_goes_on
    txy
    lda.b #$FF
    sta.b act_switches
    sta.b act_switches_2
    ldx.b #$0F
.L1:
    sta.w attack_used,x
    dex
    bpl .L1
    lda.b act_shown_kind
    asl a
    tax
    jsr.w (BattleCommandTable,x)
    lda.b #$FF
    sta.w attack_lender
    jsr.w BattleOrderAddKind
    jsr.w BattleAfflictionsSettle
    jsr.w BattleAnswersAsk
    jsr.w BattleDropGoneMonsters
    lda.b #$04
    jsr.w BattleDisplayCall
    jsr.w BattleCountStanding
    jsr.w BattleBringInBattlers
    jsr.w BattleSettleAll
    jsr.w BattleTakeAwayBattlers
    jsr.w BattleItemsHandBack
    plp
    plx
    rts

; @routine C2:1429 BattleDropGoneMonsters
; WHAT IT DOES: Takes monsters that are out of the battle off the list of those present.
; HOW: Of the monsters marked in 3A3A, one leaves 2F2F if it is hidden (bit 5 of 3F01),
; if bit 7 of 3E54 is set, or if nobody is noted for it at 32D5.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C21429, $C21424)
BattleDropGoneMonsters:
    ldx.b #$0A
.L1:
    lda.w battler_bit+9,x
    bit.w monsters_fallen
    beq .L3
    xba
    lda.w fighter_states_2+9,x
    bit.b #$20
    bne .L2
    lda.w battler_act_marks+8,x
    bmi .L2
    lda.w counter_queue+8,x
    inc a
    bne .L3
.L2:
    xba
    trb.w enemies_left
.L3:
    dex
    dex
    bpl .L1
    rts

; @routine C2:144F BattleTakeAwayBattlers
; WHAT IT DOES: Takes off the field the battlers that this act made leave (marked in 2F4C).
; HOW: Each one's bit is taken out of the marks; a monster also leaves the list of those
; present. It loses flag $01 of 3AA0, becomes hidden, and lets go of whomever it held.
; WAITS: no.
; Entry: y, handed on. Exit: a as the last battler looked at left it, y.
    %at($C2144F, $C2144A)
BattleTakeAwayBattlers:
    php
    rep #$20
    ldx.b #$12
.L1:
    lda.w battler_bit,x
    trb.w battlers_going
    beq .L2
    sep #$20
    xba
    trb.w enemies_left
    lda.b #$FE
    jsr.w BattleFlagsKeep
    lda.w fighter_states_2+1,x
    ora.b #$20
    sta.w fighter_states_2+1,x
    jsr.w BattleTiesEnd
    rep #$20
.L2:
    dex
    dex
    bpl .L1
    plp
    rts

; @routine C2:147A BattleBringInBattlers
; WHAT IT DOES: Puts on the field the battlers that this act made appear (marked in 2F4E).
; HOW: Each one's bit is taken out of the marks; a monster also joins the list of those
; present. It gets flag $01 of 3AA0, keeps only a few lasting states ($1D of 3EE4), is no
; longer hidden, and is made ready to act at once if it is of the kind that does.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C2147A, $C21475)
BattleBringInBattlers:
    php
    rep #$20
    ldx.b #$12
.L1:
    lda.w battler_bit,x
    trb.w battlers_coming
    beq .L2
    sep #$20
    xba
    tsb.w enemies_left
    lda.b #$01
    jsr.w BattleClockSetFlags
    lda.w fighter_states_1,x
    and.b #$1D
    sta.w fighter_states_1,x
    lda.w fighter_states_2+1,x
    and.b #$DF
    sta.w fighter_states_2+1,x
    jsr.w BattleQueueFirstStrike
    rep #$20
.L2:
    dex
    dex
    bpl .L1
    plp
    rts

; @routine C2:2095 BattleApplyNewEquipment
; WHAT IT DOES: Takes over the hands' equipment that the battle menu changed for a character.
; HOW: For each character with a mark at 2F30, the items of the two hands are read from
; his item records (five bytes to a character, at 2B86 and 2B9A) into his own record
; (3010 tells where), along with his state. His figures are worked out again and copied
; into the battle's tables, and what he may do is settled anew.
; WAITS: no.
; Entry: a and carry, handed back when nobody changed. Exit: a and carry as the last one left them,
; x $FF.
    %at($C22095, $C22090)
BattleApplyNewEquipment:
    ldx.b #$03
.L1:
    lda.w hands_changed,x
    beq .L2
    stz.w hands_changed,x
    phx
    phy
    txa
    sta.b battle_scratch_1
    asl a
    sta.b battle_scratch_1+1
    asl a
    adc.b battle_scratch_1
    tax
    lda.w right_hand_items,x
    xba
    lda.w left_hand_items,x
    ldx.b battle_scratch_1+1
    rep #$10
    ldy.w member_record,x
    sta.w character_gear+1,y
    xba
    sta.w character_gear,y
    lda.w fighter_states_1,x
    sta.w character_status,y
    sep #$10
    lda.w place_record,x
    jsl BattleEquipmentSum
    jsr.w BattleCopyMemberFigures
    jsr.w BattleMenuCommandsJudge
    jsr.w BattleSetPairedGuards
    ply
    plx
.L2:
    dex
    bpl .L1
    rts

; @routine C2:20DE BattleRunAway
; WHAT IT DOES: Lets the characters who have run for long enough leave the battle.
; HOW: Only while the party runs (2F45). With bit 1 of B1 set the message that running is
; impossible is asked for ($0902). Otherwise the characters marked in 3A38 are gone
; through; one who is acting, wounded or hidden stays. The others are marked as gone, let
; go of whom they held, and the display is asked to show them leave ($2206). The one gone
; through last becomes the actor of the picture.
; WAITS: no.
; Entry: x and y, kept where nobody leaves. Exit: x and y as the way taken leaves them.
    %at($C220DE, $C220D9)
BattleRunAway:
    lda.w party_running
    beq .L4
    rep #$20
    lda.w #$0902
    sta.w display_order
    sep #$20
    lda.b battle_marks
    bit.b #$02
    bne .L3
    lda.w ready_to_run
    beq .L4
    sta.b act_targets
    stz.w ready_to_run
    jsr.w BattleActRecordClear
    ldx.b #$06
.L1:
    lda.w battler_bit,x
    trb.b act_targets
    beq .L2
    xba
    lda.w fighter_gauge,x
    bne .L2
    lda.w fighter_marks,x
    bit.b #$50
    bne .L2
    lsr a
    bcc .L2
    lda.w fighter_states_1,x
    bit.b #$02
    bne .L2
    lda.w fighter_states_2+1,x
    bit.b #$20
    bne .L2
    xba
    tsb.b act_targets
    tsb.w members_gone
    tsb.w battlers_going
    lda.w fighter_marks_2,x
    ora.b #$40
    sta.w fighter_marks_2,x
    lda.w battler_requests,x
    ora.b #$40
    sta.w battler_requests,x
    jsr.w BattleTiesEnd
    txy
.L2:
    dex
    dex
    bpl .L1
    lda.b act_targets
    beq .L4
    stz.b act_targets+1
    tyx
    jsr.w BattleActRecordFill
    jsr.w BattleActRecordAdd
    rep #$20
    lda.w #$2206
    sta.w display_order
    sep #$20
.L3:
    jsr.w BattleOrderAdd
.L4:
    rts

; @routine C2:2163 BattleTakeForcedCommand
; WHAT IT DOES: Takes the next of the commands that are carried out before anybody's turn.
; HOW: The command is number `entry` of the common list: its command, spell and targets go
; to B5 to B8. 3184 links the list; an entry that points to itself is the last. 340A then
; holds the next one, bit 0 of B1 tells that this is no turn, and the command is carried
; out. The original puts $0018 on the stack first, so that the return goes to the battle's
; main loop at C2:0019.
; WAITS: as the display does.
; Entry: entry; actor, the battler's slot. Exit: what the main loop hands back.
    %at($C22163, $C2215E)
BattleTakeForcedCommand:
    pea.w $0018
    pha
    asl a
    tay
    clc
    jsr.w BattleActionLoad
    pla
    tay
    lda.w action_next,y
    cmp.w forced_action
    bne .L1
    lda.b #$FF
.L1:
    sta.w forced_action
    lda.b #$FF
    sta.w action_next,y
    lda.b #$01
    tsb.b battle_marks
    jmp.w BattleCarryOutCommand

; @routine C2:2188 BattleStartWait
; WHAT IT DOES: Takes one battler out of the line of those who have chosen, and starts its act's wait.
; HOW: Its flags at 3AA1 are set for waiting, C2:031C chooses for it if it has not, and
; the command is looked up in the common list. Only the first 30 commands are announced: a
; Jump hides the jumper at once and is noted for Mimic at 3F28 and 3F2A, and for any
; character the display shows him getting ready (request 4 with $0C). After a jump the
; original looks the targets up with an index that the routine at C2:5D26 has left at $FE,
; so they come from beyond the list.
; WAITS: as the display request does.
; Entry: slot, the battler; y, handed back on the ways that do not change it. Exit: what the main
; loop hands back.
    %at($C22188, $C22183)
BattleStartWait:
    lda.b #$80
    jsr.w BattleTurnFlagSet
    lda.w fighter_marks,x
    bit.b #$50
    bne .L4
    lda.w fighter_marks_2,x
    and.b #$7F
    ora.b #$01
    sta.w fighter_marks_2,x
    jsr.w BattleGaugeFullChooseAction
    lda.w turn_queue,x
    bmi .L4
    asl a
    tay
    lda.w action_command,y
    cmp.b #$1E
    bcs .L4
    sta.w display_script+1
    cmp.b #$16
    beq .L1
    cpx.b #$08
    bcc .L3
    bra .L4
.L1:
    lda.w battler_turn_bits,x
    bpl .L4
    rep #$20
    cpx.b #$08
    bcs .L2
    lda.w #$0016
    sta.w mimic_jump_command
    lda.w action_targets,y
    sta.w mimic_jump_targets
.L2:
    lda.w battler_bit,x
    tsb.w battlers_off_ground
    sep #$20
    lda.w fighter_states_2+1,x
    ora.b #$20
    sta.w fighter_states_2+1,x
    jsr.w BattlePanelVitals
.L3:
    jsr.w BattleClearAction
    jsr.w BattleActRecordClear
    rep #$20
    lda.w action_targets,y
    sta.b act_targets
    sep #$20
    lda.b #$0C
    sta.w display_script
    lda.b #$FF
    sta.w display_script+4
    jsr.w BattleActRecordFill
    jsr.w BattleActRecordAdd
    lda.b #$04
    jsr.w BattleDisplayCall
.L4:
    jmp.w BattleLoop

; The jump table of BattleCarryOutCommand.
    %at($C219C7, $C219C2)
BattleCommandTable:
    dw lo16(BattleCommandFight)
    dw lo16(BattleCommandItem)
    dw lo16(BattleCommandMagic)
    dw lo16(BattleCommandMorph)
    dw lo16(BattleCommandRevert)
    dw lo16(BattleCommandSteal)
    dw lo16(BattleCommandCapture)
    dw lo16(BattleCommandSwordTech)
    dw lo16(BattleCommandThrow)
    dw lo16(BattleCommandTools)
    dw lo16(BattleCommandBlitz)
    dw lo16(BattleCommandRunic)
    dw lo16(BattleCommandSpell)
    dw lo16(BattleCommandSketch)
    dw lo16(BattleCommandControl)
    dw lo16(BattleCommandSlot)
    dw lo16(BattleCommandRage)
    dw lo16(BattleCommandLeap)
    dw lo16(BattleCommandIdle)
    dw lo16(BattleCommandDance)
    dw lo16(BattleCommandRow)
    dw lo16(BattleCommandDefend)
    dw lo16(BattleCommandJump)
    dw lo16(BattleCommandMagic)
    dw lo16(BattleCommandCoinToss)
    dw lo16(BattleCommandSummon)
    dw lo16(BattleCommandHealth)
    dw lo16(BattleCommandShock)
    dw lo16(BattleCommandPossess)
    dw lo16(BattleCommandSpell)
    dw lo16(BattleCommandLoreWithRequest)
    dw lo16(BattleCommandIdle)
    dw lo16(BattleCommandNewFormation)
    dw lo16(BattleCommandShowMessage)
    dw lo16(BattleCommandSlowDamage)
    dw lo16(BattleCommandScene)
    dw lo16(BattleCommandMonstersComeGo)
    dw lo16(BattleCommandShowTwo)
    dw lo16(BattleCommandAimedSpell)
    dw lo16(BattleCommandScan)
    dw lo16(BattleCommandIdle)
    dw lo16(BattleCommandStatusRunsOut)
    dw lo16(BattleRunAway)
    dw lo16(BattleActOrderShow)
    dw lo16(BattleCommandShowBattler)
    dw lo16(BattleCommandDrainHeld)
    dw lo16(BattleVariableChange)
    dw lo16(BattleVariableBitChange)
    dw lo16(BattleActVarious)
    dw lo16(BattleCommandIdle)
    dw lo16(BattleCommandIdle)
    dw lo16(BattleCommandIdle)
