; Animation script commands that ask about the figures of a blow, move them, or turn them.
; $5B points into the script, $7AF6 is the slot whose script it is, times 16.

; @routine C2:AF61 BattleGfxMoveEnemyAway
; WHAT IT DOES: Script command: moves the enemy that is struck 256 lines up, off the screen,
; and keeps where it was.
; HOW: Clears the six words at $8057 first and gives that enemy's -8. Its line goes to
; $ECB4 and its number, times 2, to $ECB6. Nothing more is done for a party member.
; WAITS: no.
; Entry: nothing. Exit: the member's number, or 0.
    %at($C2AF61, $C2AF01)
BattleGfxMoveEnemyAway:
    tdc
    tax
.L1:
    stz.w enemy_foot_offset,x
    inx
    cpx.w #$000C
    bne .L1
    ldx.w animation_slot
    lda.w slot_target,x
    bpl .L2
    and.b #$0F
    sec
    sbc.b #$04
    asl a
    tax
    rep #$20
    lda.w #$FFF8
    sta.w enemy_foot_offset,x
    lda.w enemy_top_y,x
    sta.w moved_enemy_y
    sec
    sbc.w #$0100
    sta.w enemy_top_y,x
    stx.w moved_enemy
    tdc
    sep #$20
.L2:
    rtl

; @routine C2:AFF8 BattleGfxSkipIfAsDrawn
; WHAT IT DOES: Script command: goes over a stretch of the script unless the slot's pictures
; are flagged.
; HOW: The flag is the top bit of the slot's byte at $6F88. The operand is the number of
; bytes to go over.
; WAITS: no.
; Entry: the high byte of A, always 0. Exit: that byte with the flags below it if nothing is
; skipped, else 0.
    %at($C2AFF8, $C2AF98)
BattleGfxSkipIfAsDrawn:
    ldx.b anim_script_at
    inx
    stx.b anim_script_at
    ldx.w animation_slot
    lda.w slot_hand,x
    bpl .L1
    rtl
.L1:
    lda.b [anim_script_at]
    rep #$20
    sta.b display_scratch_10
    lda.b anim_script_at
    clc
    adc.b display_scratch_10
    sta.b anim_script_at
    tdc
    sep #$20
    rtl

; @routine C2:B017 BattleGfxSkipUnlessHome
; WHAT IT DOES: Script command: goes over a stretch of the script unless the one who is
; struck is a party member in his place.
; HOW: An enemy is always skipped for, a member if his byte at $61AE is not 0. The operand is
; the number of bytes to go over.
; WAITS: no.
; Entry: the high byte of A, always 0. Exit: that byte with 0 below it, or 0.
    %at($C2B017, $C2AFB7)
BattleGfxSkipUnlessHome:
    ldx.w animation_slot
    lda.w slot_target,x
    bmi .L1
    tay
    lda.w member_stepped_out,y
    beq .L2
.L1:
    ldy.w #$0001
    lda.b [anim_script_at],y
    rep #$20
    sta.b display_scratch_10
    lda.b anim_script_at
    clc
    adc.b display_scratch_10
    sta.b anim_script_at
    tdc
    sep #$20
.L2:
    ldx.b anim_script_at
    inx
    stx.b anim_script_at
    rtl

; @routine C2:B03E BattleGfxSkipIfEC10
; WHAT IT DOES: Script command: goes over a stretch of the script if $EC10 is not 0.
; HOW: The operand is the number of bytes to go over. The slot is read and not used.
; WAITS: no.
; Entry: the high byte of A, always 0. Exit: that byte with 0 below it, or 0.
    %at($C2B03E, $C2AFDE)
BattleGfxSkipIfEC10:
    ldx.b anim_script_at
    inx
    stx.b anim_script_at
    ldx.w animation_slot
    lda.w jump_blows_to_come
    bne .L1
    rtl
.L1:
    lda.b [anim_script_at]
    rep #$20
    sta.b display_scratch_10
    lda.b anim_script_at
    clc
    adc.b display_scratch_10
    sta.b anim_script_at
    tdc
    sep #$20
    rtl

; @routine C2:B281 BattleGfxSwapEnds
; WHAT IT DOES: Script command: makes the one who strikes and the one who is struck change
; parts, with their places.
; HOW: Exchanges the slot's bytes $6A38 and $6A39, and the pair of words at $6F7E with the
; pair at $6F82.
; WAITS: no.
; Entry: nothing. Exit: 0.
    %at($C2B281, $C2B221)
BattleGfxSwapEnds:
    ldx.w animation_slot
    lda.w slot_owner,x
    pha
    lda.w slot_target,x
    sta.w slot_owner,x
    pla
    sta.w slot_target,x
    rep #$20
    lda.w slot_start_x,x
    pha
    lda.w slot_start_y,x
    pha
    lda.w slot_end_x,x
    sta.w slot_start_x,x
    lda.w slot_end_y,x
    sta.w slot_start_y,x
    pla
    sta.w slot_end_y,x
    pla
    sta.w slot_end_x,x
    tdc
    sep #$20
    rtl

; @routine C2:B2B4 BattleGfxTurnParty
; WHAT IT DOES: Script command: turns every party member about.
; HOW: Turns over the mirror bit at $61BE and the side at $7B10, and drops the pose asked for
; at $61C0.
; WAITS: no.
; Entry: nothing. Exit: $80.
    %at($C2B2B4, $C2B254)
BattleGfxTurnParty:
    tdc
    tax
    tay
.L1:
    stz.w member_asked_pose_row,x
    lda.w member_flips,x
    eor.b #$40
    sta.w member_flips,x
    lda.w member_facing_right,y
    eor.b #$01
    sta.w member_facing_right,y
    iny
    txa
    clc
    adc.b #$20
    tax
    cmp.b #$80
    bne .L1
    rtl

; @routine C2:B2D5 BattleGfxPartyStepsDown
; WHAT IT DOES: Script command: takes 4 from the shift of every party member at $61C9.
; HOW: Those without bits 6 and 7 at $2EBD are asked for pose row 4.
; WAITS: no.
; Entry: nothing. Exit: 0.
    %at($C2B2D5, $C2B275)
BattleGfxPartyStepsDown:
    tdc
    tax
    rep #$20
.L1:
    lda.w member_ground_x,x
    sec
    sbc.w #$0004
    sta.w member_ground_x,x
    tdc
    sep #$20
    lda.w member_roulette_barred,x
    and.b #$C0
    bne .L2
    lda.b #$04
    sta.w member_asked_pose_row,x
.L2:
    rep #$20
    txa
    clc
    adc.w #$0020
    tax
    cpx.w #$0080
    bne .L1
    tdc
    sep #$20
    rtl

; @routine C2:B303 BattleGfxPartyStepsUp
; WHAT IT DOES: Script command: adds 4 to the shift of every party member at $61C9.
; HOW: Those without bits 6 and 7 at $2EBD are asked for pose row 3.
; WAITS: no.
; Entry: nothing. Exit: 0.
    %at($C2B303, $C2B2A3)
BattleGfxPartyStepsUp:
    tdc
    tax
    rep #$20
.L1:
    lda.w member_ground_x,x
    clc
    adc.w #$0004
    sta.w member_ground_x,x
    tdc
    sep #$20
    lda.w member_roulette_barred,x
    and.b #$C0
    bne .L2
    lda.b #$03
    sta.w member_asked_pose_row,x
.L2:
    rep #$20
    txa
    clc
    adc.w #$0020
    tax
    cpx.w #$0080
    bne .L1
    tdc
    sep #$20
    rtl

; @routine C2:B331 BattleGfxCarryMember
; WHAT IT DOES: Script command: puts the member who is struck where the slot's flight starts,
; 48 lines higher, and keeps his place.
; HOW: His place goes to $6256 and $625E, one word for each member.
; WAITS: no.
; Entry: the high byte of A, always 0, goes into the index. Exit: 0.
    %at($C2B331, $C2B2D1)
BattleGfxCarryMember:
    jsr.w BattleGfxSlotTargetMember
    ldx.w animation_slot
    lda.w slot_target,x
    asl a
    tax
    rep #$20
    lda.w member_x,y
    sta.w carried_member_x,x
    lda.w member_y,y
    sta.w carried_member_y,x
    ldx.w animation_slot
    lda.w slot_start_x,x
    sta.w member_x,y
    lda.w slot_start_y,x
    sec
    sbc.w #$0030
    sta.w member_y,y
    tdc
    sep #$20
    rtl

; @routine C2:B361 BattleGfxPutMemberDown
; WHAT IT DOES: Script command: puts the member of C2:B331 back in his place.
; HOW: Takes the kept place and clears the four shifts that are added to it.
; WAITS: no.
; Entry: the high byte of A, always 0, goes into the index. Exit: 0.
    %at($C2B361, $C2B301)
BattleGfxPutMemberDown:
    jsr.w BattleGfxSlotTargetMember
    ldx.w animation_slot
    lda.w slot_target,x
    asl a
    tax
    rep #$20
    lda.w carried_member_x,x
    sta.w member_x,y
    tdc
    sta.w member_leap_x,y
    sta.w member_shift_x_b,y
    lda.w carried_member_y,x
    sta.w member_y,y
    tdc
    sta.w member_leap_y,y
    sta.w member_shift_y_b,y
    tdc
    sep #$20
    rtl

; @routine C2:B38C BattleGfxBendLinesUpward
; WHAT IT DOES: Script command: slants the first layer's lines, more and more for each line
; up from where the slot's flight starts.
; HOW: The operand, with its sign, is added to the slot's word at $74D9, the slant in 256ths
; of a point per line. For 64 lines upward the slant is summed up at $12; its whole points go
; over to $16, which is written as the line's scroll at $43F5. If the slot is mirrored
; ($6F87) they are taken off instead of added. A start less than 64 lines from the top
; makes the index wrap, and the store then lands in bank $7F.
; WAITS: no.
; Entry: nothing. Exit: 0.
    %at($C2B38C, $C2B32C)
BattleGfxBendLinesUpward:
    ldx.w animation_slot
    ldy.w #$0001
    lda.b [anim_script_at],y
    sta.b display_scratch_1
    bmi .L1
    stz.b display_scratch_1+1
    bra .L2
.L1:
    lda.b #$FF
    sta.b display_scratch_1+1
.L2:
    rep #$20
    inc.b anim_script_at
    lda.w slot_distance_gone,x
    clc
    adc.b display_scratch_1
    sta.w slot_distance_gone,x
    sta.b display_scratch_1
    stz.b display_scratch_2
    stz.b display_scratch_4
    lda.w #$0040
    sta.b display_scratch_5
    lda.w slot_facing,x
    and.w #$00FF
    beq .L4
    lda.w slot_start_y,x
    and.w #$00FF
    asl a
    asl a
    tax
.L3:
    lda.b display_scratch_2
    clc
    adc.b display_scratch_1
    sta.b display_scratch_2
    lda.b display_scratch_2+1
    and.w #$00FF
    sta.b display_scratch_2+1
    lda.b display_scratch_4
    sec
    sbc.b display_scratch_2+1
    sta.b display_scratch_4
    stz.b display_scratch_2+1
    sta.w scroll_table_a,x
    dex
    dex
    dex
    dex
    dec.b display_scratch_5
    bne .L3
    tdc
    sep #$20
    rtl
.L4:
    lda.w slot_start_y,x
    and.w #$00FF
    asl a
    asl a
    tax
.L5:
    lda.b display_scratch_2
    clc
    adc.b display_scratch_1
    sta.b display_scratch_2
    lda.b display_scratch_2+1
    and.w #$00FF
    clc
    adc.b display_scratch_4
    sta.b display_scratch_4
    stz.b display_scratch_2+1
    sta.w scroll_table_a,x
    dex
    dex
    dex
    dex
    dec.b display_scratch_5
    bne .L5
    tdc
    sep #$20
    rtl

; @routine C2:B999 BattleGfxAlignTops
; WHAT IT DOES: Script command: moves the slot so that its picture begins at the target's
; upper edge.
; HOW: Down by 8 times the slot's height at $6A30, up by 4 times the target's at $74D3.
; WAITS: no.
; Entry: the high byte of A, always 0. Exit: 0.
    %at($C2B999, $C2B939)
BattleGfxAlignTops:
    ldx.w animation_slot
    lda.w slot_target_size+1,x
    rep #$20
    asl a
    asl a
    sta.b display_scratch_1
    lda.w slot_height,x
    and.w #$00FF
    asl a
    asl a
    asl a
    sta.b display_scratch_2
    lda.w slot_y,x
    clc
    adc.b display_scratch_2
    sec
    sbc.b display_scratch_1
    sta.w slot_y,x
    tdc
    sep #$20
    rtl

; @routine C2:B9C0 BattleGfxAlignBottoms
; WHAT IT DOES: Script command: moves the slot so that its picture ends at the target's lower
; edge.
; HOW: Down by 4 times the target's height at $74D3, up by 8 times the slot's at $6A30.
; WAITS: no.
; Entry: the high byte of A, always 0. Exit: 0.
    %at($C2B9C0, $C2B960)
BattleGfxAlignBottoms:
    ldx.w animation_slot
    lda.w slot_target_size+1,x
    rep #$20
    asl a
    asl a
    sta.b display_scratch_1
    lda.w slot_height,x
    and.w #$00FF
    asl a
    asl a
    asl a
    sta.b display_scratch_2
    lda.w slot_y,x
    clc
    adc.b display_scratch_1
    sec
    sbc.b display_scratch_2
    sta.w slot_y,x
    tdc
    sep #$20
    rtl
