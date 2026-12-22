; The start of the commands that strike: Fight, Capture, Steal, SwdTech, Blitz, Jump, and Umaro's ways.

; @routine C2:1512 BattleJumpSpearCheck
; WHAT IT DOES: Doubles a jump's damage for a spear in the hand.
; HOW: Items $1D to $24 set the damage step BD to 2.
; WAITS: no.
; Entry: item, what the hand holds. Exit: nothing.
    %at($C21512, $C2150D)
BattleJumpSpearCheck:
    cmp.b #$1D
    bcc BattleCommandIdle
    cmp.b #$25
    bcs BattleCommandIdle
    lda.b #$02
    sta.b strength_steps+1

; @routine C2:151E BattleCommandIdle
; WHAT IT DOES: Nothing: the start of the commands that do nothing, and a shared return.
; HOW: Returns.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C2151E, $C21519)
BattleCommandIdle:
    rts

; @routine C2:1591 BattleCommandSteal
; WHAT IT DOES: Starts Steal.
; HOW: The plain settings of a command, with special effect $A4.
; WAITS: no.
; Entry: a, its high byte goes on to the attack; actor. Exit: x the actor, y as the attack leaves
; it.
    %at($C21591, $C2158C)
BattleCommandSteal:
    tyx
    jsr.w BattleLoadBareCommand
    lda.b #$A4
    sta.w attack_effect
    jmp.w BattleCarryOutAttack

; @routine C2:159D BattleCommandBlitz
; WHAT IT DOES: Starts Blitz.
; HOW: B6 holds the Blitz's spell number, or has its top bit set when the buttons were
; wrong: then the message $43 is shown and the first Blitz, $5D, stands in with bit 0 of B3
; cleared. The attack is loaded under the full number, while B6 keeps it counted from $5D.
; WAITS: no.
; Entry: actor. Exit: x the actor, y as the attack leaves it.
    %at($C2159D, $C21598)
BattleCommandBlitz:
    lda.b act_shown_number
    bpl .L1
    lda.b #$01
    trb.b act_switches_2
    lda.b #$43
    sta.w act_message
    lda.b #$5D
    sta.b act_shown_number
    bra .L2
.L1:
    lda.b #$08
    sta.w announce_kind
.L2:
    lda.b act_shown_number
    pha
    sec
    sbc.b #$5D
    sta.b act_shown_number
    pla
    tyx
    jsr.w BattleLoadWithCommand
    jsr.w BattleTakeAttackerStrength
    jmp.w BattleCarryOutAttack

; @routine C2:15C8 BattleCommandFight
; WHAT IT DOES: Starts Fight, and once in a while turns it into a desperate last attack.
; HOW: That takes a character near death who is not muddled, does not show his image, is no
; zombie and has not vanished, a battle at least 768 steps old, a monster aimed at, a
; chance of one in sixteen, and that he has not done it in this battle (3F2F). The attack is spell
; $F0 plus the character's number; Gogo (12) has number 11, and Mog (10) is the last who
; has his own: from 11 on it stays a plain Fight.
; WAITS: no.
; Entry: actor. Exit: x and y as the attack leaves them.
    %at($C215C8, $C215C3)
BattleCommandFight:
    cpy.b #$08
    bcs BattleCommandCapture
    lda.w clock_steps+1
    cmp.b #$03
    bcc BattleCommandCapture
    lda.w fighter_states_1+1,y
    bit.b #$02
    beq BattleCommandCapture
    bit.b #$24
    bne BattleCommandCapture
    lda.w fighter_states_1,y
    bit.b #$12
    bne BattleCommandCapture
    lda.b act_targets+1
    beq BattleCommandCapture
    jsr.w BattleRandomByte
    and.b #$0F
    bne BattleCommandCapture
    lda.w battler_bit,y
    tsb.w last_stand_used
    bne BattleCommandCapture
    lda.w battler_character,y
    cmp.b #$0C
    beq .L1
    cmp.b #$0B
    bcs BattleCommandCapture
    inc a
.L1:
    dec a
    ora.b #$F0
    sta.b act_shown_number
    lda.b #$10
    trb.b battle_start_marks
    jmp.w BattleFightAsMagic

; @routine C2:1610 BattleCommandCapture
; WHAT IT DOES: Starts Capture, and any Fight that stays a plain one.
; HOW: Umaro has his own ways; everyone else strikes with his weapons.
; WAITS: no.
; Entry: actor. Exit: x and y as the attack leaves them.
    %at($C21610, $C2160B)
BattleCommandCapture:
    cpy.b #$08
    bcs BattleStrikeWithWeapons
    lda.w battler_character,y
    cmp.b #$0D
    beq BattleUmaroChoose

; @routine C2:161B BattleStrikeWithWeapons
; WHAT IT DOES: Starts an attack with the weapons in the hands.
; HOW: 3A70 gets how many more blows follow, 1 for both hands, or 7 for one who strikes
; four times (bit 0 of 3C58). The targets are gone over again, and 3413 keeps the command
; for each blow.
; WAITS: no.
; Entry: actor. Exit: x the actor, y as the attack leaves it.
    %at($C2161B, $C21616)
BattleStrikeWithWeapons:
    tyx
    lda.w fight_relics,x
    lsr a
    lda.b #$01
    bcc .L1
    lda.b #$07
.L1:
    sta.w strikes_left
    jsr.w BattleTargetsStanding
    jsr.w BattleKeepOrTakeTargets
    lda.b #$02
    trb.b act_switches
    lda.b act_shown_kind
    sta.w blow_command
    jmp.w BattleCarryOutAttack

; @routine C2:163B BattleUmaroChoose
; WHAT IT DOES: Chooses how Umaro attacks this time.
; HOW: Relic $C6 lets him throw a companion, if another character stands; relic $C5 lets
; him raise a storm. The two bits make one of four rows of chances (from row $C0 of the
; table that C2:5247 reads), and what comes up picks the way: throw, storm, charge or fight.
; WAITS: no.
; Entry: actor. Exit: x and y as the attack leaves them.
    %at($C2163B, $C21636)
BattleUmaroChoose:
    stz.b states_to_set_2
    lda.b #$C6
    cmp.w relics_worn,y
    beq .L1
    cmp.w relics_worn+1,y
    bne .L2
.L1:
    tdc
    lda.w battler_bit,y
    eor.w members_able
    beq .L2
    lda.b #$04
    tsb.b states_to_set_2
.L2:
    lda.b #$C5
    cmp.w relics_worn,y
    beq .L3
    cmp.w relics_worn+1,y
    bne .L4
.L3:
    lda.b #$08
    tsb.b states_to_set_2
.L4:
    lda.b states_to_set_2
    tax
    ora.b #$30
    asl a
    asl a
    jsr.w BattlePickByWeights
    txa
    asl a
    tax
    jmp.w (BattleUmaroAttackTable,x)

; @routine C2:167E BattleUmaroCharge
; WHAT IT DOES: Umaro charges with his whole body.
; HOW: Both hands' power in one blow that ignores defense, shown as command $23.
; WAITS: no.
; Entry: a, its high byte goes on to the attack; actor. Exit: x the actor, y as the attack leaves
; it.
    %at($C2167E, $C21679)
BattleUmaroCharge:
    tyx
    jsr.w BattleBothHandsPower
    lda.b #$20
    tsb.w attack_flags_1
    lda.b #$02
    trb.b act_switches
    lda.b #$23
    sta.b act_shown_kind
    jmp.w BattleCarryOutAttack

; @routine C2:1692 BattleUmaroThrow
; WHAT IT DOES: Umaro throws a companion at the monsters.
; HOW: Among the other characters standing, hidden ones are left out, and one who sleeps
; or is muddled ($A0 of 3EE5) becomes the only choice. With nobody left he charges
; instead. One is picked by chance and becomes the attacker: his two hands' power is added
; to Umaro's. Each sum stops at its limit, the first at $FE with the carry that the next
; one takes in. For Mog, number 10, the compare leaves a carry too, so he counts one more;
; for any number above 10 as well. The throw wakes the one thrown and clears his head.
; WAITS: no.
; Entry: a, its high byte goes on to the attack; actor. Exit: x the one thrown, y as the attack
; leaves it.
    %at($C21692, $C2168D)
BattleUmaroThrow:
    tyx
    jsr.w BattleBothHandsPower
    lda.w battler_bit,x
    eor.w members_able
    ldx.b #$06
.L1:
    bit.w battler_bit,x
    beq .L4
    xba
    lda.w fighter_states_2+1,x
    bit.b #$20
    beq .L2
    xba
    eor.w battler_bit,x
    xba
    bra .L3
.L2:
    lda.w fighter_states_1+1,x
    bit.b #$A0
    beq .L3
    xba
    lda.w battler_bit,x
    xba
.L3:
    xba
.L4:
    dex
    dex
    bpl .L1
    pha
    tdc
    pla
    beq BattleUmaroCharge
    jsr.w BattlePickOneBit
    jsr.w BattleSlotOfBit
    tyx
    lda.w battler_character,x
    cmp.b #$0A
    bne .L5
    lda.b #$02
    trb.b act_switches_2
.L5:
    lda.w weapon_power,x
    adc.w weapon_power+1,x
    bcc .L6
    lda.b #$FE
.L6:
    adc.w attack_power
    bcc .L7
    lda.b #$FF
.L7:
    sta.w attack_power
    lda.b #$24
    sta.b act_shown_kind
    lda.b #$20
    tsb.w attack_flags_1
    lda.b #$02
    trb.b act_switches
    lda.b #$01
    tsb.b act_aim_bits
    lda.w fighter_states_1+1,x
    and.b #$A0
    ora.w states_clear_marked_1+1,x
    sta.w states_clear_marked_1+1,x
    jmp.w BattleCarryOutAttack

; @routine C2:170D BattleUmaroStorm
; WHAT IT DOES: Umaro raises a storm.
; HOW: Spell $54, with the mark at 3415 cleared.
; WAITS: no.
; Entry: actor. Exit: x and y as the attack leaves them.
    %at($C2170D, $C21708)
BattleUmaroStorm:
    stz.w targets_as_aimed
    lda.b #$54
    sta.b act_shown_number

; @routine C2:1714 BattleFightAsMagic
; WHAT IT DOES: Carries the spell in B6 out in place of a Fight.
; HOW: The command becomes 2, Magic.
; WAITS: no.
; Entry: actor. Exit: x and y as the attack leaves them.
    %at($C21714, $C2170F)
BattleFightAsMagic:
    lda.b #$02
    sta.b act_shown_kind
    bra BattleCommandSpell

; @routine C2:17C7 BattleBothHandsPower
; WHAT IT DOES: Sets out an attack with the power of both hands together.
; HOW: The plain settings of a command, then the two powers' sum, 255 at most, the
; attacker's level and his strength.
; WAITS: no.
; Entry: a; attacker. Exit: a, its high byte as the settings left it.
    %at($C217C7, $C217C2)
BattleBothHandsPower:
    jsr.w BattleLoadBareCommand
    clc
    lda.w weapon_power,x
    adc.w weapon_power+1,x
    bcc .L1
    lda.b #$FF
.L1:
    sta.w attack_power
    lda.w fighter_level,x
    sta.w attack_level
    lda.w fighter_strength,x
    sta.w attack_stat
    rts

; @routine C2:17E5 BattleCommandPossess
; WHAT IT DOES: Starts Possess.
; HOW: The attack goes with the command; it cannot miss by itself and has special effect $A0.
; WAITS: no.
; Entry: a, the number handed on to the loader; actor. Exit: x the actor, y as the attack leaves
; it.
    %at($C217E5, $C217E0)
BattleCommandPossess:
    tyx
    jsr.w BattleLoadWithCommand
    lda.b #$20
    tsb.w attack_flags_3
    lda.b #$A0
    sta.w attack_effect
    jmp.w BattleCarryOutAttack

; @routine C2:17F6 BattleCommandJump
; WHAT IT DOES: Starts the landing of a Jump.
; HOW: One hand's weapon is chosen: the only one that has power, or either by chance. The
; choice goes in the carry to C2:299F, which sets the blow out. The blow
; cannot miss and is half as strong again, twice with a spear in either hand. With the
; relic in bit 7 of 3C44 there may be more jumps: one more always, two in one case of four,
; three in one of sixteen. The jumper is on the field again.
; WAITS: no.
; Entry: a, the number handed on to the loader; actor. Exit: x the actor, y as the attack leaves
; it.
    %at($C217F6, $C217F1)
BattleCommandJump:
    tyx
    jsr.w BattleLoadWithCommand
    lda.w weapon_power+1,x
    beq .L1
    sec
    lda.w weapon_power,x
    beq .L1
    jsr.w BattleTossCoin
.L1:
    jsr.w BattleLoadWeapon
    lda.b #$20
    sta.w attack_flags_3
    tsb.b act_switches_2
    inc.b strength_steps+1
    lda.w weapon_held,x
    jsr.w BattleJumpSpearCheck
    lda.w weapon_held+1,x
    jsr.w BattleJumpSpearCheck
    lda.w damage_relics,x
    bpl .L2
    dec.w jump_goes_on
    jsr.w BattleRandomByte
    inc.w strikes_left
    cmp.b #$40
    bcs .L2
    inc.w strikes_left
    cmp.b #$10
    bcs .L2
    inc.w strikes_left
.L2:
    lda.w fighter_states_2+1,x
    and.b #$DF
    sta.w fighter_states_2+1,x
    jmp.w BattleCarryOutAttack

; @routine C2:1847 BattleCommandSwordTech
; WHAT IT DOES: Starts SwdTech.
; HOW: The techniques are spells from $55 on; B6 keeps the number counted from there. The
; second one, a counter, works in two steps, told apart by bit 0 of 3E4C: the first time
; the attack is only a stance (no power, not physical, cannot miss, top bit of B6 set),
; the second time the blow itself, without the usual step forward (bit 4 of B0).
; WAITS: no.
; Entry: actor. Exit: x the actor, y as the attack leaves it.
    %at($C21847, $C21842)
BattleCommandSwordTech:
    tyx
    lda.b act_shown_number
    pha
    sec
    sbc.b #$55
    sta.b act_shown_number
    pla
    jsr.w BattleLoadWithCommand
    jsr.w BattleTakeAttackerStrength
    lda.b act_shown_number
    cmp.b #$01
    bne .L2
    lda.w battler_act_marks,x
    eor.b #$01
    sta.w battler_act_marks,x
    lsr a
    bcc .L1
    ror.b act_shown_number
    stz.w attack_power
    lda.b #$20
    tsb.w attack_flags_3
    lda.b #$01
    trb.w attack_flags_1
    bra .L3
.L1:
    lda.b #$10
    trb.b battle_start_marks
.L2:
    lda.b #$04
    sta.w announce_kind
.L3:
    jmp.w BattleCarryOutAttack

; The jump table of BattleUmaroChoose.
    %at($C21676, $C21671)
BattleUmaroAttackTable:
    dw lo16(BattleUmaroThrow)
    dw lo16(BattleUmaroStorm)
    dw lo16(BattleUmaroCharge)
    dw lo16(BattleStrikeWithWeapons)
