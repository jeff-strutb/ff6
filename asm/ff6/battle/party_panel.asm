; What the windows at the foot of the screen show: gauges, points, ailments and the monsters' names.

; @routine C2:5C54 BattlePanelGauges
; WHAT IT DOES: Copies the party's gauges to where the display reads them.
; HOW: For each of the four, three bytes: how full the turn gauge is, less 1, the morph
; gauge and the doom count.
; WAITS: no.
; Entry: nothing. Exit: $FF, the counter run out.
    %at($C25C54, $C25C3C)
BattlePanelGauges:
    sep #$30
    ldx.b #$06
    ldy.b #$03
.L1:
    lda.w fighter_gauge,x
    dec a
    sta.w member_wait_gauge,y
    lda.w member_morph_left,x
    sta.w member_morph_gauge,y
    lda.w doom_timer,x
    sta.w member_countdown,y
    dex
    dex
    dey
    bpl .L1
    rts

; @routine C2:5C73 BattleMonsterListMake
; WHAT IT DOES: Lists the monsters' names with how many there are of each, and works out
; how hard it is to run from them.
; HOW: Four names at $200D with four counts at $2015; $3ECA counts the names. Counted
; are the monsters who are there, in reach and not down, unless bit 2 of $3C9D hides the
; name. Each adds 2 to $3A3B, or 6 if bit 0 of $3C88 is set. Bit 1 of $B1 means there is
; no escape: with both halves of monsters around the party (formation 2), for a monster
; with bit 3 of $3C88, which also sets bit 2, and for $3A42. When the party stands on
; either side of them (formation 3), or with bit 6 of $B0, running takes no time.
; WAITS: no.
; Entry: nothing. Exit: $0C, the counter run out.
    %at($C25C73, $C25C5B)
BattleMonsterListMake:
    rep #$20
    ldy.b #$08
.L1:
    tdc
    sta.w enemy_window_monsters+6,y
    dec a
    sta.w monster_number+10,y
    dey
    dey
    bne .L1
    sep #$20
    lda.b #$06
    trb.b battle_marks
    lda.w sides_stand
    cmp.b #$02
    bne .L2
    lda.w enemies_on_left
    and.w enemies_left
    beq .L2
    lda.w enemies_on_right
    and.w enemies_left
    beq .L2
    lda.b #$02
    tsb.b battle_marks
.L2:
    stz.w run_distance
    stz.w panel_name_total
.L3:
    lda.w fighter_marks_2+7,y
    lsr a
    bcc .L8
    lda.w battler_bit+9,y
    bit.w monsters_fallen
    bne .L8
    bit.w battlers_in_play+1
    beq .L8
    lda.w fighter_states_1+8,y
    bit.b #$C2
    bne .L8
    lda.w monster_traits+8,y
    lsr a
    bit.b #$04
    beq .L4
    lda.b #$06
    tsb.b battle_marks
.L4:
    tdc
    rol a
    sec
    rol a
    asl a
    adc.w run_distance
    sta.w run_distance
    lda.w battler_nature+8,y
    bit.b #$04
    bne .L8
    rep #$20
    ldx.b #$00
.L5:
    lda.w enemy_window_monsters,x
    bpl .L6
    lda.w monster_name,y
    sta.w enemy_window_monsters,x
    inc.w panel_name_total
.L6:
    cmp.w monster_name,y
    bne .L7
    inc.w enemy_window_counts,x
    bra .L8
.L7:
    inx
    inx
    cpx.b #$08
    bcc .L5
.L8:
    sep #$20
    iny
    iny
    cpy.b #$0C
    bcc .L3
    lda.w sides_stand
    cmp.b #$03
    beq .L9
    lda.b battle_start_marks
    bit.b #$40
    beq .L10
.L9:
    stz.w run_distance
.L10:
    lda.w party_enemies_standing
    beq .L11
    lda.b #$02
    tsb.b battle_marks
.L11:
    rts

; @routine C2:5D26 BattlePanelVitals
; WHAT IT DOES: Copies the party's points and ailments to where the display reads them.
; HOW: Six words for each of the four: hit points now and at most, magic points now and
; at most, and the two words of ailments.
; WAITS: no.
; Entry: nothing. Exit: y $FE, the counter run out.
    %at($C25D26, $C25D0E)
BattlePanelVitals:
    php
    rep #$20
    sep #$10
    ldy.b #$06
.L1:
    lda.w fighter_hp,y
    sta.w panel_hp,y
    lda.w fighter_hp_most,y
    sta.w panel_hp_most,y
    lda.w fighter_mp,y
    sta.w panel_mp,y
    lda.w fighter_mp_most,y
    sta.w panel_mp_most,y
    lda.w fighter_states_1,y
    sta.w panel_ailments,y
    lda.w fighter_states_2,y
    sta.w panel_states,y
    dey
    dey
    bpl .L1
    plp
    rts
