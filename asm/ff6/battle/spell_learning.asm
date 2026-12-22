; Learning magic from gear and espers after a battle.

; @routine C2:5FEF BattleLearnFromGear
; WHAT IT DOES: Lets a character learn from what he wears, and wears the curse off the
; shield.
; HOW: Of the six pieces of gear, each of 30 bytes of data at D8:5000, the fourth and
; fifth bytes are how fast it teaches and which spell. The cursed shield, item $66,
; counts at $3EC0; when the count wraps at 256 it turns into item $67.
; WAITS: no.
; Entry: x the character's offset. Exit: nothing.
    %at($C25FEF, $C25FD7)
BattleLearnFromGear:
    phx
    ldy.w #$0006
.L1:
    lda.w character_gear,x
    cmp.b #$FF
    beq .L3
    cmp.b #$66
    bne .L2
    inc.w cursed_shield_battles
    bne .L2
    lda.b #$01
    tsb.b battle_scratch_2
    lda.b #$67
    sta.w character_gear,x
.L2:
    xba
    lda.b #$1E
    jsr.w BattleMultiplyBytes
    phx
    phy
    tax
    tdc
    lda.l item_data+4,x
    tay
    lda.l item_data+3,x
    jsr.w BattleLearnSpell
    ply
    plx
.L3:
    inx
    dey
    bne .L1
    plx
    rts

; @routine C2:602A BattleLearnFromEsper
; WHAT IT DOES: Lets a character learn from the esper he wears.
; HOW: An esper's data are 11 bytes at D8:6E00; the first ten are five pairs of how fast
; and which spell, $FF for none.
; WAITS: no.
; Entry: a the esper. Exit: nothing.
    %at($C2602A, $C26012)
BattleLearnFromEsper:
    phx
    jsr.w BattleEsperOffset
    ldy.w #$0005
.L1:
    tdc
    lda.l esper_data+1,x
    cmp.b #$FF
    beq .L2
    phy
    tay
    lda.l esper_data,x
    jsr.w BattleLearnSpell
    ply
.L2:
    inx
    inx
    dey
    bne .L1
    plx
    rts

; @routine C2:604B BattleLearnSpell
; WHAT IT DOES: Brings a spell nearer to being known by the points won.
; HOW: Adds speed times magic points, of which only the low byte is kept. At 100 the
; spell is marked as just learned. Bit 3 of $F0 is set if the party learns magic at all,
; so that the points are told.
; WAITS: no.
; Entry: a the speed, y the spell, z set if the speed is 0. Exit: nothing.
    %at($C2604B, $C26033)
BattleLearnSpell:
    beq BattleRewardDone
    xba
    lda.b states_held_2+1
    jsr.w BattleMultiplyBytes
    sta.b battle_scratch_1
    lda.b (states_to_clear_1),y
    cmp.b #$FF
    beq BattleRewardDone
    clc
    adc.b battle_scratch_1
    bcs .L1
    cmp.b #$64
    bcc .L2
.L1:
    lda.b #$80
.L2:
    sta.b (states_to_clear_1),y
    lda.b battle_scratch_2+1
    tsb.b battle_scratch_2

; @routine C2:6133 BattleLearnedSpellsTell
; WHAT IT DOES: Tells which spells a member has just learned.
; HOW: From the last spell to the first, each marked $80 becomes $FF, known, with a line
; that finds its number at $2F35.
; WAITS: as the lines do.
; Entry: nothing. Exit: nothing.
    %at($C26133, $C2611B)
BattleLearnedSpellsTell:
    phy
    ldy.w #$0035
.L1:
    lda.b (states_to_clear_1),y
    cmp.b #$80
    bne .L2
    lda.b #$FF
    sta.b (states_to_clear_1),y
    sty.w message_values
    lda.b #$32
    jsr.w BattleSayLine
.L2:
    dey
    bpl .L1
    ply
    rts

; @routine C2:6283 BattleLearnedSpellsOf
; WHAT IT DOES: Points $F4 at an actor's 54 bytes of learned magic.
; HOW: The actor times 54 from $1A6E.
; WAITS: no.
; Entry: a the actor. Exit: nothing.
    %at($C26283, $C2626B)
BattleLearnedSpellsOf:
    php
    xba
    lda.b #$36
    jsr.w BattleMultiplyBytes
    rep #$21
    adc.w #$1A6E
    sta.b states_to_clear_1
    plp
    rts

; @routine C2:6293 BattleEsperOffset
; WHAT IT DOES: Finds an esper's place among the data on espers.
; HOW: 11 bytes each.
; WAITS: no.
; Entry: a the esper. Exit: its offset.
    %at($C26293, $C2627B)
BattleEsperOffset:
    xba
    lda.b #$0B
    jsr.w BattleMultiplyBytes
    tax
    rts
