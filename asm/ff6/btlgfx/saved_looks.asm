; Copies of the battle's colours and of the enemies' looks, kept while an effect changes
; them, and the order in which the battlers are drawn.

; @routine C1:94E2 BattleGfxKeepColours
; WHAT IT DOES: Keeps a copy of all 256 colours.
; HOW: Copies the 512 bytes that go to colour memory from $7E00 to $7C00.
; WAITS: no.
; Entry: nothing. Exit: the last byte copied.
    %at($C194E2, $C19498)
BattleGfxKeepColours:
    tdc
    tax
.L1:
    lda.w battle_colours,x
    sta.w battle_colours_kept,x
    inx
    cpx.w #$0200
    bne .L1
    rts

; @routine C1:94F1 BattleGfxKeepEnemyLooks
; WHAT IT DOES: Keeps a copy of the palette and priority of the six enemies.
; HOW: Copies the 12 bytes at $80DB.
; WAITS: no.
; Entry: nothing. Exit: the last byte copied.
    %at($C194F1, $C194A7)
BattleGfxKeepEnemyLooks:
    tdc
    tax
.L1:
    lda.w enemy_sprite_flags,x
    sta.w enemy_looks_kept,x
    inx
    cpx.w #$000C
    bne .L1
    rts

; @routine C1:9500 BattleGfxRestoreEnemyLooks
; WHAT IT DOES: Puts the enemies' palettes and priorities back from the copy.
; HOW: Copies the 12 bytes at $810B.
; WAITS: no.
; Entry: nothing. Exit: the last byte copied.
    %at($C19500, $C194B6)
BattleGfxRestoreEnemyLooks:
    tdc
    tax
.L1:
    lda.w enemy_looks_kept,x
    sta.w enemy_sprite_flags,x
    inx
    cpx.w #$000C
    bne .L1
    rts

; @routine C1:9579 BattleGfxOrderByDepth
; WHAT IT DOES: Puts the ten battlers in the order in which they are drawn, those furthest
; down the screen first, so that they stand before the others.
; HOW: Makes a list of pairs, lower edge and number, 0 to 3 for the party and 4 to 9 for
; the enemies, and sorts it by changing neighbours until a pass changes nothing. The drawing
; clears $7B0C when it has taken the list; until then no new one is made. Also sets the
; enemies' six bytes at $80E8 to $FF.
; WAITS: no.
; Entry: a's high byte goes on. Exit: 0, or $7B0C's value if nothing was done.
    %at($C19579, $C1952F)
BattleGfxOrderByDepth:
    lda.w depth_order_ready
    beq .L1
    rts
.L1:
    tdc
    tax
.L2:
    lda.b #$FF
    sta.w enemy_sprite_flags_mask,x
    inx
    inx
    cpx.w #$000C
    bne .L2
    rep #$20
    tdc
    tax
    tay
    stz.b display_scratch_1
.L3:
    lda.w member_feet_y,x
    sta.w figures_by_depth,y
    lda.b display_scratch_1
    sta.w figures_by_depth+2,y
    inc.b display_scratch_1
    inx
    inx
    iny
    iny
    iny
    iny
    cpy.w #$0010
    bne .L3
    tdc
    tax
.L4:
    lda.w enemy_depth_line,x
    sta.w figures_by_depth,y
    lda.b display_scratch_1
    sta.w figures_by_depth+2,y
    inc.b display_scratch_1
    inx
    inx
    iny
    iny
    iny
    iny
    cpy.w #$0028
    bne .L4
.L5:
    tdc
    tax
    stz.b display_scratch_1
.L6:
    lda.w figures_by_depth,x
    cmp.w figures_by_depth+4,x
    beq .L7
    bcs .L7
    inc.b display_scratch_1
    lda.w figures_by_depth+4,x
    pha
    lda.w figures_by_depth,x
    sta.w figures_by_depth+4,x
    pla
    sta.w figures_by_depth,x
    lda.w figures_by_depth+6,x
    pha
    lda.w figures_by_depth+2,x
    sta.w figures_by_depth+6,x
    pla
    sta.w figures_by_depth+2,x
.L7:
    inx
    inx
    inx
    inx
    cpx.w #$0024
    bne .L6
    lda.b display_scratch_1
    bne .L5
    tdc
    sep #$20
    inc.w depth_order_ready
    rts
