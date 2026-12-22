; Who acts on whom, and the figures that change places while somebody steps in the way.

; @routine C1:BC86 BattleGfxWhoActs
; WHAT IT DOES: Puts the number of the figure that acts at $10: 0 to 3 for a member, $84
; on for an enemy.
; HOW: From the act at $2C6E, the first one of the turn: its second byte with bit 7 of
; its first. If $62D0 is not 0 the figure comes from the bits in bytes 14 and 15 of the
; present act record.
; WAITS: no.
; Entry: the high byte of A, always 0. Exit: the figure.
    %at($C1BC86, $C1BC37)
BattleGfxWhoActs:
    lda.w one_striker
    beq .L1
    jsr.w BattleGfxFindBlowsActor
    bra .L2
.L1:
    ldx.w #$2C6E
    stx.b display_scratch_1
    ldy.w #$0001
    lda.b (display_scratch_1)
    and.b #$80
    ora.b (display_scratch_1),y
.L2:
    sta.b display_scratch_1
    stz.b display_scratch_1+1
    rts

; @routine C1:BCA3 BattleGfxWhoIsAimedAt
; WHAT IT DOES: Puts the number of the first figure aimed at at $12: 0 to 3 for a member,
; $84 on for an enemy.
; HOW: The lowest bit of the enemies aimed at, $613E, or of the members, $613D, if no
; enemy is.
; WAITS: no.
; Entry: the high byte of A, always 0. Exit: the figure.
    %at($C1BCA3, $C1BC54)
BattleGfxWhoIsAimedAt:
    lda.w aimed_enemies
    beq .L1
    jsr.w BattleGfxNumberOfBit
    clc
    adc.b #$04
    ora.b #$80
    sta.b display_scratch_2
    rts
.L1:
    lda.w aimed_members
    jsr.w BattleGfxNumberOfBit
    sta.b display_scratch_2
    rts

; @routine C1:BCBC BattleGfxKeepPlaces
; WHAT IT DOES: Puts aside where every figure stands, before somebody steps in the way.
; HOW: Across and down of the four members, then of the six enemies, in pairs from $813B;
; then the table of the enemies' middles, feet and the members' at $800F, 60 bytes, to
; $816B.
; WAITS: no.
; Entry: nothing. Exit: 0.
    %at($C1BCBC, $C1BC6D)
BattleGfxKeepPlaces:
    tdc
    tax
    tay
    rep #$20
.L1:
    lda.w member_x,x
    sta.w figure_corners_kept,y
    lda.w member_y,x
    sta.w figure_corners_kept+2,y
    iny
    iny
    iny
    iny
    txa
    clc
    adc.w #$0020
    tax
    cpx.w #$0080
    bne .L1
    tdc
    tax
.L2:
    lda.w enemy_left_x,x
    sta.w figure_corners_kept,y
    lda.w enemy_top_y,x
    sta.w figure_corners_kept+2,y
    iny
    iny
    iny
    iny
    inx
    inx
    cpx.w #$000C
    bne .L2
    tdc
    tax
.L3:
    lda.w enemy_middle_x,x
    sta.w figure_middles_kept,x
    inx
    inx
    cpx.w #$003C
    bne .L3
    tdc
    sep #$20
    rts

; @routine C1:BD08 BattleGfxPutPlacesBack
; WHAT IT DOES: Puts every figure back where it stood before somebody stepped in the way.
; HOW: The copies of BattleGfxKeepPlaces the other way round, then the list of the
; figures from back to front is made again.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C1BD08, $C1BCB9)
BattleGfxPutPlacesBack:
    tdc
    tax
    tay
    rep #$20
.L1:
    lda.w figure_corners_kept,y
    sta.w member_x,x
    lda.w figure_corners_kept+2,y
    sta.w member_y,x
    iny
    iny
    iny
    iny
    txa
    clc
    adc.w #$0020
    tax
    cpx.w #$0080
    bne .L1
    tdc
    tax
.L2:
    lda.w figure_corners_kept,y
    sta.w enemy_left_x,x
    lda.w figure_corners_kept+2,y
    sta.w enemy_top_y,x
    iny
    iny
    iny
    iny
    inx
    inx
    cpx.w #$000C
    bne .L2
    tdc
    tax
.L3:
    lda.w figure_middles_kept,x
    sta.w enemy_middle_x,x
    inx
    inx
    cpx.w #$003C
    bne .L3
    tdc
    sep #$20
    jsr.w BattleGfxOrderByDepth
    rts

; @routine C1:BD57 BattleGfxStepInTheWay
; WHAT IT DOES: Moves the figures that protect another one to places right by it, so that
; the strike meets them.
; HOW: Byte 8 of the act record is the protected figure, bytes 6 and 7 the bits of the
; members and the enemies that step in. The protected one's places go to $14 to $16 (its
; corner) and $24 to $28 (middle, across and down, and feet). Each that steps in gets
; them, moved by the next pair of steps from C1:BE9E: from the start of the list or from
; its fourth pair, by the way the protected one looks. Members and enemies both begin at
; the first pair. An enemy's corner across is taken from its middle, and its corner down
; from its feet.
; WAITS: no.
; Entry: the high byte of A, always 0. Exit: 6.
    %at($C1BD57, $C1BD08)
BattleGfxStepInTheWay:
    ldy.w #$0008
    lda.b (display_action_pointer),y
    cmp.b #$04
    bcs .L2
    tay
    asl a
    tax
    phx
    asl a
    asl a
    asl a
    asl a
    tax
    rep #$20
    lda.w member_x,x
    sta.b display_scratch_3
    lda.w member_y,x
    sta.b display_scratch_4
    plx
    lda.w member_middle_x,x
    sta.b display_scratch_11
    lda.w member_middle_y,x
    sta.b display_scratch_12
    lda.w member_feet_y,x
    sta.b display_scratch_13
    tdc
    sep #$20
    lda.w member_facing_right,y
    beq .L1
    ldx.w #$000C
    bra .L4
.L1:
    ldx.w #$0000
    bra .L4
.L2:
    and.b #$7F
    sec
    sbc.b #$04
    asl a
    tax
    rep #$20
    lda.w enemy_middle_x,x
    sta.b display_scratch_3
    lda.w enemy_feet_y,x
    sta.b display_scratch_4
    lda.w enemy_middle_x,x
    sta.b display_scratch_11
    lda.w enemy_middle_y,x
    sta.b display_scratch_12
    lda.w enemy_feet_y,x
    sta.b display_scratch_13
    tdc
    sep #$20
    lda.w enemy_facing,x
    eor.w enemy_mirror_now,x
    and.b #$01
    bne .L3
    ldx.w #$000C
    bra .L4
.L3:
    ldx.w #$0000
.L4:
    phx
    stx.b display_scratch_10
    ldy.w #$0006
    lda.b (display_action_pointer),y
    sta.b display_scratch_5
    stz.b display_scratch_6
.L5:
    lsr.b display_scratch_5
    bcc .L6
    lda.b display_scratch_10
    tax
    rep #$20
    lda.l protector_steps,x
    sta.b display_scratch_1
    lda.l protector_steps+2,x
    sta.b display_scratch_2
    lda.b display_scratch_10
    clc
    adc.w #$0004
    sta.b display_scratch_10
    tdc
    sep #$20
    lda.b display_scratch_6
    asl a
    tay
    asl a
    asl a
    asl a
    asl a
    tax
    rep #$20
    lda.b display_scratch_3
    clc
    adc.b display_scratch_1
    sta.w member_x,x
    lda.b display_scratch_4
    clc
    adc.b display_scratch_2
    sta.w member_y,x
    lda.b display_scratch_11
    clc
    adc.b display_scratch_1
    sta.w member_middle_x,y
    lda.b display_scratch_12
    clc
    adc.b display_scratch_2
    sta.w member_middle_y,y
    lda.b display_scratch_13
    clc
    adc.b display_scratch_2
    sta.w member_feet_y,y
    tdc
    sep #$20
.L6:
    inc.b display_scratch_6
    lda.b display_scratch_6
    cmp.b #$04
    bne .L5
    plx
    stx.b display_scratch_10
    ldy.w #$0007
    lda.b (display_action_pointer),y
    sta.b display_scratch_5
    stz.b display_scratch_6
.L7:
    lsr.b display_scratch_5
    bcc .L8
    lda.b display_scratch_10
    tax
    rep #$20
    lda.l protector_steps,x
    sta.b display_scratch_1
    lda.l protector_steps+2,x
    sta.b display_scratch_2
    lda.b display_scratch_10
    clc
    adc.w #$0004
    sta.b display_scratch_10
    tdc
    sep #$20
    lda.b display_scratch_6
    asl a
    tax
    rep #$20
    lda.b display_scratch_3
    clc
    adc.b display_scratch_1
    sta.w enemy_left_x,x
    lda.b display_scratch_4
    clc
    adc.b display_scratch_2
    sta.w enemy_top_y,x
    lda.b display_scratch_11
    clc
    adc.b display_scratch_1
    sta.w enemy_middle_x,x
    lda.b display_scratch_12
    clc
    adc.b display_scratch_2
    sta.w enemy_middle_y,x
    lda.b display_scratch_13
    clc
    adc.b display_scratch_2
    sta.w enemy_feet_y,x
    tdc
    sep #$20
.L8:
    inc.b display_scratch_6
    lda.b display_scratch_6
    cmp.b #$06
    bne .L7
    rts
