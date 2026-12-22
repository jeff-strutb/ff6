; Enemies that come, go or are replaced in the middle of a battle.

; @routine C1:91CE BattleGfxReloadFormation
; WHAT IT DOES: Reads the formation again and draws its enemies.
; HOW: Three calls: the places, the pictures, and the enemies' part in the other bank.
; WAITS: for the frames that sending the pictures takes.
; Entry: nothing. Exit: nothing.
    %at($C191CE, $C19184)
BattleGfxReloadFormation:
    jsr.w BattleGfxLoadFormation
    jsr.w BattleGfxDrawFormation
    jsl BattleGfxEnemyCrumbles
    rtl

; @routine C1:9326 BattleGfxCommandNewFormation
; WHAT IT DOES: Display command 18: the enemies there are leave, and another formation
; takes their place.
; HOW: Bit 7 of the command's second byte asks for the next background first. The third
; and fourth byte say who leaves and who comes: the enemies that stand leave with nobody
; coming, the new formation is loaded with everything about the old one cleared, and then
; those the fourth byte named come, in the way the formation has at $2F48.
; WAITS: for the frames of the two movements, and of loading.
; Entry: a's high byte goes on; $0076 the command. Exit: nothing.
    %at($C19326, $C192DC)
BattleGfxCommandNewFormation:
    ldy.w #$0001
    lda.b (display_command_pointer),y
    bpl .L1
    and.b #$7F
    sta.b (display_command_pointer),y
    jsr.w BattleGfxNextBackground
.L1:
    ldy.w #$0002
    lda.w enemies_in_battle
    sta.b (display_command_pointer),y
    iny
    lda.b (display_command_pointer),y
    pha
    tdc
    sta.b (display_command_pointer),y
    jsl BattleGfxEnemiesLeaveAndCome
    tdc
    tax
.L2:
    stz.w enemy_changed,x
    stz.w enemy_has_flashed,x
    inx
    cpx.w #$0006
    bne .L2
    stz.w enemies_in_battle
    stz.w enemies_shown
    stz.w enemies_left
    lda.b #$FF
    sta.w enemies_not_hidden
    jsr.w BattleGfxLoadFormation
    jsr.w BattleGfxDrawFormation
    jsr.w BattleGfxLoadEnemyPalettes
    jsr.w BattleGfxBuildEnemySprites
    jsr.w BattleGfxArrangeSides
    jsr.w BattleGfxSendFormation
    tdc
    ldy.w #$0002
    sta.b (display_command_pointer),y
    iny
    pla
    sta.b (display_command_pointer),y
    sta.w enemies_left
    sta.w enemies_shown
    pha
    ldy.w #$0001
    lda.w enemy_arrival_way
    and.b #$0F
    sta.b (display_command_pointer),y
    jsl BattleGfxEnemiesLeaveAndCome
    pla
    sta.w enemies_in_battle
    rts

; @routine C1:9399 BattleGfxCommandEnemiesComeAndGo
; WHAT IT DOES: Display command 19: enemies of the formation come into the battle or leave
; it.
; HOW: The fourth byte has a bit for each who comes, the third for each who goes, the
; second how. For those who come, two bytes of state are cleared, and the pictures are
; drawn and sent again unless the way is $0E or $64BA is set. If nobody comes, the
; movement is done only if one of those who are to go is there.
; WAITS: for the frames of the movement.
; Entry: a's high byte goes on; $0076 the command. Exit: nothing.
    %at($C19399, $C1934F)
BattleGfxCommandEnemiesComeAndGo:
    ldy.w #$0003
    lda.b (display_command_pointer),y
    beq .L4
    sta.b display_scratch_1
    tdc
    tax
.L1:
    lsr.b display_scratch_1
    bcc .L2
    stz.w enemy_changed,x
    stz.w enemy_has_flashed,x
.L2:
    inx
    cpx.w #$0006
    bne .L1
    ldy.w #$0001
    lda.b (display_command_pointer),y
    cmp.b #$0E
    beq .L3
    lda.w party_in_armour
    bne .L3
    jsr.w BattleGfxDrawFormation
    jsr.w BattleGfxSendFormation
.L3:
    jsl BattleGfxEnemiesLeaveAndCome
    rts
.L4:
    ldy.w #$0002
    lda.w enemies_in_battle
    and.w enemies_shown
    and.b (display_command_pointer),y
    beq .L5
    jsl BattleGfxEnemiesLeaveAndCome
.L5:
    rts

; @routine C1:93E0 BattleGfxEnemiesFall
; WHAT IT DOES: Takes the enemies that have just been beaten off the screen, and brings
; the display's own lists up to what the battle program says.
; HOW: Those who were there and are no longer named at $2F2F get a palette from bright
; purple to dark, the sound $2D plays at the place of the last of them, and the palette
; sinks to black in 32 frames. The other layers are cleared and the colour arithmetic set
; to add while it lasts. If grey pictures are asked for, the palette is made grey first.
; In any case, enemies that are new at $2F2F are added, and each enemy's priority and
; mirrored look are set from $2F54.
; WAITS: 32 frames and those the clearing takes, if an enemy fell; otherwise no.
; Entry: a's high byte goes on. Exit: nothing.
    %at($C193E0, $C19396)
BattleGfxEnemiesFall:
    lda.w monsters_not_drawn
    eor.b #$FF
    sta.w enemies_not_vanished
    lda.w battle_begins_empty
    beq .L1
    stz.w enemies_not_vanished
.L1:
    lda.w enemies_left
    eor.b #$FF
    and.w enemies_in_battle
    and.w enemies_shown
    bne .L2
    jmp.w .L8
.L2:
    pha
    stz.w draw_figures_way
    jsr.w BattleGfxFrameStep
    jsr.w BattleGfxClearEnemyLayer
    jsr.w BattleGfxClearLayerMap1EE
    jsr.w BattleGfxSendLayer3Map
    jsr.w BattleGfxKeepEnemyLooks
    tdc
    tax
.L3:
    lda.l fallen_enemy_colours,x
    sta.w animation_palette_half_a,x
    inx
    cpx.w #$0020
    bne .L3
    lda.w pause_forbidden
    beq .L4
    ldx.w #$0160
    stx.b display_scratch_5
    ldx.w #$0180
    stx.b display_scratch_6
    jsl BattleGfxColoursToOneTint
.L4:
    ldx.w #$0202
    stx.b display_scratch_1
    lda.b #$10
    jsr.w BattleGfxFillColourArithmetic
    pla
    sta.b display_scratch_1
    sta.b display_scratch_2
    tdc
    tax
.L5:
    lsr.b display_scratch_2
    bcc .L6
    lda.w enemy_sprite_flags,x
    and.b #$C1
    ora.b #$06
    sta.w enemy_sprite_flags,x
    lda.b #$01
    sta.w enemy_layer,x
    lda.w enemy_left_x,x
    sta.b display_scratch_3
.L6:
    inx
    inx
    cpx.w #$000C
    bne .L5
    lda.b display_scratch_3
    sta.b display_scratch_1
    lda.b #$2D
    jsr.w BattleGfxAskSound
    lda.b #$20
.L7:
    pha
    jsr.w BattleGfxFrameStep
    jsr.w BattleGfxFallPaletteStep
    pla
    dec a
    bne .L7
    lda.w enemies_left
    sta.w enemies_in_battle
    tdc
    tax
    stx.b display_scratch_1
    jsr.w BattleGfxFillColourArithmetic
    jsr.w BattleGfxRestoreEnemyLooks
    jsl BattleGfxRequestUpdateEnemyWindow
.L8:
    lda.w enemies_in_battle
    cmp.w enemies_left
    beq .L9
    lda.w enemies_in_battle
    ora.w enemies_left
    sta.w enemies_in_battle
.L9:
    tdc
    tax
    lda.w enemy_mirror_asked
    sta.b display_scratch_1
.L10:
    lda.b #$21
    sta.w enemy_layer,x
    lda.b display_scratch_1
    and.b #$01
    sta.w enemy_mirror_now,x
    lsr.b display_scratch_1
    inx
    inx
    cpx.w #$000C
    bne .L10
    rts

; @routine C1:94BD BattleGfxFallPaletteStep
; WHAT IT DOES: One step of the fallen enemies' palette on its way to black.
; HOW: Takes 1 from red, green and blue of its 16 colours, each no further than 0.
; WAITS: no.
; Entry: nothing. Exit: 0.
    %at($C194BD, $C19473)
BattleGfxFallPaletteStep:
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
    lda.w animation_palette_half_a,y
    jsr.w BattleGfxSubtractColour
    sta.w animation_palette_half_a,y
    iny
    iny
    dex
    bne .L1
    tdc
    sep #$20
    rts
