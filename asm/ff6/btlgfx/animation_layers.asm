; The background layers attacks are drawn on: clearing them, sending their maps, and the
; screen's settings before and after an attack.

; @routine C1:AC32 BattleGfxClearAnimationMaps
; WHAT IT DOES: Clears the maps of the two animation layers, in work RAM and on the screen.
; HOW: Two routines fill the maps in bank $7F with empty tiles; the first $800 bytes of
; each are sent to video memory at $0C00 and $5400.
; WAITS: for the frames the transfers take.
; Entry: nothing. Exit: A as the last transfer leaves it.
    %at($C1AC32, $C1ABE3)
BattleGfxClearAnimationMaps:
    jsr.w BattleGfxClearLayer1Maps
    ldx.w #$0800
    stx.b display_scratch_1
    ldx.w #$C400
    lda.b #$7F
    ldy.w #$0C00
    jsr.w BattleGfxSendInPieces
    jsr.w BattleGfxClearLayer3Maps
    ldx.w #$0800
    stx.b display_scratch_1
    ldx.w #$E400
    lda.b #$7F
    ldy.w #$5400
    jmp.w BattleGfxSendInPieces

; @routine C1:AFFD BattleGfxSetColourMathFar
; WHAT IT DOES: Gives all lines of the battle picture new colour arithmetic, low on the
; screen so that the change does not show; for bank C2.
; HOW: Waits for line 160, then fills the table that is sent line by line.
; WAITS: for the picture to reach line 160.
; Entry: A the layers of the sub screen, $10 the two bytes of the colour arithmetic.
; Exit: A's low byte as it came.
    %at($C1AFFD, $C1AFAE)
BattleGfxSetColourMathFar:
    jsr.w BattleGfxWaitLowLine
    jsr.w BattleGfxFillColourArithmetic
    rtl

; @routine C1:B004 BattleGfxWaitLowLine
; WHAT IT DOES: Waits until the picture is drawn down to line 160.
; HOW: Resets the counter's byte order, latches the counters and reads the line's low
; byte, until that is 160 or more.
; WAITS: for line 160.
; Entry: nothing. Exit: nothing; A is kept.
    %at($C1B004, $C1AFB5)
BattleGfxWaitLowLine:
    pha
.L1:
    lda.l STAT78
    lda.l SLHV
    lda.l OPVCT
    cmp.b #$A0
    bcc .L1
    pla
    rts

; @routine C1:B07B BattleGfxClearLayer3MapFar
; WHAT IT DOES: Clears the map of layer 3 on the screen, for bank C2.
; HOW: Fills the map in work RAM with empty tile $1EE and sends it.
; WAITS: for the frames the transfer takes.
; Entry: nothing. Exit: A as the transfer leaves it.
    %at($C1B07B, $C1B02C)
BattleGfxClearLayer3MapFar:
    jsr.w BattleGfxClearLayerMap1EE
    jsr.w BattleGfxSendLayer3Map
    rtl

; @routine C1:B082 BattleGfxEndAttackScreen
; WHAT IT DOES: Puts the screen in order after an attack: enemies drawn again, the
; animation layers cleared, normal layers, no colour arithmetic. After three attacks (screen
; effects $0B, $45 and $6B) the struck enemies then come apart and vanish.
; HOW: Shows every enemy ($60AB), sends the enemies' map and an empty map for layer 3, sets
; the scrolls to 0, the tiles back to 8 dots with layer 3 in front, and the windows for all
; layers; then clears up after the screen effect.
; WAITS: for the frames its transfers and the vanishing take.
; Entry: nothing. Exit: A's low byte is $17.
    %at($C1B082, $C1B033)
BattleGfxEndAttackScreen:
    lda.b #$FF
    sta.w enemies_drawn_mask
    jsr.w BattleGfxFiguresOver
    stz.w draw_figures_way
    jsr.w BattleGfxFrameStep
    jsr.w BattleGfxClearEnemyLayer
    jsr.w BattleGfxClearLayerMap1EE
    jsr.w BattleGfxSendLayer3Map
    tdc
    tax
    stx.w animation_a_scroll_x
    stx.w animation_a_scroll_y
    lda.b #$17
    sta.w battle_main_layers
    lda.w battle_mode_top
    and.b #$AF
    ora.b #$08
    sta.w battle_mode_top
    jsr.w BattleGfxFrameStep
    tdc
    tax
    stx.b display_scratch_1
    stx.w animation_a_scroll_x
    stx.w animation_a_scroll_y
    stx.w scroll_table_c
    stx.w scroll_table_c+2
    jsr.w BattleGfxFillColourArithmetic
    lda.b #$33
    sta.l W12SEL
    sta.l W34SEL
    stz.w effect_window_shape
    jsl BattleGfxShutWindowsFar
    lda.b #$FF
    sta.w enemies_drawn_mask
    lda.w animation_screen_effect
    bmi .L2
    cmp.b #$6B
    beq .L1
    cmp.b #$45
    beq .L1
    cmp.b #$0B
    bne .L2
.L1:
    jsr.w BattleGfxDissolveEnemies
.L2:
    lda.b #$17
    sta.w battle_main_layers
    rts

; @routine C1:B0F6 BattleGfxSendLayer3Map
; WHAT IT DOES: Sends the battle map built at $A97F to layer 3.
; HOW: $400 bytes to $5400 in video memory.
; WAITS: for the frames the transfer takes.
; Entry: A's high byte is handed on. Exit: A as the transfer leaves it.
    %at($C1B0F6, $C1B0A7)
BattleGfxSendLayer3Map:
    ldx.w #$0400
    stx.b display_scratch_1
    ldx.w #ver($A97F,$A94F)
    lda.b #$7E
    ldy.w #$5400
    jmp.w BattleGfxSendInPieces

; @routine C1:B106 BattleGfxSendEmptyMapFar
; WHAT IT DOES: Sends an empty map to a place in video memory, for bank C2.
; HOW: Calls the routine that does it.
; WAITS: for the frames the transfer takes.
; Entry: Y the place. Exit: as C1:B10A.
    %at($C1B106, $C1B0B7)
BattleGfxSendEmptyMapFar:
    jsr.w BattleGfxSendEmptyMap
    rtl

; @routine C1:B10A BattleGfxSendEmptyMap
; WHAT IT DOES: Sends an empty map to a place in video memory.
; HOW: Clears the map at $AE3F and sends its $800 bytes.
; WAITS: for the frames the transfer takes.
; Entry: Y the place. Exit: A as the transfer leaves it.
    %at($C1B10A, $C1B0BB)
BattleGfxSendEmptyMap:
    jsr.w BattleGfxClearSpareMap
    ldx.w #$0800
    stx.b display_scratch_1
    ldx.w #ver($AE3F,$AE0F)
    lda.b #$7E
    jsr.w BattleGfxSendInPieces
    rts

; @routine C1:B11B BattleGfxClearSpareMap
; WHAT IT DOES: Fills the map at $AE3F with empty tiles.
; HOW: 1024 entries of $02EE, the four quarters side by side.
; WAITS: no.
; Entry: nothing. Exit: A is 0.
    %at($C1B11B, $C1B0CC)
BattleGfxClearSpareMap:
    rep #$20
    tdc
    tax
    lda.w #$02EE
.L1:
    sta.w tile_work_buffer,x
    sta.w tile_work_buffer+512,x
    sta.w tile_work_buffer+1024,x
    sta.w tile_work_buffer+1536,x
    inx
    inx
    cpx.w #$0200
    bne .L1
    tdc
    sep #$20
    rts

; @routine C1:B139 BattleGfxStartScreenEffect
; WHAT IT DOES: Makes the background layers ready for an attack and starts its screen
; effect.
; HOW: The effect's number is at $627D. With bit 7 set layer 1 is emptied, layer 3 gets
; large tiles and layer 1 small ones, the map with all enemies goes to both layers, and
; then layer 1 gets a second drawing of those the effect picks. Otherwise the battle
; background's colours are loaded as the attack wants them, the enemies' map and an empty
; layer 3 are sent, and both layers get large tiles. The scrolls go to 0. The effect's own
; routine is called at the end.
; WAITS: for the frames the transfers and the effect take.
; Entry: A's high byte is handed on. Exit: nothing.
    %at($C1B139, $C1B0EA)
BattleGfxStartScreenEffect:
    lda.w animation_screen_effect
    bpl .L1
    pha
    jsr.w BattleGfxFiguresOver
    stz.w draw_figures_way
    lda.w battle_mode_top
    and.b #$EF
    ora.b #$40
    sta.w battle_mode_top
    lda.b #$FF
    sta.w enemies_drawn_mask
    ldy.w #$0C00
    jsr.w BattleGfxSendEmptyMap
    jsr.w BattleGfxFrameStep
    lda.b #$0C
    sta.w battle_layer1_map_reg
    jsr.w BattleGfxClearEnemyLayer
    jsr.w BattleGfxSendLayer3Map
    tdc
    tax
    stx.w animation_a_scroll_x
    stx.w animation_a_scroll_y
    stx.w scroll_table_c
    stx.w scroll_table_c+2
    jsr.w BattleGfxFrameStep
    jsr.w BattleGfxDrawFlaggedOnLayer
    jsr.w BattleGfxSendEnemyLayer
    lda.b #$01
    sta.w draw_figures_way
    sta.w effect_records_enemy
    sta.w effect_records_member
    pla
    jmp.w .L2
.L1:
    pha
    lda.w layer1_animation_palette
    jsr.w BattleGfxLoadLayer1AnimationColours
    jsr.w BattleGfxClearEnemyLayer
    jsr.w BattleGfxClearLayerMap1EE
    jsr.w BattleGfxSendLayer3Map
    tdc
    tax
    stx.w animation_a_scroll_x
    stx.w animation_a_scroll_y
    stx.w scroll_table_c
    stx.w scroll_table_c+2
    lda.w battle_mode_top
    ora.b #$50
    sta.w battle_mode_top
    jsr.w BattleGfxTargetUnder
    pla
.L2:
    jsl BattleGfxRunScreenEffect
    rts
