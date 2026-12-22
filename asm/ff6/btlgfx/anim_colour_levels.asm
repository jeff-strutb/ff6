; Battle animations: making groups of colours lighter or darker.

; @routine C1:EB84 BattleGfxAnimSetColourLevels
; WHAT IT DOES: Sets how much is to be added to or taken from the red, green and blue of
; a group of palettes.
; HOW: The parameter's low five bits are the amount, bits 7, 6 and 5 say which parts get
; it; the others go to 0. The amounts are left at $14, $16 and $18 for the routine that
; works out the colours.
; WAITS: no.
; Entry: levels: address of the group's three bytes. Exit: nothing.
    %at($C1EB84, $C1EB1F)
BattleGfxAnimSetColourLevels:
    stx.b display_scratch_6
    tdc
    tay
    sta.b (display_scratch_6)
    iny
    sta.b (display_scratch_6),y
    iny
    sta.b (display_scratch_6),y
    stz.b display_scratch_3
    stz.b display_scratch_4
    stz.b display_scratch_5
    lda.b [anim_script_at]
    and.b #$1F
    sta.b display_scratch_1
    lda.b [anim_script_at]
    bpl .L1
    lda.b display_scratch_1
    sta.b display_scratch_3
    sta.b (display_scratch_6)
.L1:
    lda.b [anim_script_at]
    and.b #$40
    beq .L2
    lda.b display_scratch_1
    sta.b display_scratch_4
    ldy.w #$0001
    sta.b (display_scratch_6),y
.L2:
    lda.b [anim_script_at]
    and.b #$20
    beq .L3
    lda.b display_scratch_1
    sta.b display_scratch_5
    ldy.w #$0002
    sta.b (display_scratch_6),y
.L3:
    rts

; @routine C1:EBC5 BattleGfxAnimStepBackgroundLighter
; WHAT IT DOES: Script command: steps the background's colour levels and shows it lighter
; by them.
; HOW: Steps the three bytes, then goes on as the setting command does.
; WAITS: no.
; Entry: nothing. Exit: 0 and the slot.
    %at($C1EBC5, $C1EB60)
BattleGfxAnimStepBackgroundLighter:
    ldx.w #ver($88C2,$8892)
    jsr.w BattleGfxAnimStepColourAmounts
    jmp.w BattleGfxAnimLightenBackground

; @routine C1:EBCE BattleGfxAnimStepBackgroundDarker
; WHAT IT DOES: Script command: steps the background's colour levels and shows it darker
; by them.
; HOW: Steps the three bytes, then goes on as the setting command does.
; WAITS: no.
; Entry: nothing. Exit: 0 and the slot.
    %at($C1EBCE, $C1EB69)
BattleGfxAnimStepBackgroundDarker:
    ldx.w #ver($88C2,$8892)
    jsr.w BattleGfxAnimStepColourAmounts
    jmp.w BattleGfxAnimDarkenBackground

; @routine C1:EBD7 BattleGfxAnimSetBackgroundLighter
; WHAT IT DOES: Script command: sets the background's colour levels and shows it lighter
; by them.
; HOW: Sets the three bytes and runs on.
; WAITS: no.
; Entry: nothing. Exit: 0 and the slot.
    %at($C1EBD7, $C1EB72)
BattleGfxAnimSetBackgroundLighter:
    ldx.w #ver($88C2,$8892)
    jsr.w BattleGfxAnimSetColourLevels

; @routine C1:EBDD BattleGfxAnimLightenBackground
; WHAT IT DOES: Shows the battle background lighter by the amounts at $14, $16 and $18.
; HOW: 48 colours: background palettes 5, 6 and 7.
; WAITS: no.
; Entry: nothing. Exit: 0 and the slot.
    %at($C1EBDD, $C1EB78)
BattleGfxAnimLightenBackground:
    ldx.w #$00A0
    stx.b display_scratch_1
    lda.b #$30
    sta.b display_scratch_2
    jsr.w BattleGfxAnimLightenColours
    ldx.w animation_slot
    rts

; @routine C1:EBED BattleGfxAnimSetBackgroundDarker
; WHAT IT DOES: Script command: sets the background's colour levels and shows it darker
; by them.
; HOW: Sets the three bytes and runs on.
; WAITS: no.
; Entry: nothing. Exit: 0 and the slot.
    %at($C1EBED, $C1EB88)
BattleGfxAnimSetBackgroundDarker:
    ldx.w #ver($88C2,$8892)
    jsr.w BattleGfxAnimSetColourLevels

; @routine C1:EBF3 BattleGfxAnimDarkenBackground
; WHAT IT DOES: Shows the battle background darker by the amounts at $14, $16 and $18.
; HOW: 48 colours: background palettes 5, 6 and 7.
; WAITS: no.
; Entry: nothing. Exit: 0 and the slot.
    %at($C1EBF3, $C1EB8E)
BattleGfxAnimDarkenBackground:
    ldx.w #$00A0
    stx.b display_scratch_1
    lda.b #$30
    sta.b display_scratch_2
    jsr.w BattleGfxAnimDarkenColours
    ldx.w animation_slot
    rts

; @routine C1:EC03 BattleGfxAnimStepLayer1Lighter
; WHAT IT DOES: Script command: steps the colour levels of the animation on layer 1 and
; shows it lighter by them.
; HOW: Steps the three bytes, then goes on as the setting command does.
; WAITS: no.
; Entry: nothing. Exit: 0 and the slot.
    %at($C1EC03, $C1EB9E)
BattleGfxAnimStepLayer1Lighter:
    ldx.w #ver($88C5,$8895)
    jsr.w BattleGfxAnimStepColourAmounts
    jmp.w BattleGfxAnimLightenLayer1

; @routine C1:EC0C BattleGfxAnimStepLayer1Darker
; WHAT IT DOES: Script command: steps the colour levels of the animation on layer 1 and
; shows it darker by them.
; HOW: Steps the three bytes, then goes on as the setting command does.
; WAITS: no.
; Entry: nothing. Exit: 0 and the slot.
    %at($C1EC0C, $C1EBA7)
BattleGfxAnimStepLayer1Darker:
    ldx.w #ver($88C5,$8895)
    jsr.w BattleGfxAnimStepColourAmounts
    jmp.w BattleGfxAnimDarkenLayer1

; @routine C1:EC15 BattleGfxAnimSetLayer1Lighter
; WHAT IT DOES: Script command: sets the colour levels of the animation on layer 1 and
; shows it lighter by them.
; HOW: Sets the three bytes and runs on.
; WAITS: no.
; Entry: nothing. Exit: 0 and the slot.
    %at($C1EC15, $C1EBB0)
BattleGfxAnimSetLayer1Lighter:
    ldx.w #ver($88C5,$8895)
    jsr.w BattleGfxAnimSetColourLevels

; @routine C1:EC1B BattleGfxAnimLightenLayer1
; WHAT IT DOES: Shows the colours of the animation on layer 1 lighter by the amounts at
; $14, $16 and $18.
; HOW: The 16 colours of background palette 3 and the first 8 of palette 4.
; WAITS: no.
; Entry: nothing. Exit: 0 and the slot.
    %at($C1EC1B, $C1EBB6)
BattleGfxAnimLightenLayer1:
    ldx.w #$0060
    stx.b display_scratch_1
    lda.b #$10
    sta.b display_scratch_2
    jsr.w BattleGfxAnimLightenColours
    ldx.w #$0080
    stx.b display_scratch_1
    lda.b #$08
    sta.b display_scratch_2
    jsr.w BattleGfxAnimLightenColours
    ldx.w animation_slot
    rts

; @routine C1:EC37 BattleGfxAnimSetLayer1Darker
; WHAT IT DOES: Script command: sets the colour levels of the animation on layer 1 and
; shows it darker by them.
; HOW: Sets the three bytes and runs on.
; WAITS: no.
; Entry: nothing. Exit: 0 and the slot.
    %at($C1EC37, $C1EBD2)
BattleGfxAnimSetLayer1Darker:
    ldx.w #ver($88C5,$8895)
    jsr.w BattleGfxAnimSetColourLevels

; @routine C1:EC3D BattleGfxAnimDarkenLayer1
; WHAT IT DOES: Shows the colours of the animation on layer 1 darker by the amounts at
; $14, $16 and $18.
; HOW: The 16 colours of background palette 3 and the first 8 of palette 4.
; WAITS: no.
; Entry: nothing. Exit: 0 and the slot.
    %at($C1EC3D, $C1EBD8)
BattleGfxAnimDarkenLayer1:
    ldx.w #$0060
    stx.b display_scratch_1
    lda.b #$10
    sta.b display_scratch_2
    jsr.w BattleGfxAnimDarkenColours
    ldx.w #$0080
    stx.b display_scratch_1
    lda.b #$08
    sta.b display_scratch_2
    jsr.w BattleGfxAnimDarkenColours
    ldx.w animation_slot
    rts

; @routine C1:EC59 BattleGfxAnimStepLayer3Darker
; WHAT IT DOES: Script command: steps the colour levels of the animation on layer 3 and
; shows it darker by them.
; HOW: Steps the three bytes, then goes on as the setting command does.
; WAITS: no.
; Entry: nothing. Exit: 0 and the slot.
    %at($C1EC59, $C1EBF4)
BattleGfxAnimStepLayer3Darker:
    ldx.w #ver($88BF,$888F)
    jsr.w BattleGfxAnimStepColourAmounts
    jmp.w BattleGfxAnimDarkenLayer3

; @routine C1:EC62 BattleGfxAnimStepLayer3Lighter
; WHAT IT DOES: Script command: steps the colour levels of the animation on layer 3 and
; shows it lighter by them.
; HOW: Steps the three bytes, then goes on as the setting command does.
; WAITS: no.
; Entry: nothing. Exit: 0 and the slot.
    %at($C1EC62, $C1EBFD)
BattleGfxAnimStepLayer3Lighter:
    ldx.w #ver($88BF,$888F)
    jsr.w BattleGfxAnimStepColourAmounts
    jmp.w BattleGfxAnimLightenLayer3

; @routine C1:EC6B BattleGfxAnimSetLayer3Lighter
; WHAT IT DOES: Script command: sets the colour levels of the animation on layer 3 and
; shows it lighter by them.
; HOW: Sets the three bytes and runs on.
; WAITS: no.
; Entry: nothing. Exit: 0 and the slot.
    %at($C1EC6B, $C1EC06)
BattleGfxAnimSetLayer3Lighter:
    ldx.w #ver($88BF,$888F)
    jsr.w BattleGfxAnimSetColourLevels

; @routine C1:EC71 BattleGfxAnimLightenLayer3
; WHAT IT DOES: Shows the colours of the animation on layer 3 lighter by the amounts at
; $14, $16 and $18.
; HOW: The four colours of the layer's palette 4.
; WAITS: no.
; Entry: nothing. Exit: 0 and the slot.
    %at($C1EC71, $C1EC0C)
BattleGfxAnimLightenLayer3:
    ldx.w #$0020
    stx.b display_scratch_1
    lda.b #$04
    sta.b display_scratch_2
    jsr.w BattleGfxAnimLightenColours
    ldx.w animation_slot
    rts

; @routine C1:EC81 BattleGfxAnimSetLayer3Darker
; WHAT IT DOES: Script command: sets the colour levels of the animation on layer 3 and
; shows it darker by them.
; HOW: Sets the three bytes and runs on.
; WAITS: no.
; Entry: nothing. Exit: 0 and the slot.
    %at($C1EC81, $C1EC1C)
BattleGfxAnimSetLayer3Darker:
    ldx.w #ver($88BF,$888F)
    jsr.w BattleGfxAnimSetColourLevels

; @routine C1:EC87 BattleGfxAnimDarkenLayer3
; WHAT IT DOES: Shows the colours of the animation on layer 3 darker by the amounts at
; $14, $16 and $18.
; HOW: The four colours of the layer's palette 4.
; WAITS: no.
; Entry: nothing. Exit: 0 and the slot.
    %at($C1EC87, $C1EC22)
BattleGfxAnimDarkenLayer3:
    ldx.w #$0020
    stx.b display_scratch_1
    lda.b #$04
    sta.b display_scratch_2
    jsr.w BattleGfxAnimDarkenColours
    ldx.w animation_slot
    rts

; @routine C1:EC97 BattleGfxAnimStepSpritesLighter
; WHAT IT DOES: Script command: steps the colour levels of the animation's sprites and
; shows them lighter by them.
; HOW: Steps the three bytes, then goes on as the setting command does.
; WAITS: no.
; Entry: nothing. Exit: 0 and the slot.
    %at($C1EC97, $C1EC32)
BattleGfxAnimStepSpritesLighter:
    ldx.w #ver($88C8,$8898)
    jsr.w BattleGfxAnimStepColourAmounts
    jmp.w BattleGfxAnimLightenSprites

; @routine C1:ECA0 BattleGfxAnimStepSpritesDarker
; WHAT IT DOES: Script command: steps the colour levels of the animation's sprites and
; shows them darker by them.
; HOW: Steps the three bytes, then goes on as the setting command does.
; WAITS: no.
; Entry: nothing. Exit: 0 and the slot.
    %at($C1ECA0, $C1EC3B)
BattleGfxAnimStepSpritesDarker:
    ldx.w #ver($88C8,$8898)
    jsr.w BattleGfxAnimStepColourAmounts
    jmp.w BattleGfxAnimDarkenSprites

; @routine C1:ECA9 BattleGfxAnimSetSpritesLighter
; WHAT IT DOES: Script command: sets the colour levels of the animation's sprites and
; shows them lighter by them.
; HOW: Sets the three bytes and runs on.
; WAITS: no.
; Entry: nothing. Exit: 0 and the slot.
    %at($C1ECA9, $C1EC44)
BattleGfxAnimSetSpritesLighter:
    ldx.w #ver($88C8,$8898)
    jsr.w BattleGfxAnimSetColourLevels

; @routine C1:ECAF BattleGfxAnimLightenSprites
; WHAT IT DOES: Shows the animation's sprites lighter by the amounts at $14, $16 and $18.
; HOW: The 16 colours of sprite palette 3.
; WAITS: no.
; Entry: nothing. Exit: 0 and the slot.
    %at($C1ECAF, $C1EC4A)
BattleGfxAnimLightenSprites:
    ldx.w #$0160
    stx.b display_scratch_1
    lda.b #$10
    sta.b display_scratch_2
    jsr.w BattleGfxAnimLightenColours
    ldx.w animation_slot
    rts

; @routine C1:ECBF BattleGfxAnimSetSpritesDarker
; WHAT IT DOES: Script command: sets the colour levels of the animation's sprites and
; shows them darker by them.
; HOW: Sets the three bytes and runs on.
; WAITS: no.
; Entry: nothing. Exit: 0 and the slot.
    %at($C1ECBF, $C1EC5A)
BattleGfxAnimSetSpritesDarker:
    ldx.w #ver($88C8,$8898)
    jsr.w BattleGfxAnimSetColourLevels

; @routine C1:ECC5 BattleGfxAnimDarkenSprites
; WHAT IT DOES: Shows the animation's sprites darker by the amounts at $14, $16 and $18.
; HOW: The 16 colours of sprite palette 3.
; WAITS: no.
; Entry: nothing. Exit: 0 and the slot.
    %at($C1ECC5, $C1EC60)
BattleGfxAnimDarkenSprites:
    ldx.w #$0160
    stx.b display_scratch_1
    lda.b #$10
    sta.b display_scratch_2
    jsr.w BattleGfxAnimDarkenColours
    ldx.w animation_slot
    rts

; @routine C1:ECD5 BattleGfxAnimStepEnemiesDarker
; WHAT IT DOES: Script command: steps the enemies' colour levels and shows them darker by
; them.
; HOW: Steps the three bytes, then goes on as the setting command does.
; WAITS: no.
; Entry: nothing. Exit: 0 and the slot.
    %at($C1ECD5, $C1EC70)
BattleGfxAnimStepEnemiesDarker:
    ldx.w #ver($88CB,$889B)
    jsr.w BattleGfxAnimStepColourAmounts
    jmp.w BattleGfxAnimDarkenEnemies

; @routine C1:ECDE BattleGfxAnimStepEnemiesLighter
; WHAT IT DOES: Script command: steps the enemies' colour levels and shows them lighter
; by them.
; HOW: Steps the three bytes, then goes on as the setting command does.
; WAITS: no.
; Entry: nothing. Exit: 0 and the slot.
    %at($C1ECDE, $C1EC79)
BattleGfxAnimStepEnemiesLighter:
    ldx.w #ver($88CB,$889B)
    jsr.w BattleGfxAnimStepColourAmounts
    jmp.w BattleGfxAnimLightenEnemies

; @routine C1:ECE7 BattleGfxAnimSetEnemiesLighter
; WHAT IT DOES: Script command: sets the enemies' colour levels and shows them lighter by
; them.
; HOW: Sets the three bytes and runs on.
; WAITS: no.
; Entry: nothing. Exit: 0 and the slot.
    %at($C1ECE7, $C1EC82)
BattleGfxAnimSetEnemiesLighter:
    ldx.w #ver($88CB,$889B)
    jsr.w BattleGfxAnimSetColourLevels

; @routine C1:ECED BattleGfxAnimLightenEnemies
; WHAT IT DOES: Shows the enemies lighter by the amounts at $14, $16 and $18.
; HOW: 48 colours: sprite palettes 0, 1 and 2.
; WAITS: no.
; Entry: nothing. Exit: 0 and the slot.
    %at($C1ECED, $C1EC88)
BattleGfxAnimLightenEnemies:
    lda.b #$30
    sta.b display_scratch_2
    ldx.w #$0100
    stx.b display_scratch_1
    jsr.w BattleGfxAnimLightenColours
    ldx.w animation_slot
    rts

; @routine C1:ECFD BattleGfxAnimSetEnemiesDarker
; WHAT IT DOES: Script command: sets the enemies' colour levels and shows them darker by
; them.
; HOW: Sets the three bytes and runs on.
; WAITS: no.
; Entry: nothing. Exit: 0 and the slot.
    %at($C1ECFD, $C1EC98)
BattleGfxAnimSetEnemiesDarker:
    ldx.w #ver($88CB,$889B)
    jsr.w BattleGfxAnimSetColourLevels

; @routine C1:ED03 BattleGfxAnimDarkenEnemies
; WHAT IT DOES: Shows the enemies darker by the amounts at $14, $16 and $18.
; HOW: 48 colours: sprite palettes 0, 1 and 2.
; WAITS: no.
; Entry: nothing. Exit: 0 and the slot.
    %at($C1ED03, $C1EC9E)
BattleGfxAnimDarkenEnemies:
    lda.b #$30
    sta.b display_scratch_2
    ldx.w #$0100
    stx.b display_scratch_1
    jsr.w BattleGfxAnimDarkenColours
    ldx.w animation_slot
    rts

; @routine C1:ED13 BattleGfxAnimStepPartyLighter
; WHAT IT DOES: Script command: steps the party's colour levels and shows it lighter by
; them.
; HOW: Steps the three bytes, then goes on as the setting command does.
; WAITS: no.
; Entry: nothing. Exit: 0 and the slot.
    %at($C1ED13, $C1ECAE)
BattleGfxAnimStepPartyLighter:
    ldx.w #ver($88CE,$889E)
    jsr.w BattleGfxAnimStepColourAmounts
    jmp.w BattleGfxAnimLightenParty

; @routine C1:ED1C BattleGfxAnimStepPartyDarker
; WHAT IT DOES: Script command: steps the party's colour levels and shows it darker by
; them.
; HOW: Steps the three bytes, then goes on as the setting command does.
; WAITS: no.
; Entry: nothing. Exit: 0 and the slot.
    %at($C1ED1C, $C1ECB7)
BattleGfxAnimStepPartyDarker:
    ldx.w #ver($88CE,$889E)
    jsr.w BattleGfxAnimStepColourAmounts
    jmp.w BattleGfxAnimDarkenParty

; @routine C1:ED25 BattleGfxAnimSetPartyLighter
; WHAT IT DOES: Script command: sets the party's colour levels and shows it lighter by
; them.
; HOW: Sets the three bytes and runs on.
; WAITS: no.
; Entry: nothing. Exit: 0 and the slot.
    %at($C1ED25, $C1ECC0)
BattleGfxAnimSetPartyLighter:
    ldx.w #ver($88CE,$889E)
    jsr.w BattleGfxAnimSetColourLevels

; @routine C1:ED2B BattleGfxAnimLightenParty
; WHAT IT DOES: Shows the party lighter by the amounts at $14, $16 and $18.
; HOW: All 16 colours of each of sprite palettes 4 to 7. The darkening routine leaves the
; last four of each alone, this one does not.
; WAITS: no.
; Entry: nothing. Exit: 0 and the slot.
    %at($C1ED2B, $C1ECC6)
BattleGfxAnimLightenParty:
    lda.b #$10
    sta.b display_scratch_2
    ldx.w #$0180
    stx.b display_scratch_1
    jsr.w BattleGfxAnimLightenColours
    lda.b #$10
    sta.b display_scratch_2
    ldx.w #$01A0
    stx.b display_scratch_1
    jsr.w BattleGfxAnimLightenColours
    lda.b #$10
    sta.b display_scratch_2
    ldx.w #$01C0
    stx.b display_scratch_1
    jsr.w BattleGfxAnimLightenColours
    lda.b #$10
    sta.b display_scratch_2
    ldx.w #$01E0
    stx.b display_scratch_1
    jsr.w BattleGfxAnimLightenColours
    ldx.w animation_slot
    rts

; @routine C1:ED5F BattleGfxAnimSetPartyDarker
; WHAT IT DOES: Script command: sets the party's colour levels and shows it darker by
; them.
; HOW: Sets the three bytes and runs on.
; WAITS: no.
; Entry: nothing. Exit: 0 and the slot.
    %at($C1ED5F, $C1ECFA)
BattleGfxAnimSetPartyDarker:
    ldx.w #ver($88CE,$889E)
    jsr.w BattleGfxAnimSetColourLevels

; @routine C1:ED65 BattleGfxAnimDarkenParty
; WHAT IT DOES: Shows the party darker by the amounts at $14, $16 and $18.
; HOW: The first 12 colours of each of sprite palettes 4 to 7.
; WAITS: no.
; Entry: nothing. Exit: 0 and the slot.
    %at($C1ED65, $C1ED00)
BattleGfxAnimDarkenParty:
    lda.b #$0C
    sta.b display_scratch_2
    ldx.w #$0180
    stx.b display_scratch_1
    jsr.w BattleGfxAnimDarkenColours
    lda.b #$0C
    sta.b display_scratch_2
    ldx.w #$01A0
    stx.b display_scratch_1
    jsr.w BattleGfxAnimDarkenColours
    lda.b #$0C
    sta.b display_scratch_2
    ldx.w #$01C0
    stx.b display_scratch_1
    jsr.w BattleGfxAnimDarkenColours
    lda.b #$0C
    sta.b display_scratch_2
    ldx.w #$01E0
    stx.b display_scratch_1
    jsr.w BattleGfxAnimDarkenColours
    ldx.w animation_slot
    rts

; @routine C1:FC81 BattleGfxSpreadColourLevels
; WHAT IT DOES: Turns three amounts, for red, green and blue, into words that can be
; added to a colour's parts.
; HOW: Takes the low five bits of the words at $14, $16 and $18 and puts them where the
; part stands in a colour, at $22, $24 and $26.
; WAITS: no.
; Entry: the amounts in work RAM. Exit: nothing.
    %at($C1FC81, $C1FC1C)
BattleGfxSpreadColourLevels:
    stz.b display_scratch_10
    stz.b display_scratch_11
    stz.b display_scratch_12
    lda.b display_scratch_3
    and.w #$001F
    sta.b display_scratch_10
    lda.b display_scratch_4
    and.w #$001F
    asl a
    asl a
    asl a
    asl a
    asl a
    sta.b display_scratch_11
    lda.b display_scratch_5
    and.w #$001F
    asl a
    asl a
    asl a
    asl a
    asl a
    asl a
    asl a
    asl a
    asl a
    asl a
    sta.b display_scratch_12
    rts

; @routine C1:FCAC BattleGfxSubtractColour
; WHAT IT DOES: Takes amounts of red, green and blue from a colour.
; HOW: Part by part; a part that would go below 0, seen by bits outside its own five,
; becomes 0.
; WAITS: no.
; Entry: the colour; the amounts at $22, $24 and $26, each at its part's place. Exit: the
; new colour.
    %at($C1FCAC, $C1FC47)
BattleGfxSubtractColour:
    and.w #$7FFF
    sta.b display_scratch_14
    and.w #$001F
    sec
    sbc.b display_scratch_10
    sta.b display_scratch_13
    and.w #$7FE0
    bne .L1
    lda.b display_scratch_14
    and.w #$7FE0
    ora.b display_scratch_13
    sta.b display_scratch_14
    bra .L2
.L1:
    lda.b display_scratch_14
    and.w #$7FE0
    sta.b display_scratch_14
.L2:
    lda.b display_scratch_14
    and.w #$03E0
    sec
    sbc.b display_scratch_11
    sta.b display_scratch_13
    and.w #$7C1F
    bne .L3
    lda.b display_scratch_14
    and.w #$7C1F
    ora.b display_scratch_13
    sta.b display_scratch_14
    bra .L4
.L3:
    lda.b display_scratch_14
    and.w #$7C1F
    sta.b display_scratch_14
.L4:
    lda.b display_scratch_14
    and.w #$7C00
    sec
    sbc.b display_scratch_12
    sta.b display_scratch_13
    and.w #$83FF
    bne .L5
    lda.b display_scratch_14
    and.w #$03FF
    ora.b display_scratch_13
    sta.b display_scratch_14
    bra .L6
.L5:
    lda.b display_scratch_14
    and.w #$03FF
    sta.b display_scratch_14
.L6:
    rts

; @routine C1:FD13 BattleGfxAddColour
; WHAT IT DOES: Adds amounts of red, green and blue to a colour.
; HOW: Part by part; a part that would go above 31, seen by bits outside its own five,
; becomes 31.
; WAITS: no.
; Entry: the colour; the amounts at $22, $24 and $26, each at its part's place. Exit: the
; new colour.
    %at($C1FD13, $C1FCAE)
BattleGfxAddColour:
    and.w #$7FFF
    sta.b display_scratch_14
    and.w #$001F
    clc
    adc.b display_scratch_10
    sta.b display_scratch_13
    and.w #$7FE0
    bne .L1
    lda.b display_scratch_14
    and.w #$7FE0
    ora.b display_scratch_13
    sta.b display_scratch_14
    bra .L2
.L1:
    lda.b display_scratch_14
    ora.w #$001F
    sta.b display_scratch_14
.L2:
    lda.b display_scratch_14
    and.w #$03E0
    clc
    adc.b display_scratch_11
    sta.b display_scratch_13
    and.w #$7C1F
    bne .L3
    lda.b display_scratch_14
    and.w #$7C1F
    ora.b display_scratch_13
    sta.b display_scratch_14
    bra .L4
.L3:
    lda.b display_scratch_14
    ora.w #$03E0
    sta.b display_scratch_14
.L4:
    lda.b display_scratch_14
    and.w #$7C00
    clc
    adc.b display_scratch_12
    sta.b display_scratch_13
    and.w #$83FF
    bne .L5
    lda.b display_scratch_14
    and.w #$03FF
    ora.b display_scratch_13
    sta.b display_scratch_14
    bra .L6
.L5:
    lda.b display_scratch_14
    ora.w #$7C00
    sta.b display_scratch_14
.L6:
    rts
