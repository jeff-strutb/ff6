; Battle animations: what the script sets for the battlers themselves.

; @routine C1:E2D3 BattleGfxAnimShowTarget
; WHAT IT DOES: Script command: shows or hides the slot's target.
; HOW: Bit 0 of the parameter shows, bit 7 says that the command is for an enemy; it does
; nothing if the target is of the other side. $61AB has a bit for each enemy shown, $61AC
; one for each party member.
; WAITS: no.
; Entry: acc: high byte 0. Exit: the slot.
    %at($C1E2D3, $C1E26E)
BattleGfxAnimShowTarget:
    jsr.w BattleGfxAnimFindOwnerRecord
    lda.b [anim_script_at]
    bpl .L2
    lda.w slot_target,x
    bpl .L4
    and.b #$0F
    sec
    sbc.b #$04
    tax
    lda.l number_bits,x
    sta.b display_scratch_1
    lda.b [anim_script_at]
    and.b #$01
    beq .L1
    lda.w enemies_shown
    ora.b display_scratch_1
    sta.w enemies_shown
    bra .L4
.L1:
    lda.b display_scratch_1
    eor.b #$FF
    sta.b display_scratch_1
    lda.w enemies_shown
    and.b display_scratch_1
    sta.w enemies_shown
    bra .L4
.L2:
    lda.w slot_target,x
    bmi .L4
    and.b #$03
    tax
    lda.l number_bits,x
    sta.b display_scratch_1
    lda.b [anim_script_at]
    and.b #$01
    beq .L3
    lda.w members_targetable_a
    ora.b display_scratch_1
    sta.w members_targetable_a
    bra .L4
.L3:
    lda.b display_scratch_1
    eor.b #$FF
    sta.b display_scratch_1
    lda.w members_targetable_a
    and.b display_scratch_1
    sta.w members_targetable_a
.L4:
    ldx.w animation_slot
    rts

; @routine C1:E33B BattleGfxAnimShowOwner
; WHAT IT DOES: Script command: shows or hides the slot's owner.
; HOW: As C1:E2D3. For a party member the Hide status in the display's copy of his record,
; bit 5 of $2EC0, goes along with it.
; WAITS: no.
; Entry: acc: high byte 0. Exit: the slot.
    %at($C1E33B, $C1E2D6)
BattleGfxAnimShowOwner:
    jsr.w BattleGfxAnimFindOwnerRecord
    lda.b [anim_script_at]
    bpl .L2
    lda.w slot_owner,x
    bpl .L4
    and.b #$0F
    sec
    sbc.b #$04
    tax
    lda.l number_bits,x
    sta.b display_scratch_1
    lda.b [anim_script_at]
    and.b #$01
    beq .L1
    lda.w enemies_shown
    ora.b display_scratch_1
    sta.w enemies_shown
    bra .L4
.L1:
    lda.b display_scratch_1
    eor.b #$FF
    sta.b display_scratch_1
    lda.w enemies_shown
    and.b display_scratch_1
    sta.w enemies_shown
    bra .L4
.L2:
    lda.w slot_owner,x
    bmi .L4
    and.b #$03
    tax
    lda.l number_bits,x
    sta.b display_scratch_1
    lda.b [anim_script_at]
    and.b #$01
    beq .L3
    lda.w members_targetable_a
    ora.b display_scratch_1
    sta.w members_targetable_a
    lda.w party_display_records+18,y
    and.b #$DF
    sta.w party_display_records+18,y
    bra .L4
.L3:
    lda.b display_scratch_1
    eor.b #$FF
    sta.b display_scratch_1
    lda.w members_targetable_a
    and.b display_scratch_1
    sta.w members_targetable_a
    lda.w party_display_records+18,y
    ora.b #$20
    sta.w party_display_records+18,y
.L4:
    ldx.w animation_slot
    rts

; @routine C1:E5D8 BattleGfxAnimSetTargetPriority
; WHAT IT DOES: Script command: sets before or behind which layers the slot's target is
; drawn.
; HOW: The parameter replaces the priority bits, $30, of $61BD for a party member or of
; $80DC for an enemy.
; WAITS: no.
; Entry: acc: high byte 0. Exit: the slot.
    %at($C1E5D8, $C1E573)
BattleGfxAnimSetTargetPriority:
    ldx.w animation_slot
    lda.w slot_target,x
    bmi .L1
    asl a
    asl a
    asl a
    asl a
    asl a
    tay
    lda.w member_priority,y
    and.b #$CF
    ora.b [anim_script_at]
    sta.w member_priority,y
    rts
.L1:
    and.b #$7F
    sec
    sbc.b #$04
    asl a
    tay
    lda.w enemy_layer,y
    and.b #$CF
    ora.b [anim_script_at]
    sta.w enemy_layer,y
    rts

; @routine C1:E603 BattleGfxAnimSetOwnerPriority
; WHAT IT DOES: Script command: sets before or behind which layers the slot's owner, a party
; member, is drawn.
; HOW: The parameter goes to $61BD of his record.
; WAITS: no.
; Entry: acc: high byte 0. Exit: the slot.
    %at($C1E603, $C1E59E)
BattleGfxAnimSetOwnerPriority:
    jsr.w BattleGfxAnimFindOwnerRecord
    lda.b [anim_script_at]
    sta.w member_priority,y
    rts

; @routine C1:E71A BattleGfxAnimTurnTarget
; WHAT IT DOES: Script command: sets which way an enemy that is the slot's target looks.
; HOW: $80F3 becomes itself, the parameter and $617E, one exclusive or the other: with $617E
; as it stands the enemy is turned round by a parameter of 1. Does nothing to party members.
; WAITS: no.
; Entry: acc: high byte 0. Exit: the slot.
    %at($C1E71A, $C1E6B5)
BattleGfxAnimTurnTarget:
    ldx.w animation_slot
    lda.w slot_target,x
    bpl .L1
    and.b #$0F
    sec
    sbc.b #$04
    asl a
    tay
    lda.w enemy_facing,y
    eor.b [anim_script_at]
    eor.w enemy_mirror_now,y
    sta.w enemy_facing,y
.L1:
    rts

; @routine C1:E759 BattleGfxAnimSetAllPriorities
; WHAT IT DOES: Script command: sets before or behind which layers all battlers are drawn.
; HOW: The parameter goes to $61BD of the four party members, and with bit 0 set, for the
; second half of the sprite tiles, to $80DC of the six enemies.
; WAITS: no.
; Entry: nothing. Exit: the value the enemies got, and the slot.
    %at($C1E759, $C1E6F4)
BattleGfxAnimSetAllPriorities:
    lda.b [anim_script_at]
    sta.w member_priority
    sta.w member_1_priority
    sta.w member_2_priority
    sta.w member_3_priority
    tdc
    tay
    lda.b [anim_script_at]
    ora.b #$01
.L1:
    sta.w enemy_layer,y
    iny
    iny
    cpy.w #$000C
    bne .L1
    ldx.w animation_slot
    rts

; @routine C1:E77B BattleGfxClearTrail
; WHAT IT DOES: Forgets the past places of a party member's trail.
; HOW: Clears the eight pairs of sprites at $62D6.
; WAITS: no.
; Entry: nothing. Exit: 0.
    %at($C1E77B, $C1E716)
BattleGfxClearTrail:
    tdc
    tay
    rep #$20
.L1:
    sta.w trail_sprites,y
    iny
    iny
    cpy.w #$0040
    bne .L1
    sep #$20
    rts

; @routine C1:E78C BattleGfxAnimSetTrail
; WHAT IT DOES: Script command: lets the slot's owner, if a party member, leave a trail of
; his own images, or ends it.
; HOW: Bit 7 of the parameter turns the trail on, the rest is the mask that says every how
; many frames an image is kept. Turning it off clears the images.
; WAITS: no.
; Entry: acc: high byte 0. Exit: the owner for an enemy, else bit 7 of the parameter; the
; slot.
    %at($C1E78C, $C1E727)
BattleGfxAnimSetTrail:
    ldx.w animation_slot
    lda.w slot_owner,x
    bmi .L1
    sta.w trail_member
    lda.b [anim_script_at]
    and.b #$7F
    sta.w trail_frame_mask
    lda.b [anim_script_at]
    and.b #$80
    sta.w trail_on
    bne .L1
    jsr.w BattleGfxClearTrail
.L1:
    rts

; @routine C1:E7AB BattleGfxAnimSetFastSteps
; WHAT IT DOES: Script command: sets whether the slot's owner, a party member, goes through
; his poses twice as fast.
; HOW: The parameter goes to $61D0 of his record.
; WAITS: no.
; Entry: acc: high byte 0. Exit: the slot.
    %at($C1E7AB, $C1E746)
BattleGfxAnimSetFastSteps:
    jsr.w BattleGfxAnimFindOwnerRecord
    lda.b [anim_script_at]
    sta.w member_fast_steps,y
    rts

; @routine C1:E7B4 BattleGfxAnimFindOwnerRecord
; WHAT IT DOES: Finds the display record of the party member the slot belongs to.
; HOW: 32 bytes for each member, counted from $61B7; the offset is also kept at $7AF8.
; WAITS: no.
; Entry: acc: high byte 0. Exit: x, the slot; y, the record's offset.
    %at($C1E7B4, $C1E74F)
BattleGfxAnimFindOwnerRecord:
    ldx.w animation_slot
    lda.w slot_owner,x
    asl a
    asl a
    asl a
    asl a
    asl a
    tay
    sty.w anim_owner_record
    rts

; @routine C1:E7C4 BattleGfxAnimSetPoseRow
; WHAT IT DOES: Script command: asks for a row of poses for the slot's owner, a party member.
; HOW: The parameter goes to $61C0 of his record; 0 asks for none.
; WAITS: no.
; Entry: acc: high byte 0. Exit: the slot.
    %at($C1E7C4, $C1E75F)
BattleGfxAnimSetPoseRow:
    jsr.w BattleGfxAnimFindOwnerRecord
    lda.b [anim_script_at]
    sta.w member_asked_pose_row,y
    rts
