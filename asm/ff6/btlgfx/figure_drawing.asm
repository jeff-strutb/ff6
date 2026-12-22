; The order in which the battle's figures go into the sprite list, and the enemies among them.

; @routine C1:2769 BattleGfxDrawFigures
; WHAT IT DOES: Draws everybody in the battle for this frame.
; HOW: Works out which enemies there are to draw. Then takes the numbers off the screen
; whose target is gone: four can float at $631A, whose targets at $631E are 0 to 3 for
; the party and 4 to 9 for the enemies. $7B67 picks one of two ways to go on.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C12769, $C12744)
BattleGfxDrawFigures:
    lda.w enemies_in_battle
    and.w enemies_shown
    and.w enemies_drawn_mask
    sta.w enemies_to_draw
    tdc
    tax
.L1:
    lda.w single_number_shown,x
    and.b #$7F
    beq .L3
    lda.w single_number_target,x
    cmp.b #$04
    bcc .L2
    sec
    sbc.b #$04
    phx
    jsr.w BattleGfxBitOfNumber
    plx
    and.w enemies_to_draw
    bne .L3
    stz.w single_number_shown,x
    bra .L3
.L2:
    phx
    jsr.w BattleGfxBitOfNumber
    plx
    and.w members_in_battle
    and.w members_targetable_a
    bne .L3
    stz.w single_number_shown,x
.L3:
    inx
    cpx.w #$0004
    bne .L1
    lda.w draw_figures_way
    asl a
    tax
    jmp.w (BattleGfxDrawFiguresTable,x)

; @routine C1:27B9 BattleGfxDrawFiguresAll
; WHAT IT DOES: The usual way of drawing: every enemy there is.
; HOW: A jump.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C127B9, $C12794)
BattleGfxDrawFiguresAll:
    jmp.w BattleGfxDrawInOrder

; @routine C1:27BC BattleGfxDrawFiguresUnmarked
; WHAT IT DOES: The other way of drawing: the marked enemies are left out.
; HOW: A jump.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C127BC, $C12797)
BattleGfxDrawFiguresUnmarked:
    jmp.w BattleGfxDrawFiguresButMarked

; @routine C1:27BF BattleGfxDrawEnemy
; WHAT IT DOES: Draws one enemy with what belongs to it: effects before it, its damage
; number, its picture, effects behind it.
; HOW: The picture is drawn if every one of the masks for "there", "shown", and so on
; has its bit. Its sprites are counted from $60, which starts as $71 and gives it the
; count back. $619D asks for a picture upside down as well, a reflection; for that the
; enemy's record is changed and put back. What goes back into $80F3 is the flip with
; $617E already worked in, not what was there.
; WAITS: no.
; Entry: a = high byte always 0, $88D2 = number of the enemy. Exit: that number.
    %at($C127BF, $C1279A)
BattleGfxDrawEnemy:
    lda.w enemy_drawn
    pha
    sta.b drawn_figure
    asl a
    tax
    rep #$20
    lda.l battler_slots+8,x
    tax
    tdc
    sep #$20
    phx
    jsr.w BattleGfxDrawPiecesBefore
    lda.w enemy_drawn
    jsr.w BattleGfxDrawNumber
    lda.b battle_sprite_next
    sta.w enemy_sprite_next
    lda.w enemy_drawn
    jsr.w BattleGfxBitOfNumber
    and.w enemies_to_draw
    and.w enemies_in_battle
    and.w enemies_shown
    and.w enemies_not_vanished
    and.w enemies_not_hidden
    beq .L1
    jsr.w BattleGfxPutEnemySprites
    lda.w enemy_drawn
    and.b #$07
    jsr.w BattleGfxBitOfNumber
    and.w enemies_reflected
    beq .L1
    lda.w enemy_drawn
    and.b #$07
    asl a
    tax
    lda.w enemy_size_tiles+1,x
    rep #$20
    asl a
    asl a
    asl a
    sta.b battle_nmi_scratch_6
    lda.w enemy_top_y,x
    pha
    clc
    adc.b battle_nmi_scratch_6
    sta.w enemy_top_y,x
    tdc
    sep #$20
    lda.w enemy_layer,x
    pha
    lda.w enemy_facing,x
    eor.w enemy_mirror_now,x
    pha
    phx
    lda.w enemy_facing,x
    eor.w enemy_mirror_now,x
    ora.b #$02
    sta.w enemy_facing,x
    lda.w enemy_layer,x
    and.b #$CF
    ora.b #$20
    sta.w enemy_layer,x
    jsr.w BattleGfxPutEnemySprites
    plx
    pla
    sta.w enemy_facing,x
    pla
    sta.w enemy_layer,x
    rep #$20
    pla
    sta.w enemy_top_y,x
    tdc
    sep #$20
.L1:
    lda.w enemy_sprite_next
    sta.b battle_sprite_next
    plx
    jsr.w BattleGfxDrawPiecesBehind
    pla
    rts

; @routine C1:2866 BattleGfxDrawFiguresButMarked
; WHAT IT DOES: Draws everybody but the marked enemies.
; HOW: Takes the marked ones out of the mask of enemies to draw.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C12866, $C12841)
BattleGfxDrawFiguresButMarked:
    jsr.w BattleGfxCollectMarkedEnemies
    eor.b #$FF
    and.w enemies_in_battle
    and.w enemies_shown
    sta.w enemies_to_draw
    jmp.w BattleGfxDrawInOrder

; @routine C1:2877 BattleGfxCollectMarkedEnemies
; WHAT IT DOES: Gathers bit 0 of $80F4, a mark from the formation, of all six enemies in
; one mask.
; HOW: Each bit comes in at the top through the carry and moves down as the others
; follow. The marks' upper bits, normally 0, would get in too.
; WAITS: no.
; Entry: nothing. Exit: the mask, also at $88D1.
    %at($C12877, $C12852)
BattleGfxCollectMarkedEnemies:
    tdc
    tax
    stz.w enemies_to_draw
.L1:
    lda.w enemy_facing+1,x
    lsr a
    ora.w enemies_to_draw
    ror a
    sta.w enemies_to_draw
    inx
    inx
    cpx.w #$000C
    bne .L1
    lsr a
    lsr a
    sta.w enemies_to_draw
    rts

; @routine C1:2894 BattleGfxDrawInOrder
; WHAT IT DOES: Puts everybody into the sprite list from the front to the back.
; HOW: The order is a list of ten entries of four bytes at $7A47, whose third byte is 0
; to 3 for a party member and 4 to 9 for an enemy. $7B0C says that a new order lies at
; $7A1F and is to be taken over. The three effect records that belong to nobody come
; first; the first of them comes last while $62B0 is set. $7B0E and $7B0F are the
; records to draw for each enemy and for each party member. $7B68 goes round the party
; by one a frame: that member gets the second picture of the Image status.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C12894, $C1286F)
BattleGfxDrawInOrder:
    lda.w depth_order_ready
    beq .L2
    stz.w depth_order_ready
    tdc
    tax
    rep #$20
    sep #$10
.L1:
    lda.w figures_by_depth,x
    sta.w draw_order,x
    lda.w figures_by_depth+2,x
    sta.w draw_order+2,x
    lda.w figures_by_depth+20,x
    sta.w draw_order+20,x
    lda.w figures_by_depth+22,x
    sta.w draw_order+22,x
    inx
    inx
    inx
    inx
    cpx.b #$14
    bne .L1
    tdc
    sep #$20
    rep #$10
.L2:
    jsr.w BattleGfxPlaceParty
    lda.w loose_effect_behind
    bne .L3
    lda.b #$01
    sta.w effect_records_wanted
    ldx.w #$0520
    jsr.w BattleGfxDrawGroupBefore
.L3:
    lda.b #$01
    sta.w effect_records_wanted
    ldx.w #$0530
    jsr.w BattleGfxDrawGroupBefore
    lda.b #$01
    sta.w effect_records_wanted
    ldx.w #$0540
    jsr.w BattleGfxDrawGroupBefore
    tdc
    tax
.L4:
    phx
    lda.w effect_records_enemy
    sta.w effect_records_wanted
    lda.w draw_order+2,x
    cmp.b #$04
    bcc .L6
    cmp.b #$0A
    bcs .L8
    sec
    sbc.b #$04
    tax
    sta.w enemy_drawn
    lda.l number_bits,x
    and.w enemies_targeted
    bne .L5
    lda.l number_bits,x
    and.w enemies_in_battle
    and.w enemies_shown
    beq .L8
.L5:
    jsr.w BattleGfxDrawEnemy
    bra .L8
.L6:
    ora.b #$80
    sta.b drawn_figure
    and.b #$03
    asl a
    tax
    rep #$20
    lda.l battler_slots,x
    tax
    tdc
    sep #$20
    lda.w effect_records_member
    sta.w effect_records_wanted
    phx
    lda.b drawn_figure
    pha
    jsr.w BattleGfxDrawPiecesBefore
    pla
    jsr.w BattleGfxDrawMember
    and.b #$7F
    cmp.w image_turn
    bne .L7
    jsr.w BattleGfxDrawImage
.L7:
    plx
    pha
    jsr.w BattleGfxDrawPiecesBehind
    pla
.L8:
    plx
    inx
    inx
    inx
    inx
    cpx.w #$0028
    bne .L4
    lda.w loose_effect_behind
    beq .L9
    lda.b #$01
    sta.w effect_records_wanted
    ldx.w #$0520
    jsr.w BattleGfxDrawGroupBefore
.L9:
    lda.w image_turn
    inc a
    and.b #$03
    sta.w image_turn
    rts

; The jump table of BattleGfxDrawFigures.
    %at($C127B5, $C12790)
BattleGfxDrawFiguresTable:
    dw lo16(BattleGfxDrawFiguresAll)
    dw lo16(BattleGfxDrawFiguresUnmarked)
