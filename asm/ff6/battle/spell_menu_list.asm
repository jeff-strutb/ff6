; Each party member's spell list in battle: which spells stay, what they cost, which are dimmed.

; @routine C2:568D BattleSpellListBuild
; WHAT IT DOES: Fits the common spell list to one party member: puts the summons in,
; takes out what the member cannot cast, and works out the costs.
; HOW: The esper worn gives entry 0 its target and cost and is also noted at $3344. Then
; an index into the table at C2:575D says how the other entries are judged: 0 for actor
; 12 keeps them all, 2 for the actors above him drops them all, 4 for the others keeps
; the lores and the magic the member knows, by the member's 54 learning bytes, which $F0
; points at. The entries are gone through from the last to the first by the routines
; that follow. The esper's cost is halved or set to 1 by the same relics as a spell's.
; WAITS: no.
; Entry: x the member's slot times 2. Exit: nothing.
    %at($C2568D, $C25675)
BattleSpellListBuild:
    phx
    php
    rep #$10
    lda.w damage_relics+1,x
    sta.b states_held_1
    stz.b states_to_clear_2
    ldy.w member_spell_list,x
    sty.b battle_scratch_3
    iny
    iny
    iny
    sty.b states_to_clear_1
    ldy.w member_record,x
    lda.w character_esper,y
    sta.b states_to_clear_2+1
    bmi .L1
    sta.w member_esper,x
    ldy.b battle_scratch_3
    sta.w battle_work_ram,y
    clc
    adc.b #$36
    jsr.w BattleSpellAimAndCost
    sta.w battle_work_ram+2,y
    sta.w member_esper_aim,x
    xba
    jsr.w BattleSpellCostByRelic
    sta.w battle_work_ram+3,y
.L1:
    tdc
    tay
    lda.w battler_character,x
    cmp.b #$0C
    beq .L2
    iny
    iny
    bcs .L2
    iny
    iny
    xba
    lda.b #$36
    jsr.w BattleMultiplyBytes
    rep #$21
    adc.w #$1A6E
    sta.b battle_scratch_2
    sep #$20
.L2:
    tyx
    ldy.w #$0138

; @routine C2:56E9 BattleSpellListJudgeEntry
; WHAT IT DOES: Decides whether one entry of a member's spell list stays.
; HOW: An empty entry is cleared; any other goes to the way of judging chosen for the
; member, with the carry set for a lore.
; WAITS: no.
; Entry: x the way of judging, y the entry's offset, s1 the member's slot times 2. Exit:
; nothing.
    %at($C256E9, $C256D1)
BattleSpellListJudgeEntry:
    tdc
    lda.b (battle_scratch_3),y
    cmp.b #$FF
    beq BattleSpellListDropEntry
    cpy.w #$00DC
    jmp.w (BattleSpellListJudgeTable,x)

; @routine C2:56F6 BattleSpellListNextEntry
; WHAT IT DOES: Goes on to the entry before this one; after entry 1 it notes how many
; spells the member has.
; HOW: Entry 0, the summons, is not judged.
; WAITS: no.
; Entry: x the way of judging, y the entry's offset, s1 the member's slot times 2. Exit:
; nothing.
    %at($C256F6, $C256DE)
BattleSpellListNextEntry:
    dey
    dey
    dey
    dey
    bne BattleSpellListJudgeEntry
    plp
    plx
    lda.b states_to_clear_2
    sta.w member_spells_known,x
    rts

; @routine C2:5704 BattleSpellListKeepIfKnown
; WHAT IT DOES: Keeps the entry if it is a lore or a spell the member has learned.
; HOW: A learned spell's byte among the 54 at $F0 is $FF; below that it is how far the
; learning has come.
; WAITS: no.
; Entry: a the spell, x the way of judging, y the entry's offset, c set for a lore, s1
; the member's slot times 2. Exit: nothing.
    %at($C25704, $C256EC)
BattleSpellListKeepIfKnown:
    bcs BattleSpellListKeepEntry
    phy
    tay
    lda.b (battle_scratch_2),y
    ply
    inc a
    beq BattleSpellListKeepEntry

; @routine C2:570E BattleSpellListDropEntry
; WHAT IT DOES: Empties the entry.
; HOW: Cost 0, spell $FF; then the next entry.
; WAITS: no.
; Entry: x the way of judging, y the entry's offset, s1 the member's slot times 2. Exit:
; nothing.
    %at($C2570E, $C256F6)
BattleSpellListDropEntry:
    tdc
    sta.b (states_to_clear_1),y
    dec a
    sta.b (battle_scratch_3),y
    bra BattleSpellListNextEntry

; @routine C2:5716 BattleSpellListKeepEntry
; WHAT IT DOES: Keeps the entry and gives it the cost this member pays.
; HOW: Counts it at $F6 unless it is a lore; then the next entry.
; WAITS: no.
; Entry: x the way of judging, y the entry's offset, c set for a lore, s1 the member's slot
; times 2. Exit: nothing.
    %at($C25716, $C256FE)
BattleSpellListKeepEntry:
    bcs .L1
    inc.b states_to_clear_2
.L1:
    lda.b (states_to_clear_1),y
    jsr.w BattleSpellCostByRelic
    sta.b (states_to_clear_1),y
    bra BattleSpellListNextEntry

; @routine C2:5723 BattleSpellAimAndCost
; WHAT IT DOES: Looks up whom a spell is aimed at and what it costs.
; HOW: The first and the sixth of the spell's 14 bytes at C4:6AC0.
; WAITS: no.
; Entry: a the spell. Exit: the aim in the low byte, the cost in the
; high.
    %at($C25723, $C2570B)
BattleSpellAimAndCost:
    phx
    xba
    lda.b #$0E
    jsr.w BattleMultiplyBytes
    tax
    lda.l attack_cost,x
    xba
    lda.l attack_records,x
    plx
    rts

; @routine C2:5736 BattleSpellCostByRelic
; WHAT IT DOES: Works out what a spell costs a member with cost-saving relics.
; HOW: Bit 5 of $F8 halves the cost, rounding up; bit 6 makes it 1. A cost of 255 halved
; wraps to 0.
; WAITS: no.
; Entry: a the cost. Exit: the cost to pay.
    %at($C25736, $C2571E)
BattleSpellCostByRelic:
    xba
    lda.b states_held_1
    bit.b #$20
    beq .L1
    xba
    inc a
    lsr a
    xba
.L1:
    bit.b #$40
    beq .L2
    xba
    lda.b #$01
    xba
.L2:
    xba
    rts

; @routine C2:5763 BattleSpellListDim
; WHAT IT DOES: Marks which entries of a party member's spell list cannot be cast now.
; HOW: $3A4C becomes the magic points plus 1, at most 255, and bit 7 of $EF says whether
; the member is an imp. The answer for each entry is shifted into the top of its flag
; byte. The summons are also out if this member has used them already.
; WAITS: no.
; Entry: x the slot times 2, monsters are left alone. Exit: nothing.
    %at($C25763, $C2574B)
BattleSpellListDim:
    cpx.b #$08
    bcs .L5
    phx
    phy
    php
    lda.w fighter_mp+1,x
    bne .L1
    lda.w fighter_mp,x
    inc a
    bne .L2
.L1:
    lda.b #$FF
.L2:
    sta.w act_mp_cost
    lda.w fighter_states_1,x
    asl a
    asl a
    sta.b battle_scratch_1+1
    rep #$10
    lda.w battler_bit,x
    ldy.w member_spell_list,x
    tyx
    sec
    bit.w summons_used
    bne .L3
    jsr.w BattleSpellCannotCast
.L3:
    ror.w battle_work_ram+1,x
    ldy.w #$004D
.L4:
    inx
    inx
    inx
    inx
    jsr.w BattleSpellCannotCast
    ror.w battle_work_ram+1,x
    dey
    bpl .L4
    plp
    ply
    plx
.L5:
    rts

; @routine C2:57AA BattleSpellCannotCast
; WHAT IT DOES: Tells whether an entry of a spell list cannot be cast now.
; HOW: An empty entry cannot. An imp can cast nothing but spell $23. The rest is whether
; the cost is below $3A4C, the magic points plus 1.
; WAITS: no.
; Entry: x the entry's address in bank $7E. Exit: c set if it cannot be cast.
    %at($C257AA, $C25792)
BattleSpellCannotCast:
    lda.w battle_work_ram,x
    bmi .L1
    xba
    lda.b battle_scratch_1+1
    bpl .L2
    xba
    cmp.b #$23
    beq .L2
.L1:
    sec
    rts
.L2:
    lda.w battle_work_ram+3,x
    cmp.w act_mp_cost
    rts

; The jump table of BattleSpellListJudgeEntry.
    %at($C2575D, $C25745)
BattleSpellListJudgeTable:
    dw lo16(BattleSpellListKeepEntry)
    dw lo16(BattleSpellListDropEntry)
    dw lo16(BattleSpellListKeepIfKnown)
