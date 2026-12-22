; Battle animations: the three cornered window that moves, turns and grows.

; @routine C1:E3B3 BattleGfxAnimTriangleChange
; WHAT IT DOES: Script command: moves, sizes and turns the triangle by some amounts.
; HOW: Four parameters are added: across, down, size, angle. Across is turned about when bit
; 0 of $6F87 is set.
; WAITS: no.
; Entry: nothing. Exit: the slot.
    %at($C1E3B3, $C1E34E)
BattleGfxAnimTriangleChange:
    ldx.w animation_slot
    lda.b [anim_script_at]
    sta.b display_scratch_10
    ldy.w #$0001
    lda.b [anim_script_at],y
    sta.b display_scratch_11
    lda.w slot_facing,x
    and.b #$01
    beq .L1
    lda.b display_scratch_10
    eor.b #$FF
    inc a
    sta.b display_scratch_10
.L1:
    lda.w anim_mark_across
    clc
    adc.b display_scratch_10
    sta.w anim_mark_across
    lda.w anim_mark_down
    clc
    adc.b display_scratch_11
    sta.w anim_mark_down
    ldy.w #$0002
    lda.w triangle_size
    clc
    adc.b [anim_script_at],y
    sta.w triangle_size
    iny
    lda.w triangle_angle
    clc
    adc.b [anim_script_at],y
    sta.w triangle_angle
    ldy.b anim_script_at
    iny
    iny
    iny
    sty.b anim_script_at
    rts

; @routine C1:E3FF BattleGfxAnimTriangleToTarget
; WHAT IT DOES: Script command: puts the triangle's middle at the slot's target.
; HOW: Copies the place at $6F82 and $6F84.
; WAITS: no.
; Entry: nothing. Exit: the slot.
    %at($C1E3FF, $C1E39A)
BattleGfxAnimTriangleToTarget:
    ldx.w animation_slot
    lda.w slot_end_x,x
    sta.w anim_mark_across
    lda.w slot_end_y,x
    sta.w anim_mark_down
    ldy.b anim_script_at
    dey
    sty.b anim_script_at
    rts

; @routine C1:E414 BattleGfxAnimTriangleToOwner
; WHAT IT DOES: Script command: puts the triangle's middle at the slot's owner.
; HOW: Copies the place at $6F7E and $6F80. The command has no parameter, so the script is
; set back by one.
; WAITS: no.
; Entry: nothing. Exit: the slot.
    %at($C1E414, $C1E3AF)
BattleGfxAnimTriangleToOwner:
    ldx.w animation_slot
    lda.w slot_start_x,x
    sta.w anim_mark_across
    lda.w slot_start_y,x
    sta.w anim_mark_down
    ldy.b anim_script_at
    dey
    sty.b anim_script_at
    rts

; @routine C1:E429 BattleGfxAnimTriangleSet
; WHAT IT DOES: Script command: gives the triangle a place, a size and an angle.
; HOW: Four parameters: across, down, size, angle.
; WAITS: no.
; Entry: nothing. Exit: the angle and the slot.
    %at($C1E429, $C1E3C4)
BattleGfxAnimTriangleSet:
    tdc
    tay
    lda.b [anim_script_at]
    sta.w anim_mark_across
    iny
    lda.b [anim_script_at],y
    sta.w anim_mark_down
    iny
    lda.b [anim_script_at],y
    sta.w triangle_size
    iny
    lda.b [anim_script_at],y
    sta.w triangle_angle
    ldy.b anim_script_at
    iny
    iny
    iny
    sty.b anim_script_at
    ldx.w animation_slot
    rts

; @routine C1:E44D BattleGfxAnimTriangleDraw
; WHAT IT DOES: Script command: works out the triangle's corners and makes the window of it.
; HOW: Sine and cosine at the angle, and at a third and two thirds of a turn more, times the
; size. C2:DA6D turns the corners into the window's lines.
; WAITS: no.
; Entry: acc: high byte 0. Exit: A as C2:DA6D leaves it, and the slot.
    %at($C1E44D, $C1E3E8)
BattleGfxAnimTriangleDraw:
    lda.w triangle_size
    sta.b display_scratch_11
    lda.w triangle_angle
    jsr.w BattleGfxSineTimesByte
    clc
    adc.b #$80
    sta.w triangle_corners
    lda.w triangle_angle
    clc
    adc.b #$40
    jsr.w BattleGfxSineTimesByte
    clc
    adc.b #$80
    sta.w triangle_corners+1
    lda.w triangle_angle
    clc
    adc.b #$55
    jsr.w BattleGfxSineTimesByte
    clc
    adc.b #$80
    sta.w triangle_corners+2
    lda.w triangle_angle
    clc
    adc.b #$95
    jsr.w BattleGfxSineTimesByte
    clc
    adc.b #$80
    sta.w triangle_corners+3
    lda.w triangle_angle
    clc
    adc.b #$AA
    jsr.w BattleGfxSineTimesByte
    clc
    adc.b #$80
    sta.w triangle_corners+4
    lda.w triangle_angle
    clc
    adc.b #$EA
    jsr.w BattleGfxSineTimesByte
    clc
    adc.b #$80
    sta.w triangle_corners+5
    jsr.w BattleGfxDrawTriangleWindow
    ldy.b anim_script_at
    dey
    sty.b anim_script_at
    ldx.w animation_slot
    rts

; @routine C1:E4B5 BattleGfxAnimTriangleDrawSkewed
; WHAT IT DOES: Script command: as C1:E44D, for a triangle that turns the other way and has
; unequal sides.
; HOW: Uses the angle's complement. The second corner is $50 further on; the third takes its
; sine at $90 and its cosine at $4A minus a quarter turn, two angles that do not belong
; together, so that it is no longer on the circle.
; WAITS: no.
; Entry: acc: high byte 0. Exit: A as C2:DA6D leaves it, and the slot.
    %at($C1E4B5, $C1E450)
BattleGfxAnimTriangleDrawSkewed:
    lda.w triangle_size
    sta.b display_scratch_11
    lda.w triangle_angle
    eor.b #$FF
    sta.b display_scratch_1
    jsr.w BattleGfxSineTimesByte
    clc
    adc.b #$80
    sta.w triangle_corners
    lda.b display_scratch_1
    clc
    adc.b #$40
    jsr.w BattleGfxSineTimesByte
    clc
    adc.b #$80
    sta.w triangle_corners+1
    lda.b display_scratch_1
    clc
    adc.b #$50
    jsr.w BattleGfxSineTimesByte
    clc
    adc.b #$80
    sta.w triangle_corners+2
    lda.b display_scratch_1
    clc
    adc.b #$90
    jsr.w BattleGfxSineTimesByte
    clc
    adc.b #$80
    sta.w triangle_corners+3
    lda.b display_scratch_1
    clc
    adc.b #$90
    jsr.w BattleGfxSineTimesByte
    clc
    adc.b #$80
    sta.w triangle_corners+4
    lda.b display_scratch_1
    clc
    adc.b #$4A
    jsr.w BattleGfxSineTimesByte
    clc
    adc.b #$80
    sta.w triangle_corners+5
    jsr.w BattleGfxDrawTriangleWindow
    ldy.b anim_script_at
    dey
    sty.b anim_script_at
    ldx.w animation_slot
    rts
