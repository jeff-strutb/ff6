; Battle animations: flights from one place to another.

; @routine C1:F880 BattleGfxAnimSetGoal
; WHAT IT DOES: Script command: gives the slot a fixed place on the screen to fly to.
; HOW: Two parameters, across and down. The first counts from the right edge if the
; slot's pictures are mirrored.
; WAITS: no.
; Entry: nothing. Exit: 0 and the slot.
    %at($C1F880, $C1F81B)
BattleGfxAnimSetGoal:
    rep #$20
    ldx.w animation_slot
    lda.w slot_facing,x
    and.w #$00FF
    bne .L1
    lda.b [anim_script_at]
    and.w #$00FF
    sta.w slot_end_x,x
    bra .L2
.L1:
    lda.b [anim_script_at]
    and.w #$00FF
    eor.w #$00FF
    sta.w slot_end_x,x
.L2:
    inc.b anim_script_at
    lda.b [anim_script_at]
    and.w #$00FF
    sta.w slot_end_y,x
    tdc
    sep #$20
    rts

; @routine C1:F8F3 BattleGfxAnimAimAtRandomSpot
; WHAT IT DOES: Script command: aims the slot at a random spot of its target's figure.
; HOW: Across and down each, a random number is multiplied by the figure's size at $74D2
; and $74D3, at four pixels for each tile, and taken from the middle. Then the flight is
; measured. No parameter, so the pointer goes back one.
; WAITS: no.
; Entry: acc: high byte 0. Exit: 0 and the slot.
    %at($C1F8F3, $C1F88E)
BattleGfxAnimAimAtRandomSpot:
    ldx.w animation_slot
    lda.w slot_start_x,x
    sta.b line_to
    lda.w slot_start_y,x
    sta.b line_to+1
    jsr.w BattleGfxRandom
    xba
    lda.w slot_target_size,x
    lsr a
    asl a
    asl a
    sta.b display_scratch_1
    asl a
    jsr.w BattleGfxStartMultiply
    lda.l RDMPYH
    sec
    sbc.b display_scratch_1
    sta.b display_scratch_1
    lda.w slot_end_x,x
    sta.b display_scratch_2
    jsr.w BattleGfxAddInsideScreen
    sta.b line_from
    jsr.w BattleGfxRandom
    xba
    lda.w slot_target_size+1,x
    lsr a
    asl a
    asl a
    sta.b display_scratch_1
    asl a
    jsr.w BattleGfxStartMultiply
    lda.l RDMPYH
    sec
    sbc.b display_scratch_1
    sta.b display_scratch_1
    lda.w slot_end_y,x
    sta.b display_scratch_2
    jsr.w BattleGfxAddInsideScreen
    sta.b line_from+1
    jsr.w BattleGfxMeasureLine
    ldx.w animation_slot
    lda.b line_angle
    sta.w slot_direction,x
    rep #$20
    lda.b line_length
    sta.w slot_distance,x
    dec.b anim_script_at
    stz.w slot_distance_gone,x
    tdc
    sep #$20
    rts

; @routine C1:F961 BattleGfxAddInsideScreen
; WHAT IT DOES: Adds a signed offset to a coordinate and keeps the sum at $F8 at most.
; HOW: A sum that leaves 0 to 255, below or above, becomes $F8 as well, unless its low
; byte is $F8 or more, which then stands.
; WAITS: no.
; Entry: the offset at $10, the coordinate at $12. Exit: the sum, whose low byte is at $14
; as well.
    %at($C1F961, $C1F8FC)
BattleGfxAddInsideScreen:
    lda.b display_scratch_1
    bpl .L1
    lda.b display_scratch_2
    clc
    adc.b display_scratch_1
    sta.b display_scratch_3
    lda.b #$00
    adc.b #$01
    bra .L2
.L1:
    lda.b display_scratch_2
    clc
    adc.b display_scratch_1
    sta.b display_scratch_3
    lda.b #$00
    adc.b #$00
.L2:
    and.b #$01
    beq .L3
    lda.b display_scratch_3
    cmp.b #$F8
    bcs .L5
    jmp.w .L4
.L3:
    lda.b display_scratch_3
    cmp.b #$F8
    bcc .L5
.L4:
    lda.b #$F8
.L5:
    rts

; @routine C1:F993 BattleGfxAnimMeasureBackward
; WHAT IT DOES: Script command: measures the slot's flight from its goal to its start.
; HOW: The low bytes of the two places, exchanged; goes on as the usual measuring does.
; WAITS: no.
; Entry: nothing. Exit: 0 and the slot.
    %at($C1F993, $C1F92E)
BattleGfxAnimMeasureBackward:
    ldx.w animation_slot
    lda.w slot_start_x,x
    sta.b line_from
    lda.w slot_start_y,x
    sta.b line_from+1
    lda.w slot_end_x,x
    sta.b line_to
    lda.w slot_end_y,x
    sta.b line_to+1
    bra BattleGfxAnimKeepFlight

; @routine C1:F9AC BattleGfxAnimFlightDirection
; WHAT IT DOES: Tells the direction from the slot's start to its goal.
; HOW: Takes the two places and measures; the slot itself is not changed.
; WAITS: no.
; Entry: nothing. Exit: the direction, 256 to the circle.
    %at($C1F9AC, $C1F947)
BattleGfxAnimFlightDirection:
    jsr.w BattleGfxAnimTakeFlightEnds
    jsr.w BattleGfxMeasureLine
    lda.b line_angle
    rtl

; @routine C1:F9B5 BattleGfxAnimTakeFlightEnds
; WHAT IT DOES: Puts the slot's start and goal where the measuring routine takes them.
; HOW: The low bytes; a coordinate with bit 8 set, which is off the screen, becomes $FF.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C1F9B5, $C1F950)
BattleGfxAnimTakeFlightEnds:
    ldx.w animation_slot
    lda.w slot_start_x,x
    sta.b line_to
    lda.w slot_start_x+1,x
    and.b #$01
    beq .L1
    lda.b #$FF
    sta.b line_to
.L1:
    lda.w slot_start_y,x
    sta.b line_to+1
    lda.w slot_start_y+1,x
    and.b #$01
    beq .L2
    lda.b #$FF
    sta.b line_to+1
.L2:
    lda.w slot_end_x,x
    sta.b line_from
    lda.w slot_end_x+1,x
    and.b #$01
    beq .L3
    lda.b #$FF
    sta.b line_from
.L3:
    lda.w slot_end_y,x
    sta.b line_from+1
    lda.w slot_end_y+1,x
    and.b #$01
    beq .L4
    lda.b #$FF
    sta.b line_from+1
.L4:
    rts

; @routine C1:F9F9 BattleGfxAnimMeasureFlight
; WHAT IT DOES: Script command: measures the slot's flight from its start to its goal.
; HOW: Takes the two places and runs on.
; WAITS: no.
; Entry: nothing. Exit: 0 and the slot.
    %at($C1F9F9, $C1F994)
BattleGfxAnimMeasureFlight:
    jsr.w BattleGfxAnimTakeFlightEnds

; @routine C1:F9FC BattleGfxAnimKeepFlight
; WHAT IT DOES: Measures from one place to another and gives the slot the result.
; HOW: The direction, the distance and the part of it that goes across; the distance
; flown starts at 0. For a command without a parameter: the pointer goes back one.
; WAITS: no.
; Entry: the places at $7D to $80. Exit: 0 and the slot.
    %at($C1F9FC, $C1F997)
BattleGfxAnimKeepFlight:
    jsr.w BattleGfxMeasureLine
    ldx.w animation_slot
    lda.b line_across_size
    sta.w slot_distance_across,x
    lda.b line_angle
    sta.w slot_direction,x
    rep #$20
    lda.b line_length
    sta.w slot_distance,x
    dec.b anim_script_at
    stz.w slot_distance_gone,x
    tdc
    sep #$20
    rts

; @routine C1:FA1C BattleGfxAnimPlaceOnFlight
; WHAT IT DOES: Works out the slot's offset from its direction and the distance it has come.
; HOW: The sine of the direction times the distance goes down, that of the direction a
; quarter turn on goes across.
; WAITS: no.
; Entry: slot: the slot, which $7AF6 holds too. Exit: 0 and the slot.
    %at($C1FA1C, $C1F9B7)
BattleGfxAnimPlaceOnFlight:
    lda.w slot_distance_gone,x
    sta.b display_scratch_11
    lda.w slot_distance_gone+1,x
    sta.b display_scratch_11+1
    lda.w slot_direction,x
    clc
    adc.b #$40
    jsr.w BattleGfxSineTimes
    ldx.w animation_slot
    rep #$20
    lda.b display_scratch_13
    sta.w slot_offset_x,x
    tdc
    sep #$20
    lda.w slot_direction,x
    jsr.w BattleGfxSineTimes
    ldx.w animation_slot
    rep #$20
    lda.b display_scratch_13
    sta.w slot_offset_y,x
    tdc
    sep #$20
    rts

; @routine C1:FA50 BattleGfxAnimSetDistance
; WHAT IT DOES: Script command: puts the slot a given distance along its flight.
; HOW: The parameter is the distance; goes on into the placing.
; WAITS: no.
; Entry: nothing. Exit: 0 and the slot.
    %at($C1FA50, $C1F9EB)
BattleGfxAnimSetDistance:
    ldx.w animation_slot
    lda.b [anim_script_at]
    sta.w slot_distance_gone,x
    stz.w slot_distance_gone+1,x
    jmp.w BattleGfxAnimPlaceOnFlight

; @routine C1:FA5E BattleGfxAnimLeapForward
; WHAT IT DOES: Script command: takes a party member a step along his flight on an arc, and
; goes back in the script until he is there.
; HOW: Two parameters: the step, and how far to go back. The member and the slot are
; placed first; the slot's picture gets the arc's height added as well. When the whole
; distance is covered the script goes on and the member's height goes to 0.
; WAITS: no.
; Entry: nothing. Exit: 0 and the slot.
    %at($C1FA5E, $C1F9F9)
BattleGfxAnimLeapForward:
    ldx.w animation_slot
    jsr.w BattleGfxAnimMemberOnArc
    lda.b [anim_script_at]
    sta.b display_scratch_10
    stz.b display_scratch_10+1
    rep #$20
    lda.w slot_distance_gone,x
    cmp.w slot_distance,x
    bcc .L1
    inc.b anim_script_at
    tdc
    sta.w member_shift_y_b,y
    bra .L2
.L1:
    clc
    adc.b display_scratch_10
    sta.w slot_distance_gone,x
    lda.w slot_offset_y,x
    clc
    adc.b display_scratch_13
    sta.w slot_offset_y,x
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

; @routine C1:FAA3 BattleGfxAnimLeapBack
; WHAT IT DOES: Script command: takes a party member a step back along his flight on an
; arc, and goes back in the script until he is home.
; HOW: As the command before, with the distance going down; when it falls below 0 all
; three of the member's shifts go to 0 and the script goes on.
; WAITS: no.
; Entry: nothing. Exit: 0 and the slot.
    %at($C1FAA3, $C1FA3E)
BattleGfxAnimLeapBack:
    ldx.w animation_slot
    jsr.w BattleGfxAnimMemberOnArc
    lda.b [anim_script_at]
    sta.b display_scratch_10
    stz.b display_scratch_10+1
    rep #$20
    lda.w slot_distance_gone,x
    sec
    sbc.b display_scratch_10
    sta.w slot_distance_gone,x
    bpl .L1
    inc.b anim_script_at
    ldy.w anim_owner_record
    tdc
    sta.w member_leap_x,y
    sta.w member_leap_y,y
    sta.w member_shift_y_b,y
    bra .L2
.L1:
    lda.w slot_offset_y,x
    clc
    adc.b display_scratch_13
    sta.w slot_offset_y,x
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

; @routine C1:FAEE BattleGfxAnimFly
; WHAT IT DOES: Script command: flies the slot a step straight on, and goes back in the
; script until it is there.
; HOW: Two parameters: the step, and how far to go back. The slot is placed first and the
; step added after. With 0 for the second the script goes on at once.
; WAITS: no.
; Entry: nothing. Exit: 0 and the slot.
    %at($C1FAEE, $C1FA89)
BattleGfxAnimFly:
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
    cmp.w slot_distance,x
    bcc .L1
    inc.b anim_script_at
    bra .L3
.L1:
    ldy.w #$0001
    lda.b [anim_script_at],y
    and.w #$00FF
    sta.b display_scratch_10
    bne .L2
    inc.b anim_script_at
    bra .L3
.L2:
    lda.b anim_script_at
    sec
    sbc.b display_scratch_10
    sta.b anim_script_at
.L3:
    tdc
    sep #$20
    rts

; @routine C1:FB30 BattleGfxAnimPlaceOnReturnFlight
; WHAT IT DOES: Places a slot that flies to its goal and back in a bend.
; HOW: The angle at $74D8 runs through half a turn. Its sine times the whole distance is
; how far the slot has come, so that it is at the goal in the middle and home at the end.
; A second sine, $18 high and going round twice as fast, is added down.
; WAITS: no.
; Entry: nothing. Exit: 0 and the slot.
    %at($C1FB30, $C1FACB)
BattleGfxAnimPlaceOnReturnFlight:
    ldx.w animation_slot
    rep #$20
    lda.w slot_distance,x
    sta.b display_scratch_11
    tdc
    sep #$20
    lda.w slot_orbit_angle,x
    jsr.w BattleGfxSineTimes
    ldx.w animation_slot
    rep #$20
    lda.b display_scratch_13
    sta.w slot_distance_gone,x
    sep #$20
    jsr.w BattleGfxAnimPlaceOnFlight
    ldy.w #$0018
    sty.b display_scratch_11
    lda.w slot_orbit_angle,x
    clc
    adc.b #$40
    asl a
    clc
    adc.b #$90
    jsr.w BattleGfxSineTimes
    ldx.w animation_slot
    rep #$20
    lda.w slot_offset_y,x
    clc
    adc.b display_scratch_13
    sta.w slot_offset_y,x
    tdc
    sep #$20
    rts

; @routine C1:FB76 BattleGfxAnimFlyAndReturn
; WHAT IT DOES: Script command: a frame of the flight to the goal and back, going back in
; the script until the slot is home.
; HOW: The second byte after the command says how far to go back. The angle grows by 3
; each frame, by 2 when start and goal lie 128 or more apart across. From the middle on
; the pictures are drawn behind the figure.
; WAITS: no.
; Entry: nothing. Exit: 0 and the slot.
    %at($C1FB76, $C1FB11)
BattleGfxAnimFlyAndReturn:
    jsr.w BattleGfxAnimPlaceOnReturnFlight
    lda.w slot_distance_across,x
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    sta.b display_scratch_10
    lda.b #$03
    sec
    sbc.b display_scratch_10
    clc
    adc.w slot_orbit_angle,x
    sta.w slot_orbit_angle,x
    cmp.b #$80
    bcc .L1
    rep #$20
    inc.b anim_script_at
    bra .L3
.L1:
    cmp.b #$40
    bcc .L2
    lda.b #$01
    sta.w slot_behind,x
.L2:
    rep #$20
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

; @routine C1:FBEA BattleGfxAnimStartReturnFlight
; WHAT IT DOES: Script command: starts a flight past the target and back.
; HOW: The goal is moved on by half the target's width, at $74D2 in tiles, away from the
; start: to the right up to $F8, to the left without a check. The parameter is the angle
; to begin at.
; WAITS: no.
; Entry: nothing. Exit: 0 and the slot.
    %at($C1FBEA, $C1FB85)
BattleGfxAnimStartReturnFlight:
    ldx.w animation_slot
    lda.w slot_target_size,x
    asl a
    asl a
    sta.b display_scratch_10
    lda.w slot_start_x,x
    sta.b line_to
    lda.w slot_start_y,x
    sta.b line_to+1
    lda.w slot_end_x,x
    sta.b line_from
    lda.w slot_end_y,x
    sta.b line_from+1
    lda.b line_from
    cmp.b line_to
    bcc .L1
    lda.b line_from
    clc
    adc.b display_scratch_10
    sta.b line_from
    bcc .L2
    lda.b #$F8
    sta.b line_from
    bra .L2
.L1:
    lda.b line_from
    sec
    sbc.b display_scratch_10
    sta.b line_from
.L2:
    jsr.w BattleGfxMeasureLine
    ldx.w animation_slot
    lda.b line_across_size
    sta.w slot_distance_across,x
    lda.b line_angle
    sta.w slot_direction,x
    rep #$20
    lda.b line_length
    sta.w slot_distance,x
    stz.w slot_distance_gone,x
    tdc
    sep #$20
    lda.b [anim_script_at]
    sta.w slot_orbit_angle,x
    jsr.w BattleGfxAnimPlaceOnReturnFlight
    rts
