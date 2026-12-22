; Battle animations: shaking, swaying, circling and flying past.

; @routine C1:DCAE BattleGfxAnimShakePicture
; WHAT IT DOES: Script command: shifts the slot's picture by chance.
; HOW: Two random bytes, cut by the two parameters as masks, for across and down. Across it
; goes to the other side when the slot's picture is mirrored ($6F87).
; WAITS: no.
; Entry: acc: high byte 0. Exit: the shift down and the slot.
    %at($C1DCAE, $C1DC49)
BattleGfxAnimShakePicture:
    jsr.w BattleGfxRandom
    sta.b display_scratch_1
    jsr.w BattleGfxRandom
    sta.b display_scratch_2
    ldx.w animation_slot
    lda.b display_scratch_1
    and.b [anim_script_at]
    sta.w slot_offset_x,x
    stz.w slot_offset_x+1,x
    lda.w slot_facing,x
    beq .L1
    rep #$20
    lda.w slot_offset_x,x
    eor.w #$FFFF
    inc a
    sta.w slot_offset_x,x
    tdc
    sep #$20
.L1:
    ldy.w #$0001
    lda.b display_scratch_2
    and.b [anim_script_at],y
    sta.w slot_offset_y,x
    stz.w slot_offset_y+1,x
    ldy.b anim_script_at
    iny
    sty.b anim_script_at
    rts

; @routine C1:DCEC BattleGfxAnimSwirlFlat
; WHAT IT DOES: Script command: moves the slot's picture on along a flat ellipse, half as
; high as it is wide.
; HOW: Sets the mark at $1A and goes on in C1:DCF4.
; WAITS: no.
; Entry: acc: high byte 0. Exit: as C1:DCF4.
    %at($C1DCEC, $C1DC87)
BattleGfxAnimSwirlFlat:
    lda.b #$01
    sta.b display_scratch_6
    bra BattleGfxAnimSwirlStep

; @routine C1:DCF2 BattleGfxAnimSwirl
; WHAT IT DOES: Script command: moves the slot's picture on along a circle or a spiral.
; HOW: Clears the mark at $1A and goes on in C1:DCF4.
; WAITS: no.
; Entry: acc: high byte 0. Exit: as C1:DCF4.
    %at($C1DCF2, $C1DC8D)
BattleGfxAnimSwirl:
    stz.b display_scratch_6

; @routine C1:DCF4 BattleGfxAnimSwirlStep
; WHAT IT DOES: One step of a picture's turn around its base place.
; HOW: Angle at $74D8, radius at $74D9. The shift across is the sine, turned about for a
; mirrored picture by a plain complement, so that it is one dot off; the shift down is the
; cosine, of half the radius if $1A is set. Two parameters are then added, to the radius and
; to the angle.
; WAITS: no.
; Entry: acc: high byte 0; $1A, not 0 for the flat ellipse. Exit: the new angle and the slot.
    %at($C1DCF4, $C1DC8F)
BattleGfxAnimSwirlStep:
    ldx.w animation_slot
    lda.w slot_distance_gone,x
    sta.b display_scratch_11
    lda.w slot_orbit_angle,x
    jsr.w BattleGfxAnimSine
    ldx.w animation_slot
    rep #$20
    lda.w slot_facing,x
    and.w #$00FF
    beq .L1
    lda.b display_scratch_10
    eor.w #$FFFF
    sta.b display_scratch_10
.L1:
    lda.b display_scratch_10
    sta.w slot_offset_x,x
    tdc
    sep #$20
    lda.b display_scratch_6
    beq .L2
    lsr.b display_scratch_11
.L2:
    lda.w slot_orbit_angle,x
    clc
    adc.b #$40
    jsr.w BattleGfxAnimSine
    ldx.w animation_slot
    rep #$20
    lda.b display_scratch_10
    sta.w slot_offset_y,x
    tdc
    sep #$20
    lda.w slot_distance_gone,x
    clc
    adc.b [anim_script_at]
    sta.w slot_distance_gone,x
    ldy.w #$0001
    lda.w slot_orbit_angle,x
    clc
    adc.b [anim_script_at],y
    sta.w slot_orbit_angle,x
    ldy.b anim_script_at
    iny
    sty.b anim_script_at
    rts

; @routine C1:E60C BattleGfxAnimCircleMember
; WHAT IT DOES: Script command: moves the slot's party member on along a flat ellipse around
; the slot's place, wider or narrower with each step.
; HOW: Angle at $6A3A, radius at $6A3B, the widest radius at $6A3C. Down the radius counts
; half. Parameters: what is added to the radius, never below 0; the step of the angle, taken
; the other way round for a member that stands on the other side ($7B10); and how many bytes
; of the script to go over once the radius is at its widest.
; WAITS: no.
; Entry: acc: high byte 0. Exit: the new angle and the slot.
    %at($C1E60C, $C1E5A7)
BattleGfxAnimCircleMember:
    ldx.w animation_slot
    lda.w slot_owner,x
    tay
    stz.b display_scratch_1
    lda.w member_facing_right,y
    beq .L1
    dec.b display_scratch_1
.L1:
    lda.w slot_x+1,x
    sta.b display_scratch_11
    stz.b display_scratch_11+1
    lda.w slot_x,x
    clc
    adc.b #$40
    jsr.w BattleGfxSineTimes
    jsr.w BattleGfxAnimFindOwnerRecord
    rep #$20
    lda.w slot_offset_x,x
    clc
    adc.b display_scratch_13
    sta.w member_leap_x,y
    lsr.b display_scratch_11
    tdc
    sep #$20
    lda.w slot_x,x
    jsr.w BattleGfxSineTimes
    jsr.w BattleGfxAnimFindOwnerRecord
    rep #$20
    lda.w slot_offset_y,x
    clc
    adc.b display_scratch_13
    sta.w member_leap_y,y
    ldy.w #$0002
    lda.b [anim_script_at],y
    and.w #$00FF
    sta.b display_scratch_11
    lda.b [anim_script_at]
    sta.b display_scratch_10
    inc.b anim_script_at
    inc.b anim_script_at
    tdc
    sep #$20
    lda.w slot_x+1,x
    clc
    adc.b display_scratch_10
    bpl .L2
    tdc
.L2:
    cmp.w slot_y,x
    bcc .L3
    rep #$20
    lda.b anim_script_at
    clc
    adc.b display_scratch_11
    sta.b anim_script_at
    tdc
    sep #$20
    lda.w slot_y,x
.L3:
    sta.w slot_x+1,x
    lda.b display_scratch_1
    bne .L4
    lda.w slot_x,x
    sec
    sbc.b display_scratch_10+1
    sta.w slot_x,x
    rts
.L4:
    lda.w slot_x,x
    clc
    adc.b display_scratch_10+1
    sta.w slot_x,x
    rts

; @routine C1:E6A0 BattleGfxAnimSway
; WHAT IT DOES: Script command: lets the slot's picture sway about its base place.
; HOW: The shift across is the sine of the angle at $74D8, the shift down that of the angle
; at $74D9, both times the parameter. The first angle goes on by 4, the second by 6, which
; makes the path cross itself.
; WAITS: no.
; Entry: acc: high byte 0. Exit: the new second angle and the slot.
    %at($C1E6A0, $C1E63B)
BattleGfxAnimSway:
    lda.b [anim_script_at]
    sta.b display_scratch_11
    ldx.w animation_slot
    lda.w slot_orbit_angle,x
    jsr.w BattleGfxAnimSine
    rep #$20
    ldx.w animation_slot
    lda.b display_scratch_10
    sta.w slot_offset_x,x
    tdc
    sep #$20
    lda.w slot_distance_gone,x
    jsr.w BattleGfxAnimSine
    rep #$20
    ldx.w animation_slot
    lda.b display_scratch_10
    sta.w slot_offset_y,x
    tdc
    sep #$20
    lda.w slot_orbit_angle,x
    clc
    adc.b #$04
    sta.w slot_orbit_angle,x
    lda.w slot_distance_gone,x
    clc
    adc.b #$06
    sta.w slot_distance_gone,x
    rts

; @routine C1:EA18 BattleGfxAnimFlyThrough
; WHAT IT DOES: Script command: flies the slot's picture straight to its target and then on
; past it, a little to one side.
; HOW: C1:FA1C makes the shift from the way at $74DB and the distance gone at $74D9.
; Parameters: the step in dots, and how far the script goes back for the next frame. When
; the distance at $74DC is reached the picture's place there becomes its base, the way turns
; by $18 and the distance starts again with $F0 to go. The script goes on after that step,
; and also whenever $F0 dots are reached.
; WAITS: no; the script comes round again in the next frame.
; Entry: nothing. Exit: 0 and the slot.
    %at($C1EA18, $C1E9B3)
BattleGfxAnimFlyThrough:
    ldx.w animation_slot
    lda.b [anim_script_at]
    sta.w slot_orbit_angle,x
    jsr.w BattleGfxAnimPlaceOnFlight
    rep #$20
    lda.w slot_orbit_angle,x
    and.w #$00FF
    sta.b display_scratch_10
    lda.w slot_distance_gone,x
    clc
    adc.b display_scratch_10
    sta.w slot_distance_gone,x
    cmp.w #$00F0
    bcs .L1
    cmp.w slot_distance,x
    bcc .L2
    lda.w #$00F0
    sta.w slot_distance,x
    stz.w slot_distance_gone,x
    lda.w slot_x,x
    clc
    adc.w slot_offset_x,x
    sta.w slot_x,x
    stz.w slot_offset_x,x
    lda.w slot_y,x
    clc
    adc.w slot_offset_y,x
    sta.w slot_y,x
    stz.w slot_offset_y,x
    sep #$20
    lda.w slot_direction,x
    clc
    adc.b #$18
    sta.w slot_direction,x
    rep #$20
.L1:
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
    rts
