; The damage numbers that jump up over the figures.

; @routine C1:2B27 BattleGfxDrawNumber
; WHAT IT DOES: Draws the damage number over one figure and moves it on by a step.
; HOW: First the numbers of hits in a row, by BattleGfxDrawRowNumbers. $7B3E says that
; there are any others. C2:CF93 has the height for each of the 64 steps: one high jump,
; a low one, and rest. After the last step, or when the figure is gone, the number is
; dropped. Its picture is two sprites of 16 by 16.
; WAITS: no.
; Entry: a = the figure: an enemy's number, or a party member with bit 7.
; Exit: A's low byte unchanged.
    %at($C12B27, $C12B02)
BattleGfxDrawNumber:
    jsr.w BattleGfxDrawRowNumbers
    pha
    sta.b battle_nmi_scratch_8
    lda.w numbers_ready
    beq .L2
    jsr.w BattleGfxFindNumberPlace
    bcs .L1
    lda.b battle_nmi_scratch_8
    tax
    lda.w number_shown,x
    and.b #$7F
    beq .L1
    lda.w number_step,x
    cmp.b #$40
    bne .L3
.L1:
    lda.b battle_nmi_scratch_8
    tax
    stz.w number_shown,x
    stz.w number_step,x
.L2:
    jmp.w .L9
.L3:
    phx
    tax
    lda.l number_jump,x
    sta.b battle_nmi_scratch_9
    plx
    inc.w number_step,x
    stz.b battle_nmi_scratch_11+1
    lda.w number_half_width,x
    sta.b battle_nmi_scratch_11
    bpl .L4
    dec.b battle_nmi_scratch_11+1
.L4:
    rep #$20
    lda.b battle_nmi_scratch_6
    sec
    sbc.b battle_nmi_scratch_11
    sta.b battle_nmi_scratch_6
    tdc
    sep #$20
    lda.b battle_nmi_scratch_7
    sec
    sbc.b battle_nmi_scratch_9
    sta.b battle_nmi_scratch_7
    lda.b battle_sprite_next
    rep #$20
    asl a
    asl a
    tay
    tdc
    sep #$20
    lda.b battle_nmi_scratch_8
    tax
    lda.w number_shown,x
    and.b #$80
    bne .L5
    lda.b #$38
    bra .L6
.L5:
    lda.b #$3A
.L6:
    sta.w sprite_table+3,y
    sta.w sprite_table+7,y
    lda.b battle_nmi_scratch_6
    sta.w sprite_table,y
    lda.b battle_nmi_scratch_6+1
    and.b #$01
    beq .L7
    phx
    lda.w sprite_high_group,y
    tax
    lda.w sprite_high_bits,x
    ora.w sprite_high_left,y
    sta.w sprite_high_bits,x
    plx
.L7:
    rep #$20
    lda.b battle_nmi_scratch_6
    clc
    adc.w #$0010
    sta.b battle_nmi_scratch_6
    tdc
    sep #$20
    lda.b battle_nmi_scratch_6
    sta.w sprite_table+4,y
    lda.b battle_nmi_scratch_6+1
    and.b #$01
    beq .L8
    phx
    lda.w sprite_high_group+4,y
    tax
    lda.w sprite_high_bits,x
    ora.w sprite_high_left+4,y
    sta.w sprite_high_bits,x
    plx
.L8:
    lda.b battle_nmi_scratch_7
    sta.w sprite_table+1,y
    sta.w sprite_table+5,y
    lda.l number_tiles,x
    sta.w sprite_table+2,y
    inc a
    inc a
    sta.w sprite_table+6,y
    inc.b battle_sprite_next
    inc.b battle_sprite_next
.L9:
    pla
    rts

; @routine C1:2BF9 BattleGfxFindNumberPlace
; WHAT IT DOES: Finds where a figure's damage number starts from: the figure's middle and
; lower edge.
; HOW: Turns the figure at $3A into 0 to 3 for the party or 4 to 9 for the enemies, and
; takes the places from the tables of either. $2C gets the way the figure faces.
; WAITS: no.
; Entry: a = high byte always 0, $3A = the figure, a party member's with bit 7.
; Exit: true if the figure is not there; $36 across, $38 down, $3A changed.
    %at($C12BF9, $C12BD4)
BattleGfxFindNumberPlace:
    lda.b battle_nmi_scratch_8
    bpl .L2
    and.b #$03
    sta.b battle_nmi_scratch_8
    jsr.w BattleGfxBitOfNumber
    and.w members_in_battle
    and.w members_targetable_a
    bne .L1
    sec
    rts
.L1:
    lda.w member_facing_right,x
    sta.b battle_nmi_scratch_1
    txa
    asl a
    tax
    lda.w member_feet_y,x
    sta.b battle_nmi_scratch_7
    lda.w member_middle_x+1,x
    sta.b battle_nmi_scratch_6+1
    lda.w member_middle_x,x
    sta.b battle_nmi_scratch_6
    bra .L3
.L2:
    lda.b battle_nmi_scratch_8
    jsr.w BattleGfxBitOfNumber
    and.w enemies_in_battle
    and.w enemies_shown
    beq .L4
    txa
    asl a
    tax
    lda.w enemy_feet_y,x
    sta.b battle_nmi_scratch_7
    lda.w enemy_middle_x,x
    sta.b battle_nmi_scratch_6
    lda.w enemy_middle_x+1,x
    sta.b battle_nmi_scratch_6+1
    lda.w enemy_facing,x
    eor.w enemy_mirror_now,x
    and.b #$01
    eor.b #$01
    sta.b battle_nmi_scratch_1
    lda.b battle_nmi_scratch_8
    clc
    adc.b #$04
    sta.b battle_nmi_scratch_8
.L3:
    clc
    rts
.L4:
    lda.b battle_nmi_scratch_8
    clc
    adc.b #$04
    sta.b battle_nmi_scratch_8
    sec
    rts

; @routine C1:2C64 BattleGfxDrawRowNumbers
; WHAT IT DOES: Draws the numbers of hits in a row over one figure, up to four at once at
; different heights of their jump.
; HOW: Goes through the four at $631A and draws those for this figure. The place is
; worked out afresh for each, as drawing one changes it. If the figure is gone, its
; numbers are dropped.
; WAITS: no.
; Entry: a = the figure, a party member's with bit 7. Exit: the same, also at $6141.
    %at($C12C64, $C12C3F)
BattleGfxDrawRowNumbers:
    sta.w numbered_figure
    sta.b battle_nmi_scratch_8
    jsr.w BattleGfxFindNumberPlace
    bcc .L3
    tdc
    tax
.L1:
    lda.w single_number_shown,x
    and.b #$7F
    beq .L2
    lda.w single_number_target,x
    cmp.b battle_nmi_scratch_8
    bne .L2
    stz.w single_number_shown,x
    stz.w single_number_step,x
.L2:
    inx
    cpx.w #$0004
    bne .L1
    lda.w numbered_figure
    rts
.L3:
    tdc
    tax
.L4:
    lda.w single_number_shown,x
    and.b #$7F
    beq .L5
    lda.w single_number_target,x
    cmp.b battle_nmi_scratch_8
    bne .L5
    lda.b battle_nmi_scratch_8
    pha
    phx
    stx.b battle_nmi_scratch_9
    lda.w numbered_figure
    sta.b battle_nmi_scratch_8
    jsr.w BattleGfxFindNumberPlace
    ldx.b battle_nmi_scratch_9
    jsr.w BattleGfxDrawRowNumber
    plx
    pla
    sta.b battle_nmi_scratch_8
.L5:
    inx
    cpx.w #$0004
    bne .L4
    lda.w numbered_figure
    rts

; @routine C1:2CBF BattleGfxDrawRowNumber
; WHAT IT DOES: Draws one number of a row of hits and moves it on by a step.
; HOW: As BattleGfxDrawNumber, with three differences: an enemy's number is masked with
; the attributes the enemy itself may have, a number that has sunk to the windows is
; taken off the screen, and the tiles are others.
; WAITS: no.
; Entry: a = high byte always 0, x = which of the four, the place from
; BattleGfxFindNumberPlace. Exit: A's low byte unchanged.
    %at($C12CBF, $C12C9A)
BattleGfxDrawRowNumber:
    pha
    lda.w single_number_step,x
    cmp.b #$40
    bne .L1
    stz.w single_number_shown,x
    stz.w single_number_step,x
    pla
    rts
.L1:
    phx
    tax
    lda.l number_jump,x
    sta.b battle_nmi_scratch_9
    plx
    inc.w single_number_step,x
    stz.b battle_nmi_scratch_11+1
    lda.w single_number_width,x
    sta.b battle_nmi_scratch_11
    bpl .L2
    dec.b battle_nmi_scratch_11+1
.L2:
    rep #$20
    lda.b battle_nmi_scratch_6
    sec
    sbc.b battle_nmi_scratch_11
    sta.b battle_nmi_scratch_6
    tdc
    sep #$20
    lda.b battle_nmi_scratch_7
    sec
    sbc.b battle_nmi_scratch_9
    sta.b battle_nmi_scratch_7
    lda.b battle_nmi_scratch_8
    cmp.b #$04
    bcc .L3
    sec
    sbc.b #$04
    asl a
    tay
    lda.w enemy_sprite_flags_mask,y
    sta.b battle_nmi_scratch_8
    bra .L4
.L3:
    lda.b #$FF
    sta.b battle_nmi_scratch_8
.L4:
    lda.b battle_sprite_next
    rep #$20
    asl a
    asl a
    tay
    tdc
    sep #$20
    lda.w single_number_shown,x
    and.b #$80
    bne .L5
    lda.b #$38
    bra .L6
.L5:
    lda.b #$3A
.L6:
    and.b battle_nmi_scratch_8
    sta.w sprite_table+3,y
    sta.w sprite_table+7,y
    lda.b battle_nmi_scratch_6
    sta.w sprite_table,y
    lda.b battle_nmi_scratch_6+1
    and.b #$01
    beq .L7
    phx
    lda.w sprite_high_group,y
    tax
    lda.w sprite_high_bits,x
    ora.w sprite_high_left,y
    sta.w sprite_high_bits,x
    plx
.L7:
    rep #$20
    lda.b battle_nmi_scratch_6
    clc
    adc.w #$0010
    sta.b battle_nmi_scratch_6
    tdc
    sep #$20
    lda.b battle_nmi_scratch_6
    sta.w sprite_table+4,y
    lda.b battle_nmi_scratch_6+1
    and.b #$01
    beq .L8
    phx
    lda.w sprite_high_group+4,y
    tax
    lda.w sprite_high_bits,x
    ora.w sprite_high_left+4,y
    sta.w sprite_high_bits,x
    plx
.L8:
    lda.b battle_nmi_scratch_7
    cmp.b #$97
    bcc .L9
    lda.b #$E0
.L9:
    sta.w sprite_table+1,y
    sta.w sprite_table+5,y
    lda.l row_number_tiles,x
    sta.w sprite_table+2,y
    inc a
    inc a
    sta.w sprite_table+6,y
    inc.b battle_sprite_next
    inc.b battle_sprite_next
    pla
    rts
