; Names of eight to twelve letters in the battle's lists: dances, monsters, lores, espers.

if !JP == 0
; @routine C1:65FD BattleGfxListDanceName
; WHAT IT DOES: Writes the name of a dance into a list line, or twelve blanks for none.
; HOW: The number comes from the list text; names are twelve letters each at E6:FF9D.
; WAITS: no.
; Entry: a, high byte the tiles' attributes; y, place in the line. Exit: both moved on.
    %at($C165FD, $C165FD)
BattleGfxListDanceName:
    jsr.w BattleGfxRowTextStep
    lda.b (row_text_pointer)
    sta.b battle_nmi_scratch_1
    cmp.b #$FF
    bne .L1
    lda.b #$0C
    jmp.w BattleGfxListBlanks
.L1:
    lda.b #$0C
    sta.b battle_nmi_scratch_2
    sta.b battle_nmi_scratch_11
    jsr.w BattleGfxMultiplyBytesByShifts
    ldx.b battle_nmi_scratch_3
.L2:
    lda.l dance_names,x
    jsr.w BattleGfxRowTextPutTile
    inx
    dec.b battle_nmi_scratch_11
    bne .L2
    rts
endif

if !JP == 0
; @routine C1:6625 BattleGfxListMonsterName
; WHAT IT DOES: Writes the name of a monster and a blank into a list line, or eleven blanks for none.
; HOW: The number comes from the list text; names are ten letters each at CF:C050.
; WAITS: no.
; Entry: a, high byte the tiles' attributes; y, place in the line. Exit: both moved on.
    %at($C16625, $C16625)
BattleGfxListMonsterName:
    jsr.w BattleGfxRowTextStep
    lda.b (row_text_pointer)
    sta.b battle_nmi_scratch_1
    cmp.b #$FF
    bne .L1
    lda.b #$0B
    jmp.w BattleGfxListBlanks
.L1:
    lda.b #$0A
    sta.b battle_nmi_scratch_2
    sta.b battle_nmi_scratch_11
    jsr.w BattleGfxMultiplyBytesByShifts
    ldx.b battle_nmi_scratch_3
.L2:
    lda.l monster_names,x
    jsr.w BattleGfxRowTextPutTile
    inx
    dec.b battle_nmi_scratch_11
    bne .L2
    lda.b #$FF
    jsr.w BattleGfxRowTextPutTile
    rts
endif

if !JP == 0
; @routine C1:6652 BattleGfxListLoreName
; WHAT IT DOES: Writes the name of a lore into a list line, or ten blanks for none.
; HOW: The number comes from the list text; names are ten letters each at E6:F9FD.
; WAITS: no.
; Entry: a, high byte the tiles' attributes; y, place in the line. Exit: both moved on.
    %at($C16652, $C16652)
BattleGfxListLoreName:
    jsr.w BattleGfxRowTextStep
    lda.b (row_text_pointer)
    sta.b battle_nmi_scratch_1
    cmp.b #$FF
    bne .L1
    lda.b #$0A
    jmp.w BattleGfxListBlanks
.L1:
    lda.b #$0A
    sta.b battle_nmi_scratch_2
    sta.b battle_nmi_scratch_11
    jsr.w BattleGfxMultiplyBytesByShifts
    ldx.b battle_nmi_scratch_3
.L2:
    lda.l lore_names,x
    jsr.w BattleGfxRowTextPutTile
    inx
    dec.b battle_nmi_scratch_11
    bne .L2
    rts
endif

; @routine C1:667A BattleGfxListEsperName
; WHAT IT DOES: Writes a name of eight letters into a list line, or eight blanks for
; none: an esper in the US version, a dance in the Japanese one, where this place in the
; code belongs to the text code of the dances.
; HOW: The number comes from the list text; the names are at E6:F6E1 (US) or ED:7C51 (JP).
; WAITS: no.
; Entry: a, high byte the tiles' attributes; y, place in the line. Exit: both moved on.
    %at($C1667A, $C16601)
BattleGfxListEsperName:
    jsr.w BattleGfxRowTextStep
    lda.b (row_text_pointer)
    sta.b battle_nmi_scratch_1
    cmp.b #$FF
    bne .L1
    lda.b #$08
    jmp.w BattleGfxListBlanks
.L1:
    lda.b #$08
    sta.b battle_nmi_scratch_2
if !JP == 0
    sta.b battle_nmi_scratch_11
    jsr.w BattleGfxMultiplyBytesByShifts
    ldx.b battle_nmi_scratch_3
.L2:
    lda.l esper_names,x
    jsr.w BattleGfxRowTextPutTile
    inx
    dec.b battle_nmi_scratch_11
    bne .L2
    rts
else
    sta.b battle_nmi_scratch_11
    jsr.w BattleGfxMultiplyBytesByShifts
    ldx.b battle_nmi_scratch_3
.J1:
    lda.l item_text_offsets+433,x
    jsr.w BattleGfxRowTextPutKana
    inx
    dec.b battle_nmi_scratch_11
    bne .J1
    rts
endif

if !JP
; @routine_jp C1:6629 BattleGfxListMonsterNameJp
; WHAT IT DOES: Writes the name of a monster into a list line, or eight blanks for none.
; HOW: The number comes from the list text; names are eight letters each at CF:C800.
; WAITS: no.
; Entry: a, high byte the tiles' attributes; y, place in the line. Exit: both moved on.
    %at($C16629, $C16629)
BattleGfxListMonsterNameJp:
    jsr.w BattleGfxRowTextStep
    lda.b (row_text_pointer)
    sta.b battle_nmi_scratch_1
    cmp.b #$FF
    bne .J1
    lda.b #$08
    jmp.w BattleGfxListBlanks
.J1:
    lda.b #$08
    sta.b battle_nmi_scratch_2
    sta.b battle_nmi_scratch_11
    jsr.w BattleGfxMultiplyBytesByShifts
    ldx.b battle_nmi_scratch_3
.J2:
    lda.l monster_names,x
    jsr.w BattleGfxRowTextPutKana
    inx
    dec.b battle_nmi_scratch_11
    bne .J2
    rts
endif

if !JP
; @routine_jp C1:6651 BattleGfxListLoreNameJp
; WHAT IT DOES: Writes the name of a lore into a list line, or eight blanks for none.
; HOW: The number comes from the list text; names are eight letters each at ED:77B6.
; WAITS: no.
; Entry: a, high byte the tiles' attributes; y, place in the line. Exit: both moved on.
    %at($C16651, $C16651)
BattleGfxListLoreNameJp:
    jsr.w BattleGfxRowTextStep
    lda.b (row_text_pointer)
    sta.b battle_nmi_scratch_1
    cmp.b #$FF
    bne .J1
    lda.b #$08
    jmp.w BattleGfxListBlanks
.J1:
    lda.b #$08
    sta.b battle_nmi_scratch_2
    sta.b battle_nmi_scratch_11
    jsr.w BattleGfxMultiplyBytesByShifts
    ldx.b battle_nmi_scratch_3
.J2:
    lda.l lore_names_jp,x
    jsr.w BattleGfxRowTextPutKana
    inx
    dec.b battle_nmi_scratch_11
    bne .J2
    rts
endif

if !JP
; @routine_jp C1:6679 BattleGfxListEsperNameJp
; WHAT IT DOES: Writes the name of an esper into a list line, or eight blanks for none.
; HOW: The number comes from the list text; names are eight letters each at ED:750E.
; WAITS: no.
; Entry: a, high byte the tiles' attributes; y, place in the line. Exit: both moved on.
    %at($C16679, $C16679)
BattleGfxListEsperNameJp:
    jsr.w BattleGfxRowTextStep
    lda.b (row_text_pointer)
    sta.b battle_nmi_scratch_1
    cmp.b #$FF
    bne .J1
    lda.b #$08
    jmp.w BattleGfxListBlanks
.J1:
    lda.b #$08
    sta.b battle_nmi_scratch_2
    sta.b battle_nmi_scratch_11
    jsr.w BattleGfxMultiplyBytesByShifts
    ldx.b battle_nmi_scratch_3
.J2:
    lda.l esper_names,x
    jsr.w BattleGfxRowTextPutKana
    inx
    dec.b battle_nmi_scratch_11
    bne .J2
    rts
endif

; @routine C1:66A2 BattleGfxListBlanks
; WHAT IT DOES: Writes blanks into a list line.
; HOW: Tile $FF as many times as asked, counted down in $40 (0 would be 256).
; WAITS: no.
; Entry: a, low byte how many, high byte the tiles' attributes; y, place in the line.
; Exit: both moved on.
    %at($C166A2, $C166A1)
BattleGfxListBlanks:
    sta.b battle_nmi_scratch_11
.L1:
    lda.b #$FF
    jsr.w BattleGfxRowTextPutTile
    dec.b battle_nmi_scratch_11
    bne .L1
    rts
