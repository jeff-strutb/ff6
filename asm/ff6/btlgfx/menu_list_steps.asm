; The cursor in the battle menu's lists, and the lists' scrolling by a row.

; @routine C1:80D8 BattleGfxMoveListCursor
; WHAT IT DOES: Moves the cursor of a list by the pad, and says when the list must scroll.
; HOW: Four rows, and as many columns as the list has. Left from the first column goes to the
; last one of the row above, right from the last to the first one of the row below. Only one
; direction at a time counts. $0094 asks for the cursor's sound. The place before the move is
; kept in $003A, which nothing here uses.
; WAITS: no.
; Entry: $0036 the column, $0037 the row, $0039 the last column; the carry comes back if the pad
; is untouched.
; Exit: $0036 and $0037 the new place. $003C 0 for no scrolling, 1 for down, $FF for up, $BF for up
; by going left. The carry is that of the last compare.
    %at($C180D8, $C18074)
BattleGfxMoveListCursor:
    ldx.b battle_nmi_scratch_6
    stx.b battle_nmi_scratch_8
    stz.b battle_nmi_scratch_9
    lda.b battle_pad_repeating+1
    and.b #$0F
    beq .L9
    cmp.b #$08
    bne .L1
    lda.b battle_nmi_scratch_6+1
    beq .L7
    inc.b sound_hand_moves_asked
    dec.b battle_nmi_scratch_6+1
    rts
.L1:
    cmp.b #$04
    bne .L2
    lda.b battle_nmi_scratch_6+1
    cmp.b #$03
    beq .L8
    inc.b sound_hand_moves_asked
    inc.b battle_nmi_scratch_6+1
    rts
.L2:
    cmp.b #$02
    bne .L4
    lda.b battle_nmi_scratch_6
    bne .L3
    lda.b battle_nmi_scratch_7+1
    sta.b battle_nmi_scratch_6
    lda.b battle_nmi_scratch_6+1
    beq .L6
    inc.b sound_hand_moves_asked
    dec.b battle_nmi_scratch_6+1
    rts
.L3:
    inc.b sound_hand_moves_asked
    dec.b battle_nmi_scratch_6
    rts
.L4:
    cmp.b #$01
    bne .L9
    lda.b battle_nmi_scratch_6
    cmp.b battle_nmi_scratch_7+1
    bne .L5
    stz.b battle_nmi_scratch_6
    lda.b battle_nmi_scratch_6+1
    cmp.b #$03
    beq .L8
    inc.b sound_hand_moves_asked
    inc.b battle_nmi_scratch_6+1
    rts
.L5:
    inc.b sound_hand_moves_asked
    inc.b battle_nmi_scratch_6
    rts
.L6:
    lda.b #$BF
    sta.b battle_nmi_scratch_9
    rts
.L7:
    dec.b battle_nmi_scratch_9
    rts
.L8:
    inc.b battle_nmi_scratch_9
    rts
.L9:
    rts

; @routine C1:8225 BattleGfxScrollSpellsDown
; WHAT IT DOES: Scrolls the spell list down by a row.
; HOW: See the head of this file. The two versions draw their rows with routines of their own,
; of two spells and of three.
; WAITS: no.
; Entry: A the new top row. Exit: A the state stored last, its high byte that of the drawing.
    %at($C18225, $C181C1)
BattleGfxScrollSpellsDown:
    clc
    adc.b #$03
if !JP == 0
    jsr.w BattleGfxDrawSpellRow
else
    jsr.w BattleGfxDrawSpellTripleRow
endif
    lda.b #$17
    sta.w menu_steps
    jsr.w BattleGfxSendRingRow
    lda.w list_ring_row
    cmp.b #$04
    beq .L1
    inc a
    bra .L2
.L1:
    tdc
.L2:
    sta.w list_ring_row
    bra BattleGfxScrollThenSpells

; @routine C1:8243 BattleGfxScrollSpellsUp
; WHAT IT DOES: Scrolls the spell list up by a row.
; HOW: See the head of this file.
; WAITS: no.
; Entry: A the new top row. Exit: as C1:8225.
    %at($C18243, $C181DF)
BattleGfxScrollSpellsUp:
if !JP == 0
    jsr.w BattleGfxDrawSpellRow
else
    jsr.w BattleGfxDrawSpellTripleRow
endif
    lda.b #$18
    sta.w menu_steps
    jsr.w BattleGfxSendRingRow
    lda.w list_ring_row
    beq .L1
    dec a
    bra .L2
.L1:
    lda.b #$04
.L2:
    sta.w list_ring_row

; @routine C1:825B BattleGfxScrollThenSpells
; WHAT IT DOES: Sets how long the list scrolls and that the spell list goes on afterwards.
; HOW: Two stores.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C1825B, $C181F7)
BattleGfxScrollThenSpells:
    lda.b #$03
    sta.w list_scroll_frames
    lda.b #$0E
    sta.w menu_steps+1
    rts

; @routine C1:8266 BattleGfxSendRingRow
; WHAT IT DOES: Asks the frame interrupt to send the drawn row to its place in the window's ring.
; HOW: The place in video memory comes from a table of five by $7AFD.
; WAITS: no.
; Entry: the high byte of A goes into the index. Exit: the top bit of $7AFD, always clear.
    %at($C18266, $C18202)
BattleGfxSendRingRow:
    lda.w list_ring_row
    asl a
    tax
    lda.l list_ring_vram,x
    sta.w list_row_vram
    lda.l list_ring_vram+1,x
    sta.w list_row_vram+1
    inc.w list_row_send
    rts

; @routine C1:83B3 BattleGfxScrollLoresDown
; WHAT IT DOES: Scrolls the Lore list down by a row.
; HOW: See the head of this file.
; WAITS: no.
; Entry: A the new top row. Exit: as C1:8225.
    %at($C183B3, $C18352)
BattleGfxScrollLoresDown:
    clc
    adc.b #$03
    jsr.w BattleGfxDrawLoreRow
    lda.b #$17
    sta.w menu_steps
    jsr.w BattleGfxSendRingRow
    lda.w list_ring_row
    cmp.b #$04
    beq .L1
    inc a
    bra .L2
.L1:
    tdc
.L2:
    sta.w list_ring_row
    bra BattleGfxScrollThenLores

; @routine C1:83D1 BattleGfxScrollLoresUp
; WHAT IT DOES: Scrolls the Lore list up by a row.
; HOW: See the head of this file.
; WAITS: no.
; Entry: A the new top row. Exit: as C1:8225.
    %at($C183D1, $C18370)
BattleGfxScrollLoresUp:
    jsr.w BattleGfxDrawLoreRow
    lda.b #$18
    sta.w menu_steps
    jsr.w BattleGfxSendRingRow
    lda.w list_ring_row
    beq .L1
    dec a
    bra .L2
.L1:
    lda.b #$04
.L2:
    sta.w list_ring_row

; @routine C1:83E9 BattleGfxScrollThenLores
; WHAT IT DOES: Sets how long the list scrolls and that the Lore list goes on afterwards.
; HOW: Two stores.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C183E9, $C18388)
BattleGfxScrollThenLores:
    lda.b #$03
    sta.w list_scroll_frames
    lda.b #$1B
    sta.w menu_steps+1
    rts

; @routine C1:8570 BattleGfxScrollRagesDown
; WHAT IT DOES: Scrolls the Rage list down by a row.
; HOW: See the head of this file.
; WAITS: no.
; Entry: A the new top row. Exit: as C1:8225.
    %at($C18570, $C1851C)
BattleGfxScrollRagesDown:
    clc
    adc.b #$03
    jsr.w BattleGfxDrawRageRow
    lda.b #$17
    sta.w menu_steps
    jsr.w BattleGfxSendRingRow
    lda.w list_ring_row
    cmp.b #$04
    beq .L1
    inc a
    bra .L2
.L1:
    tdc
.L2:
    sta.w list_ring_row
    bra BattleGfxScrollThenRages

; @routine C1:858E BattleGfxScrollRagesUp
; WHAT IT DOES: Scrolls the Rage list up by a row.
; HOW: See the head of this file.
; WAITS: no.
; Entry: A the new top row. Exit: as C1:8225.
    %at($C1858E, $C1853A)
BattleGfxScrollRagesUp:
    jsr.w BattleGfxDrawRageRow
    lda.b #$18
    sta.w menu_steps
    jsr.w BattleGfxSendRingRow
    lda.w list_ring_row
    beq .L1
    dec a
    bra .L2
.L1:
    lda.b #$04
.L2:
    sta.w list_ring_row

; @routine C1:85A6 BattleGfxScrollThenRages
; WHAT IT DOES: Sets how long the list scrolls and that the Rage list goes on afterwards.
; HOW: Two stores.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C185A6, $C18552)
BattleGfxScrollThenRages:
    lda.b #$03
    sta.w list_scroll_frames
    lda.b #$1E
    sta.w menu_steps+1
    rts

; @routine C1:8759 BattleGfxScrollThrowDown
; WHAT IT DOES: Scrolls the list of things to throw down by a row.
; HOW: See the head of this file. The versions differ in how a row is drawn.
; WAITS: no.
; Entry: A the new top row. Exit: as C1:8225.
    %at($C18759, $C1870B)
BattleGfxScrollThrowDown:
    clc
    adc.b #$03
if !JP == 0
    jsr.w BattleGfxDrawCountedRow
else
    jsr.w BattleGfxDrawToolPairRow
endif
    lda.b #$17
    sta.w menu_steps
    jsr.w BattleGfxSendRingRow
    lda.w list_ring_row
    cmp.b #$04
    beq .L1
    inc a
    bra .L2
.L1:
    tdc
.L2:
    sta.w list_ring_row
    bra BattleGfxScrollThenThrow

; @routine C1:8777 BattleGfxScrollThrowUp
; WHAT IT DOES: Scrolls the list of things to throw up by a row.
; HOW: See the head of this file. The versions differ in how a row is drawn.
; WAITS: no.
; Entry: A the new top row. Exit: as C1:8225.
    %at($C18777, $C18729)
BattleGfxScrollThrowUp:
if !JP == 0
    jsr.w BattleGfxDrawCountedRow
else
    jsr.w BattleGfxDrawToolPairRow
endif
    lda.b #$18
    sta.w menu_steps
    jsr.w BattleGfxSendRingRow
    lda.w list_ring_row
    beq .L1
    dec a
    bra .L2
.L1:
    lda.b #$04
.L2:
    sta.w list_ring_row

; @routine C1:878F BattleGfxScrollThenThrow
; WHAT IT DOES: Sets how long the list scrolls and that the throwing list goes on afterwards.
; HOW: Two stores.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C1878F, $C18741)
BattleGfxScrollThenThrow:
    lda.b #$03
    sta.w list_scroll_frames
    lda.b #$2D
    sta.w menu_steps+1
    rts
