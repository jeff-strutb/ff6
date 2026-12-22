; Battle animations: the round window that some of them open in the picture.

; @routine C1:EFDB BattleGfxAnimMoveRoundWindow
; WHAT IT DOES: Script command: moves the round window's middle, forward as the slot's
; owner looks.
; HOW: Two signed parameters, across and down. The first is turned round for an owner
; whose side is 1. Neither goes past its limit; going left stops when the middle is left
; of $21. The sums are bytes: one that falls below 0 counts as past the limit.
; WAITS: no.
; Entry: acc: high byte 0. Exit: the slot.
    %at($C1EFDB, $C1EF76)
BattleGfxAnimMoveRoundWindow:
    ldx.w animation_slot
    lda.b [anim_script_at]
    sta.b display_scratch_10
    ldy.w #$0001
    lda.b [anim_script_at],y
    sta.b display_scratch_11
    lda.w slot_owner,x
    bmi .L6
    tay
    lda.w member_facing_right,y
.L1:
    and.b #$01
    beq .L2
    lda.b display_scratch_10
    eor.b #$FF
    inc a
    sta.b display_scratch_10
.L2:
    lda.b display_scratch_10
    bpl .L3
    lda.w round_window_across
    cmp.b #$21
    bcc .L4
.L3:
    lda.w round_window_across
    clc
    adc.b display_scratch_10
    cmp.w round_window_across_limit
    bcc .L4
    lda.w round_window_across_limit
.L4:
    sta.w round_window_across
    lda.w round_window_down
    clc
    adc.b display_scratch_11
    cmp.w round_window_down_limit
    bcc .L5
    lda.w round_window_down_limit
.L5:
    sta.w round_window_down
    ldy.b anim_script_at
    iny
    sty.b anim_script_at
    rts
.L6:
    and.b #$7F
    sec
    sbc.b #$04
    asl a
    tay
    lda.w enemy_facing,y
    eor.w enemy_mirror_now,y
    eor.b #$01
    jmp.w .L1

; @routine C1:F042 BattleGfxAnimRoundWindowOnGoal
; WHAT IT DOES: Script command: puts the round window's middle on the place the slot is
; bound for.
; HOW: The low bytes of $6F82 and $6F84. No parameter, so the pointer goes back one.
; WAITS: no.
; Entry: nothing. Exit: the slot.
    %at($C1F042, $C1EFDD)
BattleGfxAnimRoundWindowOnGoal:
    ldx.w animation_slot
    lda.w slot_end_x,x
    sta.w round_window_across
    lda.w slot_end_y,x
    sta.w round_window_down
    ldy.b anim_script_at
    dey
    sty.b anim_script_at
    rts

; @routine C1:F057 BattleGfxAnimRoundWindowOnMember
; WHAT IT DOES: Script command: puts the round window's middle on the party member the
; slot belongs to, wherever he has moved.
; HOW: Across: his place, both his shifts and 8, half his width. Down: the line he stands
; on and one shift. The low bytes of the sums are used.
; WAITS: no.
; Entry: acc: high byte 0. Exit: the lower byte of the place down, and the slot.
    %at($C1F057, $C1EFF2)
BattleGfxAnimRoundWindowOnMember:
    jsr.w BattleGfxAnimFindOwnerRecord
    rep #$20
    lda.w member_x,y
    clc
    adc.w member_leap_x,y
    clc
    adc.w member_shift_x_b,y
    clc
    adc.w #$0008
    sta.b display_scratch_10
    lda.w member_y,y
    clc
    adc.w member_leap_y,y
    sta.b display_scratch_11
    dec.b anim_script_at
    tdc
    sep #$20
    lda.b display_scratch_10
    sta.w round_window_across
    lda.b display_scratch_11
    sta.w round_window_down
    rts

; @routine C1:F086 BattleGfxAnimRoundWindowOnStart
; WHAT IT DOES: Script command: puts the round window's middle on the place the slot
; started from.
; HOW: The low bytes of $6F7E and $6F80. No parameter, so the pointer goes back one.
; WAITS: no.
; Entry: nothing. Exit: the slot.
    %at($C1F086, $C1F021)
BattleGfxAnimRoundWindowOnStart:
    ldx.w animation_slot
    lda.w slot_start_x,x
    sta.w round_window_across
    lda.w slot_start_y,x
    sta.w round_window_down
    ldy.b anim_script_at
    dey
    sty.b anim_script_at
    rts

; @routine C1:F09B BattleGfxAnimDrawRoundWindow
; WHAT IT DOES: Script command: works the round window's edges out anew.
; HOW: Calls the routine that makes the table. No parameter, so the pointer goes back one.
; WAITS: no.
; Entry: nothing. Exit: A as the drawing leaves it, and the slot.
    %at($C1F09B, $C1F036)
BattleGfxAnimDrawRoundWindow:
    jsr.w BattleGfxDrawRoundWindow
    ldy.b anim_script_at
    dey
    sty.b anim_script_at
    ldx.w animation_slot
    rts

; @routine C1:F0A7 BattleGfxAnimChangeRoundWindow
; WHAT IT DOES: Script command: moves the round window's middle and changes its size.
; HOW: Three signed parameters: across, down and size. Nothing is turned round here. Each
; stops at its limit, and going left stops when the middle is left of $21.
; WAITS: no.
; Entry: nothing. Exit: the slot.
    %at($C1F0A7, $C1F042)
BattleGfxAnimChangeRoundWindow:
    lda.b [anim_script_at]
    sta.b display_scratch_10
    ldy.w #$0001
    lda.b [anim_script_at],y
    sta.b display_scratch_11
    iny
    lda.b [anim_script_at],y
    sta.b display_scratch_12
    ldy.b anim_script_at
    iny
    iny
    sty.b anim_script_at
    lda.b display_scratch_10
    bpl .L1
    lda.w round_window_across
    cmp.b #$21
    bcc .L2
.L1:
    lda.w round_window_across
    clc
    adc.b display_scratch_10
    cmp.w round_window_across_limit
    bcc .L2
    lda.w round_window_across_limit
.L2:
    sta.w round_window_across
    lda.w round_window_down
    clc
    adc.b display_scratch_11
    cmp.w round_window_down_limit
    bcc .L3
    lda.w round_window_down_limit
.L3:
    sta.w round_window_down
    lda.w round_window_size
    clc
    adc.b display_scratch_12
    cmp.w round_window_size_limit
    bcc .L4
    lda.w round_window_size_limit
.L4:
    sta.w round_window_size
    ldx.w animation_slot
    rts

; @routine C1:F0FF BattleGfxAnimSetRoundWindowAll
; WHAT IT DOES: Script command: sets the round window's middle, size and limits.
; HOW: Seven parameters: middle across and down, size, the three limits in the same order,
; and the second measure. The angle starts at a quarter turn, or at three quarters if the
; slot's owner looks the other way.
; WAITS: no.
; Entry: acc: high byte 0. Exit: 0 and the slot.
    %at($C1F0FF, $C1F09A)
BattleGfxAnimSetRoundWindowAll:
    lda.b [anim_script_at]
    sta.w round_window_across
    ldy.w #$0001
    lda.b [anim_script_at],y
    sta.w round_window_down
    iny
    lda.b [anim_script_at],y
    sta.w round_window_size
    iny
    lda.b [anim_script_at],y
    sta.w round_window_across_limit
    iny
    lda.b [anim_script_at],y
    sta.w round_window_down_limit
    iny
    lda.b [anim_script_at],y
    sta.w round_window_size_limit
    iny
    lda.b [anim_script_at],y
    sta.w round_window_second_size
    ldx.w animation_slot
    lda.w slot_owner,x
    bpl .L1
    and.b #$7F
    sec
    sbc.b #$04
    asl a
    tay
    lda.w enemy_facing,y
    eor.w enemy_mirror_now,y
    eor.b #$01
    bra .L2
.L1:
    tay
    lda.w member_facing_right,y
.L2:
    and.b #$01
    beq .L3
    lda.b #$C0
    bra .L4
.L3:
    lda.b #$40
.L4:
    sta.w round_window_angle
    rep #$20
    lda.b anim_script_at
    clc
    adc.w #$0006
    sta.b anim_script_at
    tdc
    sep #$20
    ldx.w animation_slot
    rts
