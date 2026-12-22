; Battle animations: script commands that place party members and turn them.

; @routine C2:BBFA BattleGfxClearSlotOffset
; WHAT IT DOES: Puts an animation slot back on its place.
; HOW: Zeroes the two words that are added to it.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C2BBFA, $C2BB9C)
BattleGfxClearSlotOffset:
    ldx.w animation_slot
    rep #$20
    stz.w slot_offset_x,x
    stz.w slot_offset_y,x
    sep #$20
    rtl

; @routine C2:C1B3 BattleGfxScriptPoseByWayB
; WHAT IT DOES: Script command: gives the member who acts poses $18 to $1B, the one that
; suits the way he is about to go.
; HOW: The angle from the slot's start to its goal in steps of an eighth of a turn, and
; which way he faces, pick from the table at C2:C1A3.
; WAITS: no.
; Entry: nothing. Exit: the pose.
    %at($C2C1B3, $C2C155)
BattleGfxScriptPoseByWayB:
    jsl BattleGfxAnimFlightDirection
    pha
    jsr.w BattleGfxSlotActingMember
    lda.w slot_facing,x
    beq .L1
    lda.b #$08
.L1:
    sta.b display_scratch_1
    pla
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    clc
    adc.b display_scratch_1
    tax
    lda.l way_poses_b,x
    sta.w member_asked_pose_row,y
    rts

; @routine C2:C1D6 BattleGfxScriptShiftGoal
; WHAT IT DOES: Script command: moves the slot's goal by a way across and a way down.
; HOW: Two signed parameters. For a slot that faces the other way the way across is turned
; round. The original also reads the slot's start at $6F7E and $6F80, for nothing.
; WAITS: no.
; Entry: nothing. Exit: 0.
    %at($C2C1D6, $C2C178)
BattleGfxScriptShiftGoal:
    stz.b display_scratch_1+1
    stz.b display_scratch_2+1
    ldy.w #$0001
    lda.b [anim_script_at],y
    bpl .L1
    dec.b display_scratch_1+1
.L1:
    sta.b display_scratch_1
    iny
    lda.b [anim_script_at],y
    bpl .L2
    dec.b display_scratch_2+1
.L2:
    sta.b display_scratch_2
    rep #$20
    ldx.w animation_slot
    lda.w slot_facing,x
    and.w #$00FF
    bne .L3
    lda.w slot_start_x,x
    lda.w slot_end_x,x
    clc
    adc.b display_scratch_1
    sta.w slot_end_x,x
    lda.w slot_start_y,x
    lda.w slot_end_y,x
    clc
    adc.b display_scratch_2
    sta.w slot_end_y,x
    bra .L4
.L3:
    lda.b display_scratch_1
    eor.w #$FFFF
    inc a
    sta.b display_scratch_1
    lda.w slot_end_x,x
    clc
    adc.b display_scratch_1
    sta.w slot_end_x,x
    lda.w slot_end_y,x
    clc
    adc.b display_scratch_2
    sta.w slot_end_y,x
.L4:
    inc.b anim_script_at
    inc.b anim_script_at
    tdc
    sep #$20
    rts

; @routine C2:C247 BattleGfxScriptPoseByWay
; WHAT IT DOES: Script command: gives the member who acts poses 2 to 5, the one that suits
; the way he is about to go.
; HOW: As C2:C1B3, with the table at C2:C237.
; WAITS: no.
; Entry: nothing. Exit: the pose.
    %at($C2C247, $C2C1E9)
BattleGfxScriptPoseByWay:
    jsl BattleGfxAnimFlightDirection
    pha
    jsr.w BattleGfxSlotActingMember
    lda.w slot_facing,x
    beq .L1
    lda.b #$08
.L1:
    sta.b display_scratch_1
    pla
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    clc
    adc.b display_scratch_1
    tax
    lda.l way_poses,x
    sta.w member_asked_pose_row,y
    rts

; @routine C2:C26A BattleGfxScriptPutMemberAt
; WHAT IT DOES: Script command: puts the member who acts at a place on the screen.
; HOW: The two parameters are the place across and down; his shifts are taken away.
; WAITS: no.
; Entry: the high byte of A, always 0. Exit: 0.
    %at($C2C26A, $C2C20C)
BattleGfxScriptPutMemberAt:
    ldy.w #$0001
    lda.b [anim_script_at],y
    sta.b display_scratch_1
    iny
    lda.b [anim_script_at],y
    sta.b display_scratch_2
    stz.b display_scratch_1+1
    stz.b display_scratch_2+1
    jsr.w BattleGfxSlotActingMember
    rep #$20
    lda.b display_scratch_1
    sta.w member_x,y
    tdc
    sta.w member_leap_x,y
    sta.w member_shift_x_b,y
    lda.b display_scratch_2
    sta.w member_y,y
    tdc
    sta.w member_leap_y,y
    sta.w member_shift_y_b,y
    inc.b anim_script_at
    inc.b anim_script_at
    tdc
    sep #$20
    rts

; @routine C2:C29F BattleGfxSlotTargetMember
; WHAT IT DOES: The record of the party member the slot is aimed at.
; HOW: His number at $6A39 times 32.
; WAITS: no.
; Entry: the high byte of A, always 0. Exit: the record's offset, also at $7AF8.
    %at($C2C29F, $C2C241)
BattleGfxSlotTargetMember:
    ldx.w animation_slot
    lda.w slot_target,x
    bra BattleGfxMemberRecord

; @routine C2:C2A7 BattleGfxSlotActingMember
; WHAT IT DOES: The slot at work and the record of the party member who acts in it.
; HOW: His number at $6A38 times 32.
; WAITS: no.
; Entry: the high byte of A, always 0. Exit: x, the slot; y, the record's offset, also at
; $7AF8.
    %at($C2C2A7, $C2C249)
BattleGfxSlotActingMember:
    ldx.w animation_slot
    lda.w slot_owner,x

; @routine C2:C2AD BattleGfxMemberRecord
; WHAT IT DOES: Turns a party member's number into the offset of his record.
; HOW: Times 32 in eight bits, so an enemy's bit 7 falls out.
; WAITS: no.
; Entry: a, the number, high byte 0. Exit: the offset, also at $7AF8.
    %at($C2C2AD, $C2C24F)
BattleGfxMemberRecord:
    asl a
    asl a
    asl a
    asl a
    asl a
    tay
    sty.w anim_owner_record
    rts

; @routine C2:C2B7 BattleGfxScriptGoalAtCharacter
; WHAT IT DOES: Script command: makes the place where a character stands the slot's goal.
; HOW: The parameter is his number, looked for at $2EC6; the first member is taken if he is
; not in the party. The goal is his place with both shifts.
; WAITS: no.
; Entry: nothing. Exit: 0.
    %at($C2C2B7, $C2C259)
BattleGfxScriptGoalAtCharacter:
    ldy.w #$0001
    lda.b [anim_script_at],y
    sta.b display_scratch_1
    tdc
    tay
    tax
.L1:
    lda.w member_character,y
    cmp.b display_scratch_1
    beq .L2
    inx
    tya
    clc
    adc.b #$20
    tay
    cpx.w #$0004
    bne .L1
    tdc
    tax
.L2:
    txa
    asl a
    asl a
    asl a
    asl a
    asl a
    tay
    ldx.w animation_slot
    rep #$20
    lda.w member_x,y
    clc
    adc.w member_leap_x,y
    clc
    adc.w member_shift_x_b,y
    sta.w slot_end_x,x
    lda.w member_y,y
    clc
    adc.w member_leap_y,y
    clc
    adc.w member_shift_y_b,y
    sta.w slot_end_y,x
    inc.b anim_script_at
    tdc
    sep #$20
    rts

; @routine C2:C303 BattleGfxScriptGoalAtKeptPlace
; WHAT IT DOES: Script command: makes the place set aside for the member who acts the
; slot's goal.
; HOW: Two words from $6236, four bytes to a member.
; WAITS: no.
; Entry: the high byte of A, always 0. Exit: 0.
    %at($C2C303, $C2C2A5)
BattleGfxScriptGoalAtKeptPlace:
    ldx.w animation_slot
    lda.w slot_owner,x
    asl a
    asl a
    tay
    rep #$20
    lda.w member_kept_across,y
    sta.w slot_end_x,x
    lda.w member_kept_down,y
    sta.w slot_end_y,x
    tdc
    sep #$20
    rts

; @routine C2:C31E BattleGfxScriptKeepPlace
; WHAT IT DOES: Script command: sets the place of the member who acts aside.
; HOW: Copies it, without his shifts, to $6236.
; WAITS: no.
; Entry: the high byte of A, always 0. Exit: 0.
    %at($C2C31E, $C2C2C0)
BattleGfxScriptKeepPlace:
    jsr.w BattleGfxSlotActingMember
    lda.w slot_owner,x
    asl a
    asl a
    tax
    rep #$20
    lda.w member_x,y
    sta.w member_kept_across,x
    lda.w member_y,y
    sta.w member_kept_down,x
    tdc
    sep #$20
    rts

; @routine C2:C339 BattleGfxScriptBackToKeptPlace
; WHAT IT DOES: Script command: puts the member who acts back at the place set aside.
; HOW: Copies it from $6236 and takes his shifts away.
; WAITS: no.
; Entry: the high byte of A, always 0. Exit: 0.
    %at($C2C339, $C2C2DB)
BattleGfxScriptBackToKeptPlace:
    jsr.w BattleGfxSlotActingMember
    lda.w slot_owner,x
    asl a
    asl a
    tax
    rep #$20
    lda.w member_kept_across,x
    sta.w member_x,y
    tdc
    sta.w member_leap_x,y
    sta.w member_shift_x_b,y
    lda.w member_kept_down,x
    sta.w member_y,y
    tdc
    sta.w member_leap_y,y
    sta.w member_shift_y_b,y
    tdc
    sep #$20
    rts

; @routine C2:C362 BattleGfxScriptStayHere
; WHAT IT DOES: Script command: makes the place where the member who acts is seen just now
; his place for good, and the slot's start.
; HOW: Adds both shifts to it and takes them away.
; WAITS: no.
; Entry: the high byte of A, always 0. Exit: 0.
    %at($C2C362, $C2C304)
BattleGfxScriptStayHere:
    jsr.w BattleGfxSlotActingMember
    rep #$20
    lda.w member_x,y
    clc
    adc.w member_leap_x,y
    clc
    adc.w member_shift_x_b,y
    sta.w member_x,y
    sta.w slot_start_x,x
    tdc
    sta.w member_leap_x,y
    sta.w member_shift_x_b,y
    lda.w member_y,y
    clc
    adc.w member_leap_y,y
    clc
    adc.w member_shift_y_b,y
    sta.w member_y,y
    sta.w slot_start_y,x
    tdc
    sta.w member_leap_y,y
    sta.w member_shift_y_b,y
    tdc
    sep #$20
    rts

; @routine C2:C39B BattleGfxScriptFaceWay
; WHAT IT DOES: Script command: has the member who acts look to the right, or to the left.
; HOW: The parameter is 0 for left. When he looks that way already nothing is done; else
; $7B10 and the slot's own byte are set and his picture is mirrored.
; WAITS: no.
; Entry: the high byte of A, always 0. Exit: that byte, or 0 once he was turned to the left;
; the low byte says nothing.
    %at($C2C39B, $C2C33D)
BattleGfxScriptFaceWay:
    ldx.w animation_slot
    ldy.b anim_script_at
    iny
    sty.b anim_script_at
    lda.w slot_owner,x
    tay
    lda.b [anim_script_at]
    beq .L1
    lda.w member_facing_right,y
    bne .L2
    inc a
    sta.w member_facing_right,y
    sta.w slot_facing,x
    lda.w slot_owner,x
    jsr.w BattleGfxMirrorMember
    bra .L2
.L1:
    lda.w member_facing_right,y
    beq .L2
    tdc
    sta.w member_facing_right,y
    sta.w slot_facing,x
    lda.w slot_owner,x
    jsr.w BattleGfxMirrorMember
.L2:
    ldx.w animation_slot
    rts

; @routine C2:C3D5 BattleGfxMirrorMember
; WHAT IT DOES: Mirrors a party member's figure.
; HOW: Turns bit 6 of his flips at $61BE round.
; WAITS: no.
; Entry: a, the member, high byte 0. Exit: nothing.
    %at($C2C3D5, $C2C377)
BattleGfxMirrorMember:
    asl a
    asl a
    asl a
    asl a
    asl a
    tax
    lda.w member_flips,x
    eor.b #$40
    sta.w member_flips,x
    rts
