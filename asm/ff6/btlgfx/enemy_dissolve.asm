; Enemies that come apart line by line and fade away.

; @routine C1:AF57 BattleGfxDissolveEnemies
; WHAT IT DOES: Makes the struck enemies vanish one after the other: each comes apart, the
; even lines to one side and the odd ones to the other, while its colours go dark.
; HOW: Goes through the six bits of the result entry's byte 5. An enemy who is struck is
; drawn alone on the layer, all the others are kept by $60AB, and sound $BE is played at his
; place. For 32 frames the lines are moved by 16 times the sine of an angle that grows to a
; quarter turn, and the colours lose one step a frame. Then the enemy is struck from those
; shown ($201E) and the map is sent anew. The layer goes by scroll table 6 meanwhile, and
; by table 3 again afterwards.
; WAITS: 32 frames and some more for each struck enemy.
; Entry: nothing. Exit: A's low byte is 3.
    %at($C1AF57, $C1AF08)
BattleGfxDissolveEnemies:
    jsl BattleGfxEffectPummelFar
    lda.b #$06
    sta.w scroll_table_choice
    ldy.w #$0005
    lda.b (display_action_pointer),y
    sta.w targets_struck+1
    stz.w targets_struck
    stz.w draw_figures_way
    jsr.w BattleGfxFrameStep
.L1:
    jsr.w BattleGfxFrameStep
    lda.w targets_struck
    tax
    lda.w targets_struck+1
    and.l number_bits,x
    beq .L3
    pha
    jsr.w BattleGfxDrawEnemiesOnLayer
    jsr.w BattleGfxSetActorPose
    jsr.w BattleGfxSendEnemyLayer
    jsr.w BattleGfxFrameStep
    pla
    eor.b #$FF
    sta.w enemies_drawn_mask
    stz.w swing_angle_across
    lda.b #$80
    sta.b display_scratch_1
    lda.b #$BE
    jsr.w BattleGfxAskSound
.L2:
    jsr.w BattleGfxFrameStep
    lda.w swing_angle_across
    ldx.w #$0010
    stx.b display_scratch_11
    lda.w swing_angle_across
    jsr.w BattleGfxSineTimes
    jsr.w BattleGfxSpreadLines
    jsr.w BattleGfxDarkenLayerColours
    lda.w swing_angle_across
    clc
    adc.b #$02
    sta.w swing_angle_across
    cmp.b #$40
    bne .L2
    tdc
    tax
    stx.b display_scratch_13
    jsr.w BattleGfxSpreadLines
    lda.w enemies_in_battle
    and.w enemies_shown
    and.w enemies_drawn_mask
    sta.w enemies_in_battle
    jsr.w BattleGfxClearEnemyLayer
.L3:
    inc.w targets_struck
    lda.w targets_struck
    cmp.b #$06
    bne .L1
    jsr.w BattleGfxFrameStep
    jsr.w BattleGfxClearEnemyLayer
    tdc
    tax
    stx.b display_scratch_1
    stx.w animation_a_scroll_x
    stx.w animation_a_scroll_y
    jsr.w BattleGfxFillColourArithmetic
    lda.b #$03
    sta.w scroll_table_choice
    rts

; @routine C1:B02A BattleGfxDarkenLayerColours
; WHAT IT DOES: Takes one step of red, green and blue from sixteen colours of the
; animation layer.
; HOW: Prepares the step for the three parts of a colour, then does each colour at $7E60;
; a part that would go below 0 is left as it is.
; WAITS: no.
; Entry: nothing. Exit: A is 0.
    %at($C1B02A, $C1AFDB)
BattleGfxDarkenLayerColours:
    tdc
    tay
    rep #$20
    ldx.w #$0010
    lda.w #$00E1
    sta.b display_scratch_3
    sta.b display_scratch_4
    sta.b display_scratch_5
    jsr.w BattleGfxSpreadColourLevels
.L1:
    lda.w layer_palettes,y
    jsr.w BattleGfxSubtractColour
    sta.w layer_palettes,y
    iny
    iny
    dex
    bne .L1
    tdc
    sep #$20
    rts

; @routine C1:B04F BattleGfxWaitLowLineOnce
; WHAT IT DOES: Waits until the picture is drawn down to line 160.
; HOW: Latches the counters and reads the line until it is 160 or more. The byte order is
; not reset, so every second read gives the counter's high byte.
; WAITS: for line 160.
; Entry: nothing. Exit: nothing.
    %at($C1B04F, $C1B000)
BattleGfxWaitLowLineOnce:
    lda.l SLHV
    lda.l OPVCT
    cmp.b #$A0
    bcc BattleGfxWaitLowLineOnce
    rts

; @routine C1:B05C BattleGfxSpreadLines
; WHAT IT DOES: Moves the even lines of a layer to one side and the odd ones to the other.
; HOW: Waits until the lines concerned are drawn, then writes the shift and its opposite
; into the sixteen pairs at $63B0 and $63F0. The opposite is one less than it should be.
; WAITS: for line 160.
; Entry: $28 the shift. Exit: nothing.
    %at($C1B05C, $C1B00D)
BattleGfxSpreadLines:
    jsr.w BattleGfxWaitLowLineOnce
    tdc
    tax
    rep #$20
.L1:
    lda.b display_scratch_13
    sta.w layer1_line_shifts,x
    eor.w #$FFFF
    sta.w layer1_line_shifts+64,x
    inx
    inx
    inx
    inx
    cpx.w #$0040
    bne .L1
    tdc
    sep #$20
    rts
