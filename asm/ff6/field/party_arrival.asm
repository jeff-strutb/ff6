; The party's object on entering a map: its place, facing and level.

; @routine C0:4627 FieldPartyPlaceOnMap
; WHAT IT DOES: Puts the party's object on the tile where it is to enter the
; map.
; HOW: The tile's column and row, $1FC0 and $1FC1, times 16 are the object's
; places across and down in dots. The high byte of A is shifted in above the
; column; it is 0 when the map is loaded.
; WAITS: no.
; Entry: a, only its high byte counts. Exit: 0.
    %at($C04627, $C04627)
FieldPartyPlaceOnMap:
    ldy.w leader_object
    lda.w arrival_tile_x
    rep #$20
    asl a
    asl a
    asl a
    asl a
    sep #$20
    sta.w object_x,y
    xba
    sta.w object_x+1,y
    tdc
    lda.w arrival_tile_y
    rep #$20
    asl a
    asl a
    asl a
    asl a
    sep #$20
    sta.w object_y,y
    xba
    sta.w object_y+1,y
    tdc
    rts

; @routine C0:4651 FieldPartyStandStill
; WHAT IT DOES: Turns the party the way it is to face on the new map and has
; it stand still.
; HOW: $0743 is the facing, or has its top bit set to keep the one it has.
; The standing picture for it comes from a table. Then the movement and both
; speeds are cleared, and the walking speed is set to 2.
; WAITS: no.
; Entry: a, only its high byte counts, as part of the table's index; it is 0.
; Exit: nothing.
    %at($C04651, $C04651)
FieldPartyStandStill:
    ldy.w leader_object
    lda.w arrival_facing
    bmi .L1
    sta.w object_facing,y
    tax
    lda.l standing_pictures,x
    sta.w object_pose_drawn,y
    sta.w object_pose,y
.L1:
    tdc
    sta.w object_direction,y
    sta.w object_steps_left,y
    rep #$20
    sta.w object_speed_x,y
    sta.w object_speed_y,y
    sep #$20
    lda.b #$02
    sta.w object_speed,y
    rts

; @routine C0:467E FieldPartySetLevel
; WHAT IT DOES: Works out which level of the map the party arrives on, and how
; far in front of the map its sprite's two halves are.
; HOW: Reads the ground around the party first. On a bridge the ground does
; not tell, so the level comes with the entrance, in $0744: on level 2 the
; party is under the bridge and wholly behind the top layer, and $B4 becomes
; $01B8; else the upper half is in front of it. Off a bridge the
; level is the ground's own, and the ground also says whether the upper half
; is in front.
; WAITS: no.
; Entry: nothing. Exit: the last attribute written, with the high byte the
; ground routine left.
    %at($C0467E, $C0467E)
FieldPartySetLevel:
    jsr.w FieldTilesRoundLeader
    ldy.w leader_object
    lda.b leader_tile_floors
    and.b #$04
    beq .L2
    lda.w arrival_level
    sta.b party_level
    cmp.b #$02
    beq .L1
    ldx.w #$00F8
    stx.b leader_head_sprite
    lda.w object_upper_attributes,y
    ora.b #$30
    sta.w object_upper_attributes,y
    lda.w object_lower_attributes,y
    and.b #$CF
    ora.b #$20
    sta.w object_lower_attributes,y
    rts
.L1:
    ldx.w #$01B8
    stx.b leader_head_sprite
    lda.w object_upper_attributes,y
    and.b #$CF
    ora.b #$20
    sta.w object_upper_attributes,y
    lda.w object_lower_attributes,y
    and.b #$CF
    ora.b #$20
    sta.w object_lower_attributes,y
    rts
.L2:
    lda.b leader_tile_floors
    and.b #$03
    sta.w party_level
    lda.w object_lower_attributes,y
    and.b #$CF
    ora.b #$20
    sta.w object_lower_attributes,y
    lda.b leader_tile_floors
    and.b #$08
    beq .L3
    lda.b #$30
    bra .L4
.L3:
    lda.b #$20
.L4:
    sta.b field_scratch_1
    lda.w object_upper_attributes,y
    and.b #$CF
    ora.b field_scratch_1
    sta.w object_upper_attributes,y
    ldx.w #$00F8
    stx.b leader_head_sprite
    rts
