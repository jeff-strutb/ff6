; Where the cursors of the battle menus were, kept from one battle to the next.
; 
; In battle they are at $890F: 23 bytes for each of the four members, the members' bytes side
; by side, and the four numbers of the characters after them. The copy at $0280 is the same with
; four check bytes at its end, which make each member's column add up to 0.

; @routine C2:B60D BattleGfxSaveCursors
; WHAT IT DOES: Keeps the menu cursors of all four members for the next battle.
; HOW: One member at a time: the check byte, then the column.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C2B60D, $C2B5AD)
BattleGfxSaveCursors:
    ldx.w #$0280
    stx.b display_scratch_1
    ldx.w #ver($890F,$88DF)
    stx.b display_scratch_3
.L1:
    jsr.w BattleGfxCheckByteToSaved
    jsr.w BattleGfxCopyCursorColumn
    ldx.b display_scratch_1
    inx
    stx.b display_scratch_1
    ldx.b display_scratch_3
    inx
    stx.b display_scratch_3
    cpx.w #ver($8913,$88E3)
    bne .L1
    rtl

; @routine C2:B62D BattleGfxCheckByteToSaved
; WHAT IT DOES: Writes the check byte of a member's saved cursors.
; HOW: The negative of the sum of the 24 bytes at $14, to the row after them at $10.
; WAITS: no.
; Entry: $14 the member's column in battle, $10 the one it is kept in. Exit: nothing.
    %at($C2B62D, $C2B5CD)
BattleGfxCheckByteToSaved:
    tdc
    tay
.L1:
    clc
    adc.b (display_scratch_3),y
    iny
    iny
    iny
    iny
    cpy.w #$0060
    bne .L1
    eor.b #$FF
    inc a
    sta.b (display_scratch_1),y
    rts

; @routine C2:B641 BattleGfxCopyCursorColumn
; WHAT IT DOES: Copies a member's cursors to where they are kept.
; HOW: 24 bytes, four apart.
; WAITS: no.
; Entry: $14 the member's column in battle, $10 the one it is kept in. Exit: nothing.
    %at($C2B641, $C2B5E1)
BattleGfxCopyCursorColumn:
    ldy.w #$0000
.L1:
    lda.b (display_scratch_3),y
    sta.b (display_scratch_1),y
    iny
    iny
    iny
    iny
    cpy.w #$0060
    bne .L1
    rts

; @routine C2:B652 BattleGfxRestoreCursors
; WHAT IT DOES: Brings back the menu cursors at the start of a battle.
; HOW: Notes which characters are there, from $2EC6 and on, clears any kept column whose
; check byte is wrong, then looks for each character among the kept ones, so that he may
; stand at another place now.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C2B652, $C2B5F2)
BattleGfxRestoreCursors:
    lda.w member_character
    sta.w cursor_characters
    lda.w party_display_records+56
    sta.w cursor_characters+1
    lda.w party_display_records+88
    sta.w cursor_characters+2
    lda.w party_display_records+120
    sta.w cursor_characters+3
    ldx.w #$0280
    stx.b display_scratch_1
    ldx.w #ver($890F,$88DF)
    stx.b display_scratch_3
.L1:
    jsr.w BattleGfxSavedCursorsWrong
    bcc .L2
    jsr.w BattleGfxClearSavedCursors
.L2:
    ldx.b display_scratch_1
    inx
    stx.b display_scratch_1
    ldx.b display_scratch_3
    inx
    stx.b display_scratch_3
    cpx.w #ver($8913,$88E3)
    bne .L1
    tdc
    tax
.L3:
    lda.w cursor_characters,x
    jsr.w BattleGfxCursorsOfCharacter
    inx
    cpx.w #$0004
    bne .L3
    rtl

; @routine C2:B69A BattleGfxCursorsOfCharacter
; WHAT IT DOES: Gives a member the cursors that were kept for his character.
; HOW: Looks for the number in the four at $02DC and copies that column's 23 bytes. Nothing
; is done if the number is not there.
; WAITS: no.
; Entry: a the character's number, x the member. Exit: nothing. X is kept.
    %at($C2B69A, $C2B63A)
BattleGfxCursorsOfCharacter:
    phx
    sta.b display_scratch_5
    tdc
    tay
.L1:
    lda.w saved_cursor_characters,y
    cmp.b display_scratch_5
    beq .L2
    iny
    cpy.w #$0004
    bne .L1
    bra .L4
.L2:
    lda.b #$17
    sta.b display_scratch_6
.L3:
    lda.w saved_menu_cursors,y
    sta.w command_cursor,x
    iny
    iny
    iny
    iny
    inx
    inx
    inx
    inx
    dec.b display_scratch_6
    bne .L3
.L4:
    plx
    rts

; @routine C2:B6C6 BattleGfxClearSavedCursors
; WHAT IT DOES: Empties a column of the kept cursors.
; HOW: The cursors become 0, the character's number and the check byte $FF.
; WAITS: no.
; Entry: $10 the column. Exit: nothing.
    %at($C2B6C6, $C2B666)
BattleGfxClearSavedCursors:
    tdc
    tay
.L1:
    sta.b (display_scratch_1),y
    iny
    iny
    iny
    iny
    cpy.w #$005C
    bne .L1
    lda.b #$FF
    sta.b (display_scratch_1),y
    iny
    iny
    iny
    iny
    sta.b (display_scratch_1),y
    rts

; @routine C2:B6DE BattleGfxSavedCursorsWrong
; WHAT IT DOES: Tells whether a column of the kept cursors is damaged.
; HOW: Works out the check byte again and compares.
; WAITS: no.
; Entry: $10 the column. Exit: true if it is wrong.
    %at($C2B6DE, $C2B67E)
BattleGfxSavedCursorsWrong:
    tdc
    tay
.L1:
    clc
    adc.b (display_scratch_1),y
    iny
    iny
    iny
    iny
    cpy.w #$0060
    bne .L1
    eor.b #$FF
    inc a
    cmp.b (display_scratch_1),y
    beq .L2
    sec
    rts
.L2:
    clc
    rts
