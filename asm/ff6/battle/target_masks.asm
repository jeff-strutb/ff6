; Whom an act really hits: the sides, who can be aimed at, and the pick of one out of many.

; @routine C2:5864 BattleStatusNoneOf
; WHAT IT DOES: Tells whether a battler has none of the ailments the caller names.
; HOW: The caller pushes two words, the ailments looked for at $3EE4 and then the states
; looked for at $3EF8. The routine reads them on the stack and takes them off it, moving
; its return address up over them.
; WAITS: no.
; Entry: y the battler, the states and the ailments. Exit: c set if it has none of them.
    %at($C25864, $C2584C)
BattleStatusNoneOf:
    rep #$21
    lda.w fighter_states_1,y
    and.b 5,s
    bne .L1
    lda.w fighter_states_2,y
    and.b 3,s
    bne .L1
    sec
.L1:
    lda.b 1,s
    sta.b 5,s
    pla
    pla
    sep #$20
    rts

; @routine C2:587E BattleTargetsSettle
; WHAT IT DOES: Turns the targets asked for into the ones an act will hit.
; HOW: An act of kind 2 hits its user. Otherwise those who cannot be aimed at or are
; down are taken out; if nobody is left, or $BA bit 6 asks for it, a side is aimed at
; afresh by the user's state, and the formation may cut it down. $BA bit 5 falls back on
; $3A4E when that leaves nobody. Unless the act takes several, one target is drawn; with
; bit 5 of $BB alone it is drawn half of the time.
; WAITS: no.
; Entry: x the user. Exit: $B8 the targets.
    %at($C2587E, $C25866)
BattleTargetsSettle:
    phx
    phy
    php
    sep #$30
    lda.b act_aim
    cmp.b #$02
    bne .L1
    lda.w battler_bit,x
    sta.b act_targets
    lda.w battler_bit+1,x
    sta.b act_targets+1
    bra .L9
.L1:
    jsr.w BattleTargetsAllowed
    lda.b act_aim_bits
    bit.b #$40
    bne .L4
    bit.b #$08
    bne .L2
    jsr.w BattleTargetsStanding
.L2:
    lda.b act_targets
    ora.b act_targets+1
    beq .L3
    lda.b act_aim
    bit.b #$2C
    beq .L8
    bra .L9
.L3:
    lda.b act_aim_bits
    bit.b #$04
    bne .L5
.L4:
    jsr.w BattleTargetsBySide
    jsr.w BattleTargetsAllowed
    lda.b act_aim_bits
    bit.b #$08
    bne .L5
    jsr.w BattleTargetsStanding
.L5:
    jsr.w BattleTargetsByFormation
    lda.b act_aim_bits
    bit.b #$20
    beq .L7
    rep #$20
    lda.b act_targets
    bne .L6
    lda.w targets_spare
    sta.b act_targets
.L6:
    sep #$20
.L7:
    lda.b act_aim
    bit.b #$0C
    bne .L9
    bit.b #$20
    beq .L8
    jsr.w BattleTossCoin
    bcs .L9
.L8:
    rep #$20
    lda.b act_targets
    jsr.w BattlePickOneBit
    sta.b act_targets
.L9:
    plp
    ply
    plx
    rts

; @routine C2:58FA BattleTargetsAllowed
; WHAT IT DOES: Takes out the targets this act may not have.
; HOW: Bit 1 of $3A46 lets everything through once. Otherwise only those who can be
; aimed at stay; bit 7 of $BA rules out the party, bit 0 the user.
; WAITS: no.
; Entry: x the user. Exit: nothing.
    %at($C258FA, $C258E2)
BattleTargetsAllowed:
    php
    lda.b #$02
    trb.w aim_exceptions
    bne .L2
    jsr.w BattleTargetsInReach
    lda.b act_aim_bits
    bpl .L1
    stz.b act_targets
.L1:
    lsr a
    bcc .L2
    rep #$20
    lda.w battler_bit,x
    trb.b act_targets
.L2:
    plp
    rts

; @routine C2:5917 BattleTargetsInReach
; WHAT IT DOES: Leaves only the targets that can be aimed at.
; HOW: A target must be in all of the masks at $3403 with $2F46, $3A78 and $3408. If the
; top bit of $341B is set, those in the mask at $3F2C are out too.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C25917, $C258FF)
BattleTargetsInReach:
    php
    lda.w monsters_in_reach
    xba
    lda.w members_in_reach
    rep #$20
    and.w battlers_here
    and.w battlers_in_play
    and.b act_targets
    sta.b act_targets
    lda.w answers_allowed
    bpl .L1
    lda.w battlers_off_ground
    trb.b act_targets
.L1:
    plp
    rts

; @routine C2:5937 BattleTargetsBySide
; WHAT IT DOES: Aims at a whole side, or at both, as the user's state has it.
; HOW: Two flags are worked out in $B8. The top one says the monsters: it starts as
; whether the user is a monster and is turned over by a value below $80 at $3395, by
; being among those of the party who fight for the monsters ($3A40), by an act meant for
; the other side, and by confusion. Bit 4 of $BA skips all of that but the last turn.
; The other says both sides: set for an act of kind 4 and for a zombie. Party members in
; $3A40 count as monsters.
; WAITS: no.
; Entry: x the user. Exit: nothing.
    %at($C25937, $C2591F)
BattleTargetsBySide:
    stz.b act_targets+1
    tdc
    cpx.b #$08
    ror a
    sta.b act_targets
    lda.b act_aim_bits
    bit.b #$10
    bne .L5
    lda.w charmed_by,x
    bmi .L1
    lda.b #$80
    eor.b act_targets
    sta.b act_targets
.L1:
    lda.w battler_bit,x
    bit.w party_as_enemies
    beq .L2
    lda.b #$80
    eor.b act_targets
    sta.b act_targets
.L2:
    lda.b act_aim
    and.b #$0C
    cmp.b #$04
    bne .L3
    lda.b #$40
    tsb.b act_targets
.L3:
    lda.b act_aim
    and.b #$40
    asl a
    eor.b act_targets
    sta.b act_targets
    lda.w fighter_states_1,x
    lsr a
    lsr a
    bcc .L4
    lda.b #$40
    tsb.b act_targets
.L4:
    lda.w fighter_states_1+1,x
    asl a
    asl a
    asl a
    bcc .L6
.L5:
    lda.b #$80
    eor.b act_targets
    sta.b act_targets
.L6:
    lda.b act_targets
    asl a
    stz.b act_targets
    bmi .L7
    bcc .L8
.L7:
    php
    lda.b #$3F
    tsb.b act_targets+1
    lda.w party_as_enemies
    tsb.b act_targets
    plp
.L8:
    bmi .L9
    bcs .L10
.L9:
    lda.b #$0F
    eor.w party_as_enemies
    tsb.b act_targets
.L10:
    rts

; @routine C2:59AC BattleTargetsByFormation
; WHAT IT DOES: Cuts the targets down to those that can be reached together.
; HOW: With bits 4 and 1 of $BA, and a user who is not confused, half of the time the
; user of the act before this one takes it alone, if among the targets; the byte at
; $2C5F is in the last record of acts to be shown. Without bit 4, an act that does not
; go for both sides hits only one half of the monsters when they stand on either side
; (formation 2, halves at $2EAC and $2EAD) and only one of the party's pairs when the
; party is split (formation 3). If both sides are still hit, one is dropped by chance.
; WAITS: no.
; Entry: x the user. Exit: $B8.
    %at($C259AC, $C25994)
BattleTargetsByFormation:
    lda.b act_aim_bits
    bit.b #$10
    beq .L3
    bit.b #$02
    beq .L2
    lda.w fighter_states_1+1,x
    bit.b #$20
    bne .L2
    jsr.w BattleTossCoin
    bcs .L2
    phx
    ldx.w act_records_end
    lda.w number_sets+145,x
    asl a
    tax
    rep #$20
    lda.w battler_bit,x
    bit.b act_targets
    beq .L1
    sta.b act_targets
.L1:
    sep #$20
    plx
.L2:
    rts
.L3:
    lda.b act_aim
    and.b #$0C
    pha
    bit.b #$04
    bne .L11
    lda.w sides_stand
    cmp.b #$02
    bne .L7
    lda.w enemies_on_right
    xba
    lda.w enemies_on_left
    cpx.b #$08
    bcc .L4
    bit.w battler_bit+1,x
    beq .L6
    bra .L5
.L4:
    bit.b act_targets+1
    beq .L7
    xba
    bit.b act_targets+1
    beq .L7
    jsr.w BattleTossCoin
    bcc .L6
.L5:
    xba
.L6:
    trb.b act_targets+1
.L7:
    lda.w sides_stand
    cmp.b #$03
    bne .L11
    lda.b #$0C
    xba
    lda.b #$03
    cpx.b #$08
    bcs .L8
    bit.w battler_bit,x
    beq .L10
    bra .L9
.L8:
    bit.b act_targets
    beq .L11
    xba
    bit.b act_targets
    beq .L11
    jsr.w BattleTossCoin
    bcc .L10
.L9:
    xba
.L10:
    trb.b act_targets
.L11:
    pla
    cmp.b #$04
    beq .L12
    lda.b act_targets
    beq .L12
    lda.b act_targets+1
    beq .L12
    jsr.w BattleRandomByte
    phx
    and.b #$01
    tax
    stz.b act_targets,x
    plx
.L12:
    rts

; @routine C2:5A4D BattleTargetsStanding
; WHAT IT DOES: Takes the fallen, the hidden and the absent out of the targets.
; HOW: A monster is out if dead, a statue or a zombie, a party member only if dead.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C25A4D, $C25A35)
BattleTargetsStanding:
    phx
    php
    rep #$20
    ldx.b #$12
.L1:
    lda.w battler_bit,x
    bit.b act_targets
    beq .L4
    lda.w fighter_marks,x
    lsr a
    bcc .L3
    lda.w #$00C2
    cpx.b #$08
    bcs .L2
    lda.w #$0080
.L2:
    bit.w fighter_states_1,x
    bne .L3
    lda.w fighter_states_2,x
    bit.w #$2000
    beq .L4
.L3:
    lda.w battler_bit,x
    trb.b act_targets
.L4:
    dex
    dex
    bpl .L1
    plp
    plx
    rts
