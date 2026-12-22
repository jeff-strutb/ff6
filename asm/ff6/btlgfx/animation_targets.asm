; Starting an animation's scripts on everybody it is meant for, and running it.

; @routine C1:A798 BattleGfxPlaySpell
; WHAT IT DOES: Plays the animation of a spell or skill from its actors to its targets.
; HOW: The first ten bytes of the scene's data name for each battler the one he aims at.
; Those who aim make the target mask at $613D (bits from C1:A75A) and the list at $6142.
; After the animation is ready, a sprite script starts for every battler in the mask,
; with the size and number of the animation's own frames; for a member whose blocking
; byte (from $0A of the scene's data on) is 3, animation $48 at one by one tile starts
; instead. Without sprites and blockers this is left out. The mask of those who are hit
; (from $0E of the data, party in the low four bits) goes on to the part that finishes.
; WAITS: yes, until the animation is over.
; Entry: nothing. Exit: nothing.
    %at($C1A798, $C1A749)
BattleGfxPlaySpell:
    jsr.w BattleGfxKeepEnemyLooks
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
    ldy.w #$000E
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
    pha
    tdc
    sep #$20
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
    bmi BattleGfxRunAnimation
.L4:
    lda.w animation_target_count
    cmp.b #$04
    bcc .L5
    ora.b #$80
.L5:
    sta.w animation_actor
    lda.w animation_target_count
    tay
    lda.b (display_action_pointer),y
    cmp.b #$04
    bcc .L6
    ora.b #$80
.L6:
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
    cmp.b #$04
    bcs .L7
    clc
    adc.b #$0A
    tay
    lda.b (display_action_pointer),y
    cmp.b #$03
    beq .L8
.L7:
    lda.b display_scratch_2
    and.b #$01
    beq .L10
    ldy.w sprite_frame_size
    sty.b display_scratch_10
    ldy.w animation_sprites
    sty.b display_scratch_11
    bra .L9
.L8:
    ldy.w #$0101
    sty.b display_scratch_10
    ldy.w #$0048
    sty.b display_scratch_11
.L9:
    ldy.b display_scratch_2
    phy
    lda.b #$01
    sta.w targets_struck
    jsr.w BattleGfxStartAnimation
    ply
    sty.b display_scratch_2
.L10:
    ror.b display_scratch_2+1
    ror.b display_scratch_2
    inc.w animation_target_count
    lda.w animation_target_count
    cmp.b #$0A
    bne .L4

; @routine C1:A8B0 BattleGfxRunAnimation
; WHAT IT DOES: Starts what else an animation has, runs it to its end and puts the
; display back.
; HOW: A script each for layer 1 and layer 3 if the animation draws there, their record
; marked with the layer; one for the extra sprite animation, on the battler $0010 names
; when $62D0 is on, else on the first who acts. Then the animation runs, the effects of
; the hits follow, and the colours, layers and enemy palettes are set back. The scene's
; data pointer is moved on past the 16 bytes that were used.
; WAITS: yes, until the animation is over.
; Entry: mask of the battlers who are hit, party in the low four bits. Exit: nothing.
    %at($C1A8B0, $C1A861)
BattleGfxRunAnimation:
    ldy.w animation_layer1
    bmi .L1
    jsr.w BattleGfxPickBlowTarget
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
    jsr.w BattleGfxPickBlowTarget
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
    ldy.w animation_extra
    cpy.w #$FFFF
    beq .L10
    lda.b #$01
    sta.b display_scratch_7
    ldy.w actor_frame_size
    sty.b display_scratch_10
    ldy.w animation_extra
    sty.b display_scratch_11
    tdc
    tay
.L3:
    lda.b (display_action_pointer),y
    bmi .L7
    cmp.b #$04
    bcc .L4
    ora.b #$80
.L4:
    sta.w animation_target
    lda.w one_striker
    beq .L5
    jsr.w BattleGfxWhoActs
    lda.b display_scratch_1
    bra .L9
.L5:
    tya
    cmp.b #$04
    bcc .L6
    ora.b #$80
.L6:
    bra .L8
.L7:
    iny
    cpy.w #$000A
    bne .L3
.L8:
    sta.b display_scratch_1
.L9:
    and.b #$0F
    rep #$20
    asl a
    tax
    lda.l battler_slots,x
    tax
    tdc
    sep #$20
    jsr.w BattleGfxStartExtraThread
.L10:
    tdc
    tax
    stx.w targets_apart
    plx
    stx.w targets_struck
    phx
    stz.w effect_slots_settled
    jsr.w BattleGfxStartScreenEffect
    plx
    stx.w targets_struck
    tdc
    tax
    stx.w targets_apart
    jsr.w BattleGfxSettleTargetThreads
    jsr.w BattleGfxKeepColours
    jsr.w BattleGfxPlayAnimation
    jsr.w BattleGfxRestoreEnemyLooks
    jsr.w BattleGfxEndAttackScreen
    stz.w blow_list_on
    stz.w one_striker
    jmp.w BattleGfxNextAction
