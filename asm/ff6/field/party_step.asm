; The party's next step under the player's control.

; @routine C0:485F FieldPartyControl
; WHAT IT DOES: With the party standing square on a tile, decides from the
; direction pad whether it takes a step, and which way; if it takes none,
; button A may speak to somebody or open a chest.
; HOW: Reads the ground around the party, puts its sprite right for it, and
; stops all scrolling. Nothing moves while the event bit at $1EB9 bit 7 is
; set, while a map change, the menu or a redraw of a layer is due, or while
; $055E says an object has run into the party. On a
; slope, unless under a bridge there, right and left go diagonally if the next
; tile carries the slope on. Else the pad is asked in the order right, left,
; up, down; the party turns, a door in the way is opened, and if the tile is
; free the step starts: the step counter goes up, relics that heal and poison
; change hit points, and the speeds and scrolling are set. Speaking is also tried
; after the start of a straight step, not of a diagonal one.
; An original slip: standing and straight steps write $0886 without the
; party's index, so they always change the first object's.
; WAITS: no.
; Entry: nothing. Exit: A as the path taken leaves it.
    %at($C0485F, $C0485F)
FieldPartyControl:
    jsr.w FieldTilesRoundLeader
    lda.b leader_tile_floors
    and.b #$03
    sta.b leader_tile_levels
    jsr.w FieldLeaderHeadToFront
    jsr.w FieldLeaderPriorityHere
    ldy.b current_object
    rep #$20
    tdc
    sta.w object_speed_x,y
    sta.w object_speed_y,y
    sta.b scroll_speed_1_x
    sta.b scroll_speed_1_y
    sta.b scroll_speed_2_x
    sta.b scroll_speed_2_y
    sta.b scroll_speed_3_x
    sta.b scroll_speed_3_y
    sep #$20
    lda.w object_look,y
    ora.b #$01
    sta.w object_look,y
    lda.w event_flags+57
    bmi .L3
    lda.b map_wanted
    bne .L3
    lda.b field_menu_wanted
    bne .L3
    lda.w touch_state
    bne .L3
    lda.w layer1_redraw_stage
    beq .L1
    cmp.b #$05
    bne .L3
.L1:
    lda.w layer2_redraw_stage
    beq .L2
    cmp.b #$05
    bne .L3
.L2:
    lda.w layer3_redraw_stage
    beq .L4
    cmp.b #$05
    beq .L4
.L3:
    jmp.w .L18
.L4:
    lda.b leader_tile_floors
    and.b #$04
    beq .L5
    lda.b party_level
    cmp.b #$02
    beq .L6
.L5:
    lda.b leader_tile_floors
    and.b #$C0
    bne .L7
.L6:
    jmp.w .L14
.L7:
    lda.b pad_high
    and.b #$01
    beq .L10
    lda.b #$01
    sta.w object_facing,y
    lda.b leader_tile_floors
    bmi .L9
    lda.b tiles_round_leader+5
    tax
    lda.l tile_floors,x
    cmp.b #$F7
    beq .L8
    and.b #$40
    beq .L8
    lda.b #$05
    bra .L12
.L8:
    jmp.w .L14
.L9:
    lda.b tiles_round_leader+11
    tax
    lda.l tile_floors,x
    bpl .L14
    cmp.b #$F7
    beq .L14
    lda.b #$06
    bra .L12
.L10:
    lda.b pad_high
    and.b #$02
    beq .L14
    lda.b #$03
    sta.w object_facing,y
    lda.b leader_tile_floors
    bpl .L11
    lda.b leader_tile_floors
    bpl .L15
    lda.b tiles_round_leader+3
    tax
    lda.l tile_floors,x
    bpl .L14
    cmp.b #$F7
    beq .L14
    lda.b #$08
    bra .L12
.L11:
    lda.b tiles_round_leader+9
    tax
    lda.l tile_floors,x
    cmp.b #$F7
    beq .L14
    and.b #$40
    beq .L14
    lda.b #$07
.L12:
    sta.w object_direction,y
    sta.b step_direction
    lda.b leader_tile_floors
    and.b #$04
    bne .L13
    lda.b leader_tile_floors
    and.b #$03
    cmp.b #$03
    beq .L13
    sta.b party_level
.L13:
    jsr.w FieldLeaderHeadUnderBridge
    jsr.w FieldLeaderPriorityAhead
    jsr.w ObjectSetSpeed
    jsr.w ScrollFollowObject
    stz.b arrival_step_pending
    lda.b #$01
    sta.w object_steps_left,y
    jsr.w MapPlaceOverlaySprites
    jsr.w FieldStepCount
    jsr.w FieldStepClearPartyFlags
    lda.b #$01
    sta.b field_step_taken
    stz.w tile_event_started
    rts
.L14:
    lda.b pad_high
    and.b #$01
    beq .L15
    lda.b #$47
    sta.w object_pose,y
    lda.b #$01
    sta.w object_facing,y
    jsr.w FieldOpenDoorAhead
    bne .L18
    lda.b #$02
    jsr.w FieldStartStep
    beq .L18
    bra .L19
.L15:
    lda.b pad_high
    and.b #$02
    beq .L16
    lda.b #$07
    sta.w object_pose,y
    lda.b #$03
    sta.w object_facing,y
    jsr.w FieldOpenDoorAhead
    bne .L18
    lda.b #$04
    jsr.w FieldStartStep
    beq .L18
    bra .L19
.L16:
    lda.b pad_high
    and.b #$08
    beq .L17
    lda.b #$04
    sta.w object_pose,y
    tdc
    sta.w object_facing,y
    jsr.w FieldOpenDoorAhead
    bne .L18
    lda.b #$01
    jsr.w FieldStartStep
    beq .L18
    bra .L19
.L17:
    lda.b pad_high
    and.b #$04
    beq .L18
    lda.b #$01
    sta.w object_pose,y
    lda.b #$02
    sta.w object_facing,y
    jsr.w FieldOpenDoorAhead
    bne .L18
    lda.b #$03
    jsr.w FieldStartStep
    beq .L18
    bra .L19
.L18:
    ldy.w leader_object
    tdc
    sta.w object_direction,y
    stz.w object_steps_left
    jsr.w MapPlaceOverlaySprites
    jsr.w FieldPartyTalk
    jsr.w FieldOpenChest
    rts
.L19:
    jsr.w FieldStepCount
    jsl FieldStepPoisonAndHeal
    ldy.w leader_object
    jsr.w ObjectSetSpeed
    jsr.w ScrollFollowObject
    stz.b arrival_step_pending
    lda.b #$01
    sta.w object_steps_left
    jsr.w FieldStepClearPartyFlags
    lda.w event_leader_flags
    and.b #$DF
    sta.w event_leader_flags
    lda.w event_flags+55
    and.b #$7F
    sta.w event_flags+55
    jsr.w MapPlaceOverlaySprites
    jsr.w FieldPartyTalk
    lda.b #$01
    sta.b field_step_taken
    stz.w tile_event_started
    rts
