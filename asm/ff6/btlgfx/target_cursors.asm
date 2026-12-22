; The hands that point at targets, and the arrow over the member whose menu is open.

; @routine C1:B3AD BattleGfxStartRoulette
; WHAT IT DOES: Starts the hand that jumps from target to target and stops at one by chance.
; HOW: Clears its state, lets it run quickly for 128 to 255 passes, and raises $62B5, by
; which each frame's sprite work goes. The same number picks the target it starts from.
; WAITS: no.
; Entry: A's high byte is handed on. Exit: nothing.
    %at($C1B3AD, $C1B35E)
BattleGfxStartRoulette:
    stz.w roulette_slow
    stz.w roulette_stopped
    stz.w roulette_member
    stz.w roulette_enemy
    jsr.w BattleGfxRandom
    and.b #$7F
    clc
    adc.b #$80
    sta.w roulette_place
    sta.w roulette_quick_passes
    inc.w roulette_on
    rts

; @routine C1:B3CB BattleGfxRunRoulette
; WHAT IT DOES: One frame of the hand that picks a target by chance: quick at first, then
; slow, then at rest; at the end the battle program gets the target.
; HOW: Quick, it moves every fourth frame while $62BA counts down. Then a chance number of
; 8 to 15 slow moves follows, one in eight frames; then 32 frames of rest that count only
; on odd frames, blinking, since the even ones draw nothing. The target's bits then go from
; $62BB (members) and $62BC (enemies) to $2F42. Members with bit 7 set in $2EBD of their
; record are passed over. The hand goes to the next free sprite, counted by $71.
; Original bugs: the test for whether there is any target at all takes the passed over
; members' bits from the enemies instead of from the members; and so, when only such
; members are left, the search for the next target never ends.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C1B3CB, $C1B37C)
BattleGfxRunRoulette:
    lda.w roulette_on
    beq .L4
    stz.b battle_nmi_scratch_8
    tdc
    tax
.L1:
    lda.w member_roulette_barred,x
    asl a
    ror.b battle_nmi_scratch_8
    txa
    clc
    adc.b #$20
    tax
    cpx.w #$0080
    bne .L1
    lda.b battle_nmi_scratch_8
    lsr a
    lsr a
    lsr a
    lsr a
    eor.b #$FF
    sta.b battle_nmi_scratch_8
    lda.w members_in_battle
    and.w members_targetable_a
    and.w members_targetable_b
    and.w members_targetable_c
    sta.b battle_nmi_scratch_6
    lda.b enemies_seen
    and.b battle_nmi_scratch_8
    ora.b battle_nmi_scratch_6
    beq .L4
    lda.w roulette_stopped
    beq .L2
    lda.b battle_clock
    and.b #$01
    beq .L4
    dec.w roulette_steps_left
    bne .L3
    ldx.w roulette_member
    stx.w roulette_target
    stz.w roulette_on
    rts
.L2:
    lda.w roulette_slow
    beq .L5
    lda.b battle_clock
    and.b #$07
    bne .L9
    dec.w roulette_steps_left
    bne .L7
    inc.w roulette_stopped
    lda.b #$20
    sta.w roulette_steps_left
.L3:
    jmp.w .L9
.L4:
    jmp.w .L15
.L5:
    lda.w roulette_quick_passes
    bne .L6
    jsr.w BattleGfxRandom
    and.b #$07
    clc
    adc.b #$08
    sta.w roulette_steps_left
    inc.w roulette_slow
.L6:
    dec.w roulette_quick_passes
    lda.b battle_clock
    and.b #$03
    bne .L9
.L7:
    inc.w roulette_place
    lda.w roulette_place
    and.b #$08
    beq .L8
    lda.w roulette_place
    and.b #$07
    tax
    lda.w members_in_battle
    and.w members_targetable_a
    and.w members_targetable_b
    and.w members_targetable_c
    and.b battle_nmi_scratch_8
    and.l number_bits,x
    beq .L7
    sta.w roulette_member
    stz.w roulette_enemy
    bra .L9
.L8:
    lda.w roulette_place
    and.b #$07
    tax
    lda.b enemies_seen
    and.l number_bits,x
    beq .L7
    sta.w roulette_enemy
    stz.w roulette_member
.L9:
    ldx.w #$38E0
    stx.b battle_nmi_scratch_8
    lda.w roulette_member
    beq .L12
    jsr.w BattleGfxNumberOfBit
    asl a
    tax
    lda.w member_hand_offset,x
    beq .L10
    lda.b #$78
    sta.b battle_nmi_scratch_8+1
.L10:
    lda.w member_hand_x+1,x
    and.b #$01
    bne .L11
    lda.w member_hand_y+1,x
    and.b #$01
    bne .L11
    lda.w member_hand_x,x
    sta.b battle_nmi_scratch_6
    lda.w member_hand_y,x
    sta.b battle_nmi_scratch_6+1
    bra .L14
.L11:
    lda.b #$E0
    sta.b battle_nmi_scratch_6
    sta.b battle_nmi_scratch_6+1
    bra .L14
.L12:
    lda.w roulette_enemy
    beq .L15
    jsr.w BattleGfxNumberOfBit
    asl a
    tax
    lda.w enemy_hand_offset,x
    beq .L13
    lda.b #$78
    sta.b battle_nmi_scratch_8+1
.L13:
    lda.w enemy_hand_x+1,x
    and.b #$01
    bne .L11
    lda.w enemy_hand_y+1,x
    and.b #$01
    bne .L11
    lda.w enemy_hand_x,x
    sta.b battle_nmi_scratch_6
    lda.w enemy_hand_y,x
    sta.b battle_nmi_scratch_6+1
.L14:
    lda.b battle_sprite_next
    rep #$20
    asl a
    asl a
    tax
    lda.b battle_nmi_scratch_6
    sta.w sprite_table,x
    lda.b battle_nmi_scratch_8
    sta.w sprite_table+2,x
    tdc
    sep #$20
    inc.b battle_sprite_next
.L15:
    rts

; @routine C1:B514 BattleGfxResetHands
; WHAT IT DOES: Gives the ten hands their usual attributes and the first four their tiles.
; HOW: $38 into the last of each hand's four bytes at $88E3; tiles $E0, $E0, $E0 and $E2
; at $7A6F.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C1B514, $C1B4C5)
BattleGfxResetHands:
    tdc
    tax
    lda.b #$38
.L1:
    sta.w hand_cursors+3,x
    inx
    inx
    inx
    inx
    cpx.w #$0028
    bne .L1
    ldx.w #$E0E0
    stx.w menu_hand_tiles
    ldx.w #$E2E0
    stx.w menu_hand_tiles+2
    rts

; @routine C1:B53D BattleGfxDrawHands
; WHAT IT DOES: Each frame, turns the menu arrow and the ten hands into sprites.
; HOW: The arrow, sprite 6, stands over the member whose command menu is open; it is put
; off the screen while the menu is not at rest or the member is out of sight. A hand has
; four bytes from $88E3 on: whether it shows, x, y and attributes. The first four are the
; menus' and go to sprites 60 to 63: the second one follows a list and shows only in the
; list's lines, the third comes from $7BB5, the fourth changes its look every 16 frames by
; the pairs of tile and attributes at C1:B531. The other six point at the targets, worked
; out by a routine of their own, and go to the first six sprites.
; WAITS: no.
; Entry: A's high byte, which is 0. Exit: nothing.
    %at($C1B53D, $C1B4EE)
BattleGfxDrawHands:
    sep #$10
    lda.w member_cursor_off
    bne .L1
    lda.w figure_transfers_off
    bne .L1
    lda.w menu_arrow_on
    beq .L1
    lda.w menu_member
    asl a
    asl a
    asl a
    asl a
    asl a
    tax
    rep #$10
    jsr.w BattleGfxFloatOffset
    sep #$10
    lda.w menu_member
    asl a
    tax
    lda.w member_middle_x+1,x
    and.b #$01
    bne .L1
if !JP == 0
    lda.w member_middle_y+1,x
else
    lda.w jp_member_middle_y+1,x
endif
    and.b #$01
    bne .L1
    lda.w member_middle_x,x
    sec
    sbc.b #$08
    sta.w sprite_table+24
    lda.w member_middle_y,x
    sec
    sbc.b #$18
    clc
    adc.b battle_nmi_scratch_7
    sta.w sprite_table+25
    lda.b #$2E
    sta.w sprite_table+26
    lda.b #$28
    sta.w sprite_table+27
    bra .L2
.L1:
    lda.b #$E0
    sta.w sprite_table+24
    sta.w sprite_table+25
.L2:
    lda.w held_mark_on
    beq .L3
    lda.w held_mark_x
    sta.w hand_cursors+5
    lda.b #$01
    sta.w hand_cursors+4
    rep #$10
    ldx.w held_mark_y
    cpx.w list_top_line
    bcc .L3
    cpx.w #$00CA
    bcs .L3
    lda.w held_mark_y
    sta.w hand_cursors+6
    bra .L4
.L3:
    stz.w hand_cursors+4
.L4:
    sep #$10
    stz.w hand_cursors+8
    lda.w hand_mark_on
    beq .L5
    lda.w hand_mark_x
    sta.w hand_cursors+9
    inc.w hand_cursors+8
    lda.w hand_mark_y
    sta.w hand_cursors+10
.L5:
    tdc
    tax
    tay
.L6:
    lda.w hand_cursors,y
    bne .L7
    lda.b #$E0
    sta.w sprite_table+496,y
    sta.w sprite_table+497,y
    bra .L8
.L7:
    lda.w menu_hand_x,y
    sta.w sprite_table+496,y
    lda.w menu_hand_y,y
    sta.w sprite_table+497,y
    lda.w hand_cursors+3,y
    sta.w sprite_table+499,y
    lda.w menu_hand_tiles,x
    sta.w sprite_table+498,y
.L8:
    inx
    iny
    iny
    iny
    iny
    cpy.b #$0C
    bne .L6
    lda.w hand_cursors,y
    bne .L9
    lda.b #$E0
    sta.w sprite_table+496,y
    sta.w sprite_table+497,y
    bra .L10
.L9:
    lda.w menu_hand_x,y
    sta.w sprite_table+496,y
    lda.w menu_hand_y,y
    sta.w sprite_table+497,y
    lda.b battle_clock
    lsr a
    lsr a
    lsr a
    and.b #$02
    sta.b battle_nmi_scratch_6
    lda.w hand_cursors+3,y
    asl a
    asl a
    clc
    adc.b battle_nmi_scratch_6
    tax
    lda.l hand_looks,x
    sta.w sprite_table+498,y
    lda.l hand_looks+1,x
    sta.w sprite_table+499,y
.L10:
    jsr.w BattleGfxPlaceTargetHands
    tdc
    tay
.L11:
    lda.w hand_cursors+16,y
    bne .L12
    lda.b #$E0
    sta.w sprite_table,y
    sta.w sprite_table+1,y
    bra .L13
.L12:
    lda.w hand_cursors+17,y
    sta.w sprite_table,y
    lda.w hand_cursors+18,y
    sta.w sprite_table+1,y
    lda.w hand_cursors+19,y
    sta.w sprite_table+3,y
    lda.b #$E0
    sta.w sprite_table+2,y
.L13:
    iny
    iny
    iny
    iny
    cpy.b #$18
    bne .L11
    rep #$10
    rts

; @routine C1:B681 BattleGfxPlaceTargetHands
; WHAT IT DOES: Places a hand at every target chosen in the menu.
; HOW: The chosen members' bits are at $7B7D, the enemies' at $7B7E. One side's hands are
; shown: the members' if any of them is chosen. When $7B7F says both sides are chosen, the
; two take turns frame by frame. A target that has gone, or stands off the screen, gets
; none.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C1B681, $C1B632)
BattleGfxPlaceTargetHands:
    tdc
    tax
    lda.b #$38
.L1:
    sta.w hand_cursors+19,x
    stz.w hand_cursors+16,x
    sta.w hand_cursors+31,x
    stz.w hand_cursors+28,x
    inx
    inx
    inx
    inx
    cpx.b #$0C
    bne .L1
    lda.w several_targets_chosen
    beq .L2
    lda.b battle_clock
    and.b #$01
    beq .L3
    bra .L7
.L2:
    lda.w target_members
    beq .L7
.L3:
    tdc
    tax
    tay
    lda.w target_members
    and.w members_in_battle
    and.w members_targetable_a
    and.w members_targetable_b
    and.w members_targetable_c
    sta.b battle_nmi_scratch_6
.L4:
    lsr.b battle_nmi_scratch_6
    bcc .L6
    lda.w member_hand_offset,y
    beq .L5
    lda.b #$78
    sta.w hand_cursors+19,x
.L5:
    lda.w member_hand_x+1,y
    and.b #$01
    bne .L6
    lda.w member_hand_y+1,y
    and.b #$01
    bne .L6
    lda.w member_hand_y,y
    cmp.b #$A0
    bcs .L6
    lda.b #$01
    sta.w hand_cursors+16,x
    lda.w member_hand_x,y
    sta.w hand_cursors+17,x
    lda.w member_hand_y,y
    sta.w hand_cursors+18,x
.L6:
    iny
    iny
    inx
    inx
    inx
    inx
    cpx.b #$18
    bne .L4
    bra .L11
.L7:
    tdc
    tax
    tay
    lda.w target_enemies
    and.b enemies_seen
    sta.b battle_nmi_scratch_6
.L8:
    lsr.b battle_nmi_scratch_6
    bcc .L10
    lda.w enemy_hand_offset,y
    beq .L9
    lda.b #$78
    sta.w hand_cursors+19,x
.L9:
    lda.w enemy_hand_x+1,y
    and.b #$01
    bne .L10
    lda.w enemy_hand_y+1,y
    and.b #$01
    bne .L10
    lda.w enemy_hand_y,y
    cmp.b #$A0
    bcs .L10
    lda.b #$01
    sta.w hand_cursors+16,x
    lda.w enemy_hand_x,y
    sta.w hand_cursors+17,x
    lda.w enemy_hand_y,y
    sta.w hand_cursors+18,x
.L10:
    iny
    iny
    inx
    inx
    inx
    inx
    cpx.b #$18
    bne .L8
.L11:
    rts
