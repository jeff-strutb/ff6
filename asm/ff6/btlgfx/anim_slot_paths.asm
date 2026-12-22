; Battle animations: where a slot's picture is and the paths it moves along.

; @routine C1:CB1A BattleGfxAnimShowDie
; WHAT IT DOES: Script command: makes the slot show the face a thrown die came up with.
; HOW: The parameter is the die, 0 to 2. Its face at $EBFB picks the number, at C1:CB12,
; that is added to every picture of the script.
; WAITS: no.
; Entry: acc: high byte 0; arg: 1, the parameter's place. Exit: nothing.
    %at($C1CB1A, $C1CACB)
BattleGfxAnimShowDie:
    lda.w dice_faces
    lda.b [anim_script_at],y
    tax
    lda.w dice_faces,x
    tax
    lda.l die_face_pictures,x
    ldx.w animation_slot
    sta.w slot_picture_added,x
    jmp.w BattleGfxAnimSkipOne

; @routine C1:CB5E BattleGfxAnimCircleWide
; WHAT IT DOES: Script command: moves the slot around a wide circle.
; HOW: Radius $20; the angle comes from the frame counter at $0E, eight steps a frame.
; WAITS: no.
; Entry: acc: high byte 0. Exit: 0.
    %at($C1CB5E, $C1CB0F)
BattleGfxAnimCircleWide:
    lda.b #$20
    sta.b display_scratch_11
    lda.b battle_clock
    jmp.w BattleGfxAnimAddCircle

; @routine C1:CBA9 BattleGfxAnimAlignBottoms
; WHAT IT DOES: Script command: moves the slot down by half the height at $74D3, less the
; height at $6A30.
; HOW: Far call to the routine in the next bank; both heights are in tiles of 8 lines.
; WAITS: no.
; Entry: acc is passed on, high byte 0. Exit: A as that routine leaves it.
    %at($C1CBA9, $C1CB5A)
BattleGfxAnimAlignBottoms:
    jsl BattleGfxAlignBottoms
    rts

; @routine C1:CBAE BattleGfxAnimAlignTops
; WHAT IT DOES: Script command: moves the slot as C1:CBA9 does, but up.
; HOW: Far call to the routine in the next bank.
; WAITS: no.
; Entry: acc is passed on, high byte 0. Exit: A as that routine leaves it.
    %at($C1CBAE, $C1CB5F)
BattleGfxAnimAlignTops:
    jsl BattleGfxAlignTops
    rts

; @routine C1:CBD8 BattleGfxAnimClearOffset
; WHAT IT DOES: Script command: puts the slot back on its place.
; HOW: Far call to the routine that zeroes the slot's offset.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C1CBD8, $C1CB89)
BattleGfxAnimClearOffset:
    jsl BattleGfxClearSlotOffset
    rts

; @routine C1:CBF2 BattleGfxAnimSwingAcross
; WHAT IT DOES: Script command: swings the slot from side to side.
; HOW: The offset across becomes the sine of the slot's angle; see C1:CC01 for the three
; parameters.
; WAITS: no.
; Entry: acc: high byte 0; arg: 1, the first parameter's place. Exit: the slot's new
; angle.
    %at($C1CBF2, $C1CBA3)
BattleGfxAnimSwingAcross:
    jsr.w BattleGfxAnimSwingValue
    rep #$20
    lda.b display_scratch_10
    sta.w slot_offset_x,x
    tdc
    sep #$20
    bra BattleGfxAnimSwingAdvance

; @routine C1:CC01 BattleGfxAnimSwingValue
; WHAT IT DOES: Works out how far a swinging slot is from the middle.
; HOW: The first parameter is the reach, the third is joined to the angle at $64E8 with
; an OR ($80 gives only the negative half of the wave). The value is left in $22.
; WAITS: no.
; Entry: acc: high byte 0; arg: 1, the first parameter's place. Exit: the slot.
    %at($C1CC01, $C1CBB2)
BattleGfxAnimSwingValue:
    lda.b [anim_script_at],y
    sta.b display_scratch_11
    ldx.w animation_slot
    lda.w slot_wave_angle,x
    ldy.w #$0003
    ora.b [anim_script_at],y
    jsr.w BattleGfxAnimSine
    ldx.w animation_slot
    rts

; @routine C1:CC17 BattleGfxAnimSwingDown
; WHAT IT DOES: Script command: swings the slot up and down.
; HOW: As C1:CBF2, for the offset down.
; WAITS: no.
; Entry: acc: high byte 0; arg: 1, the first parameter's place. Exit: the slot's new
; angle.
    %at($C1CC17, $C1CBC8)
BattleGfxAnimSwingDown:
    jsr.w BattleGfxAnimSwingValue
    rep #$20
    lda.b display_scratch_10
    sta.w slot_offset_y,x
    tdc
    sep #$20

; @routine C1:CC24 BattleGfxAnimSwingAdvance
; WHAT IT DOES: Turns a swinging slot's angle on and steps over the three parameters.
; HOW: The second parameter is what the angle gains.
; WAITS: no.
; Entry: slot. Exit: nothing.
    %at($C1CC24, $C1CBD5)
BattleGfxAnimSwingAdvance:
    ldy.w #$0002
    lda.b [anim_script_at],y
    sta.b display_scratch_10
    lda.w slot_wave_angle,x
    clc
    adc.b display_scratch_10
    sta.w slot_wave_angle,x
    ldy.b anim_script_at
    iny
    iny
    iny
    sty.b anim_script_at
    rts

; @routine C1:CCDC BattleGfxAnimBob
; WHAT IT DOES: Script command: adds a wave to the slot's offset down.
; HOW: The sine of four times the angle at $64E8, 24 high; the angle then gains one.
; WAITS: no.
; Entry: acc: high byte 0. Exit: 0.
    %at($C1CCDC, $C1CC8D)
BattleGfxAnimBob:
    lda.b #$18
    sta.b display_scratch_11
    ldx.w animation_slot
    lda.w slot_wave_angle,x
    asl a
    asl a
    jsr.w BattleGfxAnimSine
    ldx.w animation_slot
    rep #$20
    lda.w slot_offset_y,x
    clc
    adc.b display_scratch_10
    sta.w slot_offset_y,x
    tdc
    sep #$20
    inc.w slot_wave_angle,x
    rts

; @routine C1:CE26 BattleGfxAnimCircleSmall
; WHAT IT DOES: Script command: moves the slot around a small circle, fast.
; HOW: Radius $10; the angle comes from the frame counter at $0E, 32 steps a frame.
; WAITS: no.
; Entry: acc: high byte 0. Exit: 0.
    %at($C1CE26, $C1CDD7)
BattleGfxAnimCircleSmall:
    lda.b #$10
    sta.b display_scratch_11
    lda.b battle_clock
    asl a
    asl a

; @routine C1:CE2E BattleGfxAnimAddCircle
; WHAT IT DOES: Adds a point of a circle to the slot's offset.
; HOW: The sine goes across, the cosine down; the radius is in $24.
; WAITS: no.
; Entry: eighth: the angle in eighths, in the low byte; high byte 0. Exit: 0.
    %at($C1CE2E, $C1CDDF)
BattleGfxAnimAddCircle:
    asl a
    asl a
    asl a
    pha
    jsr.w BattleGfxAnimSine
    ldx.w animation_slot
    rep #$20
    lda.w slot_offset_x,x
    clc
    adc.b display_scratch_10
    sta.w slot_offset_x,x
    tdc
    sep #$20
    pla
    clc
    adc.b #$40
    jsr.w BattleGfxAnimSine
    ldx.w animation_slot
    rep #$20
    lda.w slot_offset_y,x
    clc
    adc.b display_scratch_10
    sta.w slot_offset_y,x
    tdc
    sep #$20
    rts

; @routine C1:CEED BattleGfxAnimPlaceOnOwner
; WHAT IT DOES: Script command: puts the slot on its owner, where he is drawn now.
; HOW: Across it is his place, his leap and his other shift at $61D4, and eight more;
; down it is his place and his leap. For slots of party members.
; WAITS: no.
; Entry: acc: high byte 0. Exit: 0.
    %at($C1CEED, $C1CE9E)
BattleGfxAnimPlaceOnOwner:
    jsr.w BattleGfxAnimFindOwnerRecord
    rep #$20
    lda.w member_x,y
    clc
    adc.w member_leap_x,y
    clc
    adc.w member_shift_x_b,y
    clc
    adc.w #$0008
    sta.w slot_x,x
    lda.w member_y,y
    clc
    adc.w member_leap_y,y
    sta.w slot_y,x
    tdc
    sep #$20
    rts

; @routine C1:CF12 BattleGfxAnimPlainPictures
; WHAT IT DOES: Script command: shows the script's pictures as they are numbered.
; HOW: Zeroes what the slot adds to each picture's number.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C1CF12, $C1CEC3)
BattleGfxAnimPlainPictures:
    ldx.w animation_slot
    stz.w slot_picture_added,x
    rts

; @routine C1:CF19 BattleGfxAnimFlyFromMark
; WHAT IT DOES: Script command: prepares a flight from the marked place to the slot's
; goal.
; HOW: The mark at $6154 becomes the slot's start; start and goal go to $7D to $80 for
; the routine that finds direction and distance. That one takes the script back a byte
; for commands that begin again, which the step at the end makes good.
; WAITS: no.
; Entry: nothing. Exit: A as C1:F9FC leaves it.
    %at($C1CF19, $C1CECA)
BattleGfxAnimFlyFromMark:
    ldx.w animation_slot
    lda.w anim_mark_across
    sta.b line_to
    sta.w slot_start_x,x
    stz.w slot_start_x+1,x
    lda.w anim_mark_down
    sta.b line_to+1
    sta.w slot_start_y,x
    stz.w slot_start_y+1,x
    lda.w slot_end_x,x
    sta.b line_from
    lda.w slot_end_y,x
    sta.b line_from+1
    jsr.w BattleGfxAnimKeepFlight
    jmp.w BattleGfxAnimSkipOne

; @routine C1:CF42 BattleGfxAnimMarkPlace
; WHAT IT DOES: Script command: marks the place where the slot's picture is.
; HOW: The low bytes of place and offset together go to $6154 and $6155.
; WAITS: no.
; Entry: nothing. Exit: the mark's line.
    %at($C1CF42, $C1CEF3)
BattleGfxAnimMarkPlace:
    ldx.w animation_slot
    rep #$20
    lda.w slot_x,x
    clc
    adc.w slot_offset_x,x
    sta.b display_scratch_1
    lda.w slot_y,x
    clc
    adc.w slot_offset_y,x
    sta.b display_scratch_2
    tdc
    sep #$20
    lda.b display_scratch_1
    sta.w anim_mark_across
    lda.b display_scratch_2
    sta.w anim_mark_down
    rts

; @routine C1:CFC9 BattleGfxAnimFollowSlotBefore
; WHAT IT DOES: Script command: puts the slot where the one before it is.
; HOW: Copies start, goal, facing, place and offset from 16 bytes back.
; WAITS: no.
; Entry: nothing. Exit: 0.
    %at($C1CFC9, $C1CF7A)
BattleGfxAnimFollowSlotBefore:
    ldx.w animation_slot
    rep #$20
    lda.w slot_84_kind,x
    sta.w slot_start_x,x
    lda.w previous_slot_start_y,x
    sta.w slot_start_y,x
    lda.w previous_slot_end_x,x
    sta.w slot_end_x,x
    lda.w previous_slot_end_y,x
    sta.w slot_end_y,x
    lda.w previous_slot_facing,x
    sta.w slot_facing,x
    lda.w previous_slot_x,x
    sta.w slot_x,x
    lda.w previous_slot_y,x
    sta.w slot_y,x
    lda.w previous_slot_offset_x,x
    sta.w slot_offset_x,x
    lda.w previous_slot_offset_y,x
    sta.w slot_offset_y,x
    tdc
    sep #$20
    rts

; @routine C1:D12B BattleGfxAnimAimBesideTarget
; WHAT IT DOES: Script command: aims the slot beside the feet of its target and turns it
; that way.
; HOW: The goal is 24 pixels to the right of the target's middle, or to the left if the
; slot's pictures are mirrored, and eight above its lower edge. For a party member the
; shift is left out when the sum passes 255; as going left is done by adding $E8, it is
; then left out nearly always. The direction is a little past the straight one, by $28,
; and the turning speed at $60AF begins at 4.
; WAITS: no.
; Entry: acc: high byte 0. Exit: 4, under the high byte C1:E7FB leaves.
    %at($C1D12B, $C1D0DC)
BattleGfxAnimAimBesideTarget:
    jsr.w BattleGfxAnimFindOwnerRecord
    lda.w slot_facing,x
    and.b #$40
    bne .L1
    lda.b #$18
    bra .L2
.L1:
    lda.b #$E8
.L2:
    sta.b display_scratch_12
    lda.w slot_target,x
    bmi .L4
    and.b #$03
    asl a
    tay
    lda.w member_middle_x,y
    clc
    adc.b display_scratch_12
    bcc .L3
    lda.w member_middle_x,y
.L3:
    sta.w slot_end_x,x
    lda.w member_feet_y,y
    bra .L5
.L4:
    sec
    sbc.b #$04
    asl a
    tay
    lda.w enemy_middle_x,y
    clc
    adc.b display_scratch_12
    sta.w slot_end_x,x
    lda.w enemy_feet_y,y
.L5:
    sec
    sbc.b #$08
    sta.w slot_end_y,x
    jsr.w BattleGfxAnimMeasureMemberToTarget
    ldx.w animation_slot
    lda.b line_angle
    clc
    adc.b #$28
    sta.w slot_direction,x
    lda.b #$04
    sta.w anim_turn_speed
    stz.w anim_turn_count
    rts

; @routine C1:D35E BattleGfxAnimWaveDownSmall
; WHAT IT DOES: Script command: moves the slot up and down in a wave 32 high.
; HOW: Goes on in C1:D364, whose parameter is the wave's speed.
; WAITS: no.
; Entry: acc: high byte 0. Exit: the new angle.
    %at($C1D35E, $C1D30F)
BattleGfxAnimWaveDownSmall:
    lda.b #$20
    bra BattleGfxAnimWaveDown

; @routine C1:D362 BattleGfxAnimWaveDownLarge
; WHAT IT DOES: Script command: moves the slot up and down in a wave 80 high.
; HOW: Goes on in C1:D364, whose parameter is the wave's speed.
; WAITS: no.
; Entry: acc: high byte 0. Exit: the new angle.
    %at($C1D362, $C1D313)
BattleGfxAnimWaveDownLarge:
    lda.b #$50

; @routine C1:D364 BattleGfxAnimWaveDown
; WHAT IT DOES: Makes the slot's offset down the sine of the angle at $64E9 and turns
; that on.
; HOW: The script's parameter is what the angle gains.
; WAITS: no.
; Entry: height: the wave's reach in the low byte; high byte 0. Exit: the new angle.
    %at($C1D364, $C1D315)
BattleGfxAnimWaveDown:
    sta.b display_scratch_11
    ldx.w animation_slot
    lda.w slot_wave_angle_b,x
    jsr.w BattleGfxAnimSine
    ldx.w animation_slot
    rep #$20
    lda.b display_scratch_10
    sta.w slot_offset_y,x
    tdc
    sep #$20
    ldy.w #$0001
    lda.w slot_wave_angle_b,x
    clc
    adc.b [anim_script_at],y
    sta.w slot_wave_angle_b,x
    jmp.w BattleGfxAnimSkipOne

; @routine C1:D3AC BattleGfxAnimScatterAround
; WHAT IT DOES: Script command: sends the slot off forward in a direction that is a
; little random.
; HOW: The direction is $7C, or $FC with the second parameter added if $6F87 is not 0,
; then 0 to 7 at random and the first parameter. If the random part carries the sum past
; 255, that adds one more. The turning speed at $60AF begins at 8.
; WAITS: no.
; Entry: acc: high byte 0. Exit: nothing.
    %at($C1D3AC, $C1D35D)
BattleGfxAnimScatterAround:
    ldx.w animation_slot
    lda.b #$08
    sta.w anim_turn_speed
    stz.w anim_turn_count
    jsr.w BattleGfxRandom
    and.b #$07
    sta.b display_scratch_10
    lda.w slot_facing,x
    bne .L1
    lda.b #$7C
    bra .L2
.L1:
    lda.b #$FC
    ldy.w #$0002
    clc
    adc.b [anim_script_at],y
.L2:
    clc
    adc.b display_scratch_10
    ldy.w #$0001
    adc.b [anim_script_at],y
    sta.w slot_direction,x
    ldy.b anim_script_at
    iny
    iny
    sty.b anim_script_at
    rts

; @routine C1:D3E1 BattleGfxAnimSetPlace
; WHAT IT DOES: Script command: puts the slot at a fixed place on the screen.
; HOW: Two parameters, across and down.
; WAITS: no.
; Entry: nothing. Exit: 0.
    %at($C1D3E1, $C1D392)
BattleGfxAnimSetPlace:
    rep #$20
    ldx.w animation_slot
    ldy.w #$0001
    lda.b [anim_script_at],y
    and.w #$00FF
    sta.w slot_x,x
    iny
    lda.b [anim_script_at],y
    and.w #$00FF
    sta.w slot_y,x
    inc.b anim_script_at
    inc.b anim_script_at
    tdc
    sep #$20
    rts

; @routine C1:D54B BattleGfxAnimSetCircleDepth
; WHAT IT DOES: Script command: tells for a slot that goes round in a circle whether it is
; on the near or the far side.
; HOW: Bit 0 of $64E7 is set while the angle at $74D8 is $40 to $BF, the second and third
; quarters of the circle, and clear for the rest.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C1D54B, $C1D4FC)
BattleGfxAnimSetCircleDepth:
    ldx.w animation_slot
    lda.w slot_orbit_angle,x
    clc
    adc.b #$40
    bmi .L1
    lda.w slot_behind,x
    and.b #$FE
    sta.w slot_behind,x
    rts
.L1:
    lda.w slot_behind,x
    ora.b #$01
    sta.w slot_behind,x
    rts

; @routine C1:D62B BattleGfxAnimStandOnOwner
; WHAT IT DOES: Script command: moves the slot so that it stands on its owner, and shows
; him behind it, everybody else in front.
; HOW: Down it gains eight times what the size at $616C lacks to 16, less 44, or less 52
; if it lacks nothing. All battlers get the usual priority, then the owner his; the last
; write takes that back for a party member.
; WAITS: no.
; Entry: acc: high byte 0. Exit: $30.
    %at($C1D62B, $C1D5DC)
BattleGfxAnimStandOnOwner:
    ldx.w #$002C
    stx.b display_scratch_11
    lda.b #$10
    sec
    sbc.w shown_picture_height
    bne .L1
    ldx.w #$0034
    stx.b display_scratch_11
.L1:
    rep #$20
    asl a
    asl a
    asl a
    sta.b display_scratch_10
    ldx.w animation_slot
    lda.w slot_y,x
    clc
    adc.b display_scratch_10
    sec
    sbc.b display_scratch_11
    sta.w slot_y,x
    tdc
    sep #$20
    jsr.w BattleGfxFiguresOver
    ldx.w animation_slot
    lda.w slot_owner,x
    jsr.w BattleGfxFiguresFromUnder
    ldx.w animation_slot
    lda.w slot_owner,x
    asl a
    asl a
    asl a
    asl a
    asl a
    tay
    lda.b #$30
    sta.w member_priority,y
    rts

; @routine C1:D68B BattleGfxAnimClearAngles
; WHAT IT DOES: Script command: zeroes the slot's two wave angles.
; HOW: $64E8 and $64E9.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C1D68B, $C1D63C)
BattleGfxAnimClearAngles:
    ldx.w animation_slot
    stz.w slot_wave_angle,x
    stz.w slot_wave_angle_b,x
    rts

; @routine C1:D695 BattleGfxAnimWindowOnSlot
; WHAT IT DOES: Script command: puts the middle of the round window on the slot's
; picture.
; HOW: The low bytes of place and offset together go to $9614 and $9615.
; WAITS: no.
; Entry: nothing. Exit: the middle's line.
    %at($C1D695, $C1D646)
BattleGfxAnimWindowOnSlot:
    ldx.w animation_slot
    rep #$20
    lda.w slot_x,x
    clc
    adc.w slot_offset_x,x
    sta.b display_scratch_10
    lda.w slot_y,x
    clc
    adc.w slot_offset_y,x
    sta.b display_scratch_11
    tdc
    sep #$20
    lda.b display_scratch_10
    sta.w round_window_across
    lda.b display_scratch_11
    sta.w round_window_down
    rts

; @routine C1:D724 BattleGfxAnimSpiralAtRandom
; WHAT IT DOES: Script command: begins a spiral at a random angle.
; HOW: The angle at $74D8 is a random byte, the radius at $74D9 is 0.
; WAITS: no.
; Entry: acc: high byte 0. Exit: nothing.
    %at($C1D724, $C1D6D5)
BattleGfxAnimSpiralAtRandom:
    jsr.w BattleGfxRandom
    ldx.w animation_slot
    sta.w slot_orbit_angle,x
    stz.w slot_distance_gone,x
    rts

; @routine C1:D731 BattleGfxAnimSpiralAtZero
; WHAT IT DOES: Script command: begins a spiral at angle 0.
; HOW: Zeroes the angle at $74D8 and the radius at $74D9.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C1D731, $C1D6E2)
BattleGfxAnimSpiralAtZero:
    ldx.w animation_slot
    stz.w slot_orbit_angle,x
    stz.w slot_distance_gone,x
    rts

; @routine C1:D73B BattleGfxAnimPlaceOnGoal
; WHAT IT DOES: Script command: puts the slot at its goal.
; HOW: Copies $6F82 and $6F84 to the place.
; WAITS: no.
; Entry: nothing. Exit: 0.
    %at($C1D73B, $C1D6EC)
BattleGfxAnimPlaceOnGoal:
    rep #$20
    ldx.w animation_slot
    lda.w slot_end_x,x
    sta.w slot_x,x
    lda.w slot_end_y,x
    sta.w slot_y,x
    tdc
    sep #$20
    rts

; @routine C1:D750 BattleGfxAnimFollowFirstSlot
; WHAT IT DOES: Script command: puts the slot where the first of its group is.
; HOW: A group is eight slots, $80 bytes. Place and offset are copied.
; WAITS: no.
; Entry: nothing. Exit: 0.
    %at($C1D750, $C1D701)
BattleGfxAnimFollowFirstSlot:
    rep #$20
    lda.w animation_slot
    tax
    and.w #$FF80
    tay
    lda.w slot_x,y
    sta.w slot_x,x
    lda.w slot_y,y
    sta.w slot_y,x
    lda.w slot_offset_x,y
    sta.w slot_offset_x,x
    lda.w slot_offset_y,y
    sta.w slot_offset_y,x
    tdc
    sep #$20
    rts

; @routine C1:D776 BattleGfxAnimScatterForward
; WHAT IT DOES: Script command: sends the slot off forward in a direction that is a
; little random.
; HOW: The direction is $7C, or $FC if $6F87 is not 0, and 0 to 7 at random. The turning
; speed at $60AF begins at 8.
; WAITS: no.
; Entry: acc: high byte 0. Exit: nothing.
    %at($C1D776, $C1D727)
BattleGfxAnimScatterForward:
    ldx.w animation_slot
    lda.b #$08
    sta.w anim_turn_speed
    stz.w anim_turn_count
    jsr.w BattleGfxRandom
    and.b #$07
    sta.b display_scratch_10
    lda.w slot_facing,x
    bne .L1
    lda.b #$7C
    bra .L2
.L1:
    lda.b #$FC
.L2:
    clc
    adc.b display_scratch_10
    sta.w slot_direction,x
    rts

; @routine C1:D7C1 BattleGfxAnimLeapToEnd
; WHAT IT DOES: Script command: takes a leaping battler straight to the end of his leap.
; HOW: Goes on in steps of eight to the last one short of the whole distance, then places
; battler and slot there.
; WAITS: no.
; Entry: nothing. Exit: A as C1:E92C leaves it.
    %at($C1D7C1, $C1D772)
BattleGfxAnimLeapToEnd:
    ldx.w animation_slot
    rep #$20
    lda.w slot_distance_gone,x
.L1:
    clc
    adc.w #$0008
    cmp.w slot_distance,x
    bcc .L1
    sec
    sbc.w #$0008
    sta.w slot_distance_gone,x
    tdc
    sep #$20
    jsr.w BattleGfxAnimMemberOnArc
    rts

; @routine C1:D7E0 BattleGfxAnimSpiral
; WHAT IT DOES: Script command: a frame of the slot going round in a widening circle.
; HOW: The angle at $74D8 goes back by four each frame; the radius at $74D9 grows by two
; and stops below $30.
; WAITS: no.
; Entry: acc: high byte 0. Exit: the radius two further on, kept or not.
    %at($C1D7E0, $C1D791)
BattleGfxAnimSpiral:
    ldx.w animation_slot
    lda.w slot_distance_gone,x
    sta.b display_scratch_11
    lda.w slot_orbit_angle,x
    jsr.w BattleGfxAnimSine
    ldx.w animation_slot
    rep #$20
    lda.b display_scratch_10
    sta.w slot_offset_y,x
    tdc
    sep #$20
    lda.w slot_orbit_angle,x
    clc
    adc.b #$40
    jsr.w BattleGfxAnimSine
    ldx.w animation_slot
    rep #$20
    lda.b display_scratch_10
    sta.w slot_offset_x,x
    tdc
    sep #$20
    lda.w slot_orbit_angle,x
    sec
    sbc.b #$04
    sta.w slot_orbit_angle,x
    lda.w slot_distance_gone,x
    clc
    adc.b #$02
    cmp.b #$30
    bcs .L1
    sta.w slot_distance_gone,x
.L1:
    rts

; @routine C1:D828 BattleGfxAnimSlantedOrbit
; WHAT IT DOES: Script command: a frame of the slot going round in a slanted oval.
; HOW: Both ways it swings $30 far. Down it goes by the angle at $74D8 with the bits of
; $74D9 turned over, across by the angle an eighth of a turn on. The angle goes back by
; four each frame.
; WAITS: no.
; Entry: acc: high byte 0. Exit: the new angle.
    %at($C1D828, $C1D7D9)
BattleGfxAnimSlantedOrbit:
    ldx.w animation_slot
    lda.b #$30
    sta.b display_scratch_11
    lda.w slot_orbit_angle,x
    eor.w slot_distance_gone,x
    jsr.w BattleGfxAnimSine
    ldx.w animation_slot
    rep #$20
    lda.b display_scratch_10
    sta.w slot_offset_y,x
    tdc
    sep #$20
    lda.w slot_orbit_angle,x
    clc
    adc.b #$20
    jsr.w BattleGfxAnimSine
    ldx.w animation_slot
    rep #$20
    lda.b display_scratch_10
    sta.w slot_offset_x,x
    tdc
    sep #$20
    lda.w slot_orbit_angle,x
    sec
    sbc.b #$04
    sta.w slot_orbit_angle,x
    rts

; @routine C1:D865 BattleGfxAnimSine
; WHAT IT DOES: Puts the sine of an angle, times the reach at $24, into $22 as a signed
; word.
; HOW: Widens the byte that C1:6B96 works out.
; WAITS: no.
; Entry: angle: 256 to the circle, high byte 0. Exit: nothing.
    %at($C1D865, $C1D816)
BattleGfxAnimSine:
    jsr.w BattleGfxSineTimesByte
    bmi .L1
    sta.b display_scratch_10
    stz.b display_scratch_10+1
    rts
.L1:
    sta.b display_scratch_10
    lda.b #$FF
    sta.b display_scratch_10+1
    rts

; @routine C1:D8E8 BattleGfxAnimOffsetFromFlight
; WHAT IT DOES: Script command: works the slot's offset out from its direction and the
; distance it has gone.
; HOW: Goes to C1:FA1C with the slot.
; WAITS: no.
; Entry: nothing. Exit: A as that routine leaves it.
    %at($C1D8E8, $C1D899)
BattleGfxAnimOffsetFromFlight:
    ldx.w animation_slot
    jsr.w BattleGfxAnimPlaceOnFlight
    rts

; @routine C1:D8EF BattleGfxAnimSetSwirlMiddle
; WHAT IT DOES: Script command: makes the slot's offset the middle of the swirl.
; HOW: Across to $5F9E, down to $5F8E.
; WAITS: no.
; Entry: nothing. Exit: 0.
    %at($C1D8EF, $C1D8A0)
BattleGfxAnimSetSwirlMiddle:
    ldx.w animation_slot
    rep #$20
    lda.w slot_offset_x,x
    sta.w swirl_middle_across
    lda.w slot_offset_y,x
    sta.w swirl_middle_down
    tdc
    sep #$20
    rts

; @routine C1:D904 BattleGfxAnimStartSwirl
; WHAT IT DOES: Script command: prepares the swirl, in which picture and lines turn
; together.
; HOW: Zeroes its 64 bytes at $5F6D and starts the angle down at 0 and the one across at
; $10. A wave table is made at $44F5 and the lines' shifts at $63B0 are zeroed. A random
; number is drawn and not used.
; WAITS: no.
; Entry: nothing. Exit: A as C1:E5C7 leaves it.
    %at($C1D904, $C1D8B5)
BattleGfxAnimStartSwirl:
    tdc
    tax
.L1:
    stz.w swing_angle_across,x
    inx
    cpx.w #$0040
    bne .L1
    jsr.w BattleGfxRandom
    tdc
    sta.w swing_angle_across
    clc
    adc.b #$10
    sta.w swing_angle_down
    lda.b #$08
    sta.b display_scratch_11
    sta.b display_scratch_6
    ldx.w #$0100
    stx.b display_scratch_7
    ldx.w #$44F5
    tdc
    jsr.w BattleGfxMakeWaveInPairs
    jsr.w BattleGfxAnimClearLayerAWave
    ldx.w animation_slot
    rts

; @routine C1:D935 BattleGfxAnimStartWeaponInHand
; WHAT IT DOES: Script command: takes over the owner's leap as the slot's offset and sets
; the slot's place afresh.
; HOW: Across the place is $0480, or $0400 if the owner's flag at $7B10 is set; down it
; is four times $74D2, and eight.
; WAITS: no.
; Entry: acc: high byte 0. Exit: the place down.
    %at($C1D935, $C1D8E6)
BattleGfxAnimStartWeaponInHand:
    jsr.w BattleGfxAnimFindOwnerRecord
    rep #$20
    lda.w member_leap_x,y
    sta.w slot_offset_x,x
    lda.w member_leap_y,y
    sta.w slot_offset_y,x
    tdc
    sep #$20
    lda.w slot_owner,x
    tay
    lda.w member_facing_right,y
    beq .L1
    tdc
    bra .L2
.L1:
    lda.b #$80
.L2:
    sta.w slot_x,x
    lda.b #$04
    sta.w slot_x+1,x
    lda.w slot_target_size,x
    asl a
    asl a
    clc
    adc.b #$08
    sta.w slot_y,x
    rts

; @routine C1:D96B BattleGfxAnimRandomOrbit
; WHAT IT DOES: Script command: begins an orbit at a random angle, slanted at random.
; HOW: Two random bytes, for $74D8 and $74D9.
; WAITS: no.
; Entry: acc: high byte 0. Exit: nothing.
    %at($C1D96B, $C1D91C)
BattleGfxAnimRandomOrbit:
    jsr.w BattleGfxRandom
    ldx.w animation_slot
    sta.w slot_orbit_angle,x
    jsr.w BattleGfxRandom
    ldx.w animation_slot
    sta.w slot_distance_gone,x
    rts

; @routine C1:D9A6 BattleGfxAnimEndLeap
; WHAT IT DOES: Script command: puts the slot's owner back on his place, and the slot too.
; HOW: Zeroes his leap at $61C5 and $61C7 and the slot's offset.
; WAITS: no.
; Entry: acc: high byte 0. Exit: 0.
    %at($C1D9A6, $C1D957)
BattleGfxAnimEndLeap:
    jsr.w BattleGfxAnimFindOwnerRecord
    rep #$20
    tdc
    sta.w member_leap_x,y
    sta.w member_leap_y,y
    sta.w slot_offset_x,x
    sta.w slot_offset_y,x
    sep #$20
    rts

; @routine C1:D9BB BattleGfxAnimAimAtOwnerPlace
; WHAT IT DOES: Script command: makes the owner's own place the slot's goal, for the leap
; back.
; HOW: Across it is his place and the shift at $61D4, down his place alone.
; WAITS: no.
; Entry: acc: high byte 0. Exit: 0.
    %at($C1D9BB, $C1D96C)
BattleGfxAnimAimAtOwnerPlace:
    jsr.w BattleGfxAnimFindOwnerRecord
    rep #$20
    lda.w member_x,y
    clc
    adc.w member_shift_x_b,y
    sta.w slot_end_x,x
    lda.w member_y,y
    sta.w slot_end_y,x
    tdc
    sep #$20
    rts
