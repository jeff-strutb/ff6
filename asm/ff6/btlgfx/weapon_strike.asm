; The strike with a weapon: the swing at who strikes, the hit at who is struck, and the
; shield or weapon that stops it.

; @routine C1:BEB6 BattleGfxLoadParry
; WHAT IT DOES: Loads the sound and the colours of what a blow is stopped with.
; HOW: The list at C1:B756 has the sound, for $E9E7, the one at C1:B74F the palette.
; WAITS: no.
; Entry: the way of stopping, from 0, the high byte 0. Exit: the same.
    %at($C1BEB6, $C1BE67)
BattleGfxLoadParry:
    phx
    pha
    tax
    lda.l parry_sounds,x
    sta.w animation_own_sound
    lda.l parry_palettes,x
    jsr.w BattleGfxLoadUpperSpriteColours
    pla
    plx
    rts

; @routine C1:BECA BattleGfxStrike
; WHAT IT DOES: Shows one strike of a figure at another, with the weapon of the display
; command: the swing, the hit, a shield or a weapon that stops it, and a figure that
; steps in the way.
; HOW: Bytes 2 and 3 of the display command are the hand, bit 7 for the left, and the
; weapon. Bit 0 of the act record's flags takes the other set of weapon animations, bit 5
; adds a picture on the third layer. The figures' places are kept, the ones that protect
; another are moved, and two animations are started, the swing at who strikes and the hit
; at who is struck. The weapon's effect kind at $6270 then sets up the screen, and the
; animation player runs until both are over. If no member was hit though one stepped in
; the way, 32 frames pass before the figures go back. $618A and $6196 are 0 afterwards.
; WAITS: for the pictures to be sent and for the frames the animations take.
; Entry: nothing. Exit: the high byte of A 0.
    %at($C1BECA, $C1BE7B)
BattleGfxStrike:
    lda.b (display_action_pointer)
    and.b #$01
    sta.w second_weapon_records
    sta.w extra_sounds_on
    jsr.w BattleGfxKeepEnemyLooks
    jsr.w BattleGfxReadTargets
    jsr.w BattleGfxReadyActor
    lda.b (display_action_pointer)
    and.b #$20
    sta.w strike_extra_picture
    ldx.w #$0400
    stx.b display_scratch_1
    ldx.w #$B400
    lda.b #$7F
    ldy.w #$2400
    jsr.w BattleGfxSendInPieces
    lda.w second_weapon_records
    bne .L1
    jsr.w BattleGfxMarkActorDone
.L1:
    ldy.w #$0002
    lda.b (display_command_pointer),y
    and.b #$80
    sta.w strike_hand
    iny
    lda.b (display_command_pointer),y
    sta.w strike_weapon
    jsr.w BattleGfxWhoActs
    lda.w strike_weapon
    jsr.w BattleGfxOpenWeaponAnimation
    lda.w weapon_sound
    sta.w animation_own_sound
    jsr.w BattleGfxKeepPlaces
    jsr.w BattleGfxStepInTheWay
    jsr.w BattleGfxWhoActs
    jsr.w BattleGfxWhoIsAimedAt
    lda.b display_scratch_1
    and.b #$7F
    asl a
    tax
    rep #$20
    lda.l battler_slots,x
    tax
    tdc
    sep #$20
    lda.w weapon_frame_size
    sta.w slot_width,x
    lda.w weapon_frame_size+1
    sta.w slot_height,x
    lda.b #$06
    sta.w slot_picture_attributes,x
    lda.b display_scratch_1
    and.b #$03
    tay
    lda.w strike_hand
    asl a
    rol a
    and.b #$01
    eor.w member_facing_right,y
    and.b #$01
    tay
    lda.b display_scratch_1
    bpl .L2
    lda.b #$62
    bra .L3
.L2:
    lda.w weapon_animation,y
.L3:
    rep #$20
    asl a
    phx
    tax
    lda.l animation_scripts,x
    plx
    sta.b display_scratch_10
    inc a
    inc a
    sta.w slot_script_place,x
    tdc
    sep #$20
    lda.b #$D0
    sta.b display_scratch_11
    sta.w slot_script_place+2,x
    lda.b [display_scratch_10]
    lsr a
    lsr a
    lsr a
    lsr a
    inc a
    sta.w slot_speed,x
    stz.w slot_behind,x
    lda.b #$01
    sta.w slot_countdown,x
    stz.w slot_copy_number,x
    lda.b display_scratch_1
    bpl .L4
    and.b #$0F
    sec
    sbc.b #$04
    asl a
    tay
    lda.w enemy_facing,y
    eor.w enemy_mirror_now,y
    eor.b #$01
    bra .L5
.L4:
    tay
    lda.w member_facing_right,y
.L5:
    asl a
    asl a
    asl a
    asl a
    asl a
    asl a
    and.b #$40
    sta.w slot_facing,x
    phx
    lda.w strike_hand
    asl a
    rol a
    and.b #$01
    sta.w slot_hand,x
    stz.w slot_picture_added,x
    stz.w slot_orbit_angle,x
    lda.b #$01
    sta.w slot_picture_frames,x
    lda.b #$60
    sta.w slot_first_tile,x
    lda.b display_scratch_1
    sta.w slot_owner,x
    lda.b display_scratch_2
    sta.w slot_target,x
    jsr.w BattleGfxPlaceAtStriker
    rep #$20
    lda.b display_scratch_3
    sta.w slot_start_x,x
    sta.w slot_x,x
    lda.b display_scratch_4
    sta.w slot_start_y,x
    sta.w slot_y,x
    stz.w slot_offset_x,x
    stz.w slot_offset_y,x
    tdc
    sep #$20
    jsr.w BattleGfxPlaceAtStruck
    rep #$20
    lda.b display_scratch_3
    sta.w slot_end_x,x
    lda.b display_scratch_4
    sta.w slot_end_y,x
    tdc
    sep #$20
    lda.b #$01
    sta.w slot_kind,x
    lda.b display_scratch_1
    bmi .L6
    lda.b #$30
    sta.w slot_layers,x
.L6:
    lda.b display_scratch_2
    bmi .L8
    clc
    adc.b #$0A
    tay
    lda.b (display_action_pointer),y
    beq .L8
    dec a
    jsr.w BattleGfxLoadParry
    pha
    lda.b display_scratch_1
    bpl .L7
    stz.w slot_kind,x
.L7:
    pla
    phx
    tax
    lda.l parry_scripts,x
    sta.w weapon_hit_script
    stz.w second_weapon_records
    plx
    lda.b #$40
    sta.b display_scratch_3
    lda.w weapon_effect_kind
    and.b #$7F
    cmp.b #$01
    bne .L9
    lda.w weapon_effect_kind
    and.b #$80
    sta.w weapon_effect_kind
    bra .L9
.L8:
    lda.b #$60
    sta.b display_scratch_3
    lda.w weapon_effect_kind
    bpl .L10
.L9:
    lda.b display_scratch_2
    and.b #$7F
    asl a
    tax
    rep #$20
    lda.l battler_slots,x
    clc
    adc.w #$0010
    tax
    tdc
    sep #$20
    bra .L11
.L10:
    lda.b #$60
    sta.b display_scratch_3
    ldx.w #$0500
    lda.b #$01
.L11:
    ora.b #$30
    sta.w slot_layers,x
    stx.w animation_slot
    lda.b display_scratch_2
    bmi .L12
    lda.b #$02
    sta.w slot_target_size,x
    lda.b #$03
    sta.w slot_target_size+1,x
    bra .L13
.L12:
    and.b #$7F
    sec
    sbc.b #$04
    asl a
    tay
    lda.w enemy_size_tiles,y
    sta.w slot_target_size,x
    lda.w enemy_size_tiles+1,y
    sta.w slot_target_size+1,x
.L13:
    lda.w burst_frame_size
    sta.w slot_width,x
    lda.w burst_frame_size+1
    sta.w slot_height,x
    lda.b #$06
    sta.w slot_picture_attributes,x
    stz.b display_scratch_10
    stz.b display_scratch_10+1
    lda.w second_weapon_records
    beq .L14
    lda.w weapon_hit_script
    cmp.b #$60
    bcc .L14
    phx
    ldx.w #$0200
    stx.b display_scratch_10
    plx
.L14:
    lda.w weapon_hit_script
    rep #$20
    clc
    adc.b display_scratch_10
    asl a
    phx
    tax
    lda.l animation_scripts,x
    plx
    sta.b display_scratch_10
    inc a
    inc a
    sta.w slot_script_place,x
    tdc
    sep #$20
    lda.b #$D0
    sta.b display_scratch_11
    sta.w slot_script_place+2,x
    lda.b [display_scratch_10]
    lsr a
    lsr a
    lsr a
    lsr a
    inc a
    sta.w slot_speed,x
    stz.w slot_behind,x
    lda.b #$01
    sta.w slot_countdown,x
    stz.w slot_copy_number,x
    lda.b display_scratch_3
    sta.w slot_first_tile,x
    stx.b display_scratch_3
    plx
    lda.w slot_facing,x
    ldx.b display_scratch_3
    sta.w slot_facing,x
    stz.w slot_hand,x
    stz.w slot_picture_added,x
    stz.w slot_orbit_angle,x
    lda.b #$01
    sta.w slot_picture_frames,x
    lda.b display_scratch_1
    sta.w slot_owner,x
    lda.b display_scratch_2
    sta.w slot_target,x
    jsr.w BattleGfxPlaceAtStriker
    rep #$20
    lda.b display_scratch_3
    sta.w slot_start_x,x
    lda.b display_scratch_4
    sta.w slot_start_y,x
    stz.w slot_offset_x,x
    stz.w slot_offset_y,x
    tdc
    sep #$20
    jsr.w BattleGfxPlaceAtStruck
    rep #$20
    lda.b display_scratch_3
    sta.w slot_end_x,x
    sta.w slot_x,x
    lda.b display_scratch_4
    sta.w slot_end_y,x
    sta.w slot_y,x
    tdc
    sep #$20
    lda.b display_scratch_2
    bmi .L15
    and.b #$03
    clc
    adc.b #$0A
    tay
    lda.b (display_action_pointer),y
    sta.w window_row_sent,y
    bne .L16
.L15:
    ldy.w #$0004
    lda.b (display_action_pointer),y
    iny
    ora.b (display_action_pointer),y
    bne .L16
    lda.b #$0D
    sta.w animation_own_sound
    tdc
    bra .L17
.L16:
    lda.b #$01
.L17:
    sta.w slot_kind,x
    lda.w strike_extra_picture
    beq .L18
    stz.b display_scratch_1
    stz.w animation_target
    lda.b #$01
    sta.b display_scratch_10
    lda.b #$D0
    sta.b display_scratch_12
    rep #$20
    lda.l animation_scripts+848
    sta.b display_scratch_11
    tdc
    sep #$20
    lda.b #$01
    sta.b display_scratch_7
    ldx.w animation_slot
    phx
    ldx.w #$0510
    phx
    jsr.w BattleGfxStartScriptThread
    plx
    lda.w slot_layers,x
    ora.b #$02
    sta.w slot_layers,x
    plx
    stx.w animation_slot
.L18:
    jsr.w BattleGfxOrderByDepth
    stz.w draw_figures_way
    jsr.w BattleGfxFrameStep
    lda.w layer1_animation_palette
    jsr.w BattleGfxLoadLayer1AnimationColours
    jsr.w BattleGfxClearEnemyLayer
    lda.w battle_mode_top
    ora.b #$10
    sta.w battle_mode_top
    jsr.w BattleGfxSetUpWeaponEffect
    jsr.w BattleGfxFiguresOver
    jsr.w BattleGfxWhoIsAimedAt
    jsr.w BattleGfxTargetUnder
    jsr.w BattleGfxPlayAnimation
    ldy.w #$0004
    lda.b (display_action_pointer),y
    bne .L19
    iny
    iny
    lda.b (display_action_pointer),y
    beq .L19
    lda.b #$20
    jsr.w BattleGfxWaitFrames
.L19:
    jsr.w BattleGfxPutPlacesBack
    jsr.w BattleGfxClearEnemyLayer
    jsr.w BattleGfxFiguresOver
    lda.w battle_mode_top
    and.b #$AF
    sta.w battle_mode_top
    tdc
    tax
    stx.w animation_a_scroll_x
    stx.w animation_a_scroll_y
    lda.b #$01
    sta.w effect_records_enemy
    sta.w effect_records_member
    lda.w second_weapon_records
    beq .L20
    jsr.w BattleGfxMarkActorDone
    bra .L20
    %at($C1C22F, $C1C1E0)
.L20:
    jsr.w BattleGfxClearActorPose
    stz.w strike_extra_picture
    stz.w second_weapon_records
    rts
