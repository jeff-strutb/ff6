; The battle menu's lists on screen, one frame of each: spells, the esper above them, lores,
; rages, dances, Magitek attacks, things to throw and tools.

; @routine C1:8142 BattleGfxSpellList
; WHAT IT DOES: One frame of the spell list, for one spell or for two in a turn.
; HOW: Up from the first row leads to the esper, if the member has one that may be called and
; this is not the list for two spells. The entry's bit 7 at $2093 bars a spell. A spell that is
; aimed at the party goes through one more menu state before the target cursor. $6178 is what
; the spell costs, for the number on screen.
; WAITS: no.
; Entry: the carry is handed back if the menu closes; the high byte of A goes into indexes.
; Exit: A the last value stored.
    %at($C18142, $C180DE)
BattleGfxSpellList:
    stz.w scroll_mark_shown
    stz.w hand_cursors
    lda.w menu_close_asked
    beq .L1
    lda.b #$14
    sta.w menu_steps
    rts
.L1:
    ldy.w menu_member
    lda.w spell_list_column,y
    sta.b battle_nmi_scratch_6
    lda.w spell_list_row,y
    sta.b battle_nmi_scratch_6+1
    lda.w spell_list_top,y
    sta.b battle_nmi_scratch_7
if !JP == 0
    lda.b #$01
else
    lda.b #$02
endif
    sta.b battle_nmi_scratch_7+1
    jsr.w BattleGfxMoveListCursor
    lda.b battle_nmi_scratch_9
    beq .L4
    bmi .L2
    lda.w spell_list_top,y
if !JP == 0
    cmp.b #$17
else
    cmp.b #$0E
endif
    beq .L5
    inc a
    sta.w spell_list_top,y
    inc.b sound_hand_moves_asked
    jsr.w BattleGfxScrollSpellsDown
    bra .L4
.L2:
    lda.w spell_list_top,y
    bne .L3
    inc.b sound_hand_moves_asked
    lda.w two_targets_wanted
    bne .L4
    jsr.w BattleGfxEsperBarred
    bcs .L4
    jmp.w BattleGfxOpenEsper
.L3:
    dec a
    sta.w spell_list_top,y
    inc.b sound_hand_moves_asked
    jsr.w BattleGfxScrollSpellsUp
.L4:
    lda.b battle_nmi_scratch_6
    sta.w spell_list_column,y
    lda.b battle_nmi_scratch_6+1
    sta.w spell_list_row,y
.L5:
    lda.b battle_pad_repeating
    bpl .L10
    jsr.w BattleGfxPlaceOfSpell
if !JP == 0
    lda.w spell_entries+1,x
else
    lda.w jp_spell_entries+1,x
endif
    bmi .L9
    inc.b sound_chosen_asked
    jsr.w BattleGfxCommandRecord
    lda.w two_targets_wanted
    beq .L6
    lda.b #$17
    bra .L7
.L6:
    lda.b #$02
.L7:
    sta.w command_records+1,y
    jsr.w BattleGfxPlaceOfSpell
if !JP == 0
    lda.w spell_entries,x
else
    lda.w jp_spell_entries,x
endif
    sta.w chosen_action
    lda.b #$01
    sta.w target_list_behind
if !JP == 0
    lda.w spell_entries+2,x
else
    lda.w spell_entries-214,x
endif
    sta.w targeting_flags
    and.b #$40
    bne .L8
    jmp.w BattleGfxStepOpenTargetNames
.L8:
    jmp.w BattleGfxOpenTargets
.L9:
    inc.b sound_refused_asked
.L10:
    lda.b battle_pad_new+1
    bpl .L11
    inc.b sound_chosen_asked
    jmp.w BattleGfxStepCloseSpells
.L11:
    jsr.w BattleGfxPlaceOfSpell
if !JP == 0
    lda.w spell_entries+3,x
else
    lda.w spell_entries-213,x
endif
    sta.w cost_shown
if !JP == 0
    lda.b #$17
else
    lda.b #$0E
endif
    sta.b battle_nmi_scratch_6
    ldx.w #ver($0190,$0292)
    stx.b battle_nmi_scratch_2
    lda.w spell_list_top,y
    jsr.w BattleGfxPlaceListBar
    lda.w spell_list_column,y
    tax
    lda.l spell_hand_columns,x
    sta.w menu_hand_x
    lda.w spell_list_row,y
    tax
    lda.l list_hand_rows,x
    sta.w menu_hand_y
    inc.w hand_cursors
    rts

; @routine C1:82B0 BattleGfxEsperWindow
; WHAT IT DOES: One frame of the esper's own row above the spell list.
; HOW: Down or right leads back to the spells, right to the first column. A files the Summon
; command with the esper and goes to the target cursor.
; WAITS: no.
; Entry: the carry is handed back if nothing is done; the high byte of A goes into indexes.
; Exit: A the last value stored.
    %at($C182B0, $C18248)
BattleGfxEsperWindow:
    stz.w hand_cursors
    lda.w menu_close_asked
    beq .L1
    lda.b #$15
    sta.w menu_steps
    rts
.L1:
    lda.b battle_pad_repeating+1
    and.b #$05
    beq .L3
    inc.b sound_hand_moves_asked
    and.b #$01
    beq .L2
    ldx.w menu_member
    stz.w spell_list_column,x
.L2:
    jmp.w BattleGfxStepCloseEsper
.L3:
    lda.b battle_pad_repeating
    bpl .L5
    jsr.w BattleGfxEsperBarred
    bcs .L4
    inc.b sound_chosen_asked
    jsr.w BattleGfxCommandRecord
    lda.b #$19
    sta.w command_records+1,y
    lda.w member_spell_lists,x
    sta.w chosen_action
    lda.w member_spell_lists+2,x
    sta.w targeting_flags
    jmp.w BattleGfxOpenTargets
.L4:
    inc.b sound_refused_asked
.L5:
    lda.b #$38
    sta.w menu_hand_x
    lda.b #$A8
    sta.w menu_hand_y
    inc.w hand_cursors
    rts

; @routine C1:8305 BattleGfxLoreList
; WHAT IT DOES: One frame of the Lore list.
; HOW: One column in the US version, two in the Japanese one. Choosing makes the cursor's sound,
; not the one of a choice as in the other lists. $6178 is what the lore costs. The scroll mark
; takes 8 for the last top row, which is right only for the Japanese list; the US one goes to 20.
; WAITS: no.
; Entry: the carry is handed back if the menu closes; the high byte of A goes into indexes.
; Exit: A the last value stored.
    %at($C18305, $C1829D)
BattleGfxLoreList:
    stz.w hand_cursors
    stz.w scroll_mark_shown
    lda.w menu_close_asked
    beq .L1
    lda.b #$1A
    sta.w menu_steps
    rts
.L1:
    ldy.w menu_member
if !JP == 0
    stz.b battle_nmi_scratch_6
else
    lda.w lore_list_column,y
    sta.b battle_nmi_scratch_6
endif
    lda.w lore_list_row,y
    sta.b battle_nmi_scratch_6+1
    lda.w lore_list_top,y
    sta.b battle_nmi_scratch_7
if !JP == 0
    stz.b battle_nmi_scratch_7+1
else
    lda.b #$01
    sta.b battle_nmi_scratch_7+1
endif
    jsr.w BattleGfxMoveListCursor
    lda.b battle_nmi_scratch_9
    beq .L3
    bmi .L2
    lda.w lore_list_top,y
if !JP == 0
    cmp.b #$14
else
    cmp.b #$08
endif
    beq .L4
    inc a
    sta.w lore_list_top,y
    inc.b sound_hand_moves_asked
    jsr.w BattleGfxScrollLoresDown
    bra .L3
.L2:
    lda.w lore_list_top,y
    beq .L4
    dec a
    sta.w lore_list_top,y
    inc.b sound_hand_moves_asked
    jsr.w BattleGfxScrollLoresUp
.L3:
    lda.b battle_nmi_scratch_6
    sta.w lore_list_column,y
    lda.b battle_nmi_scratch_6+1
    sta.w lore_list_row,y
.L4:
    lda.b battle_pad_repeating
    bpl .L6
    jsr.w BattleGfxPlaceOfLore
    lda.w lore_entries+1,x
    bmi .L5
    inc.b sound_hand_moves_asked
    lda.w lore_entries,x
    sta.w chosen_action
    lda.w lore_entries+2,x
    sta.w targeting_flags
    jmp.w BattleGfxOpenTargets
.L5:
    inc.b sound_refused_asked
.L6:
    lda.b battle_pad_new+1
    bpl .L7
    inc.b sound_chosen_asked
    jsr.w BattleGfxStepCloseLore
    rts
.L7:
    jsr.w BattleGfxPlaceOfLore
    lda.w lore_entries+3,x
    sta.w cost_shown
    lda.b #$08
    sta.b battle_nmi_scratch_6
    ldx.w #ver($01CD,$0480)
    stx.b battle_nmi_scratch_2
    lda.w lore_list_top,y
    jsr.w BattleGfxPlaceListBar
if !JP == 0
    tdc
else
    lda.w lore_list_column,y
endif
    tax
    lda.l lore_hand_columns,x
    sta.w menu_hand_x
    lda.w lore_list_row,y
    tax
    lda.l list_hand_rows,x
    sta.w menu_hand_y
    inc.w hand_cursors
    rts

; @routine C1:84C3 BattleGfxRageList
; WHAT IT DOES: One frame of the Rage list.
; HOW: Two columns, 128 rows. An entry of $FF is empty and refused. The rage is aimed at the one
; who acts.
; WAITS: no.
; Entry: the carry is handed back if the menu closes; the high byte of A goes into indexes.
; Exit: A the last value stored.
    %at($C184C3, $C1846F)
BattleGfxRageList:
    stz.w hand_cursors
    stz.w scroll_mark_shown
    lda.w menu_close_asked
    beq .L1
    lda.b #$1D
    sta.w menu_steps
    rts
.L1:
    ldy.w menu_member
    lda.w rage_list_column,y
    sta.b battle_nmi_scratch_6
    lda.w rage_list_row,y
    sta.b battle_nmi_scratch_6+1
    lda.w rage_list_top,y
    sta.b battle_nmi_scratch_7
    lda.b #$01
    sta.b battle_nmi_scratch_7+1
    jsr.w BattleGfxMoveListCursor
    lda.b battle_nmi_scratch_9
    beq .L3
    bmi .L2
    lda.w rage_list_top,y
    cmp.b #$7C
    beq .L4
    inc a
    sta.w rage_list_top,y
    inc.b sound_hand_moves_asked
    jsr.w BattleGfxScrollRagesDown
    bra .L3
.L2:
    lda.w rage_list_top,y
    beq .L4
    dec a
    sta.w rage_list_top,y
    inc.b sound_hand_moves_asked
    jsr.w BattleGfxScrollRagesUp
.L3:
    lda.b battle_nmi_scratch_6
    sta.w rage_list_column,y
    lda.b battle_nmi_scratch_6+1
    sta.w rage_list_row,y
.L4:
    lda.b battle_pad_new+1
    bpl .L5
    inc.b sound_chosen_asked
    jsr.w BattleGfxStepCloseRage
    rts
.L5:
    lda.b battle_pad_repeating
    bpl .L7
    jsr.w BattleGfxPlaceOfRage
    lda.w rage_list,x
    cmp.b #$FF
    beq .L6
    inc.b sound_chosen_asked
    lda.w rage_list,x
    sta.w chosen_action
    lda.b #$02
    sta.w targeting_flags
    jmp.w BattleGfxOpenTargets
.L6:
    inc.b sound_refused_asked
.L7:
    lda.b #$7C
    sta.b battle_nmi_scratch_6
    ldx.w #$004B
    stx.b battle_nmi_scratch_2
    lda.w rage_list_top,y
    jsr.w BattleGfxPlaceListBar
    lda.w rage_list_column,y
    tax
    lda.l rage_hand_columns,x
    sta.w menu_hand_x
    lda.w rage_list_row,y
    tax
    lda.l list_hand_rows,x
    sta.w menu_hand_y
    inc.w hand_cursors
    rts

; @routine C1:85B1 BattleGfxDanceList
; WHAT IT DOES: One frame of the Dance list.
; HOW: Closes if the menu is asked to, else goes on into C1:85C2 for the member whose menu it is.
; WAITS: no.
; Entry: the carry is handed back if the menu closes; the high byte of A is passed on.
; Exit: A and the carry as C1:85C2.
    %at($C185B1, $C1855D)
BattleGfxDanceList:
    stz.w hand_cursors
    lda.w menu_close_asked
    beq .L1
    lda.b #$20
    sta.w menu_steps
    rts
.L1:
    ldy.w menu_member

; @routine C1:85C2 BattleGfxDanceListFrame
; WHAT IT DOES: Moves the cursor of the Dance list, takes a dance or leaves.
; HOW: Two columns, four rows, no scrolling: a move out of the window is dropped. Bit 7 of an
; entry marks a dance not learned. The dance is aimed at the one who acts.
; WAITS: no.
; Entry: Y the member; the high byte of A goes into indexes. Exit: A the last value
; stored, or as the window that opens leaves it.
    %at($C185C2, $C1856E)
BattleGfxDanceListFrame:
    lda.w dance_list_column,y
    sta.b battle_nmi_scratch_6
    lda.w dance_list_row,y
    sta.b battle_nmi_scratch_6+1
    stz.b battle_nmi_scratch_7
    lda.b #$01
    sta.b battle_nmi_scratch_7+1
    jsr.w BattleGfxMoveListCursor
    lda.b battle_nmi_scratch_9
    bne .L1
    lda.b battle_nmi_scratch_6
    sta.w dance_list_column,y
    lda.b battle_nmi_scratch_6+1
    sta.w dance_list_row,y
.L1:
    lda.b battle_pad_new+1
    bpl .L2
    inc.b sound_chosen_asked
    jsr.w BattleGfxStepCloseDance
    rts
.L2:
    lda.b battle_pad_repeating
    bpl .L4
    jsr.w BattleGfxPlaceOfDance
    lda.w dance_list,x
    bmi .L3
    inc.b sound_chosen_asked
    sta.w chosen_action
    lda.b #$02
    sta.w targeting_flags
    jmp.w BattleGfxOpenTargets
.L3:
    inc.b sound_refused_asked
.L4:
    lda.w dance_list_column,y
    tax
if !JP == 0
    lda.l item_menu_columns,x
else
    lda.l rage_hand_columns,x
endif
    sta.w menu_hand_x
    lda.w dance_list_row,y
    tax
    lda.l list_hand_rows,x
    sta.w menu_hand_y
    inc.w hand_cursors
    rts

; @routine C1:8622 BattleGfxMagitekList
; WHAT IT DOES: One frame of the list of Magitek attacks.
; HOW: Two columns, four rows, no scrolling. The byte at $2EAE of the member's 32 says who it is:
; character 0 has the full list at C1:9109, everybody else the short one at C1:9111, where bit 7
; marks a gap. The targeting comes from C1:9101.
; WAITS: no.
; Entry: the carry is handed back if the menu closes; the high byte of A goes into indexes.
; Exit: A the last value stored.
    %at($C18622, $C185CE)
BattleGfxMagitekList:
    stz.w hand_cursors
    lda.w menu_close_asked
    beq .L1
    lda.b #$29
    sta.w menu_steps
    rts
.L1:
    ldy.w menu_member
    lda.w magitek_list_column,y
    sta.b battle_nmi_scratch_6
    lda.w magitek_list_row,y
    sta.b battle_nmi_scratch_6+1
    stz.b battle_nmi_scratch_7
    lda.b #$01
    sta.b battle_nmi_scratch_7+1
    jsr.w BattleGfxMoveListCursor
    lda.b battle_nmi_scratch_9
    bne .L2
    lda.b battle_nmi_scratch_6
    sta.w magitek_list_column,y
    lda.b battle_nmi_scratch_6+1
    sta.w magitek_list_row,y
.L2:
    lda.b battle_pad_new+1
    bpl .L3
    inc.b sound_chosen_asked
    jsr.w BattleGfxStepCloseMagitek
    rts
.L3:
    sty.b battle_nmi_scratch_6
    lda.b battle_pad_repeating
    bpl .L7
    jsr.w BattleGfxPlaceOfMagitek
    lda.w menu_member
    asl a
    asl a
    asl a
    asl a
    asl a
    tay
    lda.w party_display_records,y
    bne .L4
    lda.l magitek_attacks_full,x
    bmi .L6
    bra .L5
.L4:
    lda.l magitek_attacks_short,x
    bmi .L6
.L5:
    inc.b sound_chosen_asked
    sta.w chosen_action
    ldy.b battle_nmi_scratch_6
    lda.l magitek_targeting,x
    sta.w targeting_flags
    jmp.w BattleGfxOpenTargets
.L6:
    inc.b sound_refused_asked
.L7:
    ldy.b battle_nmi_scratch_6
    lda.w magitek_list_column,y
    tax
    lda.l rage_hand_columns,x
    sta.w menu_hand_x
    lda.w magitek_list_row,y
    tax
    lda.l list_hand_rows,x
    sta.w menu_hand_y
    inc.w hand_cursors
    rts

; @routine C1:86B2 BattleGfxThrowList
; WHAT IT DOES: One frame of the list of things to throw.
; HOW: One column in the US version, two in the Japanese one, 255 and 256
; places. An entry of $FF is empty and refused, with the choice's sound asked for as well.
; WAITS: no.
; Entry: the carry is handed back if the menu closes; the high byte of A goes into indexes.
; Exit: A the last value stored.
    %at($C186B2, $C1865E)
BattleGfxThrowList:
    stz.w hand_cursors
    stz.w scroll_mark_shown
    lda.w menu_close_asked
    beq .L1
    lda.b #$2C
    sta.w menu_steps
    rts
.L1:
    ldy.w menu_member
if !JP == 0
    stz.b battle_nmi_scratch_6
else
    lda.w throw_list_column,y
    sta.b battle_nmi_scratch_6
endif
    lda.w throw_list_row,y
    sta.b battle_nmi_scratch_6+1
    lda.w throw_list_top,y
    sta.b battle_nmi_scratch_7
if !JP == 0
    tdc
else
    lda.b #$01
endif
    sta.b battle_nmi_scratch_7+1
    jsr.w BattleGfxMoveListCursor
    lda.b battle_nmi_scratch_9
    beq .L3
    bmi .L2
    lda.w throw_list_top,y
if !JP == 0
    cmp.b #$FB
else
    cmp.b #$7C
endif
    beq .L4
    inc a
    sta.w throw_list_top,y
    inc.b sound_hand_moves_asked
    jsr.w BattleGfxScrollThrowDown
    bra .L3
.L2:
    lda.w throw_list_top,y
    beq .L4
    dec a
    sta.w throw_list_top,y
    inc.b sound_hand_moves_asked
    jsr.w BattleGfxScrollThrowUp
.L3:
    lda.b battle_nmi_scratch_6
    sta.w throw_list_column,y
    lda.b battle_nmi_scratch_6+1
    sta.w throw_list_row,y
.L4:
    lda.b battle_pad_repeating
    bpl .L6
    inc.b sound_chosen_asked
    jsr.w BattleGfxPlaceOfThrow
    lda.w picked_items,x
    cmp.b #$FF
    bne .L5
    inc.b sound_refused_asked
    bra .L6
.L5:
    sta.w chosen_action
    lda.w picked_items+2,x
    sta.w targeting_flags
    jmp.w BattleGfxOpenTargets
.L6:
    lda.b battle_pad_new+1
if !JP == 0
    bpl .L7
else
    bpl .J1
endif
    inc.b sound_chosen_asked
    jsr.w BattleGfxStepCloseThrow
    rts
if !JP == 0
.L7:
    lda.b #$FB
else
.J1:
    lda.b #$7C
endif
    sta.b battle_nmi_scratch_6
    ldx.w #ver($0025,$004B)
    stx.b battle_nmi_scratch_2
    lda.w throw_list_top,y
    jsr.w BattleGfxPlaceListBar
if !JP == 0
    tdc
else
    lda.w throw_list_column,y
endif
    tax
    lda.l item_menu_columns,x
    sta.w menu_hand_x
    lda.w throw_list_row,y
    tax
    lda.l list_hand_rows,x
    sta.w menu_hand_y
    inc.w hand_cursors
    rts

; @routine C1:879A BattleGfxToolList
; WHAT IT DOES: One frame of the list of tools.
; HOW: Two columns, four rows, which hold all eight tools. The code to scroll is there, but the
; top row is 0 and it does nothing then, in either direction. No scroll mark is drawn. An entry of
; $FF is empty and refused, with the choice's sound asked for as well.
; WAITS: no.
; Entry: the carry is handed back if the menu closes; the high byte of A goes into indexes.
; Exit: A the last value stored.
    %at($C1879A, $C1874C)
BattleGfxToolList:
    stz.w hand_cursors
    stz.w scroll_mark_shown
    lda.w menu_close_asked
    beq .L1
    lda.b #$2F
    sta.w menu_steps
    rts
.L1:
    ldy.w menu_member
    lda.w tool_list_column,y
    sta.b battle_nmi_scratch_6
    lda.w tool_list_row,y
    sta.b battle_nmi_scratch_6+1
    lda.w tools_list_top,y
    sta.b battle_nmi_scratch_7
    lda.b #$01
    sta.b battle_nmi_scratch_7+1
    jsr.w BattleGfxMoveListCursor
    lda.b battle_nmi_scratch_9
    beq .L3
    bmi .L2
    lda.w tools_list_top,y
    beq .L4
    inc a
    sta.w tools_list_top,y
    inc.b sound_hand_moves_asked
    jsr.w BattleGfxShortListDown
    bra .L3
.L2:
    lda.w tools_list_top,y
    beq .L4
    dec a
    sta.w tools_list_top,y
    inc.b sound_hand_moves_asked
    jsr.w BattleGfxShortListUp
.L3:
    lda.b battle_nmi_scratch_6
    sta.w tool_list_column,y
    lda.b battle_nmi_scratch_6+1
    sta.w tool_list_row,y
.L4:
    lda.b battle_pad_repeating
    bpl .L6
    inc.b sound_chosen_asked
    jsr.w BattleGfxPlaceOfTool
    lda.w picked_items,x
    cmp.b #$FF
    bne .L5
    inc.b sound_refused_asked
    bra .L6
.L5:
    lda.w picked_items,x
    sta.w chosen_action
    lda.w picked_items+2,x
    sta.w targeting_flags
    jmp.w BattleGfxOpenTargets
.L6:
    lda.b battle_pad_new+1
    bpl .L7
    inc.b sound_chosen_asked
    jsr.w BattleGfxStepCloseTools
    rts
.L7:
    lda.w tool_list_column,y
    tax
    lda.l tools_hand_columns,x
    sta.w menu_hand_x
    lda.w tool_list_row,y
    tax
    lda.l list_hand_rows,x
    sta.w menu_hand_y
    inc.w hand_cursors
    rts
