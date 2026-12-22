; Reading a monster's script: finding the next step, and the steps that make the monster act.

; @routine C2:1A2F BattleScriptRun
; WHAT IT DOES: Reads a monster's script and puts in line what it says to do.
; HOW: Those aimed at are noted as both the first and the present ones, the count of parts
; starts at 0, and the reader takes over. Every step it meets goes on to the next one
; itself, so a script is read by a chain of jumps that ends at its end or at a pause.
; WAITS: no.
; Entry: monster, its slot. Exit: y as the reader leaves it.
    %at($C21A2F, $C21A2A)
BattleScriptRun:
    phx
    php
    lda.b act_targets
    sta.b states_to_set_1
    sta.b states_to_set_2
    sep #$20
    stz.b states_to_clear_1+1
    stx.b states_to_clear_2
    jsr.w BattleScriptStartPart
    plp
    plx

; @routine C2:1A42 BattleScriptReturn
; WHAT IT DOES: Nothing: the return that the script routines share.
; HOW: Returns.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C21A42, $C21A3D)
BattleScriptReturn:
    rts

; @routine C2:1A43 BattleScriptSkipPart
; WHAT IT DOES: Passes over a script up to the end of its part.
; HOW: Attacks are one byte, orders as long as the table at C2:1DAF says, until $FE or $FF.
; WAITS: no.
; Entry: place in the scripts. Exit: a the byte that ended the part, x the place after it.
    %at($C21A43, $C21A3E)
BattleScriptSkipPart:
    tdc
.L1:
    lda.l monster_scripts,x
    inx
    cmp.b #$FE
    bcs BattleScriptReturn
    sbc.b #$EF
    bcc .L1
    phx
    tax
    lda.l script_order_lengths,x
    plx
    dex
.L2:
    inx
    dec a
    bne .L2
    bra .L1

; @routine C2:1A5F BattleScriptFetch
; WHAT IT DOES: Brings the next four bytes of the script into work RAM.
; HOW: From CF:8700 on, the later two first, to 3A2C to 3A2F.
; WAITS: no.
; Entry: nothing. Exit: a the first of them, x the place.
    %at($C21A5F, $C21A5A)
BattleScriptFetch:
    php
    rep #$20
    ldx.b battle_scratch_2
    lda.l monster_scripts+2,x
    sta.w script_step+2
    lda.l monster_scripts,x
    sta.w script_step
    plp
    rts

; @routine C2:1A74 BattleScriptPause
; WHAT IT DOES: Stops the script here for this turn; the next turn goes on after this order ($FD).
; HOW: Notes the place at F2 and returns without reading on.
; WAITS: no.
; Entry: nothing. Exit: the place.
    %at($C21A74, $C21A6F)
BattleScriptPause:
    rep #$20
    lda.b battle_scratch_2
    sta.b battle_scratch_3
    rts

; @routine C2:1A7B BattleScriptEnd
; WHAT IT DOES: Ends the script ($FE after a part that was carried out, or $FF).
; HOW: The part being read becomes $FF, and nothing more is read.
; WAITS: no.
; Entry: nothing. Exit: $FF.
    %at($C21A7B, $C21A76)
BattleScriptEnd:
    lda.b #$FF
    sta.b states_to_clear_1+1
    rts

; @routine C2:1A80 BattleScriptPickOfThree
; WHAT IT DOES: Picks one of the order's three bytes by chance.
; HOW: A pick of $FE means doing nothing: the step's own return address is thrown away
; and the script read on from here, so the step does not go on.
; WAITS: no.
; Entry: a, its high byte is kept; y, handed on. Exit: a the pick; drop true if it was nothing.
    %at($C21A80, $C21A7B)
BattleScriptPickOfThree:
    lda.b #$03
    jsr.w BattleRandomBelow
    tax
    lda.w script_step+1,x
    cmp.b #$FE
    bne BattleScriptReturn
    pla
    pla
    bra BattleScriptStep

; @routine C2:1A91 BattleScriptQuestion
; WHAT IT DOES: Asks one of the script's questions and reads on by its answer ($FC).
; HOW: The question's number picks its routine from the table at C2:1D55. Yes goes on to
; the next step; no passes over the rest of the part.
; WAITS: no.
; Entry: y, the monster. Exit: as the end of the script leaves them.
    %at($C21A91, $C21A8C)
BattleScriptQuestion:
    lda.w script_step+1
    asl a
    tax
    jsr.w (BattleScriptQuestionTable,x)
    bcs BattleScriptStep

; @routine C2:1A9B BattleScriptNextPart
; WHAT IT DOES: Goes on with the next part of a script.
; HOW: The first targets are taken up again and the rest of the part is passed over. If
; it ended with $FF the script is over; otherwise the count of parts goes up and reading
; starts afresh.
; WAITS: no.
; Entry: y, handed back at the end of the script. Exit: as the end leaves them.
    %at($C21A9B, $C21A96)
BattleScriptNextPart:
    rep #$30
    lda.b states_to_set_2
    sta.b states_to_set_1
    sep #$20
    ldx.b battle_scratch_2
    jsr.w BattleScriptSkipPart
    inc a
    beq BattleScriptEnd
    stx.b battle_scratch_2
    inc.b states_to_clear_1+1

; @routine C2:1AAF BattleScriptStartPart
; WHAT IT DOES: Starts reading a part of a script.
; HOW: F8 is set from 3A98: where that is not 0, only questions and the orders after them
; are looked at, and every other step ends the part.
; WAITS: no.
; Entry: nothing. Exit: as the end of the script leaves them.
    %at($C21AAF, $C21AAA)
BattleScriptStartPart:
    lda.w script_asks_only
    sta.b states_held_1

; @routine C2:1AB4 BattleScriptStep
; WHAT IT DOES: Reads the next step of a script and carries it out.
; HOW: When an ordinary step is reached in the part where the last turn paused, reading
; jumps to the place noted then. The place is moved past the step by its length, an attack
; counting as one byte. While F8 is not 0 any step below $FC ends the part. An attack goes
; on to be chosen, an order to its routine in the table at C2:1D8F.
; WAITS: no.
; Entry: nothing. Exit: as the end of the script leaves them.
    %at($C21AB4, $C21AAF)
BattleScriptStep:
    sep #$20
    rep #$10
    jsr.w BattleScriptFetch
    cmp.b #$FC
    bcs .L1
    lda.b states_to_clear_1+1
    cmp.b states_to_clear_1
    bne .L1
    lda.b #$FF
    sta.b states_to_clear_1
    ldx.b battle_scratch_3
    stx.b battle_scratch_2
    jsr.w BattleScriptFetch
.L1:
    tdc
    sec
    txy
    lda.w script_step
    sbc.b #$F0
    bcs .L2
    lda.b #$0F
.L2:
    tax
    lda.l script_order_lengths,x
    tax
.L3:
    iny
    dex
    bne .L3
    sty.b battle_scratch_2
    sep #$10
    lda.b states_held_1
    beq .L4
    lda.w script_step
    cmp.b #$FC
    bcc BattleScriptNextPart
.L4:
    ldy.b states_to_clear_2
    lda.w script_step
    cmp.b #$F0
    bcc BattleScriptAttack
    and.b #$0F
    asl a
    tax
    jmp.w (BattleScriptCommandTable,x)

; @routine C2:1B05 BattleScriptThrowOrUse
; WHAT IT DOES: The monster uses or throws one of two things ($F6).
; HOW: The first byte chooses between command 1 (Item) and 8 (Throw). The second is then
; put over it, so that the choice by chance is among the second, the second again, and the
; third.
; WAITS: no.
; Entry: monster. Exit: as the end of the script leaves them.
    %at($C21B05, $C21B00)
BattleScriptThrowOrUse:
    lda.b #$01
    xba
    lda.w script_step+1
    beq .L1
    lda.b #$08
    xba
.L1:
    lda.w script_step+2
    sta.w script_step+1
    jsr.w BattleScriptPickOfThree
    xba
    bra BattleScriptQueueAttack

; @routine C2:1B1C BattleScriptCommand
; WHAT IT DOES: The monster gives one of three commands ($F4).
; HOW: A pick by chance, with nothing in the high byte.
; WAITS: no.
; Entry: monster. Exit: as the end of the script leaves them.
    %at($C21B1C, $C21B17)
BattleScriptCommand:
    tdc
    jsr.w BattleScriptPickOfThree
    bra BattleScriptQueueAttack

; @routine C2:1B22 BattleScriptAttackOfThree
; WHAT IT DOES: The monster makes one of three attacks ($F0).
; HOW: A pick by chance.
; WAITS: no.
; Entry: monster. Exit: as the end of the script leaves them.
    %at($C21B22, $C21B1D)
BattleScriptAttackOfThree:
    jsr.w BattleScriptPickOfThree

; @routine C2:1B25 BattleScriptAttack
; WHAT IT DOES: The monster makes an attack.
; HOW: The command that the attack belongs to is looked up; attack and command go on together.
; WAITS: no.
; Entry: attack; monster. Exit: as the end of the script leaves them.
    %at($C21B25, $C21B20)
BattleScriptAttack:
    jsr.w BattleCommandOfAttack

; @routine C2:1B28 BattleScriptQueueAttack
; WHAT IT DOES: Puts a monster's attack in line and reads on.
; HOW: The targets are the script's present ones, or none yet when the monster is muddled
; (bit $2000 of 3EE4), so that they are chosen by chance. The routines at C2:03B9 and 03E4 put
; the command in order and work the targets out.
; WAITS: no.
; Entry: a, the command and in its high byte the attack; monster. Exit: as
; the end of the script leaves them.
    %at($C21B28, $C21B23)
BattleScriptQueueAttack:
    tyx
    rep #$20
    pha
    lda.b states_to_set_1
    sta.b act_targets
    lda.w fighter_states_1,x
    bit.w #$2000
    beq .L1
    stz.b act_targets
.L1:
    pla
    jsr.w BattleRouletteOwnCommand
    jsr.w BattleActionWaitAndTargets
    jsr.w BattleActByOccasion
    jmp.w BattleScriptStep

; @routine C2:1B47 BattleScriptAim
; WHAT IT DOES: Changes whom the script's next attacks aim at ($F1).
; HOW: The order's byte names them as C2:1F25 reads it; those gone are left out.
; WAITS: no.
; Entry: monster. Exit: as the end of the script leaves them.
    %at($C21B47, $C21B42)
BattleScriptAim:
    lda.w script_step+1
    clc
    jsr.w BattleScriptTargets
    rep #$20
    lda.b act_targets
    sta.b states_to_set_1
    jmp.w BattleScriptStep

; @routine C2:1B57 BattleScriptMonsters
; WHAT IT DOES: Has monsters come, go or change ($F5).
; HOW: Without monsters named in the third byte it is the monster itself.
; WAITS: no.
; Entry: monster. Exit: as the end of the script leaves them.
    %at($C21B57, $C21B52)
BattleScriptMonsters:
    lda.w script_step+3
    bne .L1
    lda.w battler_bit+1,y
    sta.w script_step+3
.L1:
    lda.b #$24
    bra BattleScriptQueueAct

; @routine C2:1B66 BattleScriptMessage
; WHAT IT DOES: Shows a message ($F3).
; HOW: Act $21.
; WAITS: no.
; Entry: monster. Exit: as the end of the script leaves them.
    %at($C21B66, $C21B61)
BattleScriptMessage:
    lda.b #$21
    bra BattleScriptQueueAct

; @routine C2:1B6A BattleScriptVarious
; WHAT IT DOES: Does one of the various things of act $30 ($FB).
; HOW: Its kinds are in the table at C2:1F09.
; WAITS: no.
; Entry: monster. Exit: as the end of the script leaves them.
    %at($C21B6A, $C21B65)
BattleScriptVarious:
    lda.b #$30
    bra BattleScriptQueueAct

; @routine C2:1B6E BattleScriptChangeBattle
; WHAT IT DOES: Goes over to another battle ($F2).
; HOW: Act $20.
; WAITS: no.
; Entry: monster. Exit: as the end of the script leaves them.
    %at($C21B6E, $C21B69)
BattleScriptChangeBattle:
    lda.b #$20
    bra BattleScriptQueueAct

; @routine C2:1B72 BattleScriptVariable
; WHAT IT DOES: Sets, raises or lowers one of the script's variables ($F8).
; HOW: Act $2E.
; WAITS: no.
; Entry: monster. Exit: as the end of the script leaves them.
    %at($C21B72, $C21B6D)
BattleScriptVariable:
    lda.b #$2E
    bra BattleScriptQueueAct

; @routine C2:1B76 BattleScriptVariableBit
; WHAT IT DOES: Turns over, sets or clears one bit of a variable ($F9).
; HOW: Act $2F.
; WAITS: no.
; Entry: monster. Exit: as the end of the script leaves them.
    %at($C21B76, $C21B71)
BattleScriptVariableBit:
    lda.b #$2F

; @routine C2:1B78 BattleScriptQueueAct
; WHAT IT DOES: Puts one of the script's own acts in line and reads on.
; HOW: The act and the order's first byte make the command, its other two take the place
; of the targets.
; WAITS: no.
; Entry: act, its number; monster. Exit: as the end of the script leaves them.
    %at($C21B78, $C21B73)
BattleScriptQueueAct:
    xba
    lda.w script_step+1
    xba
    rep #$20
    sta.w action_to_queue
    lda.w script_step+2
    sta.b act_targets
    tyx
    jsr.w BattleActByOccasion
    jmp.w BattleScriptStep

; @routine C2:1B8E BattleScriptScene
; WHAT IT DOES: Plays one of the battle's scenes ($F7).
; HOW: Act $23 with the scene's number; the targets stay as they are.
; WAITS: no.
; Entry: monster. Exit: as the end of the script leaves them.
    %at($C21B8E, $C21B89)
BattleScriptScene:
    tyx
    lda.b #$23
    sta.w action_to_queue
    lda.w script_step+1
    sta.w action_to_queue+1
    jsr.w BattleActByOccasion
    jmp.w BattleScriptStep

; @routine C2:1BA0 BattleScriptAnimation
; WHAT IT DOES: Does act $2B with the order's three bytes ($FA).
; HOW: The first is its kind, the other two take the place of the targets.
; WAITS: no.
; Entry: monster. Exit: as the end of the script leaves them.
    %at($C21BA0, $C21B9B)
BattleScriptAnimation:
    tyx
    lda.w script_step+1
    xba
    lda.b #$2B
    rep #$20
    sta.w action_to_queue
    lda.w script_step+2
    sta.b act_targets
    jsr.w BattleActByOccasion
    jmp.w BattleScriptStep

; @routine C2:1DBF BattleCommandOfAttack
; WHAT IT DOES: Finds the command that an attack number belongs to.
; HOW: Eleven steps of attack numbers at C2:1DD8 are gone through from the highest; the
; first one not above the attack gives the command at C2:1DE3. Below them all it is 2, Magic.
; WAITS: no.
; Entry: attack. Exit: the command, with the attack in the high byte; c false when it was below
; every step.
    %at($C21DBF, $C21DBA)
BattleCommandOfAttack:
    phx
    pha
    xba
    pla
    ldx.b #$0A
.L1:
    cmp.l attack_command_steps,x
    bcc .L2
    lda.l attack_command_numbers,x
    bra .L3
.L2:
    dex
    bpl .L1
    lda.b #$02
.L3:
    plx
    rts

; The jump table of BattleScriptQuestion.
    %at($C21D55, $C21D50)
BattleScriptQuestionTable:
    dw lo16(BattleAskNothing)
    dw lo16(BattleAskHitByCommand)
    dw lo16(BattleAskHitBySpell)
    dw lo16(BattleAskHitByItem)
    dw lo16(BattleAskHitByElement)
    dw lo16(BattleAskHurt)
    dw lo16(BattleAskHitPointsBelow)
    dw lo16(BattleAskMagicPointsBelow)
    dw lo16(BattleAskHasState)
    dw lo16(BattleAskLacksState)
    dw lo16(BattleAskNothing)
    dw lo16(BattleAskOwnTimer)
    dw lo16(BattleAskVariableBelow)
    dw lo16(BattleAskVariableAtLeast)
    dw lo16(BattleAskLevelBelow)
    dw lo16(BattleAskLevelAtLeast)
    dw lo16(BattleAskOneKindLeft)
    dw lo16(BattleAskMonstersThere)
    dw lo16(BattleAskMonstersGone)
    dw lo16(BattleAskHowManyStand)
    dw lo16(BattleAskVariableBitSet)
    dw lo16(BattleAskVariableBitClear)
    dw lo16(BattleAskBattleTimer)
    dw lo16(BattleAskAnybody)
    dw lo16(BattleAskNobodyJoined)
    dw lo16(BattleAskIsOneOf)
    dw lo16(BattleAskWeakTo)
    dw lo16(BattleAskFormation)
    dw lo16(BattleAskAlways)

; The jump table of BattleScriptStep.
    %at($C21D8F, $C21D8A)
BattleScriptCommandTable:
    dw lo16(BattleScriptAttackOfThree)
    dw lo16(BattleScriptAim)
    dw lo16(BattleScriptChangeBattle)
    dw lo16(BattleScriptMessage)
    dw lo16(BattleScriptCommand)
    dw lo16(BattleScriptMonsters)
    dw lo16(BattleScriptThrowOrUse)
    dw lo16(BattleScriptScene)
    dw lo16(BattleScriptVariable)
    dw lo16(BattleScriptVariableBit)
    dw lo16(BattleScriptAnimation)
    dw lo16(BattleScriptVarious)
    dw lo16(BattleScriptQuestion)
    dw lo16(BattleScriptPause)
    dw lo16(BattleScriptEnd)
    dw lo16(BattleScriptEnd)
