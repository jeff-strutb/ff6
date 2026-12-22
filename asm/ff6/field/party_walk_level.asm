; Where the party may walk: the tiles round the leader, the two floors of a
; map and the bridges between them, and how the leader is drawn against them.

; @routine C0:4E16 FieldStartStep
; WHAT IT DOES: Tries to start a step of the leader up, right, down or left,
; and says whether it is refused.
; HOW: The speed is 2, or 3 with the running relic ($20 in $11DF), which the
; flag $02 in $1EB8 takes away. A step is refused when the leader's tile does
; not let one out that way, when the tile ahead is a wall, when it lies on
; another floor, or when an object is there that is not on the bridge above.
; If it is allowed, the place ahead is marked with the leader's number times
; two in the map of objects at $2000, but not when the leader goes under a
; bridge. The leader's number is its object's address by the length of an
; object. Then come the floor, the drawing order and the direction moved in.
; WAITS: no (the divider's time is covered by other work).
; Entry: A the direction, 1 up, 2 right, 3 down, 4 left; Y the leader's
; object. Exit: Z set when the step is refused.
    %at($C04E16, $C04E16)
FieldStartStep:
    sta.b step_direction
    tax
    lda.l tile_of_step,x
    tax
    lda.b tiles_round_leader,x
    tax
    lda.w event_flags+56
    and.b #$02
    bne .L1
    lda.w party_worn_effects
    and.b #$20
    beq .L1
    lda.b #$03
    bra .L2
.L1:
    lda.b #$02
.L2:
    sta.w object_speed,y
    lda.b #$7E
    pha
    plb
    phx
    lda.b step_direction
    dec a
    tax
    lda.l direction_exit_bit,x
    sta.b field_scratch_1
    plx
    lda.b leader_tile_exits
    and.b #$0F
    and.b field_scratch_1
    beq .L6
    lda.w tile_floors,x
    and.b #$07
    cmp.b #$07
    beq .L6
    lda.b leader_tile_floors
    and.b #$04
    beq .L4
    lda.b party_level
    and.b #$01
    beq .L3
    lda.w tile_floors,x
    and.b #$02
    bne .L6
    bra .L7
.L3:
    lda.w tile_floors,x
    and.b #$01
    bne .L6
    bra .L7
.L4:
    lda.w tile_floors,x
    and.b #$03
    cmp.b #$03
    beq .L7
    lda.b leader_tile_floors
    and.b #$03
    cmp.b #$03
    beq .L5
    eor.b #$03
    and.w tile_floors,x
    bne .L6
    bra .L7
.L5:
    lda.w tile_floors,x
    and.b #$04
    beq .L7
.L6:
    tdc
    pha
    plb
    tdc
    rts
.L7:
    phx
    lda.b step_direction
    jsr.w ObjectTileAhead
    plx
    ldy.b field_scratch_3
    lda.w object_on_tile,y
    bmi .L8
    lda.w tile_floors,x
    and.b #$04
    beq .L6
    lda.b leader_tile_floors
    and.b #$07
    cmp.b #$01
    beq .L6
    cmp.b #$02
    beq .L8
    lda.b party_level
    cmp.b #$02
    bne .L6
.L8:
    lda.w tile_floors,x
    and.b #$04
    beq .L9
    lda.b party_level
    cmp.b #$02
    beq .L10
.L9:
    tdc
    pha
    plb
    ldx.w leader_object
    stx.w WRDIVL
    lda.b #$29
    sta.w WRDIVB
    nop
    nop
    nop
    nop
    lda.b #$7E
    pha
    plb
    lda.l RDDIVL
    asl a
    sta.w object_on_tile,y
.L10:
    lda.b leader_tile_floors
    and.b #$07
    cmp.b #$03
    bcs .L11
    lda.b leader_tile_floors
    and.b #$03
    sta.b party_level
.L11:
    jsr.w FieldLeaderHeadUnderBridge
    jsr.w FieldLeaderPriorityAhead
    tdc
    pha
    plb
    ldy.b current_object
    lda.b step_direction
    sta.w object_direction,y
    lda.b #$01
    rts

; @routine C0:4F14 FieldLeaderHeadToFront
; WHAT IT DOES: Brings the leader's upper half back in front once the leader
; is clear of a bridge.
; HOW: Only when neither the leader's tile nor the one above it is a bridge.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C04F14, $C04F14)
FieldLeaderHeadToFront:
    ldx.b leader_head_sprite
    cpx.w #$00F8
    beq .L1
    lda.b leader_tile_floors
    and.b #$04
    bne .L1
    lda.b tile_above_leader_floors
    and.b #$04
    bne .L1
    ldx.w #$00F8
    stx.b leader_head_sprite
.L1:
    rts

; @routine C0:4F2D FieldLeaderHeadUnderBridge
; WHAT IT DOES: Puts the leader's upper half behind the others when the step
; now starting leads under a bridge.
; HOW: Looks at the tile ahead, and if that is no bridge at the one above it,
; where the head will be. The first counts when the leader is on the lower
; floor, the second when the tile above the leader is lower floor alone. The
; tile ahead's properties are left at $1A.
; WAITS: no.
; Entry: A, whose high byte takes part in the indexes and is 0 in the game;
; the direction at $B3. Exit: nothing.
    %at($C04F2D, $C04F2D)
FieldLeaderHeadUnderBridge:
    ldx.b leader_head_sprite
    cpx.w #$01B8
    beq .L2
    lda.b step_direction
    tax
    lda.l tile_of_step,x
    tax
    lda.b tiles_round_leader,x
    tax
    lda.l tile_floors,x
    sta.b field_scratch_1
    and.b #$04
    beq .L1
    lda.b party_level
    cmp.b #$02
    bne .L2
    ldx.w #$01B8
    stx.b leader_head_sprite
    bra .L2
.L1:
    lda.b step_direction
    tax
    lda.l tile_above_step,x
    tax
    lda.b tiles_round_leader,x
    tax
    lda.l tile_floors,x
    cmp.b #$F7
    beq .L2
    and.b #$04
    beq .L2
    lda.b tile_above_leader_floors
    and.b #$07
    cmp.b #$02
    bne .L2
    ldx.w #$01B8
    stx.b leader_head_sprite
.L2:
    rts

; @routine C0:4F9F FieldLeaderPriorityHere
; WHAT IT DOES: Raises the leader's sprites over the map where the tile it
; stands on asks for it.
; HOW: An object whose priority is fixed (bits $06 of $0868) goes to the
; routine for that. On a bridge the upper half is raised if the leader is on
; the upper floor, else nothing is done at all. Elsewhere the upper half
; follows the tile's bit $08 and the lower half its bit $10.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C04F9F, $C04F9F)
FieldLeaderPriorityHere:
    ldy.w leader_object
    lda.w object_look,y
    and.b #$06
    beq .L1
    jmp.w ObjectFixedLayer
.L1:
    lda.b leader_tile_floors
    and.b #$04
    beq .L2
    lda.b party_level
    cmp.b #$01
    bne .L4
    lda.w object_upper_attributes,y
    ora.b #$30
    sta.w object_upper_attributes,y
    bra .L3
.L2:
    lda.w object_upper_attributes,y
    and.b #$10
    bne .L3
    lda.b leader_tile_floors
    and.b #$08
    beq .L3
    lda.w object_upper_attributes,y
    ora.b #$30
    sta.w object_upper_attributes,y
.L3:
    lda.b leader_tile_floors
    and.b #$10
    beq .L4
    lda.w object_lower_attributes,y
    ora.b #$30
    sta.w object_lower_attributes,y
.L4:
    rts

; @routine C0:4FE6 FieldLeaderPriorityAhead
; WHAT IT DOES: Lowers the leader's sprites under the map where the tile
; ahead asks for it, as the step starts.
; HOW: Fixed priorities go to the routine for them. Ahead of a bridge the
; upper half is lowered if the leader is on the lower floor. Else it is
; lowered if it was raised and the tile does not ask for raising. The lower
; half is lowered unless the tile raises it.
; WAITS: no.
; Entry: A, whose high byte takes part in the indexes and is 0 in the game;
; the direction at $B3. Exit: Y the leader's object.
    %at($C04FE6, $C04FE6)
FieldLeaderPriorityAhead:
    ldy.w leader_object
    lda.w object_look,y
    and.b #$06
    beq .L1
    jmp.w ObjectFixedLayer
.L1:
    lda.b step_direction
    tax
    lda.l tile_of_step,x
    tax
    lda.b tiles_round_leader,x
    tax
    lda.l tile_floors,x
    and.b #$04
    beq .L2
    lda.b party_level
    cmp.b #$02
    bne .L3
    lda.w object_upper_attributes,y
    and.b #$CF
    ora.b #$20
    sta.w object_upper_attributes,y
    bra .L3
.L2:
    lda.w object_upper_attributes,y
    and.b #$10
    beq .L3
    lda.l tile_floors,x
    and.b #$08
    bne .L3
    lda.w object_upper_attributes,y
    and.b #$CF
    ora.b #$20
    sta.w object_upper_attributes,y
.L3:
    lda.l tile_floors,x
    and.b #$10
    bne .L4
    lda.w object_lower_attributes,y
    and.b #$CF
    ora.b #$20
    sta.w object_lower_attributes,y
.L4:
    rts

; @routine C0:5044 FieldTilesRoundLeader
; WHAT IT DOES: Collects the map's tiles round the leader and the properties
; of the one it stands on and the one above.
; HOW: Three columns by four rows go to $A3 to $AE, row by row: two rows
; above the leader, its own and one below, wrapped at the map's size. So $AA
; is the leader's tile and $A7 the one above. Their two property bytes go to
; $B8, $B9 and $B6, $B7. A map row is 256 bytes long in bank $7F.
; WAITS: no.
; Entry: nothing. Exit: A 0.
    %at($C05044, $C05044)
FieldTilesRoundLeader:
    ldy.w leader_object
    rep #$20
    lda.w object_y,y
    lsr a
    lsr a
    lsr a
    lsr a
    sep #$20
    sta.b field_scratch_5+1
    dec a
    and.b layer1_mask_y
    sta.b field_scratch_4+1
    dec a
    and.b layer1_mask_y
    sta.b field_scratch_3+1
    lda.b field_scratch_5+1
    inc a
    and.b layer1_mask_y
    sta.b field_scratch_6+1
    stz.b field_scratch_3
    stz.b field_scratch_4
    stz.b field_scratch_5
    stz.b field_scratch_6
    rep #$20
    lda.w object_x,y
    lsr a
    lsr a
    lsr a
    lsr a
    and.w #$00FF
    sep #$20
    dec a
    and.b layer1_mask_x
    sta.b field_scratch_1
    inc a
    and.b layer1_mask_x
    sta.b field_scratch_1+1
    inc a
    and.b layer1_mask_x
    sta.b field_scratch_2
    lda.b #$7F
    pha
    plb
    tdc
    tax
    tay
    sep #$10
    ldy.b field_scratch_1
    lda.b (field_scratch_3),y
    sta.b tiles_round_leader
    lda.b (field_scratch_4),y
    sta.b tiles_round_leader+3
    lda.b (field_scratch_5),y
    sta.b tiles_round_leader+6
    lda.b (field_scratch_6),y
    sta.b tiles_round_leader+9
    ldy.b field_scratch_1+1
    lda.b (field_scratch_3),y
    sta.b tiles_round_leader+1
    lda.b (field_scratch_4),y
    sta.b tiles_round_leader+4
    lda.b (field_scratch_5),y
    sta.b tiles_round_leader+7
    lda.b (field_scratch_6),y
    sta.b tiles_round_leader+10
    ldy.b field_scratch_2
    lda.b (field_scratch_3),y
    sta.b tiles_round_leader+2
    lda.b (field_scratch_4),y
    sta.b tiles_round_leader+5
    lda.b (field_scratch_5),y
    sta.b tiles_round_leader+8
    lda.b (field_scratch_6),y
    sta.b tiles_round_leader+11
    lda.b #$7E
    pha
    plb
    ldx.b tiles_round_leader+4
    lda.w tile_floors,x
    sta.b tile_above_leader_floors
    lda.w tile_exits,x
    sta.b tile_above_leader_exits
    ldx.b tiles_round_leader+7
    lda.w tile_floors,x
    sta.b leader_tile_floors
    lda.w tile_exits,x
    sta.b leader_tile_exits
    rep #$10
    tdc
    pha
    plb
    rts
