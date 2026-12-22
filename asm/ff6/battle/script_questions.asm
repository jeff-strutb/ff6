; The questions a monster's script can ask. Each answers yes (true) or no.

; @routine C2:1BB7 BattleAskHitPointsBelow
; WHAT IT DOES: Is somebody at or below so many hit points ($06)?
; HOW: Of those named by the first value one is taken; the second value counts in steps of 128.
; WAITS: no.
; Entry: monster. Exit: y the one looked at, c the answer.
    %at($C21BB7, $C21BB2)
BattleAskHitPointsBelow:
    jsr.w BattleAskAnybody
    bcc .L1
    tdc
    lda.w script_step+3
    xba
    rep #$20
    lsr a
    cmp.w fighter_hp,y
.L1:
    rts

; @routine C2:1BC8 BattleAskMagicPointsBelow
; WHAT IT DOES: Is somebody at or below so many magic points ($07)?
; HOW: The second value is the number itself.
; WAITS: no.
; Entry: monster. Exit: y the one looked at, c the answer.
    %at($C21BC8, $C21BC3)
BattleAskMagicPointsBelow:
    jsr.w BattleAskAnybody
    bcc .L1
    tdc
    lda.w script_step+3
    rep #$20
    cmp.w fighter_mp,y
.L1:
    rts

; @routine C2:1BD7 BattleAskHasState
; WHAT IT DOES: Is anybody in a certain state ($08)?
; HOW: The second value is the state's number: 0 to 15 are in the word at 3EE4, 16 and on
; in the one at 3EF8. For the later ones only those in 3A74 count. Everyone without the
; state is taken out of FC, and of the rest one is left by chance.
; WAITS: no.
; Entry: monster. Exit: a, y as they were left (y $FE after the look through), c the answer.
    %at($C21BD7, $C21BD2)
BattleAskHasState:
    jsr.w BattleAskAnybody
    bcc .L6
    lda.w script_step+3
    cmp.b #$10
    bcc .L1
    rep #$20
    lda.w members_able
    and.b states_to_set_1
    sta.b states_to_set_1
    sep #$20
.L1:
    lda.b #$10
    trb.w script_step+3
    rep #$20
    bne .L2
    lda.w #$3EE4
    bra .L3
.L2:
    lda.w #$3EF8
.L3:
    sta.b states_held_2
    ldx.w script_step+3
    jsr.w BattleScriptBitOfNumber
    sta.b battle_scratch_1
    ldy.b #$12
.L4:
    lda.b (states_held_2),y
    bit.b battle_scratch_1
    bne .L5
    lda.w battler_bit,y
    trb.b states_to_set_1
.L5:
    dey
    dey
    bpl .L4
    clc
    lda.b states_to_set_1
    beq .L6
    jsr.w BattlePickOneBit
    sta.b states_to_set_1
    sec
.L6:
    rts

; @routine C2:1C26 BattleAskLacksState
; WHAT IT DOES: Is nobody in a certain state ($09)?
; HOW: The answer of the question before, turned round.
; WAITS: no.
; Entry: monster. Exit: y as it was left, c the answer.
    %at($C21C26, $C21C21)
BattleAskLacksState:
    jsr.w BattleAskHasState
    jmp.w BattleAnswerTurnedRound

; @routine C2:1C2C BattleAskWeakTo
; WHAT IT DOES: Is somebody weak to an element ($1A)?
; HOW: 3BE0 holds the elements each battler is weak to, a bit for each.
; WAITS: no.
; Entry: monster. Exit: y the one looked at, c the answer.
    %at($C21C2C, $C21C27)
BattleAskWeakTo:
    jsr.w BattleAskAnybody
    bcc .L1
    lda.w elements_doubled,y
    bit.w script_step+3
    bne .L1
    clc
.L1:
    rts

; @routine C2:1C3B BattleAskHitByItem
; WHAT IT DOES: Was the monster last struck with a certain item ($03)?
; HOW: The place looked at is 20 bytes past the one for commands; one of the 20 is added
; by the next routine. The carry comes in clear.
; WAITS: no.
; Entry: monster; carry, false. Exit: y whoever did it, c the answer.
    %at($C21C3B, $C21C36)
BattleAskHitByItem:
    tya
    adc.b #$13
    tay

; @routine C2:1C3F BattleAskHitBySpell
; WHAT IT DOES: Was the monster last struck by a certain spell ($02)?
; HOW: The place looked at is one byte past the one for commands.
; WAITS: no.
; Entry: place, the monster's slot or 19 past it. Exit: y whoever did it, c the answer.
    %at($C21C3F, $C21C3A)
BattleAskHitBySpell:
    iny

; @routine C2:1C40 BattleAskHitByCommand
; WHAT IT DOES: Was the monster last struck by a certain command ($01)?
; HOW: 3290 names who did it and 3D48 with what. Either of the two values will do. The one
; who did it becomes the target.
; WAITS: no.
; Entry: place, the monster's slot, or further on for spells and items. Exit: y whoever
; did it, c the answer.
    %at($C21C40, $C21C3B)
BattleAskHitByCommand:
    tyx
    ldy.w attacked_by,x
    bmi .L1
    lda.w suffered_command,x
    cmp.w script_step+2
    beq BattleAnswerYesAimAt
    cmp.w script_step+3
    beq BattleAnswerYesAimAt
.L1:
    clc
    rts

; @routine C2:1C55 BattleAnswerYesAimAt
; WHAT IT DOES: Answers yes and aims at one battler.
; HOW: His bit goes to FC.
; WAITS: no.
; Entry: who, his slot. Exit: true.
    %at($C21C55, $C21C50)
BattleAnswerYesAimAt:
    rep #$20
    lda.w battler_bit,y
    sta.b states_to_set_1
    sec
    rts

; @routine C2:1C5E BattleAskHitByElement
; WHAT IT DOES: Was the monster last struck with a certain element ($04)?
; HOW: The place looked at is 21 bytes past the one for commands; the value has a bit for
; each element. The carry comes in clear, and a no hands on the carry of that sum.
; WAITS: no.
; Entry: monster; carry, false. Exit: y whoever did it, c the answer.
    %at($C21C5E, $C21C59)
BattleAskHitByElement:
    tya
    adc.b #$15
    tax
    ldy.w attacked_by,x
    bmi .L1
    lda.w suffered_command,x
    bit.w script_step+2
    bne BattleAnswerYesAimAt
.L1:
    rts

; @routine C2:1C70 BattleAskHurt
; WHAT IT DOES: Did anybody hurt the monster ($05)?
; HOW: 327C names who took hit points or magic points from it last; he becomes the target.
; WAITS: no.
; Entry: monster; carry, false, handed on as the no. Exit: y whoever did it, c the answer.
    %at($C21C70, $C21C6B)
BattleAskHurt:
    tyx
    ldy.w hurt_by,x
    bmi .L1
    rep #$20
    lda.w battler_bit,y
    sta.b states_to_set_1
    sec
.L1:
    rts

; @routine C2:1C7F BattleAskBattleTimer
; WHAT IT DOES: Has the battle lasted long enough ($16)?
; HOW: Looks at the battle's own timer, 3A44.
; WAITS: no.
; Entry: nothing. Exit: the answer.
    %at($C21C7F, $C21C7A)
BattleAskBattleTimer:
    rep #$20
    lda.w battle_time
    bra BattleTimerReached

; @routine C2:1C86 BattleAskOwnTimer
; WHAT IT DOES: Has the monster been there long enough ($0B)?
; HOW: Looks at the monster's timer at 3DC0.
; WAITS: no.
; Entry: monster. Exit: the answer.
    %at($C21C86, $C21C81)
BattleAskOwnTimer:
    rep #$20
    lda.w battler_time,y

; @routine C2:1C8B BattleTimerReached
; WHAT IT DOES: Has a timer reached the question's 16-bit value?
; HOW: Half the timer is compared.
; WAITS: no.
; Entry: timer. Exit: the answer.
    %at($C21C8B, $C21C86)
BattleTimerReached:
    lsr a
    cmp.w script_step+2
    rts

; @routine C2:1C90 BattleAskVariableAtLeast
; WHAT IT DOES: Is a variable at least so much ($0D)?
; HOW: The first value is the variable's number.
; WAITS: no.
; Entry: monster. Exit: a the variable, c the answer.
    %at($C21C90, $C21C8B)
BattleAskVariableAtLeast:
    ldx.w script_step+2
    jsr.w BattleVariableRead
    lda.b battle_scratch_1
    cmp.w script_step+3
    rts

; @routine C2:1C9C BattleAskVariableBelow
; WHAT IT DOES: Is a variable less than so much ($0C)?
; HOW: The other question, turned round.
; WAITS: no.
; Entry: monster. Exit: the answer.
    %at($C21C9C, $C21C97)
BattleAskVariableBelow:
    jsr.w BattleAskVariableAtLeast
    jmp.w BattleAnswerTurnedRound

; @routine C2:1CA2 BattleAskVariableBitSet
; WHAT IT DOES: Is a bit of a variable set ($14)?
; HOW: The first value is the variable's number, the second the bit's.
; WAITS: no.
; Entry: monster. Exit: a the bit, c the answer.
    %at($C21CA2, $C21C9D)
BattleAskVariableBitSet:
    ldx.w script_step+3
    jsr.w BattleScriptBitOfNumber
    ldx.w script_step+2
    jsr.w BattleVariableRead
    bit.b battle_scratch_1
    beq .L1
    sec
.L1:
    rts

; @routine C2:1CB4 BattleAskVariableBitClear
; WHAT IT DOES: Is a bit of a variable clear ($15)?
; HOW: The other question, turned round.
; WAITS: no.
; Entry: monster. Exit: the answer.
    %at($C21CB4, $C21CAF)
BattleAskVariableBitClear:
    jsr.w BattleAskVariableBitSet
    jmp.w BattleAnswerTurnedRound

; @routine C2:1CBA BattleAskLevelAtLeast
; WHAT IT DOES: Is somebody's level at least so much ($0F)?
; HOW: 3B18 holds the levels.
; WAITS: no.
; Entry: monster. Exit: a the level, y the one looked at, c the answer.
    %at($C21CBA, $C21CB5)
BattleAskLevelAtLeast:
    jsr.w BattleAskAnybody
    bcc .L1
    lda.w fighter_level,y
    cmp.w script_step+3
.L1:
    rts

; @routine C2:1CC6 BattleAskLevelBelow
; WHAT IT DOES: Is somebody's level less than so much ($0E)?
; HOW: The other question, turned round; so it is also yes when there is nobody to look at.
; WAITS: no.
; Entry: monster. Exit: y the one looked at, c the answer.
    %at($C21CC6, $C21CC1)
BattleAskLevelBelow:
    jsr.w BattleAskLevelAtLeast
    jmp.w BattleAnswerTurnedRound

; @routine C2:1CCC BattleAskOneKindLeft
; WHAT IT DOES: Is only one kind of monster left ($10)?
; HOW: 3ECA counts them.
; WAITS: no.
; Entry: nothing. Exit: the answer.
    %at($C21CCC, $C21CC7)
BattleAskOneKindLeft:
    lda.b #$01
    cmp.w panel_name_total
    rts

; @routine C2:1CD2 BattleAskIsOneOf
; WHAT IT DOES: Is the monster itself one of those named ($19)?
; HOW: The first value has a bit for each of the six places.
; WAITS: no.
; Entry: monster; carry, false, handed on as the no. Exit: the answer.
    %at($C21CD2, $C21CCD)
BattleAskIsOneOf:
    lda.w battler_bit+1,y
    bit.w script_step+2
    beq .L1
    sec
.L1:
    rts

; @routine C2:1CDC BattleAskMonstersThere
; WHAT IT DOES: Are all the monsters named still there ($11)?
; HOW: 3A75 has the marks of those standing.
; WAITS: no.
; Entry: monster, meant when none is named. Exit: the answer.
    %at($C21CDC, $C21CD7)
BattleAskMonstersThere:
    jsr.w BattleNameItselfIfNone
    lda.w monsters_able
    bra BattleAllNamedAmong

; @routine C2:1CE4 BattleAskMonstersGone
; WHAT IT DOES: Are all the monsters named gone ($12)?
; HOW: 3A73 less 3A75 are the ones who have fallen. Asking this also lets the steps after
; it be carried out when the monster itself is the one who fell (F8).
; WAITS: no.
; Entry: monster, meant when none is named. Exit: the answer.
    %at($C21CE4, $C21CDF)
BattleAskMonstersGone:
    stz.b states_held_1
    jsr.w BattleNameItselfIfNone
    lda.w formation_monsters
    eor.w monsters_able

; @routine C2:1CEF BattleAllNamedAmong
; WHAT IT DOES: Are all the monsters named among those given?
; HOW: Compares the marks they share with the marks named.
; WAITS: no.
; Entry: marks. Exit: the answer.
    %at($C21CEF, $C21CEA)
BattleAllNamedAmong:
    and.w script_step+2
    cmp.w script_step+2
    clc
    bne .L1
    sec
.L1:
    rts

; @routine C2:1CFA BattleAskHowManyStand
; WHAT IT DOES: Do so many characters, or so few monsters, still stand ($13)?
; HOW: With a first value of 0 the characters (3A76) must be at least the second value;
; otherwise the monsters (3A77) at most that many.
; WAITS: no.
; Entry: nothing. Exit: the answer.
    %at($C21CFA, $C21CF5)
BattleAskHowManyStand:
    lda.w script_step+2
    bne .L1
    lda.w members_able_count
    cmp.w script_step+3
    rts
.L1:
    lda.w script_step+3
    cmp.w foes_able_count
    rts

; @routine C2:1D0D BattleAskNobodyJoined
; WHAT IT DOES: Is bit 3 of 1EDF still clear ($18)?
; HOW: The bit is set when a battler joins the party for good in a battle.
; WAITS: no.
; Entry: carry, false, handed on as the no. Exit: the answer.
    %at($C21D0D, $C21D08)
BattleAskNobodyJoined:
    lda.w battler_joined_marks
    bit.b #$08
    bne .L1
    sec
.L1:
    rts

; @routine C2:1D16 BattleAskFormation
; WHAT IT DOES: Is this a certain battle ($1B)?
; HOW: The two values make the battle's number, compared with 11E0.
; WAITS: no.
; Entry: nothing. Exit: the answer.
    %at($C21D16, $C21D11)
BattleAskFormation:
    rep #$20
    lda.w script_step+2
    cmp.w battle_number
    beq .L1
    clc
.L1:
    rts

; @routine C2:1D22 BattleAskAlways
; WHAT IT DOES: Always yes ($1C).
; HOW: Clears F8, so that the steps after it are carried out in any case.
; WAITS: no.
; Entry: nothing. Exit: true.
    %at($C21D22, $C21D1D)
BattleAskAlways:
    stz.b states_held_1
    sec
    rts

; @routine C2:1D26 BattleAnswerTurnedRound
; WHAT IT DOES: Turns an answer round.
; HOW: Turns the carry into bit 0, flips it and turns it back.
; WAITS: no.
; Entry: a, which leaves no trace; answer. Exit: the other answer.
    %at($C21D26, $C21D21)
BattleAnswerTurnedRound:
    sep #$20
    rol a
    eor.b #$01
    lsr a

; @routine C2:1D2C BattleAskNothing
; WHAT IT DOES: Nothing: the questions that have no meaning, and a shared return.
; HOW: Returns.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C21D2C, $C21D27)
BattleAskNothing:
    rts

; @routine C2:1D2D BattleScriptBitOfNumber
; WHAT IT DOES: Makes the value that has one bit set, bit 0 for number 0.
; HOW: Turns a carry through an 8-bit value, number + 1 times; from 8 on it comes round
; with a 0 between. The question about states comes in with a 16-bit A, and then it is a
; 16-bit value with room for all sixteen.
; WAITS: no.
; Entry: number of the bit. Exit: the value.
    %at($C21D2D, $C21D28)
BattleScriptBitOfNumber:
    tdc
    sec
.L1:
    rol a
    dex
    bpl .L1
    rts

; @routine C2:1D34 BattleAskAnybody
; WHAT IT DOES: Is anybody of those named there ($17)? The questions about battlers begin with it.
; HOW: The first value names them as C2:1F25 reads it. They go to FC, and the last of them
; is the one to look at. For the monster itself ($36) the characters' half of FC is then
; emptied; the original does it twice, where the monsters' half may have been meant.
; WAITS: no.
; Entry: monster. Exit: a the first value, y the one to look at, c the answer.
    %at($C21D34, $C21D2F)
BattleAskAnybody:
    lda.w script_step+2
    pha
    sec
    jsr.w BattleScriptTargets
    bcc .L1
    rep #$20
    lda.b act_targets
    sta.b states_to_set_1
    jsr.w BattleSlotOfBit
    sep #$21
.L1:
    pla
    php
    cmp.b #$36
    bne .L2
    stz.b states_to_set_1
    stz.b states_to_set_1
.L2:
    plp
    rts

; @routine C2:1DEE BattleNameItselfIfNone
; WHAT IT DOES: Names the monster itself where a question names no monster.
; HOW: An empty 3A2E gets the monster's bit.
; WAITS: no.
; Entry: monster. Exit: nothing.
    %at($C21DEE, $C21DE9)
BattleNameItselfIfNone:
    lda.w script_step+2
    bne .L1
    lda.w battler_bit+1,y
    sta.w script_step+2
.L1:
    rts
