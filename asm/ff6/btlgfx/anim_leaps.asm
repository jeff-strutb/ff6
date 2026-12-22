; Battle animations: battlers that leap to their target and back in a high arc.

; @routine C1:DD55 BattleGfxAnimEnemyLeapsBack
; WHAT IT DOES: Script command: takes the leaping enemy one frame back to where he stood.
; HOW: C1:DDEC moves him; the arc's height is added to his upper edge here. Parameters: the
; steps in a frame, and how far the script goes back. At the end he gets the place kept at
; $64E8 and $64EA.
; WAITS: no; the script comes round again in the next frame.
; Entry: nothing. Exit: 0 and the slot.
    %at($C1DD55, $C1DCF0)
BattleGfxAnimEnemyLeapsBack:
    tdc
    inc a
    jsr.w BattleGfxAnimMoveLeapingEnemy
    ldx.w animation_slot
    lda.b [anim_script_at]
    sta.b display_scratch_12
    stz.b display_scratch_12+1
    rep #$20
    lda.w slot_distance_across,x
    sec
    sbc.b display_scratch_12
    sta.w slot_distance_across,x
    bpl .L1
    lda.w slot_wave_angle,x
    sta.w enemy_left_x,y
    lda.w slot_leap_start_y,x
    sta.w enemy_top_y,y
    inc.b anim_script_at
    bra .L2
.L1:
    lda.b display_scratch_3
    clc
    adc.b display_scratch_13
    sta.w enemy_top_y,y
    ldy.w #$0001
    lda.b [anim_script_at],y
    and.w #$00FF
    sta.b display_scratch_10
    lda.b anim_script_at
    sec
    sbc.b display_scratch_10
    sta.b anim_script_at
.L2:
    tdc
    sep #$20
    ldx.w animation_slot
    rts

; @routine C1:DDA0 BattleGfxAnimEnemyLeapsAhead
; WHAT IT DOES: Script command: takes the leaping enemy one frame on toward his target.
; HOW: As C1:DD55. At the end he stands without the arc, and the steps are counted anew for
; the way back.
; WAITS: no; the script comes round again in the next frame.
; Entry: nothing. Exit: 0 and the slot.
    %at($C1DDA0, $C1DD3B)
BattleGfxAnimEnemyLeapsAhead:
    tdc
    jsr.w BattleGfxAnimMoveLeapingEnemy
    ldx.w animation_slot
    lda.b [anim_script_at]
    sta.b display_scratch_12
    stz.b display_scratch_12+1
    rep #$20
    lda.w slot_distance_across,x
    sec
    sbc.b display_scratch_12
    sta.w slot_distance_across,x
    bpl .L1
    lda.b display_scratch_3
    sta.w enemy_top_y,y
    lda.w slot_distance_gone,x
    and.w #$00FF
    sta.w slot_distance_across,x
    inc.b anim_script_at
    bra .L2
.L1:
    lda.b display_scratch_3
    clc
    adc.b display_scratch_13
    sta.w enemy_top_y,y
    ldy.w #$0001
    lda.b [anim_script_at],y
    and.w #$00FF
    sta.b display_scratch_10
    lda.b anim_script_at
    sec
    sbc.b display_scratch_10
    sta.b anim_script_at
.L2:
    tdc
    sep #$20
    ldx.w animation_slot
    rts

; @routine C1:DDEC BattleGfxAnimMoveLeapingEnemy
; WHAT IT DOES: Moves a leaping enemy along his line and finds how high the arc is there.
; HOW: $80AB and $80B7 have how far he is from where he stood; that and the place kept at
; $64E8 and $64EA give his left and upper edge. The arc is half a turn of the sine over the
; whole leap, 32 dots high: the steps left are multiplied by 65535 over all of them.
; WAITS: no.
; Entry: back: 1 to go back, 0 to go ahead, its high byte 0. Exit: the enemy's place in the
; tables; $14, his upper edge without the arc; $28, the arc, below 0 for up.
    %at($C1DDEC, $C1DD87)
BattleGfxAnimMoveLeapingEnemy:
    pha
    ldx.w animation_slot
    lda.w slot_owner,x
    and.b #$7F
    sec
    sbc.b #$04
    asl a
    tay
    sty.w anim_owner_record
    lda.b [anim_script_at]
    rep #$20
    sta.b display_scratch_12
    lda.w enemy_leap_across,y
    sta.b display_scratch_1
    lda.w enemy_leap_down,y
    sta.b display_scratch_2
    tdc
    sep #$20
    pla
    beq .L1
    jsr.w BattleGfxAnimLineBack
    bra .L2
.L1:
    jsr.w BattleGfxAnimLineAhead
.L2:
    ldx.w animation_slot
    lda.b #$FF
    sta.l WRDIVL
    sta.l WRDIVH
    lda.w slot_distance_gone,x
    sta.l WRDIVB
    ldy.w anim_owner_record
    rep #$20
    lda.b display_scratch_1
    sta.w enemy_leap_across,y
    clc
    adc.w slot_wave_angle,x
    sta.w enemy_left_x,y
    lda.b display_scratch_2
    sta.w enemy_leap_down,y
    clc
    adc.w slot_leap_start_y,x
    pha
    sta.w enemy_top_y,y
    lda.w slot_distance_across,x
    and.w #$00FF
    sta.b display_scratch_10
    lda.l RDDIVL
    sta.b display_scratch_11
    jsr.w BattleGfxMultiplyWordByByteLow
    tdc
    sep #$20
    ldx.w #$0020
    stx.b display_scratch_11
    lda.b display_scratch_12+1
    lsr a
    clc
    adc.b #$80
    jsr.w BattleGfxSineTimes
    plx
    stx.b display_scratch_3
    ldy.w anim_owner_record
    ldx.w animation_slot
    rts

; @routine C1:DE79 BattleGfxAnimEnemyOnArc
; WHAT IT DOES: Puts the slot's enemy at a place on an arc that is given by an angle and a
; distance. Nothing found calls it; C1:E92C is its fellow for party members.
; HOW: The way at $74DB and the distance gone at $74D9 give the place, counted from where he
; stood. The arc is half a turn of the sine over the length at $74DC, 32 dots high; a length
; above 255 counts as 255.
; WAITS: no.
; Entry: acc: high byte 0. Exit: nothing.
    %at($C1DE79, $C1DE14)
BattleGfxAnimEnemyOnArc:
    ldx.w animation_slot
    lda.w slot_owner,x
    and.b #$7F
    sec
    sbc.b #$04
    asl a
    tay
    sty.w anim_owner_record
    lda.w slot_distance_gone,x
    sta.b display_scratch_11
    lda.w slot_distance_gone+1,x
    sta.b display_scratch_11+1
    lda.w slot_direction,x
    clc
    adc.b #$40
    jsr.w BattleGfxSineTimes
    ldx.w animation_slot
    ldy.w anim_owner_record
    rep #$20
    lda.b display_scratch_13
    clc
    adc.w slot_wave_angle,x
    sta.w enemy_left_x,y
    tdc
    sep #$20
    lda.w slot_direction,x
    jsr.w BattleGfxSineTimes
    ldx.w animation_slot
    lda.b #$FF
    sta.l WRDIVL
    sta.l WRDIVH
    lda.w slot_distance+1,x
    beq .L1
    lda.b #$FF
    bra .L2
.L1:
    lda.w slot_distance,x
.L2:
    sta.l WRDIVB
    ldy.w anim_owner_record
    lda.w slot_distance_gone,x
    rep #$20
    sta.b display_scratch_10
    lda.b display_scratch_13
    pha
    lda.l RDDIVL
    sta.b display_scratch_11
    jsr.w BattleGfxMultiplyWordByByteLow
    tdc
    sep #$20
    ldx.w #$0020
    stx.b display_scratch_11
    lda.b display_scratch_12+1
    lsr a
    clc
    adc.b #$80
    jsr.w BattleGfxSineTimes
    ldy.w anim_owner_record
    ldx.w animation_slot
    rep #$20
    pla
    clc
    adc.b display_scratch_13
    clc
    adc.w slot_leap_start_y,x
    sta.w enemy_top_y,y
    tdc
    sep #$20
    rts

; @routine C1:E0C9 BattleGfxAnimMoveLeapingMember
; WHAT IT DOES: Moves a leaping party member along his line and puts him on the arc.
; HOW: His shifts at $61C5 and $61C7 say how far he is from where he stood, and $61D2 how
; high the arc is there. The slot's own picture goes with him by $74CE and $74D0, unless
; $EBFA says that he moves alone. The arc is half a turn of the sine over the whole leap;
; its height is the script's third parameter.
; WAITS: no.
; Entry: back: 1 to go back, 0 to go ahead, its high byte 0. Exit: 0.
    %at($C1E0C9, $C1E064)
BattleGfxAnimMoveLeapingMember:
    pha
    jsr.w BattleGfxAnimFindOwnerRecord
    lda.b [anim_script_at]
    rep #$20
    sta.b display_scratch_12
    lda.w member_leap_x,y
    sta.b display_scratch_1
    lda.w member_leap_y,y
    sta.b display_scratch_2
    tdc
    sep #$20
    pla
    beq .L1
    jsr.w BattleGfxAnimLineBack
    bra .L2
.L1:
    jsr.w BattleGfxAnimLineAhead
.L2:
    ldx.w animation_slot
    lda.b #$FF
    sta.l WRDIVL
    sta.l WRDIVH
    lda.w slot_distance_gone,x
    sta.l WRDIVB
    ldy.w anim_owner_record
    rep #$20
    lda.w leap_moves_battler_only
    and.w #$00FF
    beq .L3
    lda.b display_scratch_1
    sta.w member_leap_x,y
    lda.b display_scratch_2
    sta.w member_leap_y,y
    bra .L4
.L3:
    lda.b display_scratch_1
    sta.w member_leap_x,y
    sta.w slot_offset_x,x
    lda.b display_scratch_2
    sta.w member_leap_y,y
    sta.w slot_offset_y,x
.L4:
    lda.w slot_distance_across,x
    and.w #$00FF
    sta.b display_scratch_10
    lda.l RDDIVL
    sta.b display_scratch_11
    jsr.w BattleGfxMultiplyWordByByteLow
    tdc
    sep #$20
    ldy.w #$0002
    lda.b [anim_script_at],y
    sta.b display_scratch_11
    stz.b display_scratch_11+1
    lda.b display_scratch_12+1
    lsr a
    clc
    adc.b #$80
    jsr.w BattleGfxSineTimes
    ldy.w anim_owner_record
    ldx.w animation_slot
    rep #$20
    lda.w leap_moves_battler_only
    and.w #$00FF
    bne .L5
    lda.w slot_offset_y,x
    clc
    adc.b display_scratch_13
    sta.w slot_offset_y,x
.L5:
    lda.b display_scratch_13
    sta.w member_shift_y_b,y
    tdc
    sep #$20
    rts

; @routine C1:E170 BattleGfxAnimMemberLeapsAhead
; WHAT IT DOES: Script command: takes the leaping party member one frame on toward his
; target.
; HOW: Parameters: the steps in a frame, how far the script goes back, and the arc's height.
; At the end he stands without the arc, and the steps are counted anew for the way back.
; WAITS: no; the script comes round again in the next frame.
; Entry: nothing. Exit: 0 and the slot.
    %at($C1E170, $C1E10B)
BattleGfxAnimMemberLeapsAhead:
    tdc
    jsr.w BattleGfxAnimMoveLeapingMember
    ldx.w animation_slot
    lda.b [anim_script_at]
    sta.b display_scratch_12
    stz.b display_scratch_12+1
    jsr.w BattleGfxAnimFindOwnerRecord
    rep #$20
    lda.w slot_distance_across,x
    sec
    sbc.b display_scratch_12
    sta.w slot_distance_across,x
    bpl .L2
    lda.w leap_moves_battler_only
    and.w #$00FF
    bne .L1
    lda.w member_leap_y,y
    sta.w slot_offset_y,x
.L1:
    lda.w slot_distance_gone,x
    and.w #$00FF
    sta.w slot_distance_across,x
    tdc
    sta.w member_shift_y_b,y
    inc.b anim_script_at
    inc.b anim_script_at
    bra .L3
.L2:
    ldy.w #$0001
    lda.b [anim_script_at],y
    and.w #$00FF
    sta.b display_scratch_10
    lda.b anim_script_at
    sec
    sbc.b display_scratch_10
    sta.b anim_script_at
.L3:
    tdc
    sep #$20
    ldx.w animation_slot
    rts

; @routine C1:E1C6 BattleGfxAnimMemberLeapsBack
; WHAT IT DOES: Script command: takes the leaping party member one frame back to where he
; stood.
; HOW: Parameters as for C1:E170. At the end all his shifts are cleared, and the slot's
; shift down.
; WAITS: no; the script comes round again in the next frame.
; Entry: nothing. Exit: 0 and the slot.
    %at($C1E1C6, $C1E161)
BattleGfxAnimMemberLeapsBack:
    tdc
    inc a
    jsr.w BattleGfxAnimMoveLeapingMember
    ldx.w animation_slot
    lda.b [anim_script_at]
    sta.b display_scratch_12
    stz.b display_scratch_12+1
    jsr.w BattleGfxAnimFindOwnerRecord
    rep #$20
    lda.w slot_distance_across,x
    sec
    sbc.b display_scratch_12
    sta.w slot_distance_across,x
    bpl .L1
    stz.w slot_offset_y,x
    tdc
    sta.w member_shift_y_b,y
    sta.w member_leap_x,y
    sta.w member_leap_y,y
    inc.b anim_script_at
    inc.b anim_script_at
    bra .L2
.L1:
    ldy.w #$0001
    lda.b [anim_script_at],y
    and.w #$00FF
    sta.b display_scratch_10
    lda.b anim_script_at
    sec
    sbc.b display_scratch_10
    sta.b anim_script_at
.L2:
    tdc
    sep #$20
    ldx.w animation_slot
    rts

; @routine C1:E92C BattleGfxAnimMemberOnArc
; WHAT IT DOES: Puts the slot's party member, and the slot's picture with him, at a place on
; an arc that is given by an angle and a distance.
; HOW: The way at $74DB and the distance gone at $74D9 give his shifts. The arc is half a
; turn of the sine over the length at $74DC, 32 dots high, and goes to $61D2; a length above
; 255 counts as 255.
; WAITS: no.
; Entry: the slot. Exit: 0, the slot and the member's record.
    %at($C1E92C, $C1E8C7)
BattleGfxAnimMemberOnArc:
    lda.w slot_distance_gone,x
    sta.b display_scratch_11
    lda.w slot_distance_gone+1,x
    sta.b display_scratch_11+1
    lda.w slot_direction,x
    clc
    adc.b #$40
    jsr.w BattleGfxSineTimes
    jsr.w BattleGfxAnimFindOwnerRecord
    rep #$20
    lda.b display_scratch_13
    sta.w member_leap_x,y
    sta.w slot_offset_x,x
    tdc
    sep #$20
    lda.w slot_direction,x
    jsr.w BattleGfxSineTimes
    ldx.w animation_slot
    lda.b #$FF
    sta.l WRDIVL
    sta.l WRDIVH
    lda.w slot_distance+1,x
    beq .L1
    lda.b #$FF
    bra .L2
.L1:
    lda.w slot_distance,x
.L2:
    sta.l WRDIVB
    ldy.w anim_owner_record
    lda.w slot_distance_gone,x
    rep #$20
    sta.b display_scratch_10
    lda.b display_scratch_13
    sta.w member_leap_y,y
    sta.w slot_offset_y,x
    lda.l RDDIVL
    sta.b display_scratch_11
    jsr.w BattleGfxMultiplyWordByByteLow
    tdc
    sep #$20
    ldx.w #$0020
    stx.b display_scratch_11
    lda.b display_scratch_12+1
    lsr a
    clc
    adc.b #$80
    jsr.w BattleGfxSineTimes
    ldy.w anim_owner_record
    ldx.w animation_slot
    rep #$20
    lda.b display_scratch_13
    sta.w member_shift_y_b,y
    tdc
    sep #$20
    ldx.w animation_slot
    rts
