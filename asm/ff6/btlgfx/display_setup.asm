; Setting up the battle display: everything between the black screen and the first turn.

; @routine C1:0076 BattleGfxSetUpNextFormation
; WHAT IT DOES: Sets the display up again for another formation while the battle goes on:
; the party's state, the lists and the windows.
; HOW: The same steps as at the start of a battle, without the pictures and the screen
; registers. $E9EF is 0 while the party's state is taken over, so that all of it comes
; through, and is raised again afterwards.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C10076, $C10076)
BattleGfxSetUpNextFormation:
if !JP == 0
    jsr.w BattleGfxResetWithRecords
else
    jsr.w BattleGfxResetFlags
endif
    jsr.w BattleGfxClearPartyRecords
    stz.w battle_held
    jsr.w BattleGfxTakePartyState
    inc.w battle_held
    jsr.w BattleGfxRememberPartyState
    jsr.w BattleGfxListParty
    jsr.w BattleGfxDrawFixedTexts
    jsr.w BattleGfxRedoPartySetOut
    jsr.w BattleGfxLoadSharedSpriteColours
    jsr.w BattleGfxClearPartyMap
    jsr.w BattleGfxDrawFixedTexts
    jsr.w BattleGfxLayoutPartyMap
    inc.w window_send_asked
    jsr.w BattleGfxReadCharacterFlags
    jsr.w BattleGfxOrderByDepth
    jsl BattleGfxRestoreCursors
    rts

; @routine C1:0F17 BattleGfxStartEffectState
; WHAT IT DOES: Two steps of the display's setting up, done in a row: C2:B6F7, then the
; unshifted copies of the scroll tables.
; HOW: Calls them.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C10F17, $C10EFA)
BattleGfxStartEffectState:
    jsl BattleGfxBuildScrollTables
    jsr.w BattleGfxCopyMenuScroll
    rts

if !JP == 0
; @routine C1:0FE0 BattleGfxResetWithRecords
; WHAT IT DOES: Clears the display records of the four figures, then resets the battle's
; flags. The Japanese version goes straight to the flags.
; HOW: 128 bytes from $61B6 are zeroed, then it runs on into the next routine.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C10FE0, $C10FE0)
BattleGfxResetWithRecords:
    tdc
    tax
.L1:
    stz.w member_records,x
    inx
    cpx.w #$0080
    bne .L1
endif

; @routine C1:0FEB BattleGfxResetFlags
; WHAT IT DOES: Puts the display's flags in order for a new formation and reads the
; formation.
; HOW: No sound command waits, the window design comes from the player's options, the
; enemies there are the ones the formation begins with, and two lists are emptied.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C10FEB, $C10FC3)
BattleGfxResetFlags:
    stz.w sound_ports_asked
    stz.w sound_command_busy
    lda.w timer_messages
    sta.w battle_timer_flags
    lda.w config_display
    and.b #$07
    sta.w window_look
    stz.w menu_open_forbidden
    lda.b #$FF
    sta.w btlgfx_enemies_seen
    sta.w enemies_not_hidden
    sta.w pause_held_off
    jsl BattleGfxSetUpParty
    jsr.w BattleGfxLoadFormation
    lda.w formation_enemies
    sta.w enemies_in_battle
    sta.w enemies_left
    sta.w enemies_shown
    tdc
    tax
    dex
    stx.w member_step_facing
    stx.w member_step_facing+2
    rts

; @routine C1:102A BattleGfxSetUpBattle
; WHAT IT DOES: Sets up the whole display for a battle, from cleared memory to the
; opening scene, and gives the display free when the scene is over.
; HOW: With the screen dark: sprites and video memory cleared, the battle program's
; state taken over, pictures, windows and line tables made, queues emptied. Then the
; interrupt is switched on and the opening script runs with the enemies hidden until it
; shows them. Formation $1D7 begins with no enemies seen; $1E5 cannot be paused (US) and
; has the figures' colours changed beforehand. $E9EF is raised for the length of the
; script, so the battle program does not run in it.
; WAITS: two vertical blanks before the interrupt goes on, then for the opening scene.
; Entry: nothing. Exit: nothing.
    %at($C1102A, $C11002)
BattleGfxSetUpBattle:
    jsl FieldDoorTimers
    tdc
    tax
    lda.b #$E0
.L1:
    sta.w sprite_table,x
    inx
    cpx.w #$0200
    bne .L1
    tdc
    tax
.L2:
    stz.w sprite_high_bits,x
    inx
    cpx.w #$0020
    bne .L2
    ldy.w #$4000
    ldx.w #$2000
    jsr.w BattleGfxClearVideoMemory
    ldy.w #$2C00
    ldx.w #$0400
    jsr.w BattleGfxClearVideoMemory
    rep #$20
    tdc
    tax
.L3:
    sta.l member_pose_tiles,x
    sta.l member_pose_tiles+256,x
    sta.l member_pose_tiles+512,x
    sta.l member_pose_tiles+768,x
    inx
    inx
    cpx.w #$0100
    bne .L3
    sep #$20
    ldx.w battle_background
    stx.w battle_background_shown
    lda.b #$FF
    sta.b battle_nmi_busy
    stz.w battle_held
if !JP == 0
    jsr.w BattleGfxResetWithRecords
else
    jsr.w BattleGfxResetFlags
endif
    lda.w monsters_not_drawn
    eor.b #$FF
    sta.w enemies_not_vanished
    jsr.w BattleGfxClearPartyRecords
    jsr.w BattleGfxTakePartyState
    jsr.w BattleGfxRememberPartyState
    jsr.w BattleGfxListParty
    lda.b #$FF
    sta.w enemies_drawn_mask
    sta.b row_blank_tile
    lda.b #$51
    sta.b row_mark_tile_first
    inc a
    sta.b row_mark_tile_second
    tdc
    tax
.L4:
    lda.b #$C8
    sta.w sprite_table+460,x
    lda.b #$97
    sta.w sprite_table+461,x
    tdc
    sta.w sprite_table+462,x
    sta.w sprite_table+463,x
    inx
    inx
    inx
    inx
    cpx.w #$0024
    bne .L4
    lda.b #$80
    sta.w sprite_high_bits+28
    lda.b #$AA
    sta.w sprite_high_bits+29
    sta.w sprite_high_bits+30
    stz.w sprite_high_bits+31
    ldx.w #$6800
    ldy.w #$0800
    jsr.w BattleGfxFillMapTile0EE
    ldx.w #$7000
    ldy.w #$0800
    jsr.w BattleGfxFillMapTile0EE
    ldx.w #$0C00
    ldy.w #$0400
    jsr.w BattleGfxFillMapTile2EE
    ldx.w #$5400
    ldy.w #$0400
    jsr.w BattleGfxFillMapTile1EE
    ldx.w #$7800
    ldy.w #$0800
    jsr.w BattleGfxFillMapTile1EE
    jsr.w BattleGfxMakeDistanceTable
    tdc
    tax
.L5:
    lda.l countdown_places,x
    sta.w countdown_tiles_from,x
    inx
    cpx.w #$0008
    bne .L5
    jsr.w BattleGfxLoadBackground
    jsr.w BattleGfxDrawFormation
    jsr.w BattleGfxLoadEnemyPalettes
    jsr.w BattleGfxBuildEnemySprites
    jsr.w BattleGfxArrangeSides
    jsr.w BattleGfxSendFormationAtOnce
    jsr.w BattleGfxLoadWindows
    jsr.w BattleGfxDrawWindowFrames
    jsr.w BattleGfxStartEffectState
    jsr.w BattleGfxStartHdma
    jsr.w BattleGfxClearSwings
    jsr.w BattleGfxDrawSlotAndLabels
    jsr.w BattleGfxClearPartyMap
    jsr.w BattleGfxDrawFixedTexts
    jsr.w BattleGfxLayoutPartyMap
    inc.w window_send_asked
    jsr.w BattleGfxStartParty
    jsr.w BattleGfxLoadSharedSpriteColours
    jsr.w BattleGfxResetHands
    ldx.w #$E000
    stx.b unpack_source
    lda.b #$D2
    sta.b unpack_source+2
    ldx.w #$A400
    stx.b unpack_target
    lda.b #$7F
    sta.b unpack_target+2
    jsl BattleGfxUnpack
    ldx.w #$0400
    stx.b battle_nmi_scratch_6
    ldx.w #$B800
    lda.b #$7F
    ldy.w #$2E00
    jsr.w BattleGfxSendToVideo
    ldx.w #$0080
    stx.b battle_nmi_scratch_6
    ldx.w #ver($5FAD,$5F7D)
    lda.b #$7E
    ldy.w #$4000
    jsr.w BattleGfxSendToVideo
    tdc
    tax
.L6:
    lda.w figures_by_depth,x
    sta.w draw_order,x
    inx
    cpx.w #$0028
    bne .L6
    lda.b #$09
    sta.w battle_mode_top
    lda.b #$09
    sta.w menu_screen_setup
    lda.b #$02
    sta.w slots_screen_setup
    stz.w battle_picture_mosaic
    stz.w menu_screen_setup+1
    stz.w slots_screen_setup+1
    lda.b #$0C
    sta.w battle_layer1_map_reg
    lda.b #$61
    sta.w battle_layer2_map_reg
    lda.b #$54
    sta.w battle_layer3_4_map_regs
    sta.w battle_layer3_4_map_regs+1
    lda.b #$69
    sta.w menu_screen_setup+2
    lda.b #$6C
    sta.w slots_screen_setup+2
    lda.b #$71
    sta.w menu_screen_setup+3
    sta.w slots_screen_setup+3
    lda.b #$79
    sta.w menu_layer_places
    sta.w menu_layer_places+1
    sta.w slots_layer_places+1
    lda.b #$40
    sta.w slots_layer_places
    lda.b #$10
    sta.w battle_layer1_2_tiles_reg
    sta.w message_kept_897D
    lda.b #$55
    sta.w battle_layer3_4_tiles_reg
    lda.b #$17
    sta.w battle_main_layers
    sta.w menu_main_layers
    stz.w edge_lines_layers+2
    stz.w edge_lines_layers+3
    stz.w battle_sub_layers
    stz.w menu_sub_layers
    lda.b #$22
    sta.w menu_layer_places+2
    sta.w slots_layer_places+2
    lda.b #$55
    sta.w menu_layer_places+3
    sta.w slots_layer_places+3
    tdc
    tax
    rep #$20
    lda.w #$FF97
.L7:
    sta.w opening_light_lines,x
    inx
    inx
    cpx.w #$01C0
    bne .L7
    tdc
    sep #$20
    lda.b #$80
    sta.w battle_brightness
    tdc
    tax
.L8:
    lda.b #$08
    sta.w window_table_clean,x
    stz.w effect_window_lines,x
    lda.b #$F7
    sta.w window_table_clean+1,x
    sta.w effect_window_lines+1,x
    inx
    inx
    inx
    inx
    cpx.w #$025C
    bne .L8
.L9:
    stz.w window_table_clean,x
    stz.w effect_window_lines,x
    lda.b #$F7
    sta.w window_table_clean+1,x
    sta.w effect_window_lines+1,x
    inx
    inx
    inx
    inx
    cpx.w #$0400
    bne .L9
    rep #$20
    phb
    lda.w #$025F
    ldx.w #ver($9A1F,$99EF)
    ldy.w #ver($9F1F,$9EEF)
    mvn $7E,$7E
    plb
    tdc
    sep #$20
    tdc
    tax
    lda.b #$E0
.L10:
    sta.w fixed_colour_lines,x
    inx
    inx
    inx
    inx
    cpx.w #$025C
    bne .L10
    tdc
    tax
    lda.b #$E0
    sta.b display_scratch_1
    stz.b display_scratch_6
.L11:
    lda.b #$02
    sta.w battle_line_arithmetic+605,x
    lda.b #$82
    sta.w battle_line_arithmetic+606,x
    lda.b display_scratch_1
    sta.w battle_line_arithmetic+607,x
    inc.b display_scratch_6
    lda.b display_scratch_6
    cmp.b #$03
    bne .L12
    stz.b display_scratch_6
    lda.b display_scratch_1
    cmp.b #$FF
    beq .L12
    inc.b display_scratch_1
.L12:
    inx
    inx
    inx
    inx
    cpx.w #$0120
    bne .L11
    tdc
    tax
    tay
.L13:
    lda.w battle_line_arithmetic+611,x
    sta.w opening_light_lines+305,y
    lda.b #$82
    sta.w opening_light_lines+304,y
    inx
    inx
    inx
    inx
    iny
    iny
    cpy.w #$0090
    bne .L13
    ldx.w #$FFFF
    stx.w menu_queue_place
    stx.w menu_queue_place+2
    tdc
    tax
    dec a
.L14:
    sta.w item_change_queue,x
    inx
    cpx.w #$0040
    bne .L14
    tdc
    tax
    dec a
    sta.w tile_quarter_asked
.L15:
    sta.w command_records,x
    inx
    cpx.w #$0020
    bne .L15
    tdc
    tax
    stx.w hands_changed
    stx.w hands_changed+2
    jsr.w BattleGfxMakeWaveTables
    jsr.w BattleGfxClearLayerMap
    ldx.w #$04C0
    stx.b battle_nmi_scratch_6
    ldx.w #ver($A97F,$A94F)
    lda.b #$7E
    ldy.w #$0C00
    jsr.w BattleGfxSendToVideo
    lda.b #$4C
    sta.w opening_upper_edge
    stz.w opening_lower_edge
    lda.b #$01
    sta.w opening_effect_on
    ldx.w #$21FF
    stx.w battle_timer_tiles
    stx.w battle_timer_tiles+2
    stx.w battle_timer_tiles+4
    stx.w battle_timer_tiles+6
    stx.w battle_timer_tiles+8
    jsr.w BattleGfxReadCharacterFlags
    jsr.w BattleGfxOrderByDepth
    jsr.w BattleGfxUpdatePlaces
    jsl BattleGfxRestoreCursors
    ldx.w battle_formation
    cpx.w #$01D7
    bne .L16
    inc.w battle_begins_empty
    stz.w enemies_not_vanished
    stz.w enemies_in_battle
    bra .L18
.L16:
    cpx.w #$01E5
    bne .L18
    ldx.w #$0000
    stx.b display_scratch_5
    ldx.w #$0200
    stx.b display_scratch_6
    jsl BattleGfxColoursToOneTint
    inc.w pause_forbidden
    tdc
    tax
.L17:
    lda.w member_palettes,x
    sta.w member_colours_plain,x
    inx
    cpx.w #$0080
    bne .L17
.L18:
    lda.b #$01
    sta.w effect_records_wanted
    sta.w effect_records_enemy
    sta.w effect_records_member
    stz.w draw_figures_way
    stz.w targets_first_set
    lda.b #$17
    sta.l TM
    sta.l TMW
    stz.b battle_nmi_busy
    inc.w window_restore_asked
    jsl BattleGfxSceneAnimationStart
    rep #$20
    jsl BattleGfxBackgroundFrame
    tdc
    sep #$20
    lda.w enemies_in_battle
    pha
    stz.w enemies_in_battle
.L19:
    lda.l RDNMI
    bpl .L19
.L20:
    lda.l RDNMI
    bpl .L20
    lda.b #$81
    sta.l NMITIMEN
    cli
    inc.w battle_opening
    inc.w battle_held
    tdc
    tax
.L21:
    lda.l script_opening,x
    sta.w display_script,x
    inx
    cpx.w #$0009
    bne .L21
    pla
    sta.w display_script+3
    lda.w enemies_shown
    pha
    stz.w enemies_shown
    lda.w enemy_arrival_way
    and.b #$0F
    sta.w display_script+1
    tax
    lda.l opening_enemies_first,x
    beq .L22
    ldx.w display_script
    phx
    ldx.w display_script+2
    phx
    ldx.w display_script+4
    stx.w display_script
    ldx.w display_script+6
    stx.w display_script+2
    plx
    stx.w display_script+6
    plx
    stx.w display_script+4
.L22:
    jsl BattleGfxRunDisplayScript
    pla
    sta.w enemies_shown
.L23:
    jsr.w BattleGfxFrameStep
    lda.w opening_effect_on
    bne .L23
    tdc
    tax
    stx.b display_scratch_1
    jsr.w BattleGfxFillColourArithmetic
    inc.w hdma5_asked
    stz.w battle_held
    stz.w battle_opening
    stz.w pause_held_off
    rts
