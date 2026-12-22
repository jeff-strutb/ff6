; Which battle it is, and how the two sides stand to each other.

; @routine C2:2E3A BattleChooseFormation
; WHAT IT DOES: Draws how the two sides stand: 0 face to face, 1 the party taken from behind, 2 the party
; between its enemies, 3 the enemies between the party.
; HOW: $2F48 has one bit in its high half for each way the battle allows. The relic bit $3A6D bit 1 takes
; out 2 and 1, and fewer than three people standing take out 3, each only if another way is left. One
; of the rest is drawn by weight.
; WAITS: no.
; Entry: nothing. Exit: the way drawn; $201F is set too.
    %at($C22E3A, $C22E35)
BattleChooseFormation:
    lda.w party_relic_bits
    lsr a
    lsr a
    lda.w formation_ways_allowed
    bcc .L2
    bit.b #$B0
    beq .L1
    and.b #$B0
.L1:
    bit.b #$D0
    beq .L2
    and.b #$D0
.L2:
    pha
    lda.w members_able_count
    cmp.b #$03
    pla
    bcs .L3
    bit.b #$70
    beq .L3
    and.b #$70
.L3:
    ldx.b #$10
    jsr.w BattlePickByWeights
    stx.w sides_stand
    rts

; @routine C2:2E68 BattleApplyFormation
; WHAT IT DOES: Carries out what the way the sides stand brings with it, and tells the display each
; member's row.
; HOW: Any way but face to face drops bit 0 of $11E4, a special meeting. A jump table then has one routine
; for each way. Bit 5 of $3AA1, the back row, goes to each member's figure.
; WAITS: no.
; Entry: the way in $201F. Exit: nothing.
    %at($C22E68, $C22E63)
BattleApplyFormation:
    ldx.w sides_stand
    cpx.b #$00
    beq .L1
    lda.b #$01
    trb.w battle_request_flags
.L1:
    txa
    asl a
    tax
    jsr.w (BattleFormationTable,x)
    ldx.b #$06
.L2:
    phx
    lda.w fighter_marks_2,x
    and.b #$20
    pha
    txa
    asl a
    asl a
    asl a
    asl a
    tax
    pla
    sta.w party_display_records+23,x
    plx
    dex
    dex
    bpl .L2
    rts

; @routine C2:2E9B BattleRollFirstBlow
; WHAT IT DOES: Rolls whether the party gets the first blow, when it stands face to face or has its
; enemies between.
; HOW: 32 in 256 face to face, 56 in 256 from the sides, doubled by the relic bit $3A6D bit 0. Not when a
; monster strikes first ($B1 bit 7), nor when the battle forbids it ($2F4B bit 2).
; WAITS: no.
; Entry: the way the sides stand, times two. Exit: nothing; $B0 bit 6 for a first blow.
    %at($C22E9B, $C22E96)
BattleRollFirstBlow:
    lda.b battle_marks
    bmi .L2
    lda.w battle_song_options
    bit.b #$04
    bne .L2
    txa
    asl a
    asl a
    ora.b #$20
    sta.b battle_scratch_1
    lda.w party_relic_bits
    lsr a
    bcc .L1
    asl.b battle_scratch_1
.L1:
    jsr.w BattleRandomByte
    cmp.b battle_scratch_1
    bcs .L2
    lda.b #$40
    tsb.b battle_start_marks
.L2:
    rts

; @routine C2:2EC1 BattleStandBetweenEnemies
; WHAT IT DOES: The party between its enemies: everybody stands in the front row, and no one can run.
; HOW: Bit 5 of $3AA1 is cleared for each member.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C22EC1, $C22EBC)
BattleStandBetweenEnemies:
    ldx.b #$06
.L1:
    lda.b #$DF
    jsr.w BattleStateFlagsKeep
    dex
    dex
    bpl .L1
    bra BattleMarkBadStart

; @routine C2:2ECE BattleStandTakenFromBehind
; WHAT IT DOES: The party taken from behind: front and back row change places.
; HOW: Bit 5 of $3AA1 is turned over for each member.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C22ECE, $C22EC9)
BattleStandTakenFromBehind:
    ldx.b #$06
.L1:
    lda.w fighter_marks_2,x
    eor.b #$20
    sta.w fighter_marks_2,x
    dex
    dex
    bpl .L1

; @routine C2:2EDC BattleMarkBadStart
; WHAT IT DOES: Marks a battle that began badly for the party.
; HOW: Bit 5 of $B1.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C22EDC, $C22ED7)
BattleMarkBadStart:
    lda.b #$20
    tsb.b battle_marks
    rts

; @routine C2:30E8 BattleLoadFormation
; WHAT IT DOES: Settles the battle's number and loads its formation.
; HOW: Eight pairs of numbers at CF:3780 put another battle in the place of one, each when its event bit
; in the word $3EB9 is set (the top bit for the last pair). Bit 15 of the number means one of the four from
; there on, at random. A first battle leaves its number in $3ED4. Then the four bytes at CF:5900
; go to $2F48, the ways to stand turned over, and the 15 byte formation at CF:6200 goes to $3F44, with one
; byte of the next behind it.
; WAITS: no.
; Entry: the battle in $11E0. Exit: nothing.
    %at($C230E8, $C230E3)
BattleLoadFormation:
    php
    rep #$30
    lda.w script_variables+9
    sta.b battle_scratch_1
    ldx.w #$001C
.L1:
    lda.b battle_scratch_1
    bpl .L2
    lda.l battle_replacements,x
    cmp.w battle_number
    bne .L2
    lda.l battle_replacements+2,x
    sta.w battle_number
.L2:
    asl.b battle_scratch_1
    dex
    dex
    dex
    dex
    bpl .L1
    lda.w #$8000
    trb.w battle_number
    beq .L3
    sep #$30
    tdc
    jsr.w BattleRandomByte
    and.b #$03
    rep #$31
    adc.w battle_number
    sta.w battle_number
.L3:
    lda.w first_battle
    asl a
    lda.w battle_number
    bcc .L4
    sta.w first_battle
.L4:
    asl a
    asl a
    tax
    lda.l battle_records+2,x
    sta.w battle_guest_record
    lda.l battle_records,x
    eor.w #$00F0
    sta.w formation_ways_allowed
    lda.w battle_number
    asl a
    asl a
    asl a
    asl a
    sec
    sbc.w battle_number
    tax
    tdc
    tay
.L5:
    lda.l battle_formations,x
    sta.w formation_record,y
    inx
    inx
    iny
    iny
    cpy.w #$0010
    bcc .L5
    plp
    rts

; The jump table of BattleApplyFormation.
    %at($C22E93, $C22E8E)
BattleFormationTable:
    dw lo16(BattleRollFirstBlow)
    dw lo16(BattleStandTakenFromBehind)
    dw lo16(BattleStandBetweenEnemies)
    dw lo16(BattleRollFirstBlow)
