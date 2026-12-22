; Codes of the window text that write a name: monsters, commands, items, spells, espers.

; @routine C1:6990 BattleGfxTextMonsterName
; WHAT IT DOES: Text code 11: the name of a kind of monster in the enemy window.
; HOW: The operand picks one of the words at $200D, the monster's number or $FFFF. Names
; are ten letters with a blank behind them (US) or eight letters (JP).
; WAITS: no.
; Entry: a, high byte passes through; y, place in the rows. Exit: a as left; y moved on.
    %at($C16990, $C169AB)
BattleGfxTextMonsterName:
    jsr.w BattleGfxNextTextByte
if !JP == 0
    lda.b #$0A
else
    lda.b #$08
endif
    sta.b display_scratch_1
    lda.b (battle_text_pointer)
    asl a
    tax
    rep #$20
    lda.w enemy_window_monsters,x
    cmp.w #$FFFF
if !JP == 0
    bne .L2
else
    bne .J1
endif
    tdc
    sep #$20
if !JP == 0
    inc.b display_scratch_1
endif
.L1:
    lda.b #$FF
if !JP == 0
    jsr.w BattleGfxPutLetter
else
    jsr.w BattleGfxPutKana
endif
    inx
    dec.b display_scratch_1
    bne .L1
    rts
if !JP == 0
.L2:
    rep #$20
    sta.b display_scratch_11
    lda.w #$000A
    sta.b display_scratch_10
    jsr.w BattleGfxMultiplyWordByByteLow
else
.J1:
    asl a
    asl a
    asl a
    tax
endif
    tdc
    sep #$20
if !JP == 0
    ldx.b display_scratch_12
endif
.L3:
    lda.l monster_names,x
if !JP == 0
    jsr.w BattleGfxPutLetter
else
    jsr.w BattleGfxPutKana
endif
    inx
    dec.b display_scratch_1
    bne .L3
if !JP == 0
    lda.b #$FF
    jmp.w BattleGfxPutLetter
else
    rts
endif

if !JP
; @routine_jp C1:69E2 BattleGfxTextMonsterCountJp
; WHAT IT DOES: Text code 12: how many there are of a kind of monster, if two or more.
; HOW: The operand picks one of the words at $2015. One, none, a number with its top bit
; set, and everything in battle $01C8 show a blank.
; WAITS: no.
; Entry: a, high byte passes through; y, place in the rows. Exit: y moved on.
    %at($C169E2, $C169E2)
BattleGfxTextMonsterCountJp:
    jsr.w BattleGfxNextTextByte
    ldx.w battle_formation
    cpx.w #$01C8
    beq .J1
    lda.b (battle_text_pointer)
    asl a
    tax
    lda.w enemy_window_counts,x
    bmi .J1
    cmp.b #$02
    bcs .J2
.J1:
    lda.b #$AC
.J2:
    clc
    adc.b #$53
    jmp.w BattleGfxPutKana
endif

; @routine C1:69D7 BattleGfxTextCommandNameJp
; WHAT IT DOES: In the Japanese version, the name of a battle command, six letters. In
; the US version nothing is left of it but the step over the operand.
; HOW: Names are at EC:E300.
; WAITS: no.
; Entry: a, high byte passes through; y, place in the rows. Exit: a as left; y moved on.
    %at($C169D7, $C16A02)
BattleGfxTextCommandNameJp:
    jsr.w BattleGfxNextTextByte
if !JP
    lda.b (battle_text_pointer)
    cmp.b #$FF
    bne .J1
    lda.b #$06
    jmp.w BattleGfxTextNoName
.J1:
    xba
    lda.b #$06
    sta.b display_scratch_1
    jsr.w BattleGfxStartMultiply
    rep #$20
    lda.l RDMPYL
    tax
    tdc
    sep #$20
.J2:
    lda.l command_names,x
    jsr.w BattleGfxPutKana
    inx
    dec.b display_scratch_1
    bne .J2
endif
    rts

; @routine C1:69DB BattleGfxTextCommandName
; WHAT IT DOES: A name of seven letters: a battle command in the US version, a state such
; as petrified in the Japanese one.
; HOW: Names are at D8:CEA0 (US) or C2:ADE1 (JP).
; WAITS: no.
; Entry: a, high byte passes through; y, place in the rows. Exit: a as left; y moved on.
    %at($C169DB, $C16A2F)
BattleGfxTextCommandName:
    jsr.w BattleGfxNextTextByte
    lda.b (battle_text_pointer)
    cmp.b #$FF
    bne .L1
    lda.b #$07
    jmp.w BattleGfxTextNoName
.L1:
    xba
    lda.b #$07
    sta.b display_scratch_1
    jsr.w BattleGfxStartMultiply
    rep #$20
    lda.l RDMPYL
    tax
    tdc
    sep #$20
if !JP == 0
.L2:
    lda.l command_names,x
else
.L2:
    lda.l battle_command_names_jp,x
endif
if !JP == 0
    jsr.w BattleGfxPutLetter
else
    jsr.w BattleGfxPutKana
endif
    inx
    dec.b display_scratch_1
    bne .L2
    rts

; @routine C1:6A08 BattleGfxTextStateName
; WHAT IT DOES: The name of a state such as petrified, ten letters, in the US version; the
; name of an item, nine letters, in the Japanese one.
; HOW: Names are at C2:ADE1 (US) or E6:F700 (JP).
; WAITS: no.
; Entry: a, high byte passes through; y, place in the rows. Exit: a as left; y moved on.
    %at($C16A08, $C16A5C)
BattleGfxTextStateName:
    jsr.w BattleGfxNextTextByte
    lda.b (battle_text_pointer)
    cmp.b #$FF
if !JP == 0
    bne .L1
else
    bne .J1
endif
if !JP == 0
    lda.b #$0A
    jmp.w BattleGfxTextNoName
.L1:
    xba
    lda.b #$0A
else
    lda.b #$09
    jmp.w BattleGfxTextNoName
.J1:
    xba
    lda.b #$09
endif
    sta.b display_scratch_1
    jsr.w BattleGfxStartMultiply
    rep #$20
    lda.l RDMPYL
    tax
    tdc
    sep #$20
.L2:
    lda.l state_names,x
if !JP == 0
    jsr.w BattleGfxPutLetter
else
    jsr.w BattleGfxPutKana
endif
    inx
    dec.b display_scratch_1
    bne .L2
    rts

; @routine C1:6A35 BattleGfxTextItemKind
; WHAT IT DOES: In the US version, what kind of thing an item is (dirk, sword, lance), seven
; letters. In the Japanese one, the name of a spell, five letters, or of an esper, eight.
; HOW: US: an item's name begins with its symbol, tile $D8 on, and the symbol picks the
; kind's name at D2:6F00; blanks for an item with no symbol. JP: numbers from $36 on are
; espers, at ED:750E, the others spells, at ED:7400.
; WAITS: no.
; Entry: a, high byte passes through; y, place in the rows. Exit: a as left; y moved on.
    %at($C16A35, $C16A89)
BattleGfxTextItemKind:
    jsr.w BattleGfxNextTextByte
    lda.b (battle_text_pointer)
    cmp.b #$FF
if !JP == 0
    bne .L2
else
    bne .J1
endif
if !JP == 0
.L1:
    lda.b #$07
    jmp.w BattleGfxTextNoName
.L2:
    xba
    lda.b #$0D
    sta.b display_scratch_1
    jsr.w BattleGfxStartMultiply
    rep #$20
    lda.l RDMPYL
    tax
    tdc
    sep #$20
    lda.l item_names,x
    cmp.b #$FF
    beq .L1
    sec
    sbc.b #$D8
    xba
    lda.b #$07
    sta.b display_scratch_1
    jsr.w BattleGfxStartMultiply
    rep #$20
    lda.l RDMPYL
    tax
    tdc
    sep #$20
.L3:
    lda.l item_kind_names,x
    jsr.w BattleGfxPutLetter
    inx
    dec.b display_scratch_1
    bne .L3
    rts
else
    lda.b #$05
    jmp.w BattleGfxTextNoName
.J1:
    cmp.b #$36
    bcc .J3
    sec
    sbc.b #$36
    xba
    lda.b #$08
    sta.b display_scratch_1
    jsr.w BattleGfxStartMultiply
    rep #$20
    lda.l RDMPYL
    tax
    tdc
    sep #$20
.J2:
    lda.l spell_names+270,x
    jsr.w BattleGfxPutKana
    inx
    dec.b display_scratch_1
    bne .J2
    rts
.J3:
    xba
    lda.b #$05
    sta.b display_scratch_1
    jsr.w BattleGfxStartMultiply
    rep #$20
    lda.l RDMPYL
    tax
    tdc
    sep #$20
.J4:
    lda.l spell_names,x
    jsr.w BattleGfxPutKana
    inx
    dec.b display_scratch_1
    bne .J4
    rts
endif

if !JP == 0
; @routine C1:6A7F BattleGfxTextItemName
; WHAT IT DOES: The name of an item, its symbol and twelve letters.
; HOW: Names are at D2:B300.
; WAITS: no.
; Entry: a, high byte passes through; y, place in the rows. Exit: a as left; y moved on.
    %at($C16A7F, $C16A7F)
BattleGfxTextItemName:
    jsr.w BattleGfxNextTextByte
    lda.b (battle_text_pointer)
    cmp.b #$FF
    bne .L1
    lda.b #$0D
    jmp.w BattleGfxTextNoName
.L1:
    xba
    lda.b #$0D
    sta.b display_scratch_1
    jsr.w BattleGfxStartMultiply
    rep #$20
    lda.l RDMPYL
    tax
    tdc
    sep #$20
.L2:
    lda.l item_names,x
    jsr.w BattleGfxPutLetter
    inx
    dec.b display_scratch_1
    bne .L2
    rts
endif

if !JP == 0
; @routine C1:6AAC BattleGfxTextAttackNameWide
; WHAT IT DOES: The name of a spell, an esper or another attack, spells filled up with
; three blanks to the ten letters of the other attacks.
; HOW: Writes the name, then looks at the operand again. An esper's eight letters are not
; filled up.
; WAITS: no.
; Entry: a, high byte passes through; y, place in the rows. Exit: a as left; y moved on.
    %at($C16AAC, $C16AAC)
BattleGfxTextAttackNameWide:
    jsr.w BattleGfxTextAttackName
    lda.b (battle_text_pointer)
    cmp.b #$FF
    beq .L1
    cmp.b #$36
    bcc .L1
    rts
.L1:
    lda.b #$03
    jmp.w BattleGfxTextNoName
endif

if !JP == 0
; @routine C1:6ABF BattleGfxTextAttackName
; WHAT IT DOES: The name of a spell (seven letters), an esper (eight) or another attack
; (ten).
; HOW: Numbers below $36 are spells, at E6:F567, those below $51 espers, the others attacks
; at E6:F7B9. The espers are looked for at E6:F675, which is right for spells of five
; letters as in the Japanese version; the names really begin at E6:F6E1, so here an esper's
; number would show pieces of spell names.
; WAITS: no.
; Entry: a, high byte passes through; y, place in the rows. Exit: a as left; y moved on.
    %at($C16ABF, $C16ABF)
BattleGfxTextAttackName:
    jsr.w BattleGfxNextTextByte
    lda.b (battle_text_pointer)
    cmp.b #$FF
    bne .L1
    lda.b #$07
    jmp.w BattleGfxTextNoName
.L1:
    cmp.b #$36
    bcc .L5
    cmp.b #$51
    bcc .L3
    sec
    sbc.b #$51
    xba
    lda.b #$0A
    sta.b display_scratch_1
    jsr.w BattleGfxStartMultiply
    rep #$20
    lda.l RDMPYL
    tax
    tdc
    sep #$20
.L2:
    lda.l attack_names,x
    jsr.w BattleGfxPutLetter
    inx
    dec.b display_scratch_1
    bne .L2
    rts
.L3:
    sec
    sbc.b #$36
    xba
    lda.b #$08
    sta.b display_scratch_1
    jsr.w BattleGfxStartMultiply
    rep #$20
    lda.l RDMPYL
    tax
    tdc
    sep #$20
.L4:
    lda.l spell_names+270,x
    jsr.w BattleGfxPutLetter
    inx
    dec.b display_scratch_1
    bne .L4
    rts
.L5:
    xba
    lda.b #$07
    sta.b display_scratch_1
    jsr.w BattleGfxStartMultiply
    rep #$20
    lda.l RDMPYL
    tax
    tdc
    sep #$20
.L6:
    lda.l spell_names,x
    jsr.w BattleGfxPutLetter
    inx
    dec.b display_scratch_1
    bne .L6
    rts
endif

; @routine C1:6B38 BattleGfxTextNoName
; WHAT IT DOES: Writes blanks where a name would be.
; HOW: Counted down in $1A; 0 would be 256.
; WAITS: no.
; Entry: a, how many; y, place in the rows. Exit: y moved on.
    %at($C16B38, $C16ADC)
BattleGfxTextNoName:
    sta.b display_scratch_6
.L1:
    lda.b #$FF
    jsr.w BattleGfxPutLetter
    dec.b display_scratch_6
    bne .L1
    rts
