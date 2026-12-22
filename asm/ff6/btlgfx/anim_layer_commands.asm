; Battle animations: how a slot uses the screen's layers.

; @routine C1:DC68 BattleGfxAnimSetSlotLayer
; WHAT IT DOES: Script command: sets what the slot draws with: 0 sprites, 1 layer A, 2 layer
; B.
; HOW: The parameter replaces the two lowest bits of $6F86. The number that is added to the
; script's pictures, $6F8C, goes back to 0.
; WAITS: no.
; Entry: nothing. Exit: the slot.
    %at($C1DC68, $C1DC03)
BattleGfxAnimSetSlotLayer:
    ldx.w animation_slot
    lda.w slot_layers,x
    and.b #$FC
    ora.b [anim_script_at]
    sta.w slot_layers,x
    stz.w slot_picture_added,x
    rts

; @routine C1:DC94 BattleGfxAnimPickMapQuarter
; WHAT IT DOES: Script command: picks which quarter of its layer's map the next picture goes
; into, for either layer or both.
; HOW: The quarter is in the parameter's lower half.
; WAITS: no.
; Entry: nothing. Exit: the slot.
    %at($C1DC94, $C1DC2F)
BattleGfxAnimPickMapQuarter:
    lda.b [anim_script_at]
    bpl .L1
    and.b #$0F
    sta.w animation_a_map_quarter
.L1:
    lda.b [anim_script_at]
    and.b #$40
    beq .L2
    lda.b [anim_script_at]
    and.b #$0F
    sta.w animation_b_map_quarter
.L2:
    ldx.w animation_slot
    rts

; @routine C1:E53B BattleGfxAnimSwingOnWave
; WHAT IT DOES: Script command: moves the slot's picture round a middle, ever wider, and
; bends the lines of layer A in a wave that runs on.
; HOW: Angles at $5F7D for across and $5F6D for down, radii at $5F9D and $5F8D, the middle at
; $5F9E and $5F8E. The two parameters are added to the angles. The radius across grows by one
; to at most 64, the other is half of it. The 256 bytes of the wave at $44F5 are copied to
; $63B0, turned on by eight more bytes in each frame.
; WAITS: no.
; Entry: nothing. Exit: 0 and the slot.
    %at($C1E53B, $C1E4D6)
BattleGfxAnimSwingOnWave:
    lda.w swing_size_down
    sta.b display_scratch_11
    stz.b display_scratch_11+1
    lda.w swing_angle_down
    jsr.w BattleGfxSineTimes
    ldx.w animation_slot
    rep #$20
    lda.b display_scratch_13
    clc
    adc.w swirl_middle_across
    sta.w slot_offset_x,x
    tdc
    sep #$20
    lda.w swing_size_across
    sta.b display_scratch_11
    lda.w swing_angle_across
    jsr.w BattleGfxSineTimes
    ldx.w animation_slot
    rep #$20
    lda.b display_scratch_13
    clc
    adc.w swirl_middle_down
    sta.w slot_offset_y,x
    lda.b [anim_script_at]
    sta.b display_scratch_10
    inc.b anim_script_at
    tdc
    sep #$20
    lda.w swing_angle_down
    clc
    adc.b display_scratch_10
    sta.w swing_angle_down
    lda.w swing_angle_across
    clc
    adc.b display_scratch_10+1
    sta.w swing_angle_across
    lda.w swing_size_down
    clc
    adc.b #$01
    cmp.b #$40
    bcc .L1
    lda.b #$40
.L1:
    sta.w swing_size_down
    lsr a
    sta.w swing_size_across
    lda.w swing_wave_phase
    inc.w swing_wave_phase
    inc.w swing_wave_phase
    asl a
    asl a
    tay
    tdc
    tax
    sep #$10
    rep #$20
.L2:
    lda.w line_effect_table,y
    sta.w layer1_line_shifts,x
    iny
    iny
    inx
    inx
    bne .L2
    tdc
    sep #$20
    rep #$10
    ldx.w animation_slot
    rts

; @routine C1:E5C7 BattleGfxAnimClearLayerAWave
; WHAT IT DOES: Makes the lines of layer A straight again.
; HOW: Clears the 256 bytes at $63B0.
; WAITS: no.
; Entry: nothing. Exit: 0.
    %at($C1E5C7, $C1E562)
BattleGfxAnimClearLayerAWave:
    tdc
    tax
    rep #$20
.L1:
    sta.w layer1_line_shifts,x
    inx
    inx
    cpx.w #$0100
    bne .L1
    sep #$20
    rts

; @routine C1:E6E0 BattleGfxAnimSetBackgroundDrift
; WHAT IT DOES: Script command: lets the battle background slide by some dots in each frame.
; HOW: Two parameters, across and down, go to all 32 pairs of words at $6330, which are added
; to the background's scrolling. Across it is turned about when $6F87 is not 0. The words'
; high bytes are whatever stands at $11 and $13.
; WAITS: no.
; Entry: nothing. Exit: 0 and the slot.
    %at($C1E6E0, $C1E67B)
BattleGfxAnimSetBackgroundDrift:
    ldx.w animation_slot
    tdc
    tay
    lda.b [anim_script_at]
    sta.b display_scratch_1
    iny
    lda.b [anim_script_at],y
    sta.b display_scratch_2
    lda.w slot_facing,x
    beq .L1
    lda.b display_scratch_1
    eor.b #$FF
    inc a
    sta.b display_scratch_1
.L1:
    rep #$20
    tdc
    tay
.L2:
    lda.b display_scratch_1
    sta.w layer2_line_shifts,y
    lda.b display_scratch_2
    sta.w layer2_line_shifts+2,y
    iny
    iny
    iny
    iny
    cpy.w #$0080
    bne .L2
    inc.b anim_script_at
    tdc
    sep #$20
    ldx.w animation_slot
    rts

; @routine C1:E735 BattleGfxAnimSetColourArithmetic
; WHAT IT DOES: Script command: sets how colours are added on the battle picture.
; HOW: Parameters: the values of CGWSEL and CGADSUB, and the layers on the second screen.
; WAITS: no.
; Entry: nothing. Exit: A as C1:C239 leaves it, and the slot.
    %at($C1E735, $C1E6D0)
BattleGfxAnimSetColourArithmetic:
    ldy.w #$0001
    lda.b [anim_script_at]
    sta.b display_scratch_1
    lda.b [anim_script_at],y
    sta.b display_scratch_1+1
    iny
    lda.b [anim_script_at],y
    jsr.w BattleGfxFillColourArithmetic
    ldx.w animation_slot
    ldy.b anim_script_at
    iny
    iny
    sty.b anim_script_at
    rts

; @routine C1:E750 BattleGfxAnimHoldDrawingOrder
; WHAT IT DOES: Script command: sets whether the battlers keep the order they are drawn in.
; HOW: While $62D2 is not 0 the animation's loop does not sort them by depth.
; WAITS: no.
; Entry: nothing. Exit: the slot.
    %at($C1E750, $C1E6EB)
BattleGfxAnimHoldDrawingOrder:
    lda.b [anim_script_at]
    sta.w drawing_order_held
    ldx.w animation_slot
    rts

; @routine C1:E9B2 BattleGfxAnimAnchorLayer
; WHAT IT DOES: Script command: takes the slot's present place as the one that a layer is
; scrolled from, for either layer or both.
; HOW: Sets the layer's picture place and its picture's middle to the same, which makes the
; scrolling 0 there.
; WAITS: no.
; Entry: acc: high byte 0. Exit: 0 and the slot.
    %at($C1E9B2, $C1E94D)
BattleGfxAnimAnchorLayer:
    ldx.w animation_slot
    lda.b [anim_script_at]
    bpl .L1
    rep #$20
    lda.w slot_x,x
    clc
    adc.w slot_offset_x,x
    sta.w layer1_map_x
    sta.w layer1_middle_x
    lda.w slot_y,x
    clc
    adc.w slot_offset_y,x
    sta.w layer1_map_y
    sta.w layer1_middle_y
    tdc
    sep #$20
.L1:
    lda.b [anim_script_at]
    and.b #$40
    beq .L2
    rep #$20
    lda.w slot_x,x
    clc
    adc.w slot_offset_x,x
    sta.w layer3_map_x
    sta.w layer3_middle_x
    lda.w slot_y,x
    clc
    adc.w slot_offset_y,x
    sta.w layer3_map_y
    sta.w layer3_middle_y
    tdc
    sep #$20
.L2:
    rts

; @routine C1:E9FE BattleGfxAnimLetGoOn
; WHAT IT DOES: Script command: lets slots go on that were being held.
; HOW: Bit 7 of the parameter clears $60AC, which holds the slots on layer A, bit 6 clears
; $60AD for layer B, and bit 5 clears $99, which holds all slots but those of the whole
; screen.
; WAITS: no.
; Entry: nothing. Exit: the slot.
    %at($C1E9FE, $C1E999)
BattleGfxAnimLetGoOn:
    ldx.w animation_slot
    lda.b [anim_script_at]
    bpl .L1
    stz.w layer1_animation_held
.L1:
    and.b #$40
    beq .L2
    stz.w layer3_animation_held
.L2:
    lda.b [anim_script_at]
    and.b #$20
    beq .L3
    stz.b animation_last_slots_only
.L3:
    rts

; @routine C1:EAAB BattleGfxAnimSetMosaic
; WHAT IT DOES: Script command: sets the byte at $8970, which stands among the battle
; picture's screen settings between the screen mode and the map places, where MOSAIC goes.
; HOW: The parameter is stored as it is.
; WAITS: no.
; Entry: nothing. Exit: the slot.
    %at($C1EAAB, $C1EA46)
BattleGfxAnimSetMosaic:
    lda.b [anim_script_at]
    sta.w battle_picture_mosaic
    ldx.w animation_slot
    rts

; @routine C1:EAB4 BattleGfxAnimKeepMaps
; WHAT IT DOES: Script command: sets for either layer whether its map stays as it is and the
; layer only moves.
; HOW: With bit 7, bit 5 of the parameter goes to $60A7 for layer A; with bit 6, bit 4 goes
; to $60A8 for layer B.
; WAITS: no.
; Entry: nothing. Exit: the slot.
    %at($C1EAB4, $C1EA4F)
BattleGfxAnimKeepMaps:
    lda.b [anim_script_at]
    bpl .L1
    and.b #$20
    sta.w animation_a_keep_map
.L1:
    lda.b [anim_script_at]
    and.b #$40
    beq .L2
    lda.b [anim_script_at]
    and.b #$10
    sta.w animation_b_keep_map
.L2:
    ldx.w animation_slot
    rts
