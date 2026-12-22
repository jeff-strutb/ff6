; How a battle ends: who has won, what is kept of it, and the last battle's next stage.

; @routine C2:47E3 BattleLeaveParty
; WHAT IT DOES: Takes a character out of the party for good.
; HOW: Clears the character's flags in the saved game, found by its number at place_record.
; WAITS: no.
; Entry: the character's slot. Exit: nothing.
    %at($C247E3, $C247CB)
BattleLeaveParty:
    phx
    lda.w place_record,x
    tax
    stz.w character_flags,x
    plx

; @routine C2:47EC BattleEndNothing
; WHAT IT DOES: Nothing; the return that the check for the end leaves by.
; HOW: A bare return.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C247EC, $C247D4)
BattleEndNothing:
    rts

; @routine C2:47ED BattleCheckEnd
; WHAT IT DOES: Decides whether the battle is over, and how: called off by a command, fled,
; lost, swallowed whole, or won. After a win Gau may come back and Shadow may leave.
; HOW: An end that something asked for at battle_end_way goes by the table at C2:48F5, unless
; not_last_battle says that this is the last battle's row of stages. Then, in this order: the flag
; that the battle is to end without more ado; the battle that must not end now (end_held_off);
; nobody of the party standing, which is a loss, or an escape when somebody got away; no
; monster standing, which is the next stage of the last battle or a win.
; WAITS: as the last messages do.
; Entry: a and y as they are, for they are handed back. Exit: drop when the battle ended or
; began anew, so that the loop which called returns as well; only the high byte of A counts.
    %at($C247ED, $C247D5)
BattleCheckEnd:
    lda.w not_last_battle
    beq .L1
    lda.w battle_end_way
    beq .L1
    tax
    jmp.w (BattleEndTable,x)
.L1:
    lda.w battle_flags+8
    and.b #$20
    beq .L2
    tsb.w script_variables+12
    bra .L3
.L2:
    lda.w end_held_off
    bne BattleEndNothing
    lda.w members_able
    bne .L6
    lda.w members_swallowed
    beq .L4
    cmp.w members_all
    bne .L4
    lda.b #$80
    tsb.w script_variables+12
.L3:
    bra BattleEndPlain
.L4:
    lda.w members_gone
    bne BattleEndFled
    lda.w colosseum_match
    bne .L5
    lda.b #$29
.L5:
    jsr.w BattleEndSay
    bra BattleEndClose
.L6:
    lda.w foes_able_count
    bne BattleEndNothing
    lda.w not_last_battle
    bne .L7
    jsr.w BattleLastBattleStage
.L7:
    ldx.w slot_of_character+11
    bmi .L8
    lda.b #$01
    trb.w battle_request_flags
    beq .L8
    jsr.w BattleRandomByte
    cmp.b #$A0
    bcs .L8
    lda.w script_variables+13
    bit.b #$02
    bne BattleEndGauReturns
    lda.w members_able_count
    cmp.b #$02
    bcs BattleEndGauReturns
.L8:
    ldx.w slot_of_character+3
    bmi .L9
    jsr.w BattleRandomByte
    cmp.b #$10
    bcs .L9
    lda.w sides_stand
    bne .L9
    lda.w members_able_count
    cmp.b #$02
    bcc .L9
    lda.w fighter_states_1,x
    bit.b #$C2
    bne .L9
    lda.b #$08
    bit.w script_variables+13
    bne .L9
    bit.w event_roster_second
    bne BattleEndShadowLeaves
.L9:
    jsr.w BattleWon

; @routine C2:488F BattleEndClose
; WHAT IT DOES: Writes the party back into the saved game and closes the battle down.
; HOW: The battle's loop, which called the check for the end, is left as well.
; WAITS: as the display's closing does.
; Entry: nothing. Exit: a as the closing leaves it; y as the writing back does.
    %at($C2488F, $C24877)
BattleEndClose:
    jsr.w BattleWriteBack
    pla
    pla
    jmp.w BattleCloseDisplay

; @routine C2:4897 BattleEndFled
; WHAT IT DOES: Ends a battle the party ran away from.
; HOW: No item for the winner of a colosseum match ($FF at menu_answer), and bit $10 of (script_variables + 12)
; tells the field that the party fled.
; WAITS: as the display's closing does.
; Entry: nothing. Exit: a and y as the closing leaves them.
    %at($C24897, $C2487F)
BattleEndFled:
    lda.b #$FF
    sta.w menu_answer
    lda.b #$10
    tsb.w script_variables+12

; @routine C2:48A1 BattleEndPlain
; WHAT IT DOES: Ends a battle with neither prize nor message.
; HOW: Settles the display, writes back and closes.
; WAITS: as the display does.
; Entry: nothing. Exit: a and y as the closing leaves them.
    %at($C248A1, $C24889)
BattleEndPlain:
    jsr.w BattleEndSettle
    bra BattleEndClose

; @routine C2:48A6 BattleEndShadowLeaves
; WHAT IT DOES: Shadow leaves the party after the battle, for good.
; HOW: Clears the event flag of his being there and his place in the party, takes his esper
; away with $FF, marks him as no longer present, and queues the scene of his going.
; WAITS: as the battle does, whose loop goes on until the scene is over.
; Entry: the event flag's bit; his slot. Exit: a and y as the battle's loop leaves them.
    %at($C248A6, $C2488E)
BattleEndShadowLeaves:
    trb.w event_roster_second
    jsr.w BattleLeaveParty
    rep #$10
    ldy.w member_record,x
    lda.b #$FF
    sta.w character_esper,y
    sep #$10
    lda.b #$FE
    jsr.w BattleFlagsKeep
    lda.b #$02
    tsb.w battle_options
    ldx.b #$0B

; @routine C2:48C4 BattleEndScene
; WHAT IT DOES: Has a scene played before the battle can end.
; HOW: Queues command $23 with the scene's number and starts the battle's loop afresh.
; WAITS: as the battle does.
; Entry: the scene; y, which goes on to the battle's loop. Exit: a and y as the battle's loop
; leaves them.
    %at($C248C4, $C248AC)
BattleEndScene:
    pla
    pla
    lda.b #$23
    jsr.w BattleActNow
    jmp.w BattleLoop

; @routine C2:48CE BattleEndGauReturns
; WHAT IT DOES: Gau comes back to the party after a battle on the Veldt.
; HOW: Lists him among those to come in and those who stand on the monsters' side, has the
; loop look at the lists (bit $04 of aim_exceptions), and queues the scene of his coming.
; WAITS: as the battle does.
; Entry: his slot; y, which goes on to the battle's loop. Exit: a and y as the battle's loop
; leaves them.
    %at($C248CE, $C248B6)
BattleEndGauReturns:
    lda.w battler_bit,x
    tsb.w battlers_coming
    tsb.w party_as_enemies
    lda.b #$04
    tsb.w aim_exceptions
    ldx.b #$1B
    bra BattleEndScene

; @routine C2:48E0 BattleEndGauLeaps
; WHAT IT DOES: Gau has leapt: he leaves the party, and the battle ends.
; HOW: Clears his place in the party and the event flag of his being there.
; WAITS: as the display's closing does.
; Entry: nothing. Exit: a and y as the closing leaves them.
    %at($C248E0, $C248C8)
BattleEndGauLeaps:
    ldx.w slot_of_character+11
    jsr.w BattleLeaveParty
    lda.b #$08
    trb.w battler_joined_marks

; @routine C2:48EB BattleEndRagesLearnt
; WHAT IT DOES: Ends a battle after which Gau knows the monsters that were in it.
; HOW: Notes them, writes back and closes.
; WAITS: as the display's closing does.
; Entry: nothing. Exit: a and y as the closing leaves them.
    %at($C248EB, $C248D3)
BattleEndRagesLearnt:
    jsr.w BattleLearnRages
    bra BattleEndClose

; @routine C2:48F0 BattleEndLostByMessage
; WHAT IT DOES: Ends the battle as a loss with a message of its own.
; HOW: Message $36, then written back and closed as any other.
; WAITS: as the message does.
; Entry: nothing. Exit: a and y as the closing leaves them.
    %at($C248F0, $C248D8)
BattleEndLostByMessage:
    lda.b #$36
    jsr.w BattleEndSay
    bra BattleEndClose

; @routine C2:4903 BattleEndSettle
; WHAT IT DOES: Brings the display to rest: no gauge, no menu, everything that was still moving
; played out, equipment changed in battle put on.
; HOW: Morph time spent is taken off, each character's window is closed (request 3), then 32
; times the display runs on (request 1) with bit $80 of battle_marks set, and last come the
; items taken back and request 10.
; WAITS: as the display requests do.
; Entry: nothing. Exit: x and the carry as the last routine leaves them.
    %at($C24903, $C248EB)
BattleEndSettle:
    jsr.w BattleMorphSupplyPay
    ldx.b #$06
.L1:
    stz.w member_morph_left,x
    txa
    lsr a
    sta.b display_call_member
    lda.b #$03
    jsr.w BattleDisplayCall
    dex
    dex
    bpl .L1
    lda.b #$80
    tsb.b battle_marks
    ldx.b #$20
.L2:
    lda.b #$01
    jsr.w BattleDisplayCall
    dex
    bne .L2
    lda.b #$0F
    tsb.w items_to_hand_back
    jsr.w BattleItemsHandBack
    lda.b #$0A
    jsr.w BattleDisplayCall
    jmp.w BattleApplyNewEquipment

; @routine C2:4936 BattleWriteBack
; WHAT IT DOES: Writes what the battle has changed into the saved game: hit points, magic
; points, lasting statuses, the bag, the flags that monster scripts keep, and that this
; formation has been met.
; HOW: Magic points are written only for a character that has any. Characters $10 and $11 leave
; the party when they have fallen, and so do those noted at members_lost_for_good. The bag is copied from
; the battle's item list, 256 places of five bytes, and gives up the colosseum's bet. The
; hit points of the monster at hp_kept_monster are kept for the next time it is met. The formation is
; noted if one of its monsters has a number below 256.
; WAITS: no.
; Entry: nothing. Exit: Y, always $FB.
    %at($C24936, $C2491E)
BattleWriteBack:
    ldx.b #$06
.L1:
    lda.w battler_character,x
    bmi .L7
    cmp.b #$10
    beq .L2
    cmp.b #$11
    bne .L3
.L2:
    lda.w fighter_states_1,x
    bit.b #$C2
    bne .L4
.L3:
    lda.w battler_bit,x
    bit.w members_lost_for_good
    beq .L5
.L4:
    jsr.w BattleLeaveParty
.L5:
    lda.w fighter_states_2+1,x
    and.b #$C0
    xba
    lda.w fighter_states_1,x
    rep #$30
    ldy.w member_record,x
    sta.w character_status,y
    lda.w fighter_hp,x
    sta.w character_hp,y
    lda.w fighter_mp_most,x
    beq .L6
    lda.w fighter_mp,x
    sta.w character_mp,y
.L6:
    sep #$30
.L7:
    dex
    dex
    bpl .L1
    rep #$10
    ldx.w #$00FF
    ldy.w #$04FB
.L8:
    lda.w battle_items,y
    sta.w bag_items,x
    inc a
    beq .L9
    lda.w battle_items+3,y
.L9:
    sta.w bag_counts,x
    dey
    dey
    dey
    dey
    dey
    dex
    bpl .L8
    lda.w colosseum_match
    beq .L13
    lda.w menu_answer
    cmp.b #$FF
    beq .L13
    ldx.w #$00FF
.L10:
    cmp.w bag_items,x
    bne .L12
    dec.w bag_counts,x
    beq .L11
    bpl .L12
.L11:
    lda.b #$FF
    sta.w bag_items,x
    stz.w bag_counts,x
.L12:
    dex
    bpl .L10
.L13:
    sep #$10
    ldx.w hp_kept_monster
    bmi .L14
    rep #$20
    lda.w fighter_hp,x
    sta.w script_variables+14
    sep #$20
.L14:
    ldx.b #$13
.L15:
    lda.w script_variables+4,x
    sta.w battle_flags,x
    dex
    bpl .L15
    lda.w battle_song_options
    bit.b #$02
    bne .L18
    ldx.b #$0A
.L16:
    lda.w monster_number+1,x
    bne .L17
    lda.w first_battle+1
    lsr a
    bne .L18
    lda.w first_battle
    jsr.w BattleBitInTable
    ora.w formations_met,x
    sta.w formations_met,x
    bra .L18
.L17:
    dex
    dex
    bpl .L16
.L18:
    rts

; @routine C2:4A07 BattleLearnRages
; WHAT IT DOES: Gau learns the rage of every monster that was in the battle.
; HOW: Each monster with a number below 256 sets its bit in the table of rages.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C24A07, $C249EF)
BattleLearnRages:
    ldx.b #$0A
.L1:
    lda.w monster_number+1,x
    bne .L2
    phx
    clc
    lda.w monster_number,x
    jsr.w BattleBitInTable
    ora.w rages_known,x
    sta.w rages_known,x
    plx
.L2:
    dex
    dex
    bpl .L1
    rts

; @routine C2:4A22 BattleNextStage
; WHAT IT DOES: Goes from one stage of the last battle to the next without leaving it. Who has
; fallen stays behind and makes room for those waiting.
; HOW: Closes the display script, settles the display and writes back. Whoever goes along keeps
; his statuses but for dance, rage and others of $1101; the rest are taken off the list of
; those here, and their statuses and the monsters' are wiped. Request 12 changes the
; scene, and the battle is set up again from the start.
; WAITS: as the display does.
; Entry: nothing. Exit: a and y as the new battle leaves them.
    %at($C24A22, $C24A0A)
BattleNextStage:
    jsr.w BattleTurnShowEnd
    jsr.w BattleEndSettle
    jsr.w BattleWriteBack
    ldx.b #$12
.L1:
    cpx.b #$08
    bcs .L3
    lda.w fighter_marks,x
    lsr a
    bcc .L2
    lda.w fighter_states_1,x
    bit.b #$C2
    bne .L2
    lda.w battler_turn_bits,x
    bit.b #$04
    beq .L2
    rep #$20
    lda.w fighter_states_2,x
    and.w #$EEFE
    sta.w fighter_states_2,x
    sep #$20
    bra .L4
.L2:
    lda.b #$FF
    sta.w battler_character,x
    lda.w battler_bit,x
    trb.w battlers_off_ground
    trb.w summons_used
    trb.w last_stand_used
.L3:
    jsr.w BattleWipeStatuses
.L4:
    dex
    dex
    bpl .L1
    lda.b #$0C
    jsr.w BattleDisplayCall
    pla
    pla
    jmp.w BattleSetUpAndRun

; @routine C2:4A76 BattleLastBattleStage
; WHAT IT DOES: Looks whether the battle just won is a stage of the last battle that another
; one follows, and if so goes on to that one.
; HOW: Three pairs of formations at C2:4AAB, this one and the next lying two bytes apart in one
; row; the way the scene changes is the byte at C2:4AB3.
; WAITS: as the display does, when it goes on.
; Entry: y, handed back when there is no next stage. Exit: drop when it went on, with y as the
; new battle leaves it: the battle's loop is left then.
    %at($C24A76, $C24A5E)
BattleLastBattleStage:
    rep #$20
    ldx.b #$04
.L1:
    lda.l last_battle_stages,x
    cmp.w battle_number
    bne .L2
    lda.l last_battle_stages+2,x
    sta.w battle_number
    sep #$20
    lda.l last_battle_changes,x
    sta.w stage_change_way
    pla
    pla
    bra BattleNextStage
.L2:
    dex
    dex
    bpl .L1
    sep #$20
    rts

; @routine C2:4A9E BattleWipeStatuses
; WHAT IT DOES: Takes every status off a battler.
; HOW: Clears its four bytes.
; WAITS: no.
; Entry: the battler's slot. Exit: nothing.
    %at($C24A9E, $C24A86)
BattleWipeStatuses:
    stz.w fighter_states_1,x
    stz.w fighter_states_1+1,x
    stz.w fighter_states_2,x
    stz.w fighter_states_2+1,x
    rts

; The jump table of BattleCheckEnd.
    %at($C248F5, $C248DD)
BattleEndTable:
    skip 2
    dw lo16(BattleEndFled)
    dw lo16(BattleEndGauLeaps)
    dw lo16(BattleEndLostByMessage)
    dw lo16(BattleEndPlain)
    dw lo16(BattleEndRagesLearnt)
    dw lo16(BattleNextStage)
