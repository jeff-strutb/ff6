; The start of the commands that change who does what: Sketch, Control, Rage, Leap, Morph, Row and others.

; @routine C2:151F BattleCommandSketch
; WHAT IT DOES: Starts Sketch.
; HOW: The sketch itself goes first, as special effect $AA. If it worked, 3417 names the
; monster and 3400 the attack drawn. The sketcher then takes over two of the monster's
; entries (3C81 and 322D), and the attack is started in the monster's place, with 3417
; naming the sketcher.
; WAITS: no.
; Entry: a, its high byte goes on to the attack; actor. Exit: x and y as the attack leaves them; x
; the actor if the sketch failed.
    %at($C2151F, $C2151A)
BattleCommandSketch:
    tyx
    jsr.w BattleLoadBareCommand
    lda.b #$FF
    sta.b act_shown_detail
    lda.b #$AA
    sta.w attack_effect
    jsr.w BattleCarryOutAttack
    ldy.w attack_lender
    bmi BattleCommandIdle
    stx.w attack_lender
    lda.w special_attack_picture,y
    sta.w special_attack_picture,x
    lda.w special_attack,y
    sta.w special_attack,x
    stz.w targets_as_aimed
    lda.w attack_waiting
    sta.b act_shown_number
    lda.b #$FF
    sta.w attack_waiting
    lda.b #$01
    tsb.b act_switches

; @routine C2:1554 BattleStartAttackBySpell
; WHAT IT DOES: Starts the attack in B6 as the command it belongs to.
; HOW: The command for the attack's number goes to B5, and that command's start routine
; is called from the table at C2:19C7.
; WAITS: no.
; Entry: actor. Exit: x and y as the start routine leaves them.
    %at($C21554, $C2154F)
BattleStartAttackBySpell:
    lda.b act_shown_number
    jsr.w BattleCommandOfAttack
    sta.b act_shown_kind
    asl a
    tax
    jmp.w (BattleCommandTable,x)

; @routine C2:1560 BattleCommandRage
; WHAT IT DOES: Starts Rage: the actor fights like the monster whose rage he has.
; HOW: Without one of his own (33A8 is $FF) he copies the rage of the last one who raged,
; 3A93, or slot 0's if that is no slot. He is marked as raging, one of the monster's two
; attacks is chosen, his figures become the monster's for the length of the attack, and
; what he may do is settled again after it.
; WAITS: no.
; Entry: actor. Exit: x and y as the attack leaves them.
    %at($C21560, $C2155B)
BattleCommandRage:
    lda.w rage_monster,y
    inc a
    bne .L2
    ldx.w last_rager
    cpx.b #$14
    bcc .L1
    ldx.b #$00
.L1:
    lda.w rage_monster,x
    sta.w rage_monster,y
    tdc
    sta.w rage_monster+1,y
.L2:
    sty.w last_rager
    lda.w fighter_states_2+1,y
    ora.b #$01
    sta.w fighter_states_2+1,y
    jsr.w BattleRageTakeMonster
    tyx
    jsr.w BattleSetDeathAndPoisonGuards
    jsr.w BattleStartAttackBySpell
    jmp.w BattleSetPairedGuards

; @routine C2:1907 BattleCommandCoinToss
; WHAT IT DOES: Starts GP Rain.
; HOW: Special effect $A2 with a power of one more than nothing; it ignores defense and is
; dealt out among the targets ($60 of 11A2). A monster's has caption kind 5.
; WAITS: no.
; Entry: a, its high byte goes on to the attack; actor. Exit: x the actor, y as the attack leaves
; it.
    %at($C21907, $C21902)
BattleCommandCoinToss:
    tyx
    jsr.w BattleLoadBareCommand
    inc.w attack_power
    lda.b #$60
    tsb.w attack_flags_1
    stz.w damage_varies
    cpx.b #$08
    bcc .L1
    lda.b #$05
    sta.w announce_kind
.L1:
    lda.b #$A2
    sta.w attack_effect
    jmp.w BattleCarryOutAttack

; @routine C2:1927 BattleCommandRevert
; WHAT IT DOES: Starts Revert.
; HOW: One who is not in the other shape only has it shown that nothing happens.
; WAITS: no.
; Entry: a; x, carried through; actor; set, false, the carry handed on to the change of shape.
; Exit: as the act leaves them; without one, x as it came and y the actor.
    %at($C21927, $C21922)
BattleCommandRevert:
    lda.w fighter_states_2+1,y
    bit.b #$08
    bne BattleChangeShape

; @routine C2:192E BattleShowNothingHappens
; WHAT IT DOES: Asks the display to show that a battler's command comes to nothing.
; HOW: Request $0E with the battler's number as its detail in the high byte.
; WAITS: no.
; Entry: actor. Exit: nothing.
    %at($C2192E, $C21929)
BattleShowNothingHappens:
    tya
    lsr a
    xba
    lda.b #$0E
    jmp.w BattleOrderAddWord

; @routine C2:1936 BattleCommandMorph
; WHAT IT DOES: Starts Morph.
; HOW: Sets the carry, which tells the shared routine to set the state.
; WAITS: no.
; Entry: a; actor. Exit: x the actor, y as the act leaves it.
    %at($C21936, $C21931)
BattleCommandMorph:
    sec

; @routine C2:1937 BattleChangeShape
; WHAT IT DOES: Changes Terra's shape: the state of being morphed is set or taken away.
; HOW: The state is bit 3 of 11AD; bit 2 of 11A4 has it taken away. The carry says which:
; set for Morph, clear for Revert.
; WAITS: no.
; Entry: a; actor; set, true to set the state. Exit: x the actor, y as the act leaves it.
    %at($C21937, $C21932)
BattleChangeShape:
    php
    tyx
    jsr.w BattleLoadBareCommand
    plp
    lda.b #$08
    sta.w hand_attack+1
    bcc .L1
    tdc
.L1:
    lsr a
    tsb.w attack_flags_3
    jmp.w BattleStrikeSelf

; @routine C2:194C BattleCommandRow
; WHAT IT DOES: Starts Row: the actor changes between the front and the back row.
; HOW: Turns bit 5 of 3AA1 over.
; WAITS: no.
; Entry: a; actor. Exit: x the actor, y as the act leaves it.
    %at($C2194C, $C21947)
BattleCommandRow:
    tyx
    lda.w fighter_marks_2,x
    eor.b #$20
    sta.w fighter_marks_2,x
    jsr.w BattleLoadBareCommand
    jmp.w BattleStrikeSelf

; @routine C2:195B BattleCommandRunic
; WHAT IT DOES: Starts Runic: the actor stands ready to catch the next spell.
; HOW: Sets bit 2 of 3E4C.
; WAITS: no.
; Entry: a; actor. Exit: x the actor, y as the act leaves it.
    %at($C2195B, $C21956)
BattleCommandRunic:
    tyx
    lda.w battler_act_marks,x
    ora.b #$04
    sta.w battler_act_marks,x
    jsr.w BattleLoadBareCommand
    jmp.w BattleStrikeSelf

; @routine C2:196A BattleCommandDefend
; WHAT IT DOES: Starts Defend.
; HOW: Sets bit 1 of 3AA1 through the routine at C2:5BAB.
; WAITS: no.
; Entry: a; actor. Exit: x the actor, y as the act leaves it.
    %at($C2196A, $C21965)
BattleCommandDefend:
    tyx
    lda.b #$02
    jsr.w BattleTurnFlagSet
    jsr.w BattleLoadBareCommand
    jmp.w BattleStrikeSelf

; @routine C2:1976 BattleCommandControl
; WHAT IT DOES: Starts Control, or lets the monster under control act.
; HOW: While the actor controls a monster (bit 4 of 3EF9), 32B8 names it: his turn is
; shown and the monster carries out the attack in B6. Otherwise he tries to take
; control: special effect $A6, not physical, without a common miss.
; WAITS: no.
; Entry: a, its high byte goes on to the attack; actor. Exit: x and y as the attack leaves them.
    %at($C21976, $C21971)
BattleCommandControl:
    lda.w fighter_states_2+1,y
    bit.b #$10
    beq .L1
    jsr.w BattleShowNothingHappens
    lda.w control_whom,y
    tay
    jmp.w BattleStartAttackBySpell
.L1:
    tyx
    jsr.w BattleLoadBareCommand
    lda.b #$A6
    sta.w attack_effect
    lda.b #$01
    trb.w attack_flags_1
    lda.b #$20
    tsb.w attack_flags_3
    jmp.w BattleCarryOutAttack

; @routine C2:199D BattleCommandLeap
; WHAT IT DOES: Starts Leap.
; HOW: Special effect $A8, not physical, on one target (BB is $40).
; WAITS: no.
; Entry: a, its high byte goes on to the attack; actor. Exit: x the actor, y as the attack leaves
; it.
    %at($C2199D, $C21998)
BattleCommandLeap:
    tyx
    jsr.w BattleLoadBareCommand
    lda.b #$A8
    sta.w attack_effect
    lda.b #$01
    trb.w attack_flags_1
    lda.b #$40
    sta.b act_aim
    jmp.w BattleCarryOutAttack
