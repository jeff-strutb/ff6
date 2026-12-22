; Battle animations: pictures and party members that home in on a target.

; @routine C1:DBA2 BattleGfxAnimHomePicture
; WHAT IT DOES: Script command: flies the slot's picture one step toward its target,
; turning as it goes.
; HOW: The slot's place at $6A3A and $6A3C counts as $FF when bit 8 is set. The line from
; there to the target at $6F82 and $6F84 gives an angle and a distance. The way is turned
; toward that angle, the turn allowed growing every eighth frame. Parameters: the step in
; dots, and how far to go back in the script for the next frame. Within a step and four dots
; of the target the script goes on instead.
; WAITS: no.
; Entry: nothing. Exit: the distance when the target is reached, else 0; the slot.
    %at($C1DBA2, $C1DB3D)
BattleGfxAnimHomePicture:
    ldx.w animation_slot
    rep #$20
    lda.w slot_x,x
    sta.b display_scratch_10
    and.w #$0100
    beq .L1
    dec a
    sta.b display_scratch_10
.L1:
    lda.w slot_y,x
    sta.b display_scratch_11
    and.w #$0100
    beq .L2
    dec a
    sta.b display_scratch_11
.L2:
    tdc
    sep #$20
    lda.b display_scratch_10
    sta.b line_to
    lda.b display_scratch_11
    sta.b line_to+1
    lda.w slot_end_x,x
    sta.b line_from
    lda.w slot_end_y,x
    sta.b line_from+1
    jsr.w BattleGfxMeasureLine
    ldx.w animation_slot
    lda.b #$07
    sta.b display_scratch_11
    jsr.w BattleGfxAnimLimitTurn
    lda.b line_angle
    sec
    sbc.w slot_direction,x
    bmi .L3
    lda.w slot_direction,x
    clc
    adc.b display_scratch_10
    sta.w slot_direction,x
    bra .L4
.L3:
    lda.w slot_direction,x
    sec
    sbc.b display_scratch_10
    sta.w slot_direction,x
.L4:
    lda.b [anim_script_at]
    clc
    adc.b #$04
    sta.b display_scratch_11
    ldx.w animation_slot
    lda.b line_length
    cmp.b display_scratch_11
    bcs .L5
    ldy.b anim_script_at
    iny
    sty.b anim_script_at
    rts
.L5:
    lda.b [anim_script_at]
    tay
    sty.b display_scratch_11
    lda.w slot_direction,x
    clc
    adc.b #$40
    jsr.w BattleGfxSineTimes
    ldx.w animation_slot
    rep #$20
    lda.w slot_x,x
    clc
    adc.b display_scratch_13
    sta.w slot_x,x
    tdc
    sep #$20
    ldx.w animation_slot
    lda.b [anim_script_at]
    tay
    sty.b display_scratch_11
    lda.w slot_direction,x
    jsr.w BattleGfxSineTimes
    ldx.w animation_slot
    rep #$20
    lda.w slot_y,x
    clc
    adc.b display_scratch_13
    sta.w slot_y,x
    ldy.w #$0001
    lda.b [anim_script_at],y
    and.w #$00FF
    sta.b display_scratch_10
    lda.b anim_script_at
    sec
    sbc.b display_scratch_10
    sta.b anim_script_at
    tdc
    sep #$20
    ldx.w animation_slot
    rts

; @routine C1:E7CD BattleGfxAnimLimitTurn
; WHAT IT DOES: Finds how far a homing slot turns in this frame, and lets later turns be
; wider.
; HOW: The turn is the difference between the angle to the target and the slot's way, its
; size only, and at most $60AF. While $60AF is below 16 it grows by one each time the count
; at $60B0 has none of the mask's bits.
; WAITS: no.
; Entry: the slot; $85, the angle to the target; $24, the mask. Exit: $22, the turn.
    %at($C1E7CD, $C1E768)
BattleGfxAnimLimitTurn:
    lda.b line_angle
    sec
    sbc.w slot_direction,x
    bmi .L2
.L1:
    cmp.w anim_turn_speed
    bcc .L3
    lda.w anim_turn_speed
    bra .L3
.L2:
    eor.b #$FF
    inc a
    bra .L1
.L3:
    sta.b display_scratch_10
    lda.w anim_turn_speed
    cmp.b #$10
    bcs .L4
    inc.w anim_turn_count
    lda.w anim_turn_count
    and.b display_scratch_11
    bne .L4
    inc.w anim_turn_speed
.L4:
    rts

; @routine C1:E7FB BattleGfxAnimMeasureMemberToTarget
; WHAT IT DOES: Measures the line from the slot's party member to the slot's target.
; HOW: The member's place with its shifts, across $61B7, $61C5 and $61D4, down $61B9 and
; $61C7. A place with bit 8 set counts as $FF.
; WAITS: no.
; Entry: acc: high byte 0. Exit: as C1:6C8E: $85, the angle; $86, the distance.
    %at($C1E7FB, $C1E796)
BattleGfxAnimMeasureMemberToTarget:
    jsr.w BattleGfxAnimFindOwnerRecord
    rep #$20
    lda.w member_x,y
    clc
    adc.w member_leap_x,y
    clc
    adc.w member_shift_x_b,y
    sta.b display_scratch_10
    lda.w member_y,y
    clc
    adc.w member_leap_y,y
    sta.b display_scratch_11
    tdc
    sep #$20
    lda.b display_scratch_10+1
    and.b #$01
    beq .L1
    lda.b #$FF
    bra .L2
.L1:
    lda.b display_scratch_10
.L2:
    sta.b line_to
    lda.b display_scratch_11+1
    and.b #$01
    beq .L3
    lda.b #$FF
    bra .L4
.L3:
    lda.b display_scratch_11
.L4:
    sta.b line_to+1
    lda.w slot_end_x,x
    sta.b line_from
    lda.w slot_end_y,x
    sta.b line_from+1
    jsr.w BattleGfxMeasureLine
    rts

; @routine C1:E843 BattleGfxAnimHomeMember
; WHAT IT DOES: Script command: flies the slot's party member one step toward its target,
; turning as he goes.
; HOW: As C1:DBA2 does with a picture, but it is the member's shifts at $61C5 and $61C7
; that move, and the turn allowed grows every fourth frame. Within 16 dots of the screen's
; edges, or beyond them, any turn is allowed.
; WAITS: no.
; Entry: acc: high byte 0. Exit: the distance when the target is reached, else 0; the slot.
    %at($C1E843, $C1E7DE)
BattleGfxAnimHomeMember:
    jsr.w BattleGfxAnimMeasureMemberToTarget
    ldx.w animation_slot
    lda.b #$03
    sta.b display_scratch_11
    jsr.w BattleGfxAnimLimitTurn
    lda.b line_angle
    sec
    sbc.w slot_direction,x
    bmi .L1
    lda.w slot_direction,x
    clc
    adc.b display_scratch_10
    sta.w slot_direction,x
    bra .L2
.L1:
    lda.w slot_direction,x
    sec
    sbc.b display_scratch_10
    sta.w slot_direction,x
.L2:
    lda.b [anim_script_at]
    clc
    adc.b #$04
    sta.b display_scratch_11
    ldx.w animation_slot
    lda.b line_length
    cmp.b display_scratch_11
    bcs .L3
    ldy.b anim_script_at
    iny
    sty.b anim_script_at
    rts
.L3:
    lda.b [anim_script_at]
    tay
    sty.b display_scratch_11
    lda.w slot_direction,x
    clc
    adc.b #$40
    jsr.w BattleGfxSineTimes
    ldx.w anim_owner_record
    rep #$20
    lda.w member_leap_x,x
    clc
    adc.b display_scratch_13
    sta.w member_leap_x,x
    clc
    adc.w member_x,x
    clc
    adc.w member_shift_x_b,x
    and.w #$01FF
    tax
    tdc
    sep #$20
    cpx.w #$0010
    bcc .L4
    cpx.w #$00F0
    bcc .L5
.L4:
    lda.b #$FF
    sta.w anim_turn_speed
.L5:
    ldx.w animation_slot
    lda.b [anim_script_at]
    tay
    sty.b display_scratch_11
    lda.w slot_direction,x
    jsr.w BattleGfxSineTimes
    ldx.w anim_owner_record
    rep #$20
    lda.w member_leap_y,x
    clc
    adc.b display_scratch_13
    sta.w member_leap_y,x
    clc
    adc.w member_y,x
    and.w #$01FF
    sta.b display_scratch_13
    tax
    tdc
    sep #$20
    cpx.w #$0010
    bcc .L6
    cpx.w #$00F0
    bcc .L7
.L6:
    lda.b #$FF
    sta.w anim_turn_speed
.L7:
    rep #$20
    ldy.w #$0001
    lda.b [anim_script_at],y
    and.w #$00FF
    sta.b display_scratch_10
    lda.b anim_script_at
    sec
    sbc.b display_scratch_10
    sta.b anim_script_at
    tdc
    sep #$20
    ldx.w animation_slot
    rts
