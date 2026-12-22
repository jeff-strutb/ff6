; The target cursor among the enemies: which one is nearest in the way that was pressed.

; @routine C1:7198 BattleGfxStartNearest
; WHAT IT DOES: Gets ready to look for the nearest enemy.
; HOW: Nothing found, the distance as large as can be, and the place of the enemy under the
; cursor.
; WAITS: no.
; Entry: a, high byte (0 in use) goes into indexes. Exit: nothing.
    %at($C17198, $C1713C)
BattleGfxStartNearest:
    lda.b #$FF
    sta.b nearest_distance
    sta.b nearest_distance+1
    sta.b nearest_place
    jsr.w BattleGfxFigureAtCursor
    asl a
    tax
    rep #$20
    lda.w enemy_middle_x,x
    lsr a
    lsr a
    lsr a
    sta.b battle_nmi_scratch_6
    lda.w enemy_middle_y,x
    lsr a
    lsr a
    lsr a
    sta.b battle_nmi_scratch_7
    tdc
    sep #$20
    rts

; @routine C1:71BB BattleGfxLookAtPlace
; WHAT IT DOES: Finds how far the enemy at a place in the cursor's group is from the cursor.
; HOW: The enemy has to be in the group's mask, be there to be seen, and the place filled.
; The mask is looked up before the test for an empty place, for which it reads beyond the
; table of bits; that does no harm, as the test follows.
; WAITS: no.
; Entry: a, high byte (0 in use) goes into indexes; y, the place, 0 to 5. Exit: true if an
; enemy is there, with $3A to $41 set.
    %at($C171BB, $C1715F)
BattleGfxLookAtPlace:
    lda.w target_group
    tax
    lda.w column_masks,x
    pha
    tya
    clc
    adc.l target_group_lists,x
    tax
    lda.w target_groups,x
    tax
    pla
    and.b enemies_seen
    and.l figure_bits,x
    beq .L1
    lda.w target_group
    tax
    tya
    clc
    adc.l target_group_lists,x
    tax
    lda.w target_groups,x
    bpl .L2
.L1:
    clc
    rts
.L2:
    asl a
    tax
    rep #$20
    lda.w enemy_middle_x,x
    lsr a
    lsr a
    lsr a
    sta.b battle_nmi_scratch_8
    lda.w enemy_middle_y,x
    lsr a
    lsr a
    lsr a
    sta.b battle_nmi_scratch_9
    lda.b battle_nmi_scratch_8
    sec
    sbc.b battle_nmi_scratch_6
    sta.b battle_nmi_scratch_10
    lda.b battle_nmi_scratch_9
    sec
    sbc.b battle_nmi_scratch_7
    sta.b battle_nmi_scratch_11
    tdc
    sep #$20
    sec
    rts

; @routine C1:7210 BattleGfxKeepNearest
; WHAT IT DOES: Keeps an enemy if none before was as near.
; HOW: Adds the squares of both distances, made by the slow multiplication at C1:18B0, and
; compares with the least so far. The first found stays when two are equally far.
; WAITS: no.
; Entry: y, the place in the group; c, goes into the multiplication, where it ends up in the
; scratch byte $2E. Exit: nothing.
    %at($C17210, $C171B4)
BattleGfxKeepNearest:
    rep #$20
    lda.b battle_nmi_scratch_10
    bpl .L1
    eor.w #$FFFF
    inc a
    sta.b battle_nmi_scratch_10
.L1:
    lda.b battle_nmi_scratch_11
    bpl .L2
    eor.w #$FFFF
    inc a
    sta.b battle_nmi_scratch_11
.L2:
    tdc
    sep #$20
    lda.b battle_nmi_scratch_10
    sta.b battle_nmi_scratch_1
    sta.b battle_nmi_scratch_2
    jsr.w BattleGfxMultiplyBytesByShifts
    ldx.b battle_nmi_scratch_3
    phx
    lda.b battle_nmi_scratch_11
    sta.b battle_nmi_scratch_1
    sta.b battle_nmi_scratch_2
    jsr.w BattleGfxMultiplyBytesByShifts
    rep #$20
    pla
    clc
    adc.b battle_nmi_scratch_3
    cmp.b nearest_distance
    bcs .L3
    sta.b nearest_distance
    tdc
    sep #$20
    tya
    sta.b nearest_place
    rts
.L3:
    tdc
    sep #$20
    rts

; @routine C1:7255 BattleGfxNearestAbove
; WHAT IT DOES: Finds the nearest enemy of the group above the cursor.
; HOW: Only those within an eighth of a turn to either side of straight up count.
; WAITS: no.
; Entry: a, high byte (0 in use) goes into indexes. Exit: a, 0; $75, the place or $FF.
    %at($C17255, $C171F9)
BattleGfxNearestAbove:
    jsr.w BattleGfxStartNearest
    tdc
    tay
.L1:
    jsr.w BattleGfxLookAtPlace
    bcs .L3
.L2:
    tdc
    sep #$20
    iny
    cpy.w #$0006
    bne .L1
    rts
.L3:
    rep #$20
    lda.b battle_nmi_scratch_11
    bpl .L2
    lda.b battle_nmi_scratch_10
    bpl .L4
    lda.b battle_nmi_scratch_11
    cmp.b battle_nmi_scratch_10
    beq .L5
    bcc .L5
    bra .L2
.L4:
    lda.b battle_nmi_scratch_11
    clc
    adc.b battle_nmi_scratch_10
    beq .L5
    bpl .L2
.L5:
    tdc
    sep #$20
    jsr.w BattleGfxKeepNearest
    jmp.w .L2

; @routine C1:728F BattleGfxNearestBelow
; WHAT IT DOES: Finds the nearest enemy of the group below the cursor.
; HOW: Only those within an eighth of a turn to either side of straight down count.
; WAITS: no.
; Entry: a, high byte (0 in use) goes into indexes. Exit: a, 0; $75, the place or $FF.
    %at($C1728F, $C17233)
BattleGfxNearestBelow:
    jsr.w BattleGfxStartNearest
    tdc
    tay
.L1:
    jsr.w BattleGfxLookAtPlace
    bcs .L3
.L2:
    tdc
    sep #$20
    iny
    cpy.w #$0006
    bne .L1
    rts
.L3:
    rep #$20
    lda.b battle_nmi_scratch_11
    beq .L2
    bmi .L2
    lda.b battle_nmi_scratch_10
    bmi .L4
    lda.b battle_nmi_scratch_10
    cmp.b battle_nmi_scratch_11
    bcc .L5
    beq .L5
    bra .L2
.L4:
    lda.b battle_nmi_scratch_11
    clc
    adc.b battle_nmi_scratch_10
    beq .L5
    bmi .L2
.L5:
    tdc
    sep #$20
    jsr.w BattleGfxKeepNearest
    jmp.w .L2

; @routine C1:72CB BattleGfxNearestLeft
; WHAT IT DOES: Finds the nearest enemy of the group left of the cursor.
; HOW: Only those within an eighth of a turn to either side of straight left count.
; WAITS: no.
; Entry: a, high byte (0 in use) goes into indexes. Exit: a, 0; $75, the place or $FF.
    %at($C172CB, $C1726F)
BattleGfxNearestLeft:
    jsr.w BattleGfxStartNearest
    tdc
    tay
.L1:
    jsr.w BattleGfxLookAtPlace
    bcs .L3
.L2:
    tdc
    sep #$20
    iny
    cpy.w #$0006
    bne .L1
    rts
.L3:
    rep #$20
    lda.b battle_nmi_scratch_10
    bpl .L2
    lda.b battle_nmi_scratch_11
    bpl .L4
    lda.b battle_nmi_scratch_10
    cmp.b battle_nmi_scratch_11
    bcc .L5
    beq .L5
    bra .L2
.L4:
    lda.b battle_nmi_scratch_11
    clc
    adc.b battle_nmi_scratch_10
    beq .L5
    bpl .L2
.L5:
    tdc
    sep #$20
    jsr.w BattleGfxKeepNearest
    jmp.w .L2

; @routine C1:7305 BattleGfxNearestRight
; WHAT IT DOES: Finds the nearest enemy of the group right of the cursor.
; HOW: Only those within an eighth of a turn to either side of straight right count.
; WAITS: no.
; Entry: a, high byte (0 in use) goes into indexes. Exit: a, 0; $75, the place or $FF.
    %at($C17305, $C172A9)
BattleGfxNearestRight:
    jsr.w BattleGfxStartNearest
    tdc
    tay
.L1:
    jsr.w BattleGfxLookAtPlace
    bcs .L3
.L2:
    tdc
    sep #$20
    iny
    cpy.w #$0006
    bne .L1
    rts
.L3:
    rep #$20
    lda.b battle_nmi_scratch_10
    beq .L2
    bmi .L2
    lda.b battle_nmi_scratch_11
    bmi .L4
    lda.b battle_nmi_scratch_11
    cmp.b battle_nmi_scratch_10
    beq .L5
    bcc .L5
    bra .L2
.L4:
    lda.b battle_nmi_scratch_11
    clc
    adc.b battle_nmi_scratch_10
    beq .L5
    bmi .L2
.L5:
    tdc
    sep #$20
    jsr.w BattleGfxKeepNearest
    jmp.w .L2
