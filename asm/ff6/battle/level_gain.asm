; Gaining levels: when, what they bring, what the esper worn adds, and the arts that come of themselves.

; @routine C2:606C BattleRewardDone
; WHAT IT DOES: Nothing: where learning and levelling end.
; HOW: A bare return.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C2606C, $C26054)
BattleRewardDone:
    rts

; @routine C2:606D BattleLevelsGain
; WHAT IT DOES: Raises a character's level as long as his experience is enough.
; HOW: The first gain says so, with the line at $F2, which is then cleared. Level 99 is
; the last. A level of 0 would run through 64 KB of table.
; WAITS: as the lines do.
; Entry: x the character's offset, y is only passed on. Exit: y as it came.
    %at($C2606D, $C26055)
BattleLevelsGain:
    stz.b states_held_1
    tdc
    lda.w character_level,x
    cmp.b #$63
    bcs BattleRewardDone
    rep #$20
    asl a
    phx
    tax
    tdc
.L1:
    clc
    adc.l character_starting_data+1406,x
    bcc .L2
    inc.b states_held_1
.L2:
    dex
    dex
    bne .L1
    plx
    asl a
    rol.b states_held_1
    asl a
    rol.b states_held_1
    asl a
    rol.b states_held_1
    sta.b states_to_clear_2
    lda.w character_experience+1,x
    cmp.b states_to_clear_2+1
    sep #$20
    bcc BattleRewardDone
    bne .L3
    lda.w character_experience,x
    cmp.b states_to_clear_2
    bcc BattleRewardDone
.L3:
    lda.b battle_scratch_3
    beq .L4
    stz.b battle_scratch_3
    jsr.w BattleSayLine
.L4:
    jsr.w BattleLevelRaise
    phx
    lda.w character_level,x
    xba
    lda.w character_number,x
    jsr.w BattleLevelTeaches
    plx
    bra BattleLevelsGain

; @routine C2:60C2 BattleLevelRaise
; WHAT IT DOES: Raises a character one level.
; HOW: The new level picks the hit points and magic points gained, put at $FC and $FE;
; the esper worn may add to them or to a strength, through the table at C2:614E by the
; eleventh of its data bytes. Hit points stop at 9999 and magic points at 999.
; WAITS: no.
; Entry: x the character's offset. Exit: nothing.
    %at($C260C2, $C260AA)
BattleLevelRaise:
    php
    inc.w character_level,x
    stz.b states_to_set_1+1
    stz.b states_to_set_2+1
    phx
    tdc
    lda.w character_level,x
    tax
    lda.l level_hp_gains+96,x
    sta.b states_to_set_2
    lda.l blitz_levels+6,x
    sta.b states_to_set_1
    plx
    lda.w character_esper,x
    bmi .L2
    phy
    phx
    txy
    jsr.w BattleEsperOffset
    tdc
    lda.l esper_data+10,x
    bmi .L1
    asl a
    tax
    jsr.w (BattleLevelBonusTable,x)
.L1:
    plx
    ply
.L2:
    rep #$21
    lda.w character_hp_most,x
    pha
    and.w #$C000
    sta.b battle_scratch_1
    pla
    and.w #$3FFF
    adc.b states_to_set_1
    cmp.w #$2710
    bcc .L3
    lda.w #$270F
.L3:
    ora.b battle_scratch_1
    sta.w character_hp_most,x
    clc
    lda.w character_mp_most,x
    pha
    and.w #$C000
    sta.b battle_scratch_1
    pla
    and.w #$3FFF
    adc.b states_to_set_2
    cmp.w #$03E8
    bcc .L4
    lda.w #$03E7
.L4:
    ora.b battle_scratch_1
    sta.w character_mp_most,x
    plp
    rts

; @routine C2:6170 BattleBonusTenth
; WHAT IT DOES: Adds a tenth to the points gained.
; HOW: 26/256.
; WAITS: no.
; Entry: x the table's index. Exit: nothing.
    %at($C26170, $C26158)
BattleBonusTenth:
    lda.b #$1A
    bra BattleBonusPart

; @routine C2:6174 BattleBonusThird
; WHAT IT DOES: Adds three tenths to the points gained.
; HOW: 78/256.
; WAITS: no.
; Entry: x the table's index. Exit: nothing.
    %at($C26174, $C2615C)
BattleBonusThird:
    lda.b #$4E
    bra BattleBonusPart

; @routine C2:6178 BattleBonusHalf
; WHAT IT DOES: Adds a half to the points gained.
; HOW: 128/256.
; WAITS: no.
; Entry: x the table's index. Exit: nothing.
    %at($C26178, $C26160)
BattleBonusHalf:
    lda.b #$80

; @routine C2:617A BattleBonusPart
; WHAT IT DOES: Adds a part of the points gained to them.
; HOW: Hit points at $FC for an index below 6, else magic points at $FE. The part is at
; least 1.
; WAITS: no.
; Entry: a the part in 256ths, x the table's index. Exit: nothing.
    %at($C2617A, $C26162)
BattleBonusPart:
    cpx.w #$0006
    ldx.w #$0000
    bcc .L1
    inx
    inx
.L1:
    xba
    lda.b states_to_set_1,x
    jsr.w BattleMultiplyBytes
    xba
    bne BattleBonusAdd
    inc a

; @routine C2:618E BattleBonusAdd
; WHAT IT DOES: Adds to the points gained.
; HOW: An 8-bit number to a word.
; WAITS: no.
; Entry: a how much, x 0 for hit points, 2 for magic points. Exit: nothing.
    %at($C2618E, $C26176)
BattleBonusAdd:
    clc
    adc.b states_to_set_1,x
    sta.b states_to_set_1,x
    bcc BattleBonusNone
    inc.b states_to_set_1+1,x

; @routine C2:6197 BattleBonusNone
; WHAT IT DOES: Nothing, for two bonuses that do not exist.
; HOW: A bare return.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C26197, $C2617F)
BattleBonusNone:
    rts

; @routine C2:6198 BattleBonusMagic
; WHAT IT DOES: Raises magic power by 1 or 2.
; HOW: The fourth of the strengths; the count is carried down to the routine that adds.
; WAITS: no.
; Entry: x the table's index, y the character's offset. Exit: nothing.
    %at($C26198, $C26180)
BattleBonusMagic:
    iny

; @routine C2:6199 BattleBonusStamina
; WHAT IT DOES: Raises stamina by 1 or 2.
; HOW: The third of the strengths.
; WAITS: no.
; Entry: x the table's index, y the character's offset, or 1 more from the routine
; above. Exit: nothing.
    %at($C26199, $C26181)
BattleBonusStamina:
    iny

; @routine C2:619A BattleBonusSpeed
; WHAT IT DOES: Raises speed by 1 or 2.
; HOW: The second of the strengths.
; WAITS: no.
; Entry: x the table's index, y the character's offset, or more from the routines above.
; Exit: nothing.
    %at($C2619A, $C26182)
BattleBonusSpeed:
    iny

; @routine C2:619B BattleBonusVigor
; WHAT IT DOES: Raises vigor, or the strength the routines above have moved on to, by 1
; or 2.
; HOW: Bit 1 of the table's index says 1, else 2. The strength stops at 128.
; WAITS: no.
; Entry: x the table's index, y the character's offset plus the strength. Exit: nothing.
    %at($C2619B, $C26183)
BattleBonusVigor:
    txa
    lsr a
    lsr a
    tyx
    lda.w character_strengths,x
    inc a
    bcs .L1
    inc a
.L1:
    cmp.b #$81
    bcc .L2
    lda.b #$80
.L2:
    sta.w character_strengths,x
    rts

; @routine C2:61B0 BattleBonusDouble
; WHAT IT DOES: Doubles the hit points gained.
; HOW: Adds them to themselves.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C261B0, $C26198)
BattleBonusDouble:
    tdc
    tax
    lda.b states_to_set_1
    bra BattleBonusAdd

; @routine C2:61B6 BattleLevelTeaches
; WHAT IT DOES: Gives a character what comes with the level he has reached: spells to
; characters 0 and 6, a sword skill to 2, a blitz to 5.
; HOW: Two lists of 16 pairs at EC:E3C0, a spell and its level, by which the spell is
; marked as just learned unless it is known. For the other two a bit found by level goes
; into $1CF7 or $1D28; bits 6 and 7 of $F0 see to it that each line is said only once in
; a battle.
; WAITS: as the line does.
; Entry: a the character in the low byte, the level in the high, y is only passed on.
; Exit: y as it came.
    %at($C261B6, $C2619E)
BattleLevelTeaches:
    ldx.w #$0000
    cmp.b #$00
    beq .L2
    ldx.w #$0020
    cmp.b #$06
    beq .L2
    ldx.w #$0000
    cmp.b #$02
    bne .L1
    jsr.w BattleArtOfLevel
    beq .L6
    tsb.w sword_techniques_known
    bne .L6
    lda.b #$40
    tsb.b battle_scratch_2
    bne .L6
    lda.b #$42
    jmp.w BattleSayLine
.L1:
    ldx.w #$0008
    cmp.b #$05
    bne .L6
    jsr.w BattleArtOfLevel
    beq .L6
    tsb.w blitzes_known
    bne .L6
    lda.b #$80
    tsb.b battle_scratch_2
    bne .L6
    lda.b #$33
    jmp.w BattleSayLine
.L2:
    phy
    xba
    ldy.w #$0010
.L3:
    cmp.l terra_spell_levels+1,x
    bne .L5
    pha
    phy
    tdc
    lda.l terra_spell_levels,x
    tay
    lda.b (states_to_clear_1),y
    cmp.b #$FF
    beq .L4
    lda.b #$80
    sta.b (states_to_clear_1),y
.L4:
    ply
    pla
.L5:
    inx
    inx
    dey
    bne .L3
    ply
.L6:
    rts

; @routine C2:6222 BattleArtOfLevel
; WHAT IT DOES: Finds which of eight arts comes with a level.
; HOW: Looks for the level in eight bytes at E6:F490 while a bit moves up in $EE; it
; falls out at the top if there is none.
; WAITS: no.
; Entry: a the level in the high byte, x where the list starts. Exit: a the art's bit, z set
; if there is none.
    %at($C26222, $C2620A)
BattleArtOfLevel:
    lda.b #$01
    sta.b battle_scratch_1
    xba
.L1:
    cmp.l sword_skill_levels,x
    beq .L2
    inx
    asl.b battle_scratch_1
    bcc .L1
.L2:
    lda.b battle_scratch_1
    rts

; The jump table of BattleLevelRaise.
    %at($C2614E, $C26136)
BattleLevelBonusTable:
    dw lo16(BattleBonusTenth)
    dw lo16(BattleBonusThird)
    dw lo16(BattleBonusHalf)
    dw lo16(BattleBonusTenth)
    dw lo16(BattleBonusThird)
    dw lo16(BattleBonusHalf)
    dw lo16(BattleBonusDouble)
    dw lo16(BattleBonusNone)
    dw lo16(BattleBonusNone)
    dw lo16(BattleBonusVigor)
    dw lo16(BattleBonusVigor)
    dw lo16(BattleBonusSpeed)
    dw lo16(BattleBonusSpeed)
    dw lo16(BattleBonusStamina)
    dw lo16(BattleBonusStamina)
    dw lo16(BattleBonusMagic)
    dw lo16(BattleBonusMagic)
