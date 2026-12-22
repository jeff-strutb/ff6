; The change to the next background in the battle that goes up through several.

; @routine C1:91D9 BattleGfxPartyToBlack
; WHAT IT DOES: Lets the party's figures go dark until they are black.
; HOW: Keeps the colours and takes 0 to 31 shades from the party's four palettes, a step
; every four frames. Then the colour arithmetic is switched off on all lines.
; WAITS: 128 frames.
; Entry: nothing. Exit: nothing.
    %at($C191D9, $C1918F)
BattleGfxPartyToBlack:
    inc.w party_figures_off
    jsr.w BattleGfxKeepColours
    tdc
.L1:
    jsr.w BattleGfxWaitFourFrames
    pha
    ora.b #$E0
    tax
    sta.b display_scratch_3
    sta.b display_scratch_4
    sta.b display_scratch_5
    ldx.w #$0180
    stx.b display_scratch_1
    lda.b #$40
    sta.b display_scratch_2
    jsr.w BattleGfxAnimDarkenColours
    pla
    inc a
    cmp.b #$20
    bne .L1
    stz.w party_figures_off
    tdc
    tax
    stx.b display_scratch_1
    jmp.w BattleGfxFillColourArithmetic

; @routine C1:9209 BattleGfxPartyFromBlack
; WHAT IT DOES: Brings the party's figures back from black.
; HOW: Keeps the colours, blackens the party's palettes, lets all four be shown at
; $61AC, and takes 31 to 1 shades from the kept colours, a step every four frames. Then
; the figures come before the background again.
; WAITS: 129 frames.
; Entry: nothing. Exit: nothing.
    %at($C19209, $C191BF)
BattleGfxPartyFromBlack:
    inc.w party_figures_off
    jsr.w BattleGfxKeepColours
    tdc
    tax
.L1:
    stz.w member_palettes,x
    inx
    cpx.w #$0080
    bne .L1
    jsr.w BattleGfxFrameStep
    lda.b #$0F
    sta.w members_targetable_a
    lda.b #$1F
.L2:
    jsr.w BattleGfxWaitFourFrames
    pha
    ora.b #$E0
    tax
    sta.b display_scratch_3
    sta.b display_scratch_4
    sta.b display_scratch_5
    ldx.w #$0180
    stx.b display_scratch_1
    lda.b #$40
    sta.b display_scratch_2
    jsr.w BattleGfxAnimDarkenColours
    pla
    dec a
    bne .L2
    lda.b #$30
    jsr.w BattleGfxSetPartyPriority
    jsr.w BattleGfxWaitFourFrames
    stz.w party_figures_off
    tdc
    tax
    stx.b display_scratch_1
    jmp.w BattleGfxFillColourArithmetic

; @routine C1:9253 BattleGfxWaitFourFrames
; WHAT IT DOES: Lets four frames pass.
; HOW: A call with the number.
; WAITS: 4 frames.
; Entry: a's high byte goes on. Exit: nothing.
    %at($C19253, $C19209)
BattleGfxWaitFourFrames:
    pha
    lda.b #$04
    jsr.w BattleGfxWaitFrames
    pla
    rts

; @routine C1:925B BattleGfxSetPartyPriority
; WHAT IT DOES: Sets the priority that the four party figures are drawn with.
; HOW: Writes it into each member's record of 32 bytes.
; WAITS: no.
; Entry: a is the priority as the sprite's attributes have it. Exit: nothing.
    %at($C1925B, $C19211)
BattleGfxSetPartyPriority:
    sta.w member_priority
    sta.w member_1_priority
    sta.w member_2_priority
    sta.w member_3_priority
    rts

; @routine C1:9268 BattleGfxAddLayer2ToFigures
; WHAT IT DOES: Sets the colour arithmetic of every line to add the subscreen to layer 2.
; HOW: Both registers get 2 on all lines, and layer 5, the figures, is the subscreen.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C19268, $C1921E)
BattleGfxAddLayer2ToFigures:
    ldx.w #$0202
    stx.b display_scratch_1
    lda.b #$10
    jmp.w BattleGfxFillColourArithmetic

; @routine C1:9272 BattleGfxNextBackground
; WHAT IT DOES: Leaves the background of this battle for the next one, by scrolling: the
; picture goes by, the new one is loaded, and the party comes back out of the dark.
; HOW: The number of the background goes up by one. The screen moves 152 lines, one every
; eight frames; if the last background, $36, is the next, a sound command goes out on the
; way, 32 lines in. With the new background loaded and the scroll back at 0, the battle's
; other pictures are loaded again and the party is brought back from black. The flags that
; held the battle are cleared.
; WAITS: 1216 frames for the scroll, and those of loading and of the party's return; twice
; for the beam to be below line 160.
; Entry: a's high byte goes on. Exit: nothing.
    %at($C19272, $C19228)
BattleGfxNextBackground:
    stz.w command_records_filled
    inc.w battle_background_shown
    lda.b #$62
    sta.w battle_layer2_map_reg
    stz.w members_in_battle
    stz.w enemies_in_battle
    lda.w battle_background_shown
    pha
    jsr.w BattleGfxLoadNextBackground
    jsr.w BattleGfxFrameStep
    tdc
    tax
    stx.w shake_down
    inc.b sound_command_89_asked
.L1:
    lda.b #$08
    jsr.w BattleGfxWaitFrames
    lda.w battle_background_shown
    cmp.b #$36
    bne .L2
    ldx.w shake_down
    cpx.w #$FFE0
    bne .L2
    inc.w sound_command_busy
    lda.b #$10
    sta.w sound_command
    lda.b #$52
    sta.w sound_operand_1
    lda.b #$FF
    sta.w sound_operand_2
    jsl SoundDoorRequest
    stz.w sound_command_busy
.L2:
    ldx.w shake_down
    dex
    stx.w shake_down
    cpx.w #$FF68
    bne .L1
    stz.w shake_across
    pla
    sta.w background_keep_map_2
    pha
    jsr.w BattleGfxChangeBackgroundPart
    jsr.w BattleGfxFrameStep
    jsr.w BattleGfxWaitLowLine
    tdc
    tax
    stx.w shake_down
    jsr.w BattleGfxFrameStep
    pla
    jsr.w BattleGfxLoadOtherBackground
    jsr.w BattleGfxWaitLowLine
    lda.b #$61
    sta.w battle_layer2_map_reg
    jsr.w BattleGfxSetUpNextFormation
    jsr.w BattleGfxAddLayer2ToFigures
    tdc
    jsr.w BattleGfxSetPartyPriority
    jsr.w BattleGfxPartyFromBlack
    lda.b #$17
    sta.w menu_main_layers
    sta.w battle_main_layers
    stz.w pause_held_off
    stz.w running_forbidden
    stz.w screen_shake
    stz.w battle_held
    lda.w battle_background_shown
    cmp.b #$36
    bne .L3
    lda.w monsters_not_drawn
    eor.b #$FF
    sta.w enemies_not_vanished
    stz.w battle_begins_empty
.L3:
    rts
