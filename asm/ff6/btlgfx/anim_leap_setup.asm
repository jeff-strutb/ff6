; Battle animations: the line from who acts to whom he aims at.

; @routine C1:E20F BattleGfxAnimLineBetweenBattlers
; WHAT IT DOES: Sets the ends of a line from the slot's owner to its target, as they stand.
; HOW: Middle and lower edge of each, from the enemies' or the party's tables; the far end is
; four dots lower.
; WAITS: no.
; Entry: acc: high byte 0. Exit: $614C and $614D, the near end; $614E and $614F, the far one.
    %at($C1E20F, $C1E1AA)
BattleGfxAnimLineBetweenBattlers:
    ldx.w animation_slot
    lda.w slot_owner,x
    bpl .L1
    and.b #$7F
    sec
    sbc.b #$04
    asl a
    tay
    lda.w enemy_middle_x,y
    sta.w line_start
    lda.w enemy_feet_y,y
    sta.w line_start+1
    bra .L2
.L1:
    and.b #$03
    asl a
    tay
    lda.w member_middle_x,y
    sta.w line_start
    lda.w member_feet_y,y
    sta.w line_start+1
.L2:
    lda.w slot_target,x
    bpl .L3
    and.b #$7F
    sec
    sbc.b #$04
    asl a
    tay
    lda.w enemy_middle_x,y
    sta.w line_end
    lda.w enemy_feet_y,y
    clc
    adc.b #$04
    sta.w line_end+1
    bra .L4
.L3:
    and.b #$03
    asl a
    tay
    lda.w member_middle_x,y
    sta.w line_end
    lda.w member_feet_y,y
    clc
    adc.b #$04
    sta.w line_end+1
.L4:
    rts

; @routine C1:E26D BattleGfxAnimSetLineByPlaces
; WHAT IT DOES: Script command: sets the slot's line from the place at its owner to the place
; on its target.
; HOW: The two places were found when the slot was started. When $64BA is not 0 the far end
; is 24 dots higher.
; WAITS: no.
; Entry: nothing. Exit: as C1:E29C.
    %at($C1E26D, $C1E208)
BattleGfxAnimSetLineByPlaces:
    ldx.w animation_slot
    lda.w slot_start_x,x
    sta.w line_start
    lda.w slot_start_y,x
    sta.w line_start+1
    lda.w slot_end_x,x
    sta.w line_end
    lda.w party_in_armour
    and.b #$FF
    beq .L1
    lda.w slot_end_y,x
    sec
    sbc.b #$18
    bra .L2
.L1:
    lda.w slot_end_y,x
.L2:
    sta.w line_end+1
    bra BattleGfxAnimKeepLine

; @routine C1:E299 BattleGfxAnimSetLineByBattlers
; WHAT IT DOES: Script command: sets the slot's line from where its owner stands to where its
; target does.
; HOW: The ends come from C1:E20F, the rest is C1:E29C.
; WAITS: no.
; Entry: acc: high byte 0. Exit: as C1:E29C.
    %at($C1E299, $C1E234)
BattleGfxAnimSetLineByBattlers:
    jsr.w BattleGfxAnimLineBetweenBattlers

; @routine C1:E29C BattleGfxAnimKeepLine
; WHAT IT DOES: Works out a line's directions and lengths and gives them to the slot.
; HOW: C2:DCC8 finds both. The longer of the two lengths is the number of steps, all of them
; at $74D9 and those left at $74D7. The commands that use this have no parameter, so the
; script is set back by one.
; WAITS: no.
; Entry: the ends at $614C to $614F. Exit: the number of steps and the slot.
    %at($C1E29C, $C1E237)
BattleGfxAnimKeepLine:
    jsl BattleGfxMeasureWay
    ldx.w animation_slot
    rep #$20
    dec.b anim_script_at
    lda.w line_directions
    sta.w slot_distance_gone+1,x
    lda.w line_lengths
    sta.w slot_distance,x
    tdc
    sep #$20
    lda.w line_lengths
    cmp.w line_lengths+1
    bcc .L1
    lda.w line_lengths
    bra .L2
.L1:
    lda.w line_lengths+1
.L2:
    sta.w slot_distance_across,x
    sta.w slot_distance_gone,x
    stz.w slot_line_remainder,x
    stz.w slot_orbit_angle,x
    rts
