; Who still stands, and what battlers do in answer to an act: counterattacks, last acts, cover.

; @routine C2:4AB9 BattleCountStanding
; WHAT IT DOES: Finds out anew who is here and who stands, and how many on either side.
; HOW: Who is just leaving (battlers_going) does not count, who is just coming (battlers_coming) counts
; unseen; the others have to be here and not fallen. members_able becomes the characters standing,
; monsters_able the monsters, party_enemies_standing the characters who fight on the monsters' side and are
; therefore not in members_able. members_able_count is how many of the first there are, foes_able_count how many of
; the other two together.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C24AB9, $C24AA1)
BattleCountStanding:
    rep #$20
    lda.w battlers_going
    eor.w #$FFFF
    and.w battlers_coming
    sta.w battlers_coming
    sta.w battlers_here
    stz.w members_able
    stz.w party_enemies_standing
    sep #$20
    ldx.b #$06
.L1:
    lda.w fighter_marks,x
    lsr a
    lda.w battler_bit,x
    bit.w battlers_going
    bne .L3
    bit.w battlers_coming
    bne .L2
    bcc .L3
    tsb.w battlers_here
    xba
    lda.w fighter_states_1,x
    bit.b #$C2
    bne .L3
    xba
.L2:
    and.w battlers_in_play
    tsb.w members_able
    and.w party_as_enemies
    tsb.w party_enemies_standing
    trb.w members_able
.L3:
    dex
    dex
    bpl .L1
    ldx.b #$0A
.L4:
    lda.w fighter_marks_2+7,x
    lsr a
    lda.w battler_bit+9,x
    bit.w battlers_going+1
    bne .L6
    bit.w battlers_coming+1
    bne .L5
    bcc .L6
    tsb.w battlers_here+1
    bit.w monsters_fallen
    bne .L6
    xba
    lda.w fighter_states_1+8,x
    bit.b #$C2
    bne .L6
    xba
.L5:
    and.w battlers_in_play+1
    tsb.w monsters_able
.L6:
    dex
    dex
    bpl .L4
    phx
    php
    lda.w members_able
    jsr.w BattleCountBits
    stx.w members_able_count
    lda.w monsters_able
    xba
    lda.w party_enemies_standing
    rep #$20
    jsr.w BattleCountBits
    stx.w foes_able_count
    plp
    plx
    rts

; @routine C2:4B7B BattleAnswerTake
; WHAT IT DOES: Takes the next answer to an act out of a battler's line and carries it out: a
; counterattack or a last act.
; HOW: While the line's first entry is a monster's script, the script is run, which may put
; acts of its own into the line. Any other entry leaves the line (its next one, at action_next,
; moves up, one that is its own next was the last) and is carried out like a turn, unless it
; is a character's who has got away, or for whom there is nobody left to fight, or who
; cannot act. If more is waiting answer_battler remembers the battler, so that the loop comes back here;
; after the last one the display script is closed if anything was shown (top bit of battle_start_marks
; clear). The original returns to an address it put on the stack, the battle's loop.
; WAITS: as the act does.
; Entry: a, unused; the battler's slot; y, which goes on to the battle's loop when the line is
; empty. Exit: a and y as the battle's loop leaves them.
    %at($C24B7B, $C24B63)
BattleAnswerTake:
    sec
    ror.w answer_battler
    lda.b #$01
    tsb.b battle_marks
    pea.w $0018
.L1:
    lda.w counter_queue,x
    bmi .L7
    asl a
    tay
    jsr.w BattleActionLoad
    cmp.b #$1F
    bne .L2
    jsr.w BattleAnswerDropFirst
    jsr.w BattleAnswerRunScript
    bra .L1
.L2:
    lda.w counter_queue,x
    tay
    lda.w action_next,y
    cmp.w counter_queue,x
    bne .L3
    lda.b #$FF
.L3:
    sta.w counter_queue,x
    lda.b #$FF
    sta.w action_next,y
    lda.b act_shown_kind
    cmp.b #$1E
    bcs .L4
    cpx.b #$08
    bcs .L4
    lda.w battler_bit,x
    bit.w members_gone
    bne .L5
    bit.w party_as_enemies
    bne .L4
    lda.w foes_able_count
    beq .L5
    lda.w fighter_marks,x
    bit.b #$50
    bne .L5
.L4:
    lda.w battler_requests,x
    ora.b #$04
    sta.w battler_requests,x
    jsr.w BattleCarryOutCommand
    jsr.w BattleMimicRemember
.L5:
    lda.w counter_queue,x
    inc a
    bne .L6
    lda.b battle_start_marks
    bmi .L7
    jmp.w BattleTurnShowEnd
.L6:
    stx.w answer_battler
.L7:
    rts

; @routine C2:4BF4 BattleAnswerRunScript
; WHAT IT DOES: Runs the part of a monster's script that answers an act.
; HOW: Only for one that is noted in answer_scripts_left, which is cleared. script_asks_only becomes $FFFF when the
; script may run nothing but what is meant for its end. The script runs from the place at
; answer_script_start, and where it stopped is kept at answer_script_resume and answer_resume_part.
; WAITS: no.
; Entry: the monster's slot; y, handed back when no script ran. Exit: y as the script leaves
; it; the high byte of A.
    %at($C24BF4, $C24BDC)
BattleAnswerRunScript:
    php
    rep #$20
    stz.w script_asks_only
    lda.w battler_bit,x
    trb.w answer_scripts_left
    beq .L5
    trb.w fell_just_now
    bne .L2
    lda.w members_in_reach
    bmi .L1
    cpx.w quick_battler
    bne .L3
.L1:
    lda.w states_answered_1,x
    bit.w #$B000
    bne .L3
    lda.w states_answered_2,x
    bit.w #$0210
    bne .L3
    lda.w charmed_one,x
    bpl .L3
    bra .L4
.L2:
    lda.w battler_bit,x
    tsb.w fall_answers_given
    beq .L1
.L3:
    dec.w script_asks_only
.L4:
    lda.w answer_script_start,x
    sta.b battle_scratch_2
    lda.w answer_script_resume,x
    sta.b battle_scratch_3
    lda.w answer_resume_part,x
    sta.b states_to_clear_1
    clc
    jsr.w BattleScriptRun
    lda.b battle_scratch_3
    sta.w answer_script_resume,x
    sep #$20
    lda.b states_to_clear_1+1
    sta.w answer_resume_part,x
.L5:
    plp
    rts

; @routine C2:4C54 BattleAnswerDropFirst
; WHAT IT DOES: Takes the first entry out of a battler's line of answers.
; HOW: The line of answers lies one byte after the line of turns, so the routine for that one
; is called with the slot one higher.
; WAITS: no.
; Entry: the battler's slot. Exit: nothing.
    %at($C24C54, $C24C3C)
BattleAnswerDropFirst:
    phx
    inx
    jsr.w BattleQueueDropFirst
    plx
    rts

; @routine C2:4C5B BattleAnswersAsk
; WHAT IT DOES: After an act, has everybody it hit or felled answer it: monsters by their
; scripts, characters by a counterattack.
; HOW: last_hit_by says who hit each battler last, with the top bit when it was by this act; his bit
; is put at act_targets as the target. Hitting oneself gives nobody to answer. Who has not fallen
; answers only when hit, and not while answers are being carried out. A battler with a script
; for it and nothing else in the line gets command $1F; any other character may
; counter a physical act.
; WAITS: no.
; Entry: y. Exit: y, the last attacker's slot if there was one, or that of the last character
; whose statuses were asked.
    %at($C24C5B, $C24C43)
BattleAnswersAsk:
    ldx.b #$12
.L1:
    lda.w fighter_marks,x
    lsr a
    bcc .L5
    lda.w answers_allowed
    beq .L5
    stz.b act_targets
    stz.b act_targets+1
    lda.w last_hit_by,x
    bpl .L2
    asl a
    sta.b battle_scratch_1
    cpx.b battle_scratch_1
    beq .L2
    tay
    rep #$20
    lda.w battler_bit,y
    sta.b act_targets
    lda.w battler_bit,x
    trb.w fall_answers_given
.L2:
    rep #$20
    lda.w battler_bit,x
    bit.w fell_just_now
    sep #$20
    bne .L3
    lda.b battle_marks
    lsr a
    bcs .L5
    lda.b act_targets
    ora.b act_targets+1
    beq .L5
.L3:
    lda.w answer_script_start+1,x
    bmi .L4
    lda.w counter_queue,x
    bpl .L4
    lda.b #$1F
    sta.w action_to_queue
    jsr.w BattleActAnswer
    bra .L5
.L4:
    cpx.b #$08
    bcs .L5
    lda.w attack_flags_1
    lsr a
    bcc .L5
    jsr.w BattleAnswerCharacter
.L5:
    dex
    dex
    bpl .L1

; @routine C2:4CC2 BattleAnswersNothing
; WHAT IT DOES: Nothing; the return of the routines that ask for answers.
; HOW: A bare return.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C24CC2, $C24CAA)
BattleAnswersNothing:
    rts

; @routine C2:4CC3 BattleAnswerCharacter
; WHAT IT DOES: A character's answer to a physical act: the Retort, a stand-in's own attack
; for the character that dog_answers_for names, or the counterattack of a relic.
; HOW: Bit 0 of battler_act_marks stands for the Retort, command 7 with technique $56. The one of
; dog_answers_for answers one time in two with an attack of number $FC or $FD. The relic, bit $02 of
; fight_relics, answers three times in four with a plain fight, unless the character is petrified,
; asleep, stopped or kept from it by another status of $A0CA and $3211, two sets that are
; pushed for the test, or is off in members_unhurt.
; WAITS: no.
; Entry: the character's slot; y. Exit: y, the slot once the statuses have been asked.
    %at($C24CC3, $C24CAB)
BattleAnswerCharacter:
    lda.w battler_act_marks,x
    lsr a
    bcc .L1
    lda.b #$07
    sta.w action_to_queue
    lda.b #$56
    sta.w action_to_queue+1
    jmp.w BattleActAnswer
.L1:
    lda.b act_targets+1
    beq BattleAnswersNothing
    cpx.w dog_answers_for
    bne .L2
    jsr.w BattleRandomByte
    lsr a
    bcc .L2
    lsr a
    tdc
    adc.b #$FC
    sta.w action_to_queue+1
    lda.b #$02
    sta.w action_to_queue
    jmp.w BattleActAnswer
.L2:
    lda.w battler_bit,x
    bit.w members_unhurt
    bne BattleAnswersNothing
    lda.w fight_relics,x
    bit.b #$02
    beq BattleAnswersNothing
    jsr.w BattleRandomByte
    cmp.b #$C0
    bcs BattleAnswersNothing
    txy
    pea.w $A0CA
    pea.w $3211
    jsr.w BattleStatusNoneOf
    bcc BattleAnswersNothing
    stz.w action_to_queue
    stz.w action_to_queue+1
    jmp.w BattleActAnswer
