; Battle animations: what the script does to the screen as a whole.

; @routine C1:CB4A BattleGfxAnimAskHdma5
; WHAT IT DOES: Script command: asks for a new table for HDMA channel 5.
; HOW: The frame interrupt looks at $7B96.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C1CB4A, $C1CAFB)
BattleGfxAnimAskHdma5:
    inc.w hdma5_asked
    rts

; @routine C1:CB53 BattleGfxAnimForbidMenus
; WHAT IT DOES: Script command: lets no command menu open from here on.
; HOW: Adds one to $628B.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C1CB53, $C1CB04)
BattleGfxAnimForbidMenus:
    inc.w menus_forbidden
    rts

; @routine C1:CB57 BattleGfxAnimBlankMaps
; WHAT IT DOES: Script command: empties the animation's screen maps in bank $7F.
; HOW: Goes on in the routine that fills them with the blank tile.
; WAITS: no.
; Entry: nothing. Exit: A as that routine leaves it.
    %at($C1CB57, $C1CB08)
BattleGfxAnimBlankMaps:
    jmp.w BattleGfxClearLayer1Maps

; @routine C1:CB5A BattleGfxAnimMoveBattlerOnly
; WHAT IT DOES: Script command: from here on the leap commands move the battler alone and
; not the slot's picture with him.
; HOW: Adds one to $EBFA, which those commands look at.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C1CB5A, $C1CB0B)
BattleGfxAnimMoveBattlerOnly:
    inc.w leap_moves_battler_only
    rts

; @routine C1:CB67 BattleGfxAnimDarken
; WHAT IT DOES: Script command: makes the screen one step darker.
; HOW: $E9F9 is the brightness; at 0 it stays.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C1CB67, $C1CB18)
BattleGfxAnimDarken:
    lda.w battle_brightness
    beq .L1
    dec a
    sta.w battle_brightness
.L1:
    rts

; @routine C1:CBE2 BattleGfxAnimSmallTiles
; WHAT IT DOES: Script command: sets the slot's $6A37 to 0 and the first background layer
; to small tiles.
; HOW: Takes bit 4 out of $896F, the background mode of the battle's upper part.
; WAITS: no.
; Entry: nothing. Exit: the new mode.
    %at($C1CBE2, $C1CB93)
BattleGfxAnimSmallTiles:
    ldx.w animation_slot
    tdc
    sta.w slot_first_tile,x
    lda.w battle_mode_top
    and.b #$EF
    sta.w battle_mode_top
    rts

; @routine C1:CC95 BattleGfxAnimSpinPlane
; WHAT IT DOES: Script command: a frame of the mode 7 picture spinning while its scale
; changes.
; HOW: The angle is the frame counter at $0E, two steps a frame, turned round. With the
; scale at $E9F0 it gives the four values of the matrix: A and D from the angle, B from a
; quarter turn on, C the opposite of B. The scale then goes down by two.
; WAITS: no.
; Entry: nothing. Exit: the new scale.
    %at($C1CC95, $C1CC46)
BattleGfxAnimSpinPlane:
    lda.b battle_clock
    asl a
    eor.b #$FF
    inc a
    sta.b display_scratch_2
    lda.w plane_spin_scale
    sta.b display_scratch_11
    lda.b display_scratch_2
    jsr.w BattleGfxSineTimes
    rep #$20
    lda.b display_scratch_13
    sta.w mode7_values
    sta.w mode7_values+6
    tdc
    sep #$20
    lda.w plane_spin_scale
    sta.b display_scratch_11
    lda.b display_scratch_2
    clc
    adc.b #$40
    jsr.w BattleGfxSineTimes
    rep #$20
    lda.b display_scratch_13
    sta.w mode7_values+2
    eor.w #$FFFF
    inc a
    sta.w mode7_values+4
    tdc
    sep #$20
    lda.w plane_spin_scale
    sec
    sbc.b #$02
    sta.w plane_spin_scale
    rts

; @routine C1:CD0F BattleGfxAnimOpenShutter
; WHAT IT DOES: Script command: narrows the picture window to a band of lines.
; HOW: Far call to the routine in the next bank; the parameter is how many lines from
; the top and the bottom are shut.
; WAITS: no.
; Entry: acc is passed on, high byte 0. Exit: A as that routine leaves it.
    %at($C1CD0F, $C1CCC0)
BattleGfxAnimOpenShutter:
    jsl BattleGfxShutter
    rts

; @routine C1:CD14 BattleGfxAnimSetRoundWindow
; WHAT IT DOES: Script command: sets $961B, which the round window's routines look at.
; HOW: It is the parameter.
; WAITS: no.
; Entry: arg: 1, the parameter's place. Exit: nothing.
    %at($C1CD14, $C1CCC5)
BattleGfxAnimSetRoundWindow:
    lda.b [anim_script_at],y
    sta.w effect_window_shape
    jmp.w BattleGfxAnimSkipOne

; @routine C1:CD1C BattleGfxAnimWindowLayers3And4
; WHAT IT DOES: Script command: says which windows cut the third and fourth background
; layers.
; HOW: The parameter goes to the hardware register at once.
; WAITS: no.
; Entry: arg: 1, the parameter's place. Exit: nothing.
    %at($C1CD1C, $C1CCCD)
BattleGfxAnimWindowLayers3And4:
    lda.b [anim_script_at],y
    sta.l W34SEL
    jmp.w BattleGfxAnimSkipOne

; @routine C1:CFA7 BattleGfxAnimSetColourMath
; WHAT IT DOES: Script command: sets the colour arithmetic byte of the battle's upper
; part.
; HOW: The parameter goes to $897D and its kept copy at $607D, its low four bits to
; $62A9.
; WAITS: no.
; Entry: arg: 1, the parameter's place. Exit: nothing.
    %at($C1CFA7, $C1CF58)
BattleGfxAnimSetColourMath:
    lda.b [anim_script_at],y
    sta.w battle_layer1_2_tiles_reg
    sta.w message_kept_897D
    and.b #$0F
    sta.w layer1_shakes_along
    bra BattleGfxAnimSkipOne

; @routine C1:CFB6 BattleGfxAnimSetLayerMap
; WHAT IT DOES: Script command: sets the screen setting at $8971.
; HOW: It is the parameter.
; WAITS: no.
; Entry: arg: 1, the parameter's place. Exit: nothing.
    %at($C1CFB6, $C1CF67)
BattleGfxAnimSetLayerMap:
    lda.b [anim_script_at],y
    sta.w battle_layer1_map_reg
    bra BattleGfxAnimSkipOne

; @routine C1:CFBD BattleGfxAnimWindowLayers1And2
; WHAT IT DOES: Script command: says which windows cut the first and second background
; layers.
; HOW: The parameter goes to the hardware register at once.
; WAITS: no.
; Entry: arg: 1, the parameter's place. Exit: nothing.
    %at($C1CFBD, $C1CF6E)
BattleGfxAnimWindowLayers1And2:
    lda.b [anim_script_at],y
    sta.l W12SEL

; @routine C1:D061 BattleGfxAnimSetPlaneEdges
; WHAT IT DOES: Script command: sets how the mode 7 picture is flipped and what is beyond
; its edges.
; HOW: The parameter goes to the hardware register at once.
; WAITS: no.
; Entry: arg: 1, the parameter's place. Exit: nothing.
    %at($C1D061, $C1D012)
BattleGfxAnimSetPlaneEdges:
    lda.b [anim_script_at],y
    sta.l M7SEL
    jmp.w BattleGfxAnimSkipOne

; @routine C1:D06A BattleGfxAnimScalePlane
; WHAT IT DOES: Script command: changes the mode 7 picture's size and moves its middle.
; HOW: Four signed parameters are added: to A, to D, and to the middle across and down.
; WAITS: no.
; Entry: arg: 1, the first parameter's place. Exit: 0.
    %at($C1D06A, $C1D01B)
BattleGfxAnimScalePlane:
    stz.b display_scratch_1+1
    lda.b [anim_script_at],y
    bpl .L1
    dec.b display_scratch_1+1
.L1:
    sta.b display_scratch_1
    rep #$20
    lda.w mode7_values
    clc
    adc.b display_scratch_1
    sta.w mode7_values
    tdc
    sep #$20
    iny
    stz.b display_scratch_1+1
    lda.b [anim_script_at],y
    bpl .L2
    dec.b display_scratch_1+1
.L2:
    sta.b display_scratch_1
    rep #$20
    lda.w mode7_values+6
    clc
    adc.b display_scratch_1
    sta.w mode7_values+6
    sep #$20
    iny
    stz.b display_scratch_1+1
    lda.b [anim_script_at],y
    bpl .L3
    dec.b display_scratch_1+1
.L3:
    sta.b display_scratch_1
    iny
    stz.b display_scratch_2+1
    lda.b [anim_script_at],y
    bpl .L4
    dec.b display_scratch_2+1
.L4:
    sta.b display_scratch_2
    rep #$20
    lda.w mode7_values+8
    clc
    adc.b display_scratch_1
    sta.w mode7_values+8
    lda.w mode7_values+10
    clc
    adc.b display_scratch_2
    sta.w mode7_values+10
    lda.b anim_script_at
    clc
    adc.w #$0004
    sta.b anim_script_at
    tdc
    sep #$20
    rts

; @routine C1:D0D0 BattleGfxAnimSetMode
; WHAT IT DOES: Script command: sets the background mode of the battle's upper part.
; HOW: The parameter takes the place of the low three bits of $896F.
; WAITS: no.
; Entry: arg: 1, the parameter's place. Exit: nothing.
    %at($C1D0D0, $C1D081)
BattleGfxAnimSetMode:
    lda.w battle_mode_top
    and.b #$F8
    ora.b [anim_script_at],y
    sta.w battle_mode_top
    jmp.w BattleGfxAnimSkipOne

; @routine C1:D123 BattleGfxAnimSetLayersShown
; WHAT IT DOES: Script command: says which layers the battle's upper part shows.
; HOW: The parameter goes to $898D, a bit for each layer and one for the sprites.
; WAITS: no.
; Entry: arg: 1, the parameter's place. Exit: nothing.
    %at($C1D123, $C1D0D4)
BattleGfxAnimSetLayersShown:
    lda.b [anim_script_at],y
    sta.w battle_main_layers
    jmp.w BattleGfxAnimSkipOne

; @routine C1:D24A BattleGfxAnimLayer3InFront
; WHAT IT DOES: Script command: puts the third background layer in front of everything.
; HOW: Sets bit 3 of $896F, the background mode of the battle's upper part.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C1D24A, $C1D1FB)
BattleGfxAnimLayer3InFront:
    lda.w battle_mode_top
    ora.b #$08
    sta.w battle_mode_top
    rts

; @routine C1:D451 BattleGfxAnimHideCursors
; WHAT IT DOES: Script command: takes the marker over the member at the menu off the
; screen, or allows it again.
; HOW: The parameter goes to $62BE; anything but 0 hides it.
; WAITS: no.
; Entry: arg: 1, the parameter's place. Exit: nothing.
    %at($C1D451, $C1D402)
BattleGfxAnimHideCursors:
    lda.b [anim_script_at],y
    sta.w member_cursor_off
    jmp.w BattleGfxAnimSkipOne

; @routine C1:D488 BattleGfxAnimStopFigureTransfers
; WHAT IT DOES: Script command: stops the figures' tiles from being sent each frame, or
; lets them be sent again.
; HOW: The parameter goes to $62BD; anything but 0 stops them.
; WAITS: no.
; Entry: arg: 1, the parameter's place. Exit: nothing.
    %at($C1D488, $C1D439)
BattleGfxAnimStopFigureTransfers:
    lda.b [anim_script_at],y
    sta.w figure_transfers_off
    jmp.w BattleGfxAnimSkipOne

; @routine C1:D490 BattleGfxAnimHideParty
; WHAT IT DOES: Script command: hides the party's figures, or shows them again.
; HOW: The parameter goes to $62BF; anything but 0 hides them.
; WAITS: no.
; Entry: arg: 1, the parameter's place. Exit: nothing.
    %at($C1D490, $C1D441)
BattleGfxAnimHideParty:
    lda.b [anim_script_at],y
    sta.w party_figures_off
    jmp.w BattleGfxAnimSkipOne

; @routine C1:DAE1 BattleGfxAnimPlaySound
; WHAT IT DOES: Script command: plays a sound at the place the animation is aimed at.
; HOW: The parameter is the sound, 0 being the attack's own at $E9E7; the slot's goal
; across is where it is heard, left to right.
; WAITS: no.
; Entry: nothing. Exit: the slot.
    %at($C1DAE1, $C1DA92)
BattleGfxAnimPlaySound:
    ldx.w animation_slot
    lda.w slot_end_x,x
    sta.b display_scratch_1
    lda.b [anim_script_at]
    beq .L1
    jmp.w BattleGfxAskSound
.L1:
    lda.w animation_own_sound
    jmp.w BattleGfxAskSound
