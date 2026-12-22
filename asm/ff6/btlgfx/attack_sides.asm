; Who stands on which side in a battle, and the lists the target hand moves through.

; @routine C1:1442 BattleGfxClearSideLists
; WHAT IT DOES: Empties the lists of who stands where, before a battle's figures are
; arranged.
; HOW: The screen has up to four columns, from left to right: enemies ($7A86), party
; ($7A8C), enemies ($7A92), party ($7A98), six numbers each, $FF for nobody. The hand's
; distance from each enemy ($807B) is cleared too.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C11442, $C1141A)
BattleGfxClearSideLists:
    tdc
    tax
    dec a
.L1:
    sta.w target_groups,x
    inx
    cpx.w #$0018
    bne .L1
    tdc
    tax
.L2:
    stz.w enemy_hand_offset,x
    inx
    cpx.w #$000C
    bne .L2
    rts

; @routine C1:145A BattleGfxListEnemiesLeft
; WHAT IT DOES: Puts all six enemies into the leftmost column.
; HOW: Numbers 0 to 5 at $7A86.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C1145A, $C11432)
BattleGfxListEnemiesLeft:
    tdc
    tax
.L1:
    txa
    sta.w target_groups,x
    inx
    cpx.w #$0006
    bne .L1
    rts

; @routine C1:1467 BattleGfxListEnemiesRight
; WHAT IT DOES: Puts all six enemies into the third column, right of a party column.
; HOW: Numbers 0 to 5 at $7A92.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C11467, $C1143F)
BattleGfxListEnemiesRight:
    tdc
    tax
.L1:
    txa
    sta.w column_3_enemies,x
    inx
    cpx.w #$0006
    bne .L1
    rts

; @routine C1:1474 BattleGfxListPartyTogether
; WHAT IT DOES: Puts the four party members into the second column.
; HOW: Numbers 0 to 3 at $7A8C.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C11474, $C1144C)
BattleGfxListPartyTogether:
    tdc
    tax
.L1:
    txa
    sta.w column_2_party,x
    inx
    cpx.w #$0004
    bne .L1
    rts

; @routine C1:1481 BattleGfxArrangeFrontAttack
; WHAT IT DOES: Arranges an ordinary battle: enemies left, party right.
; HOW: The hand stands at the right edge of an enemy, its width away from the corner.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C11481, $C11459)
BattleGfxArrangeFrontAttack:
    jsr.w BattleGfxListEnemiesLeft
    jsr.w BattleGfxListPartyTogether
    tdc
    tax
.L1:
    lda.w enemy_size_tiles,x
    asl a
    asl a
    asl a
    sta.w enemy_hand_offset,x
    inx
    inx
    cpx.w #$000C
    bne .L1
    rts

; @routine C1:149A BattleGfxArrangeBackAttack
; WHAT IT DOES: Arranges a back attack: party left, enemies right.
; HOW: The formation is mirrored: an enemy's corner becomes 256 less its place less its
; width, and it turns round. The hand now stands at the party's right edges.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C1149A, $C11472)
BattleGfxArrangeBackAttack:
    jsr.w BattleGfxListEnemiesRight
    jsr.w BattleGfxListPartyTogether
    tdc
    tax
    lda.b #$20
.L1:
    sta.w member_hand_offset,x
    inx
    inx
    cpx.w #$0008
    bne .L1
    tdc
    tax
.L2:
    lda.w enemy_size_tiles,x
    asl a
    asl a
    asl a
    sta.b display_scratch_1
    lda.w enemy_left_x,x
    eor.b #$FF
    inc a
    sec
    sbc.b display_scratch_1
    sta.w enemy_left_x,x
    lda.w enemy_facing,x
    eor.w enemy_mirror_now,x
    eor.b #$01
    sta.w enemy_facing,x
    inx
    inx
    cpx.w #$000C
    bne .L2
    rts

; @routine C1:14D7 BattleGfxArrangePincerAttack
; WHAT IT DOES: Arranges a pincer attack: the party in the middle, enemies on both sides.
; HOW: An enemy whose right edge lies at 104 or further right goes over to the right
; side, mirrored, 64 pixels nearer to the edge, and turned round. The others stay left.
; $0010 and $0012 count the two lists, $0016 is the enemy's number.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C114D7, $C114AF)
BattleGfxArrangePincerAttack:
    jsr.w BattleGfxListPartyTogether
    tdc
    tax
    stz.b display_scratch_1
    stz.b display_scratch_2
    stz.b display_scratch_4
.L1:
    lda.w enemy_size_tiles,x
    asl a
    asl a
    asl a
    sta.b display_scratch_3
    lda.w enemy_left_x,x
    clc
    adc.b display_scratch_3
    cmp.b #$68
    bcc .L2
    lda.w enemy_left_x,x
    sec
    sbc.b #$40
    clc
    adc.b display_scratch_3
    eor.b #$FF
    inc a
    sta.w enemy_left_x,x
    lda.w enemy_facing,x
    eor.w enemy_mirror_now,x
    eor.b #$01
    sta.w enemy_facing,x
    lda.b display_scratch_2
    tay
    lda.b display_scratch_4
    sta.w column_3_enemies,y
    inc.b display_scratch_2
    bra .L3
.L2:
    lda.b display_scratch_3
    sta.w enemy_hand_offset,x
    lda.b display_scratch_1
    tay
    lda.b display_scratch_4
    sta.w target_groups,y
    inc.b display_scratch_1
.L3:
    inc.b display_scratch_4
    inx
    inx
    cpx.w #$000C
    bne .L1
    rts

; @routine C1:1533 BattleGfxArrangeSideAttack
; WHAT IT DOES: Arranges a side attack: the enemies in the middle, the party on both
; sides, members 2 and 3 left and members 0 and 1 right.
; HOW: Every enemy moves 48 pixels right. One whose middle is still in the left half of
; the screen turns round; one in the right half has the hand at its right edge.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C11533, $C1150B)
BattleGfxArrangeSideAttack:
    jsr.w BattleGfxListEnemiesRight
    tdc
    sta.w column_4_party
    inc a
    sta.w column_4_party+1
    inc a
    sta.w column_2_party
    inc a
    sta.w column_2_party+1
    lda.b #$20
    sta.w member_hand_offset+4
    sta.w member_hand_offset+6
    tdc
    tax
.L1:
    lda.w enemy_size_tiles,x
    asl a
    asl a
    asl a
    sta.b display_scratch_2
    lsr a
    sta.b display_scratch_1
    lda.w enemy_left_x,x
    clc
    adc.b #$30
    sta.w enemy_left_x,x
    clc
    adc.b display_scratch_1
    bmi .L2
    lda.w enemy_facing,x
    eor.w enemy_mirror_now,x
    eor.b #$01
    sta.w enemy_facing,x
    bra .L3
.L2:
    lda.b display_scratch_2
    sta.w enemy_hand_offset,x
.L3:
    inx
    inx
    cpx.w #$000C
    bne .L1
    rts

; @routine C1:1588 BattleGfxArrangeSides
; WHAT IT DOES: Places enemies and party for the kind of attack this battle is, makes the
; lists the target hand uses, and tells the battle program which enemies are on which
; side.
; HOW: $201F is the kind: front, back, pincer or side. Battle $23F has its one enemy put
; by its size instead: halfway across a width of 128, 24 further right, its feet at 128
; and up or down from there by one of four steps, or its top at 0 for enemies whose
; entry in the table at EC:E800 is 0. That table is looked up with the low byte of the
; enemy's number only.
; WAITS: no.
; Entry: nothing. Exit: the last value used; the callers want its high byte, 0.
    %at($C11588, $C11560)
BattleGfxArrangeSides:
    jsr.w BattleGfxClearSideLists
    stz.w column_masks
    stz.w column_masks+1
    stz.w column_masks+2
    stz.w column_masks+3
    tdc
    tax
.L1:
    stz.w enemy_facing,x
    inx
    cpx.w #$000C
    bne .L1
    lda.w battle_formation_kind
    asl a
    tax
    jsr.w BattleGfxArrangeByKind
    jsr.w BattleGfxListTargets
    lda.w column_masks
    sta.w enemies_on_left
    lda.w column_masks+2
    sta.w enemies_on_right
    ldx.w battle_formation
    cpx.w #$023F
    bne .L4
    lda.w enemy_size_tiles
    asl a
    asl a
    asl a
    sta.b display_scratch_1
    lda.w enemy_size_tiles+1
    asl a
    asl a
    asl a
    sta.b display_scratch_2
    lda.b #$80
    sec
    sbc.b display_scratch_2
    tax
    stx.w enemy_top_y
    lda.w formation_enemy_numbers
    tax
    lda.l size_placed_step_choice,x
    bne .L2
    stz.w enemy_top_y
    bra .L3
.L2:
    dec a
    tax
    lda.w enemy_top_y
    clc
    adc.l size_placed_steps,x
    sta.w enemy_top_y
.L3:
    lda.b #$80
    sec
    sbc.b display_scratch_1
    lsr a
    clc
    adc.b #$18
    tax
    stx.w enemy_left_x
.L4:
    rts

; @routine C1:1604 BattleGfxArrangeByKind
; WHAT IT DOES: Goes to the arrangement for the kind of attack.
; HOW: A table of four: front, back, pincer, side.
; WAITS: no.
; Entry: the kind times 2. Exit: nothing.
    %at($C11604, $C115DC)
BattleGfxArrangeByKind:
    jmp.w (BattleGfxArrangeByKindTable,x)

; @routine C1:1607 BattleGfxListTargets
; WHAT IT DOES: Makes the lists that say who comes next when the target hand moves right,
; left, down or up, and the four masks of who stands in each column.
; HOW: Eight lists of six from $7A9E. The enemies' four are their numbers sorted by left
; edge, by right edge (backward), by upper edge and by lower edge (backward). The party
; stands in a fixed order, so its lists are 0 to 3 and 3 to 0, twice. The masks at $7B79
; have a bit for each number in the columns' lists.
; WAITS: no.
; Entry: nothing. Exit: the last value used, below 256.
    %at($C11607, $C115DF)
BattleGfxListTargets:
    tdc
    tax
    dec a
.L1:
    sta.w enemies_by_left_edge,x
    inx
    cpx.w #$0030
    bne .L1
    tdc
    tax
    sta.b display_scratch_1
    lda.b #$03
    sta.b display_scratch_2
.L2:
    lda.b display_scratch_1
    sta.w party_forward_a,x
    sta.w party_forward_b,x
    lda.b display_scratch_2
    sta.w party_backward_a,x
    sta.w party_backward_b,x
    inc.b display_scratch_1
    dec.b display_scratch_2
    inx
    cpx.w #$0004
    bne .L2
    tdc
    tax
    tay
    rep #$20
.L3:
    lda.w enemy_left_x,x
    sta.w target_sort_pairs,y
    inx
    inx
    iny
    iny
    iny
    iny
    cpx.w #$000C
    bne .L3
    tdc
    sep #$20
    jsr.w BattleGfxSortTargets
    tdc
    tax
    tay
.L4:
    lda.w target_sort_pairs+2,x
    sta.w enemies_by_left_edge,y
    iny
    inx
    inx
    inx
    inx
    cpy.w #$0006
    bne .L4
    tdc
    tax
    tay
    rep #$20
.L5:
    lda.w enemy_size_tiles,x
    and.w #$00FF
    asl a
    asl a
    asl a
    clc
    adc.w enemy_left_x,x
    sta.w target_sort_pairs,y
    inx
    inx
    iny
    iny
    iny
    iny
    cpx.w #$000C
    bne .L5
    tdc
    sep #$20
    jsr.w BattleGfxSortTargets
    tdc
    tax
    ldy.w #$0005
.L6:
    lda.w target_sort_pairs+2,x
    sta.w enemies_by_right_edge,y
    dey
    inx
    inx
    inx
    inx
    cpx.w #$0018
    bne .L6
    tdc
    tax
    tay
    rep #$20
.L7:
    lda.w enemy_top_y,x
    sta.w target_sort_pairs,y
    inx
    inx
    iny
    iny
    iny
    iny
    cpx.w #$000C
    bne .L7
    tdc
    sep #$20
    jsr.w BattleGfxSortTargets
    tdc
    tax
    tay
.L8:
    lda.w target_sort_pairs+2,x
    sta.w enemies_by_top_edge,y
    iny
    inx
    inx
    inx
    inx
    cpy.w #$0006
    bne .L8
    tdc
    tax
    tay
    rep #$20
.L9:
    lda.w enemy_size_tiles+1,x
    and.w #$00FF
    asl a
    asl a
    asl a
    clc
    adc.w enemy_top_y,x
    sta.w target_sort_pairs,y
    inx
    inx
    iny
    iny
    iny
    iny
    cpx.w #$000C
    bne .L9
    tdc
    sep #$20
    jsr.w BattleGfxSortTargets
    tdc
    tax
    ldy.w #$0005
.L10:
    lda.w target_sort_pairs+2,x
    sta.w enemies_by_bottom_edge,y
    dey
    inx
    inx
    inx
    inx
    cpx.w #$0018
    bne .L10
    tdc
    tay
.L11:
    lda.w target_groups,y
    bmi .L12
    tax
    lda.l figure_bits,x
    ora.w column_masks
    sta.w column_masks
.L12:
    lda.w column_2_party,y
    bmi .L13
    tax
    lda.l figure_bits,x
    ora.w column_masks+1
    sta.w column_masks+1
.L13:
    lda.w column_3_enemies,y
    bmi .L14
    tax
    lda.l figure_bits,x
    ora.w column_masks+2
    sta.w column_masks+2
.L14:
    lda.w column_4_party,y
    bmi .L15
    tax
    lda.l figure_bits,x
    ora.w column_masks+3
    sta.w column_masks+3
.L15:
    iny
    cpy.w #$0006
    bne .L11
    rts

; @routine C1:1752 BattleGfxSortTargets
; WHAT IT DOES: Sorts the six enemies by the places at $7AD0, smallest first.
; HOW: Pairs of a place and a number, numbered 0 to 5 here; neighbours change over until
; a pass finds nothing to change. Places compare without a sign. $0014 counts a pass's
; changes.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C11752, $C1172A)
BattleGfxSortTargets:
    rep #$20
    tdc
    tax
    stz.b display_scratch_1
.L1:
    lda.b display_scratch_1
    sta.w target_sort_pairs+2,x
    inc.b display_scratch_1
    inx
    inx
    inx
    inx
    cpx.w #$0018
    bne .L1
.L2:
    tdc
    tax
    stz.b display_scratch_3
.L3:
    lda.w target_sort_pairs,x
    cmp.w target_sort_pairs+4,x
    beq .L4
    bcc .L4
    inc.b display_scratch_3
    lda.w target_sort_pairs+4,x
    pha
    lda.w target_sort_pairs,x
    sta.w target_sort_pairs+4,x
    pla
    sta.w target_sort_pairs,x
    lda.w target_sort_pairs+6,x
    pha
    lda.w target_sort_pairs+2,x
    sta.w target_sort_pairs+6,x
    pla
    sta.w target_sort_pairs+2,x
.L4:
    inx
    inx
    inx
    inx
    cpx.w #$0014
    bne .L3
    lda.b display_scratch_3
    bne .L2
    tdc
    sep #$20
    rts

; The jump table of BattleGfxArrangeByKind.
    %at($C1143A, $C11412)
BattleGfxArrangeByKindTable:
    dw lo16(BattleGfxArrangeFrontAttack)
    dw lo16(BattleGfxArrangeBackAttack)
    dw lo16(BattleGfxArrangePincerAttack)
    dw lo16(BattleGfxArrangeSideAttack)
