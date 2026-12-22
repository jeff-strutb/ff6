; Playing an attack's animation: who is struck, which threads start, and their order.

; @routine C1:A98C BattleGfxScriptBlowList
; WHAT IT DOES: Display command 21: one battler strikes up to ten blows, each at a target
; of its own, and all of them are shown in one animation.
; HOW: The result entry's first ten bytes are the blows' targets, one with bit 7 set for a
; blow not used. Each blow used sets its bit in $613D and $613E, and the list is copied to
; $6142 with enemies counted from 0 and members marked by bit 7. The attack's data is
; loaded, then every blow with its bit set starts the animation on its own eight threads.
; A member who guards gets animation $48 instead. At the end the actor's $61BB is cleared
; and the rest is as for the other kind of blow list.
; WAITS: for the frames that loading and the animation take.
; Entry: nothing. Exit: nothing.
    %at($C1A98C, $C1A93D)
BattleGfxScriptBlowList:
    jsr.w BattleGfxKeepEnemyLooks
    inc.w one_striker
    inc.w blow_list_on
    tdc
    tay
    sty.w aimed_members
.L1:
    lda.b (display_action_pointer),y
    bmi .L3
    tya
    asl a
    tax
    lda.l target_bits,x
    ora.w aimed_members
    sta.w aimed_members
    lda.l target_bits+1,x
    ora.w aimed_enemies
    sta.w aimed_enemies
    lda.b (display_action_pointer),y
    cmp.b #$04
    bcc .L2
    sec
    sbc.b #$04
    bra .L3
.L2:
    ora.b #$80
.L3:
    sta.w blow_targets,y
    iny
    cpy.w #$000A
    bne .L1
    jsr.w BattleGfxPickBlowTarget
    jsr.w BattleGfxResetAnimationState
    tdc
    tay
    sty.b display_scratch_8
    ldy.w #$0002
    lda.b (display_command_pointer),y
    jsr.w BattleGfxOpenAnimation
    lda.w aimed_members
    asl a
    asl a
    asl a
    asl a
    sta.b display_scratch_2
    lda.w aimed_enemies
    sta.b display_scratch_2+1
    rep #$20
    lda.b display_scratch_2
    lsr a
    lsr a
    lsr a
    lsr a
    sta.b display_scratch_2
    pha
    tdc
    sep #$20
    jsr.w BattleGfxPickBlowTarget
    stz.w animation_target_count
    lda.b #$01
    sta.b display_scratch_7
    sta.w targets_loop_rounds
    lda.w targets_blocked
    ora.w targets_blocked+1
    ora.w targets_apart
    ora.w targets_apart+1
    bne .L4
    ldy.w animation_sprites
    bmi .L10
.L4:
    lda.w animation_target_count
    tay
    lda.b (display_action_pointer),y
    cmp.b #$04
    bcc .L5
    ora.b #$80
.L5:
    sta.w animation_target
    lda.w animation_target_count
    and.b #$0F
    rep #$20
    asl a
    tax
    lda.l battler_slots,x
    tax
    tdc
    sep #$20
    lda.w animation_target_count
    tay
    lda.w animation_on_actor
    bne .L6
    lda.b (display_action_pointer),y
    cmp.b #$04
    bcs .L6
    clc
    adc.b #$0A
    tay
    lda.b (display_action_pointer),y
    cmp.b #$03
    beq .L7
.L6:
    lda.b display_scratch_2
    and.b #$01
    beq .L9
    ldy.w sprite_frame_size
    sty.b display_scratch_10
    ldy.w animation_sprites
    sty.b display_scratch_11
    bra .L8
.L7:
    ldy.w #$0101
    sty.b display_scratch_10
    ldy.w #$0048
    sty.b display_scratch_11
.L8:
    ldy.b display_scratch_2
    phy
    lda.b #$01
    sta.w targets_struck
    jsr.w BattleGfxStartAnimation
    ply
    sty.b display_scratch_2
.L9:
    ror.b display_scratch_2+1
    ror.b display_scratch_2
    inc.w animation_target_count
    lda.w animation_target_count
    cmp.b #$0A
    bne .L4
.L10:
    jsr.w BattleGfxWhoActs
    lda.b display_scratch_1
    bmi .L11
    asl a
    asl a
    asl a
    asl a
    asl a
    tay
    tdc
    sta.w member_act_pose,y
.L11:
    jmp.w BattleGfxRunAnimation

; @routine C1:AAE7 BattleGfxStartLayerAnimations
; WHAT IT DOES: Starts the animations that an attack plays on the two background layers.
; HOW: Their numbers come from the attack's data at $6275 and $6277, negative for none.
; They run on the threads $500 and $510, marked 1 and 2, at the action's first target.
; WAITS: no.
; Entry: A's high byte is handed on. Exit: A's low byte is the last thread's flags.
    %at($C1AAE7, $C1AA98)
BattleGfxStartLayerAnimations:
    ldy.w animation_layer1
    bmi .L1
    jsr.w BattleGfxPickTarget
    lda.b display_scratch_2
    sta.w animation_target
    lda.b #$01
    sta.b display_scratch_7
    ldx.w #$0500
    ldy.w layer1_frame_size
    sty.b display_scratch_10
    ldy.w animation_layer1
    sty.b display_scratch_11
    jsr.w BattleGfxStartAnimation
    ldx.w #$0500
    lda.w slot_layers,x
    ora.b #$01
    sta.w slot_layers,x
.L1:
    ldy.w animation_layer3
    bmi .L2
    jsr.w BattleGfxPickTarget
    lda.b display_scratch_2
    sta.w animation_target
    lda.b #$01
    sta.b display_scratch_7
    ldx.w #$0510
    ldy.w layer3_frame_size
    sty.b display_scratch_10
    ldy.w animation_layer3
    sty.b display_scratch_11
    jsr.w BattleGfxStartAnimation
    ldx.w #$0510
    lda.w slot_layers,x
    ora.b #$02
    sta.w slot_layers,x
.L2:
    rts

; @routine C1:AB40 BattleGfxResetAnimationState
; WHAT IT DOES: Puts the switches of the animation player back to their resting values.
; HOW: $7B0E and $7B0F become 1, five others 0.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C1AB40, $C1AAF1)
BattleGfxResetAnimationState:
    lda.b #$01
    sta.w effect_records_enemy
    sta.w effect_records_member
    stz.w effect_records_in_turns
    stz.w layer1_animation_held
    stz.w layer3_animation_held
    stz.w animation_last_slots_only
    rts

; @routine C1:AB55 BattleGfxBeginAttack
; WHAT IT DOES: Makes ready for an attack: remembers how the enemies are shown, reads the
; targets, lets the actor's figure turn and step out, and resets the player.
; HOW: Four routines one after the other.
; WAITS: no.
; Entry: nothing. Exit: A's low byte is 1.
    %at($C1AB55, $C1AB06)
BattleGfxBeginAttack:
    stz.w loose_effect_behind
    jsr.w BattleGfxKeepEnemyLooks
    jsr.w BattleGfxReadTargets
    jsr.w BattleGfxReadyActor
    jmp.w BattleGfxResetAnimationState

; @routine C1:AB9C BattleGfxPlayCasting
; WHAT IT DOES: Plays the glow round a member who casts a spell, before the spell itself.
; HOW: The spell's number picks the glow: one kind below $18, a second to $35, a third to
; $50, none from $51 on. The glow is attack data like any other; $62C0 says meanwhile that
; it is played on the actor and no target counts as struck.
; WAITS: for the frames the glow takes.
; Entry: nothing. Exit: nothing.
    %at($C1AB9C, $C1AB4D)
BattleGfxPlayCasting:
    ldy.w #$0002
    tdc
    tax
    lda.b (display_command_pointer),y
    cmp.b #$18
    bcc .L1
    inx
    inx
    cmp.b #$36
    bcc .L1
    inx
    inx
    cmp.b #$51
    bcc .L1
    stz.w animation_on_actor
    bra .L3
.L1:
    inc.w animation_on_actor
    rep #$20
    lda.l casting_glows,x
    sta.b display_scratch_8
    tdc
    sep #$20
    jsr.w BattleGfxOpenAnimation
    jsr.w BattleGfxPlayAttack
    jsr.w BattleGfxWhoActs
    lda.b display_scratch_1
    bmi .L2
    and.b #$03
    tax
    lda.w action_not_counted
    bne .L2
    inc.w member_stepped_out,x
.L2:
    stz.w animation_on_actor
    jsr.w BattleGfxResetAnimationState
.L3:
    jsr.w BattleGfxClearActorPose
    rts

; @routine C1:ABE8 BattleGfxShowMagic
; WHAT IT DOES: Shows a spell: command 2, and also commands 23 and 25.
; HOW: Spell $F9 is changed into a plain attack with weapon $4E, struck three times.
; Otherwise the actor makes ready, a member who casts gets his glow unless the entry's
; flag $10 says no, and if anybody is a target the spell's animation is played. The maps
; of both animation layers are cleared at the end.
; WAITS: for the frames all this takes.
; Entry: nothing. Exit: A as the last transfer or the last attack leaves it.
    %at($C1ABE8, $C1AB99)
BattleGfxShowMagic:
    ldy.w #$0002
    lda.b (display_command_pointer),y
    cmp.b #$F9
    bne .L1
    tdc
    sta.b (display_command_pointer),y
    iny
    lda.b #$4E
    sta.b (display_command_pointer),y
    jsr.w BattleGfxStrike
    jsr.w BattleGfxStrike
    jsr.w BattleGfxStrike
    rts
.L1:
    jsr.w BattleGfxBeginAttack
    jsr.w BattleGfxClearActorPose
    ldy.w #$0001
    lda.b (display_action_pointer),y
    cmp.b #$04
    bcs .L2
    lda.b (display_action_pointer)
    and.b #$10
    bne .L2
    jsr.w BattleGfxPlayCasting
.L2:
    jsr.w BattleGfxAnyTargets
    bcc .L3
    tdc
    tay
    sty.b display_scratch_8
    iny
    iny
    lda.b (display_command_pointer),y
    jsr.w BattleGfxOpenAnimation
    jsr.w BattleGfxPlayAttack
.L3:
    jsr.w BattleGfxClearAnimationMaps
    rts

; @routine C1:AC58 BattleGfxPlayAttack
; WHAT IT DOES: Plays the attack whose data is loaded, from its start to its end.
; HOW: Starts the threads, runs them until none is left, takes the enemies' state back
; from its copy and puts the screen in order.
; WAITS: for the frames the animation takes.
; Entry: nothing. Exit: A as the last routine leaves it.
    %at($C1AC58, $C1AC09)
BattleGfxPlayAttack:
    jsr.w BattleGfxStartAttack
    jsr.w BattleGfxPlayAnimation
    jsr.w BattleGfxRestoreEnemyLooks
    jmp.w BattleGfxEndAttackScreen

; @routine C1:AC68 BattleGfxStartAttack
; WHAT IT DOES: Starts everything an attack's animation is made of: a thread on each
; target, the layers' threads, the extra animation and the screen effect.
; HOW: Three sets of target bits come from the result entry: all targets to $12, those
; at byte 4 to $607E, those at byte 6 to $6080. While $62C0 is set, for a glow on the
; actor, every target counts in the second set and none in the third. A target that
; guards gets animation $63, one of the third set animation $42, any other the attack's
; own. The sets move down a bit with each target; $607E and $6080 are put back at the
; end. The screen effect finds in $6080 the third set as the entry has it, the members'
; bits in the upper half of the low byte.
; WAITS: for the frames the screen effect takes to start.
; Entry: nothing. Exit: A as the copying of the colours at the end leaves it.
    %at($C1AC68, $C1AC19)
BattleGfxStartAttack:
    ldy.w #$0002
    lda.b (display_action_pointer),y
    asl a
    asl a
    asl a
    asl a
    sta.b display_scratch_2
    iny
    lda.b (display_action_pointer),y
    sta.b display_scratch_2+1
    iny
    lda.b (display_action_pointer),y
    asl a
    asl a
    asl a
    asl a
    sta.w targets_struck
    iny
    lda.b (display_action_pointer),y
    sta.w targets_struck+1
    sta.w enemies_targeted
    iny
    lda.b (display_action_pointer),y
    asl a
    asl a
    asl a
    asl a
    sta.w targets_apart
    iny
    lda.b (display_action_pointer),y
    sta.w targets_apart+1
    rep #$20
    lda.b display_scratch_2
    lsr a
    lsr a
    lsr a
    lsr a
    sta.b display_scratch_2
    lda.w targets_struck
    lsr a
    lsr a
    lsr a
    lsr a
    sta.w targets_struck
    lda.w targets_apart
    lsr a
    lsr a
    lsr a
    lsr a
    sta.w targets_apart
    lda.w animation_on_actor
    and.w #$00FF
    beq .L1
    stz.w targets_apart
    tdc
    dec a
    sta.w targets_struck
.L1:
    tdc
    sep #$20
    ldx.w targets_apart
    phx
    ldx.w targets_struck
    phx
    jsr.w BattleGfxWhoActs
    sta.w animation_actor
    stz.w animation_target_count
    lda.b #$01
    sta.b display_scratch_7
    sta.w targets_loop_rounds
    lda.w targets_blocked
    ora.w targets_blocked+1
    ora.w targets_apart
    ora.w targets_apart+1
    bne .L2
    ldy.w animation_sprites
    bmi .L8
.L2:
    lda.w animation_target_count
    sta.w animation_target
    and.b #$0F
    rep #$20
    asl a
    tax
    lda.l battler_slots,x
    tax
    tdc
    sep #$20
    lda.w animation_on_actor
    bne .L3
    lda.w animation_target_count
    cmp.b #$04
    bcs .L3
    clc
    adc.b #$0A
    tay
    lda.b (display_action_pointer),y
    cmp.b #$03
    beq .L5
.L3:
    lda.w targets_apart
    and.b #$01
    bne .L4
    lda.b display_scratch_2
    and.b #$01
    beq .L7
    ldy.w sprite_frame_size
    sty.b display_scratch_10
    ldy.w animation_sprites
    sty.b display_scratch_11
    bra .L6
.L4:
    ldy.w #$0202
    sty.b display_scratch_10
    ldy.w #$0042
    sty.b display_scratch_11
    bra .L6
.L5:
    ldy.w #$0101
    sty.b display_scratch_10
    ldy.w #$0063
    sty.b display_scratch_11
.L6:
    ldy.b display_scratch_2
    phy
    jsr.w BattleGfxStartAnimation
    ply
    sty.b display_scratch_2
.L7:
    ror.b display_scratch_2+1
    ror.b display_scratch_2
    ror.w targets_struck+1
    ror.w targets_struck
    ror.w targets_apart+1
    ror.w targets_apart
    inc.w animation_target_count
    lda.w animation_target_count
    cmp.b #$0A
    bne .L2
.L8:
    jsr.w BattleGfxStartLayerAnimations
    ldy.w animation_extra
    cpy.w #$FFFF
    beq .L12
    bmi .L13
    lda.b #$01
    sta.b display_scratch_7
    ldy.w actor_frame_size
    sty.b display_scratch_10
    ldy.w animation_extra
    sty.b display_scratch_11
    jsr.w BattleGfxWhoActs
    lda.b display_scratch_1
    and.b #$0F
    rep #$20
    asl a
    tax
    lda.l battler_slots,x
    tax
    tdc
    sep #$20
    lda.w animation_screen_effect
    and.b #$7F
    cmp.b #$12
    bne .L9
    lda.b #$03
    bra .L11
.L9:
    cmp.b #$11
    bne .L10
    lda.b #$06
    bra .L11
.L10:
    lda.b #$01
.L11:
    pha
    phx
    jsr.w BattleGfxPickTarget
    lda.b display_scratch_2
    sta.w animation_target
    plx
    phx
    jsr.w BattleGfxStartExtraThread
    plx
    rep #$20
    txa
    clc
    adc.w #$0010
    tax
    tdc
    sep #$20
    pla
    dec a
    bne .L11
.L12:
    bra .L14
.L13:
    jsr.w BattleGfxWhoActs
    jsr.w BattleGfxPickTarget
    lda.b display_scratch_2
    sta.w animation_target
    lda.b #$01
    sta.b display_scratch_7
    ldx.w #$0520
    ldy.w actor_frame_size
    sty.b display_scratch_10
    rep #$20
    lda.w animation_extra
    and.w #$7FFF
    sta.b display_scratch_11
    tdc
    sep #$20
    jsr.w BattleGfxStartAnimation
.L14:
    ldy.w #$0006
    lda.b (display_action_pointer),y
    asl a
    asl a
    asl a
    asl a
    sta.w targets_apart
    iny
    lda.b (display_action_pointer),y
    sta.w targets_apart+1
    plx
    stx.w targets_struck
    phx
    stz.w effect_slots_settled
    jsr.w BattleGfxStartScreenEffect
    plx
    stx.w targets_struck
    plx
    stx.w targets_apart
    jsr.w BattleGfxSettleTargetThreads
    jsr.w BattleGfxKeepColours
    rts

; @routine C1:AE2C BattleGfxSettleTargetThreads
; WHAT IT DOES: Once an attack's threads are started, changes those of the targets it does
; not strike in the plain way.
; HOW: Keeps the entry's four bytes from 10 on at $62A5. If no target is struck without
; being in one of the two sets apart ($6080 and $6082), the five threads of the whole
; screen are marked by $80, and ended if any of the three sets has a target in it. Then,
; target by target: one of the sets apart loses the seven threads after its first; one
; not struck has all eight marked by $80. The sets $607E and $6080 are used up, $6082 is
; put back. Nothing at all is done while $E9EE is set.
; WAITS: no.
; Entry: the three sets. Exit: nothing.
    %at($C1AE2C, $C1ADDD)
BattleGfxSettleTargetThreads:
    jsr.w BattleGfxWhoActs
    lda.w effect_slots_settled
    beq .L1
    rts
.L1:
    ldx.w targets_blocked
    phx
    rep #$20
    ldy.w #$000A
    lda.b (display_action_pointer),y
    sta.w member_blockers
    iny
    iny
    lda.b (display_action_pointer),y
    sta.w member_blockers+2
    lda.w targets_blocked
    eor.w #$FFFF
    sta.b display_scratch_4
    lda.w targets_apart
    eor.w #$FFFF
    sta.b display_scratch_3
    lda.w targets_struck
    and.b display_scratch_3
    and.b display_scratch_4
    sta.b display_scratch_14
    tdc
    sep #$20
    lda.b display_scratch_14
    ora.b display_scratch_14+1
    bne .L3
    lda.w targets_apart
    ora.w targets_apart+1
    ora.w targets_blocked
    ora.w targets_blocked+1
    ora.w targets_struck
    ora.w targets_struck+1
    beq .L2
    stz.w slot_80_kind
    stz.w slot_81_kind
    stz.w slot_82_kind
    stz.w slot_83_kind
    stz.w slot_84_kind
    stz.w animation_last_slots_only
    stz.w layer3_animation_held
    stz.w layer1_animation_held
.L2:
    lda.w slot_80_hand
    ora.b #$80
    sta.w slot_80_hand
    lda.w slot_81_hand
    ora.b #$80
    sta.w slot_81_hand
    lda.w slot_82_hand
    ora.b #$80
    sta.w slot_82_hand
    lda.w slot_83_hand
    ora.b #$80
    sta.w slot_83_hand
    lda.w slot_84_hand
    ora.b #$80
    sta.w slot_84_hand
.L3:
    tdc
    tax
.L4:
    lda.w targets_blocked
    and.b #$01
    bne .L6
    lda.w targets_apart
    and.b #$01
    bne .L6
    lda.w targets_struck
    and.b #$01
    bne .L7
    phx
    lda.b #$08
    sta.b display_scratch_5
.L5:
    lda.w slot_hand,x
    ora.b #$80
    sta.w slot_hand,x
    rep #$20
    txa
    clc
    adc.w #$0010
    tax
    tdc
    sep #$20
    dec.b display_scratch_5
    bne .L5
    plx
    bra .L7
.L6:
    lda.w slot_1_kind,x
    and.b #$02
    sta.w slot_1_kind,x
    lda.w slot_2_kind,x
    and.b #$02
    sta.w slot_2_kind,x
    lda.w slot_3_kind,x
    and.b #$02
    sta.w slot_3_kind,x
    lda.w slot_4_kind,x
    and.b #$02
    sta.w slot_4_kind,x
    lda.w slot_5_kind,x
    and.b #$02
    sta.w slot_5_kind,x
    lda.w slot_6_kind,x
    and.b #$02
    sta.w slot_6_kind,x
    lda.w slot_7_kind,x
    and.b #$02
    sta.w slot_7_kind,x
.L7:
    rep #$20
    txa
    clc
    adc.w #$0080
    tax
    sep #$20
    ror.w targets_blocked+1
    ror.w targets_blocked
    ror.w targets_struck+1
    ror.w targets_struck
    ror.w targets_apart+1
    ror.w targets_apart
    cpx.w #$0500
    beq .L8
    jmp.w .L4
.L8:
    plx
    stx.w targets_blocked
    rts
