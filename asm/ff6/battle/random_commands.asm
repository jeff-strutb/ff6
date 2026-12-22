; Commands and attacks taken at random for a battler who does not obey: Rage, Dance, confusion, the arena.

; @routine C2:0420 BattleCommandAtRandom
; WHAT IT DOES: Draws a command for a member who acts by himself, from his own four and Fight, with
; an attack to go with it.
; HOW: The commands come from his menu at $202E and go with their attacks to $F6. A command stays
; if it is in the set at C2:04D0 and, unless he is confused, charmed or in the arena (bit 7 of
; $F4, which being berserk clears), also in the set at C2:04D4. The pairs at C2:04D8 say which
; commands need an attack drawn, and the two jump tables draw it. The command lies on the stack
; meanwhile, where a drawing routine that finds nothing to draw strikes it out with $FF; it also
; counts $F5 down then. $F5 is how many are left, and one of them is drawn.
; WAITS: no.
; Entry: X the battler. Exit: A the command, and over it the attack; Y what is left of the count.
    %at($C20420, $C20420)
BattleCommandAtRandom:
    txa
    xba
    lda.b #$06
    jsr.w BattleMultiplyBytes
    tay
    stz.b states_to_set_2
    stz.b states_to_set_2+1
    lda.w member_commands,y
    sta.b states_to_clear_2
    lda.w member_commands+3,y
    sta.b states_held_1
    lda.w member_commands+6,y
    sta.b states_held_2
    lda.w member_commands+9,y
    sta.b states_to_set_1
    lda.b #$05
    sta.b states_to_clear_1+1
    lda.w fighter_states_1+1,x
    asl a
    asl a
    sta.b states_to_clear_1
    asl a
    bpl .L1
    stz.b states_to_clear_1
    bra .L2
.L1:
    lda.w charmed_by,x
    eor.b #$80
    tsb.b states_to_clear_1
    lda.w colosseum_match
    tsb.b states_to_clear_1
.L2:
    txy
    phx
    ldx.b #$06
.L3:
    phx
    lda.b states_to_clear_2,x
    pha
    bmi .L4
    clc
    jsr.w BattleBitInTable
    and.l commands_at_random,x
    beq .L4
    lda.b states_to_clear_1
    bmi .L5
    lda.b 1,s
    clc
    jsr.w BattleBitInTable
    and.l commands_when_berserk,x
    bne .L5
.L4:
    lda.b #$FF
    sta.b 1,s
    dec.b states_to_clear_1+1
.L5:
    tdc
    lda.b 1,s
    ldx.b #$08
.L6:
    cmp.l commands_with_attacks,x
    bne .L7
    jsr.w (BattleRandomAttackFirstTable,x)
    xba
    bra .L9
.L7:
    cmp.l commands_with_attacks+1,x
    bne .L8
    jsr.w (BattleRandomAttackSecondTable,x)
    xba
    bra .L9
.L8:
    dex
    dex
    bpl .L6
.L9:
    pla
    plx
    sta.b states_to_clear_2,x
    xba
    sta.b states_to_clear_2+1,x
    dex
    dex
    bpl .L3
    lda.b states_to_clear_1+1
    jsr.w BattleRandomBelow
    tay
    ldx.b #$08
.L10:
    lda.b states_to_clear_2,x
    bmi .L11
    dey
    bmi .L12
.L11:
    dex
    dex
    bpl .L10
    tdc
    bra .L13
.L12:
    xba
    lda.b states_to_clear_2+1,x
    xba
.L13:
    plx
    rts

; @routine C2:04F6 BattleLoreAtRandom
; WHAT IT DOES: Draws one of the lores a member knows.
; HOW: The lores follow the spells in his spell list, $D8 bytes on. A mute member (flag 8 of
; $3EE5) or one who knows none has the command struck out. Lore numbers begin at $8B.
; WAITS: no.
; Entry: Y the battler; stack3 the command being looked at. Exit: A the attack; the command, or $FF
; when it is struck out.
    %at($C204F6, $C204F6)
BattleLoreAtRandom:
    lda.w fighter_states_1+1,y
    bit.b #$08
    bne BattleCommandStrikeOut
    lda.w lores_known_count
    beq BattleCommandStrikeOut
    pha
    rep #$21
    lda.w member_spell_list,y
    adc.w #$00D8
    sta.b battle_scratch_1
    sep #$20
    pla
    xba
    lda.b #$60
    jsr.w BattleSpellListPick
    clc
    adc.b #$8B
    rts

; @routine C2:051A BattleSpellAtRandom
; WHAT IT DOES: Draws one of the spells a member knows.
; HOW: Looks through his spell list of $D8 bytes. A mute member or one who knows none has the command
; struck out.
; WAITS: no.
; Entry: Y the battler; stack3 the command being looked at; the carry only carried through. Exit: A
; the spell; the carry as the search leaves it, or the caller's; the command, or $FF when it is
; struck out.
    %at($C2051A, $C2051A)
BattleSpellAtRandom:
    lda.w fighter_states_1+1,y
    bit.b #$08
    bne BattleCommandStrikeOut
    lda.w member_spells_known,y
    beq BattleCommandStrikeOut
    pha
    rep #$20
    lda.w member_spell_list,y
    sta.b battle_scratch_1
    sep #$20
    pla
    xba
    lda.b #$D8

; @routine C2:0534 BattleSpellListPick
; WHAT IT DOES: Finds the entry of a spell list that a drawn number stands for.
; HOW: Goes from the list's end towards its start, four bytes an entry, and counts only entries that
; are not $FF. The entry at offset 0 (the esper, before the spells) is not looked at.
; WAITS: no.
; Entry: A's high byte how many entries are filled, its low byte the list's length; $EE where the
; list lies in bank $7E. Exit: A the number found, or 0 when the list held fewer; the carry set
; when the last entry looked at was $FF.
    %at($C20534, $C20534)
BattleSpellListPick:
    phx
    phy
    tay
    xba
    jsr.w BattleRandomBelow
    tax
.L1:
    lda.b (battle_scratch_1),y
    cmp.b #$FF
    beq .L2
    dex
    bmi .L3
.L2:
    dey
    dey
    dey
    dey
    bne .L1
    tdc
.L3:
    ply
    plx
    rts

; @routine C2:054F BattleCommandStrikeOut
; WHAT IT DOES: Takes the command being looked at out of the drawing.
; HOW: Counts $F5 down and writes $FF over the command, which lies on the stack of the routine that
; draws the commands.
; WAITS: no.
; Entry: nothing. Exit: A 0, and $FF for the command on the stack.
    %at($C2054F, $C2054F)
BattleCommandStrikeOut:
    dec.b states_to_clear_1+1
    lda.b #$FF
    sta.b 3,s
    tdc
    rts

; @routine C2:0557 BattleMorphAtRandom
; WHAT IT DOES: Lets Morph be drawn only with more than 15 of its supply left.
; HOW: One compare with $1CF6.
; WAITS: no.
; Entry: stack3 the command being looked at. Exit: A 0; the command, or $FF when it is struck out.
    %at($C20557, $C20557)
BattleMorphAtRandom:
    lda.b #$0F
    cmp.w morph_time
    tdc
    bcs BattleCommandStrikeOut
    rts

; @routine C2:0560 BattleSwordTechAtRandom
; WHAT IT DOES: Draws one of the sword techniques a member knows.
; HOW: One of his hands must hold a weapon with flag 2 at $3BA4; without one the command is struck
; out. $2020 is the number of the last one known, and their attacks begin at $55.
; WAITS: no.
; Entry: Y the battler; stack3 the command being looked at. Exit: A the attack; the command, or $FF
; when it is struck out.
    %at($C20560, $C20560)
BattleSwordTechAtRandom:
    lda.w weapon_abilities,y
    ora.w weapon_abilities+1,y
    bit.b #$02
    beq BattleCommandStrikeOut
    lda.w swordtechs_beyond_first
    inc a
    jsr.w BattleRandomBelow
    clc
    adc.b #$55
    rts

; @routine C2:0575 BattleBlitzAtRandom
; WHAT IT DOES: Draws one of the blitzes that are known.
; HOW: One bit at random of the set at $1D28; its number plus $5D is the attack.
; WAITS: no.
; Entry: nothing. Exit: A the attack.
    %at($C20575, $C20575)
BattleBlitzAtRandom:
    tdc
    lda.w blitzes_known
    jsr.w BattlePickOneBit
    jsr.w BattleHighestBit
    txa
    clc
    adc.b #$5D
    rts

; @routine C2:0584 BattleBeamAtRandom
; WHAT IT DOES: Draws one of the first three beams of Magitek armour.
; HOW: A number from 0 to 2 plus $83.
; WAITS: no.
; Entry: nothing. Exit: A the attack; the carry of the sum, clear.
    %at($C20584, $C20584)
BattleBeamAtRandom:
    lda.b #$03
    jsr.w BattleRandomBelow
    clc
    adc.b #$83
    rts

; @routine C2:058D BattleToolAtRandom
; WHAT IT DOES: Draws one of the tools the party has.
; HOW: One bit at random of the set at $3A9B; its number plus $A3 is the tool's item number.
; WAITS: no.
; Entry: nothing. Exit: A the tool.
    %at($C2058D, $C2058D)
BattleToolAtRandom:
    tdc
    lda.w tools_owned
    jsr.w BattlePickOneBit
    jsr.w BattleHighestBit
    txa
    clc
    adc.b #$A3
    rts

; @routine C2:059C BattleDanceStepAtRandom
; WHAT IT DOES: Draws the next step of a member's dance, and first the dance if none is chosen.
; HOW: The dance is one bit at random of the set at $1D4C and is kept at $32E1. Each dance has four
; steps at CF:FE80. The random number is held against the three limits at C2:05CE, 16, 48 and 144,
; so the steps come up 7, 6, 2 and 1 times in 16.
; WAITS: no.
; Entry: Y the battler. Exit: A the step's attack; the carry of the last compare, set when the
; random number reached the first limit.
    %at($C2059C, $C2059C)
BattleDanceStepAtRandom:
    phx
    lda.w dance_chosen,y
    cmp.b #$FF
    bne .L1
    tdc
    lda.w dances_known
    jsr.w BattlePickOneBit
    jsr.w BattleHighestBit
    txa
    sta.w dance_chosen,y
.L1:
    asl a
    asl a
    sta.b battle_scratch_1
    jsr.w BattleRandomByte
    ldx.b #$02
.L2:
    cmp.l dance_step_limits,x
    bcs .L3
    inc.b battle_scratch_1
.L3:
    dex
    bpl .L2
    ldx.b battle_scratch_1
    lda.l dance_steps,x
    plx
    rts

; @routine C2:05D1 BattleRageAttackAtRandom
; WHAT IT DOES: Draws one of the two attacks of a member's rage, and first the rage if none is chosen.
; HOW: The rage is a monster's number at $33A8. With none ($FF) a place in the list at $257E is drawn,
; out of the $3A9A that are known, and the list is counted through to it; if the list ends too
; soon the number stays 0, though the attack is then looked up as that of number $FF (or of the
; last entry looked at). CF:4600 has two attacks for each monster, an even chance each.
; WAITS: no.
; Entry: Y the battler. Exit: A the attack.
    %at($C205D1, $C205D1)
BattleRageAttackAtRandom:
    phx
    php
    tdc
    sta.w rage_monster+1,y
    lda.w rage_monster,y
    cmp.b #$FF
    bne .L3
    inc a
    sta.w rage_monster,y
    lda.w rage_count
    jsr.w BattleRandomBelow
    inc a
    sta.b battle_scratch_1
    ldx.b #$00
.L1:
    lda.w rage_list,x
    cmp.b #$FF
    beq .L3
    dec.b battle_scratch_1
    beq .L2
    inx
    bne .L1
    bra .L3
.L2:
    sta.w rage_monster,y
.L3:
    jsr.w BattleTossCoin
    rep #$30
    rol a
    tax
    sep #$20
    lda.l rage_attacks,x
    plp
    plx
    rts

; @routine C2:0610 BattleRageTakeMonster
; WHAT IT DOES: Gives a member in a rage what the monster has: its special attack, its look when it
; attacks, and its strengths and weaknesses.
; HOW: The special attack's picture is at CF:37C0, one byte for each of 256 monsters. The monster's
; record of 32 bytes gives the weapon it strikes with, for both hands; the called routine adds the
; rest.
; WAITS: no.
; Entry: Y the battler. Exit: nothing.
    %at($C20610, $C20610)
BattleRageTakeMonster:
    php
    lda.w rage_monster,y
    tax
    xba
    lda.l monster_attack_looks,x
    sta.w special_attack_picture,y
    lda.b #$20
    jsr.w BattleMultiplyBytes
    rep #$10
    tax
    lda.l monster_records+26,x
    sta.w weapon_held,y
    sta.w weapon_held+1,y
    jsr.w BattleLoadMonsterNature
    plp
    rts

; @routine C2:0634 BattleMonsterActAtRandom
; WHAT IT DOES: Queues an attack at random for a monster that is confused, berserk or charmed, or that
; fights in the arena.
; HOW: Four attacks for each monster are at CF:3D00. One place of the four is drawn; from there down,
; and then again and again from the last, the first that is not $FF is taken. If all are $FF the
; original looks 256 times over and then gives $FF. A berserk monster (flag $10 of $3EE5) uses its
; special attack $EE instead.
; WAITS: no.
; Entry: X the battler. Exit: A as the queueing leaves it.
    %at($C20634, $C20634)
BattleMonsterActAtRandom:
    phx
    rep #$30
    lda.w monster_number_by_slot,x
    asl a
    asl a
    tax
    lda.l control_attacks,x
    sta.b battle_scratch_2
    lda.l control_attacks+2,x
    sta.b battle_scratch_3
    sep #$30
    stz.b battle_scratch_1
    jsr.w BattleRandomByte
    and.b #$03
    tax
.L1:
    lda.b battle_scratch_2,x
    cmp.b #$FF
    bne .L2
    dex
    bpl .L1
    inc.b battle_scratch_1
    beq .L2
    ldx.b #$03
    bra .L1
.L2:
    plx
    pha
    lda.w fighter_states_1+1,x
    bit.b #$10
    beq .L3
    lda.b #$EE
    sta.b 1,s
.L3:
    pla
    jsr.w BattleCommandOfAttack
    jsr.w BattleActionWaitAndTargets
    jmp.w BattleActTurn

; The jump table of BattleCommandAtRandom.
    %at($C204E2, $C204E2)
BattleRandomAttackFirstTable:
    dw lo16(BattleSpellAtRandom)
    dw lo16(BattleSwordTechAtRandom)
    dw lo16(BattleRageAttackAtRandom)
    dw lo16(BattleLoreAtRandom)
    dw lo16(BattleBeamAtRandom)

; The jump table of BattleCommandAtRandom.
    %at($C204EC, $C204EC)
BattleRandomAttackSecondTable:
    dw lo16(BattleSpellAtRandom)
    dw lo16(BattleBlitzAtRandom)
    dw lo16(BattleDanceStepAtRandom)
    dw lo16(BattleMorphAtRandom)
    dw lo16(BattleToolAtRandom)
