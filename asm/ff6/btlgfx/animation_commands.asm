; Commands of animation scripts: the family behind command $80, from number $74 on.

; @routine C1:C9A2 BattleGfxAnimationSound2C
; WHAT IT DOES: Command $8B: asks for sound command $2C.
; HOW: Counts $6281 up; the routine that talks to the sound program looks there.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C1C9A2, $C1C953)
BattleGfxAnimationSound2C:
    inc.w sound_command_2c_asked
    rts

; @routine C1:C9A6 BattleGfxAnimationEnemyLowest
; WHAT IT DOES: Command $8A: puts the enemy that is struck behind the layers.
; HOW: Sprite priority 0: clears bits 4 and 5 of its attribute byte at $80DC. Nothing
; happens if a member is struck.
; WAITS: no.
; Entry: the high byte of A, always 0. Exit: nothing.
    %at($C1C9A6, $C1C957)
BattleGfxAnimationEnemyLowest:
    ldx.w animation_slot
    lda.w slot_target,x
    bpl .L1
    and.b #$7F
    sec
    sbc.b #$04
    asl a
    tay
    lda.w enemy_layer,y
    and.b #$CF
    sta.w enemy_layer,y
.L1:
    rts

; @routine C1:C9BE BattleGfxAnimationShake
; WHAT IT DOES: Command $89: starts, changes or ends the shaking of the screen.
; HOW: Its operand goes to $6285.
; WAITS: no.
; Entry: 1, the step to the operand. Exit: nothing.
    %at($C1C9BE, $C1C96F)
BattleGfxAnimationShake:
    lda.b [anim_script_at],y
    sta.w screen_shake
    jmp.w BattleGfxAnimSkipOne

; @routine C1:C9C6 BattleGfxAnimationToMember
; WHAT IT DOES: Command $88: puts the animation where the member who is struck is drawn
; now.
; HOW: Across: his place and the two shifts at $61C5 and $61D4, and 8 dots for the middle.
; Down: his place and the shift at $61C7.
; WAITS: no.
; Entry: the high byte of A, always 0. Exit: 0.
    %at($C1C9C6, $C1C977)
BattleGfxAnimationToMember:
    ldx.w animation_slot
    lda.w slot_target,x
    asl a
    asl a
    asl a
    asl a
    asl a
    tay
    rep #$20
    lda.w member_x,y
    clc
    adc.w member_leap_x,y
    clc
    adc.w member_shift_x_b,y
    clc
    adc.w #$0008
    sta.w slot_x,x
    lda.w member_y,y
    clc
    adc.w member_leap_y,y
    sta.w slot_y,x
    tdc
    sep #$20
    rts

; @routine C1:C9F4 BattleGfxAnimationSoundIfAsked
; WHAT IT DOES: Command $87: plays a sound like command $86, but only while $ECBB is not
; 0, as it is for Rage, Dance and strikes with bit 0 of the act record's flags.
; HOW: The place between left and right comes from $6F80, which is how far down the
; striker's end is, not how far across: it looks like a slip for $6F7E.
; WAITS: no.
; Entry: 1, the step to the operand. Exit: nothing.
    %at($C1C9F4, $C1C9A5)
BattleGfxAnimationSoundIfAsked:
    lda.w extra_sounds_on
    beq .L1
    ldx.w animation_slot
    lda.w slot_start_y,x
    sta.b display_scratch_1
    bra BattleGfxAnimationPlaySound
.L1:
    jmp.w BattleGfxAnimSkipOne

; @routine C1:CA06 BattleGfxAnimationSoundMiddle
; WHAT IT DOES: Command $8C: plays a sound in the middle.
; HOW: Place $80 between left and right.
; WAITS: no.
; Entry: 1, the step to the operand. Exit: nothing.
    %at($C1CA06, $C1C9B7)
BattleGfxAnimationSoundMiddle:
    lda.b #$80
    sta.b display_scratch_1
    bra BattleGfxAnimationPlaySound

; @routine C1:CA0C BattleGfxAnimationSound
; WHAT IT DOES: Command $86: plays a sound from where the figure that strikes stands.
; HOW: The place between left and right is the slot's $6F7E.
; WAITS: no.
; Entry: 1, the step to the operand. Exit: nothing.
    %at($C1CA0C, $C1C9BD)
BattleGfxAnimationSound:
    ldx.w animation_slot
    lda.w slot_start_x,x
    sta.b display_scratch_1

; @routine C1:CA14 BattleGfxAnimationPlaySound
; WHAT IT DOES: Plays the sound a command names, or the animation's own.
; HOW: The operand is the sound; 0 stands for the one at $E9E7.
; WAITS: no.
; Entry: the step to the operand, and the place between left and right at $10. Exit:
; nothing.
    %at($C1CA14, $C1C9C5)
BattleGfxAnimationPlaySound:
    lda.b [anim_script_at],y
    bne .L1
    lda.w animation_own_sound
.L1:
    jsr.w BattleGfxAskSound
    jmp.w BattleGfxAnimSkipOne

; @routine C1:CA21 BattleGfxAnimationLoadColours
; WHAT IT DOES: Command $85: door to the command that loads three sprite palettes from one
; of two sets.
; HOW: A far call.
; WAITS: no.
; Entry: the high byte of A, always 0. Exit: A as the command leaves it.
    %at($C1CA21, $C1C9D2)
BattleGfxAnimationLoadColours:
    jsl BattleGfxLoadBackgroundColours
    rts

; @routine C1:CA26 BattleGfxAnimationEnemyBack
; WHAT IT DOES: Command $84: puts the enemy that command $83 had moved off the screen back
; in its place.
; HOW: Its upper edge was kept at $ECB4 and its number times 2 at $ECB6.
; WAITS: no.
; Entry: nothing. Exit: 0.
    %at($C1CA26, $C1C9D7)
BattleGfxAnimationEnemyBack:
    rep #$20
    ldx.w moved_enemy
    lda.w moved_enemy_y
    sta.w enemy_top_y,x
    tdc
    sep #$20
    rts

; @routine C1:CA35 BattleGfxAnimationEnemyAway
; WHAT IT DOES: Command $83: door to the command that moves the enemy that is struck off
; the screen.
; HOW: A far call.
; WAITS: no.
; Entry: nothing. Exit: A as the command leaves it.
    %at($C1CA35, $C1C9E6)
BattleGfxAnimationEnemyAway:
    jsl BattleGfxMoveEnemyAway
    rts

; @routine C1:CA3A BattleGfxAnimationMoveEnemies
; WHAT IT DOES: Command $82: moves all enemies to the side.
; HOW: The operand, signed, is added to the left edge of all six.
; WAITS: no.
; Entry: 1, the step to the operand. Exit: 0.
    %at($C1CA3A, $C1C9EB)
BattleGfxAnimationMoveEnemies:
    stz.b display_scratch_1+1
    lda.b [anim_script_at],y
    sta.b display_scratch_1
    bpl .L1
    dec.b display_scratch_1+1
.L1:
    rep #$20
    tdc
    tax
.L2:
    lda.w enemy_left_x,x
    clc
    adc.b display_scratch_1
    sta.w enemy_left_x,x
    inx
    inx
    cpx.w #$000C
    bne .L2
    inc.b anim_script_at
    tdc
    sep #$20
    rts

; @routine C1:CA5E BattleGfxAnimationDarkenStart
; WHAT IT DOES: Command $81: sets the first of the three amounts command $80 works with
; back to 0.
; HOW: Clears $88CB, the red one; the two after it are left as they are.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C1CA5E, $C1CA0F)
BattleGfxAnimationDarkenStart:
    stz.w sprite_colours_darker
    rts

; @routine C1:CA62 BattleGfxAnimationDarken
; WHAT IT DOES: Command $80: darkens or brightens the same colours of three sprite
; palettes, one step.
; HOW: The first operand is the change: bits 7, 6 and 5 pick red, green and blue, bit 4
; set brightens, and the low four bits say by how much. The amounts are kept at $88CB.
; Then the three palettes, 32 bytes apart, are worked out from the clean copy. The second
; and third operands are the number of colours and where they start.
; WAITS: no.
; Entry: nothing. Exit: A as the colour routine leaves it, 0.
    %at($C1CA62, $C1CA13)
BattleGfxAnimationDarken:
    ldx.b anim_script_at
    inx
    stx.b anim_script_at
    ldx.w #ver($88CB,$889B)
    jsr.w BattleGfxAnimStepColourAmounts
    tdc
    jsr.w BattleGfxDarkenPalette
    lda.b #$20
    jsr.w BattleGfxDarkenPalette
    lda.b #$40
    jsr.w BattleGfxDarkenPalette
    ldx.b anim_script_at
    inx
    inx
    stx.b anim_script_at
    rts

; @routine C1:CA82 BattleGfxDarkenPalette
; WHAT IT DOES: Works out some colours of one sprite palette, darkened by the amounts at
; $14, $16 and $18.
; HOW: The script has the number of colours one byte on and where they start two bytes on;
; the sprite palettes begin 256 bytes into the colours.
; WAITS: no.
; Entry: how far into the sprite palettes the palette is. Exit: 0.
    %at($C1CA82, $C1CA33)
BattleGfxDarkenPalette:
    sta.b display_scratch_1
    ldy.w #$0001
    lda.b [anim_script_at],y
    sta.b display_scratch_2
    iny
    lda.b [anim_script_at],y
    clc
    adc.b display_scratch_1
    sta.b display_scratch_1
    lda.b #$01
    sta.b display_scratch_1+1
    jmp.w BattleGfxAnimDarkenColours

; @routine C1:CA9A BattleGfxAnimationHideEnemies
; WHAT IT DOES: Command $7F: takes all enemies off the screen.
; HOW: Clears $61AB, which has a bit for each enemy that is shown.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C1CA9A, $C1CA4B)
BattleGfxAnimationHideEnemies:
    stz.w enemies_shown
    rts

; @routine C1:CA9E BattleGfxAnimationTurnMemberOver
; WHAT IT DOES: Command $7E: turns the member who is struck upside down, or up again.
; HOW: Flips bit 7 of his byte at $61BE. Nothing happens if an enemy is struck.
; WAITS: no.
; Entry: the high byte of A, always 0. Exit: nothing.
    %at($C1CA9E, $C1CA4F)
BattleGfxAnimationTurnMemberOver:
    ldx.w animation_slot
    lda.w slot_target,x
    bmi .L1
    asl a
    asl a
    asl a
    asl a
    asl a
    tax
    lda.w member_flips,x
    eor.b #$80
    sta.w member_flips,x
.L1:
    rts

; @routine C1:CAB5 BattleGfxAnimationSkipUnlessHome
; WHAT IT DOES: Command $74: door to the command that skips as many bytes as its operand
; says, unless a member is struck whose mark at $61AE is 0.
; HOW: A far call.
; WAITS: no.
; Entry: the high byte of A, always 0. Exit: A as the command leaves it.
    %at($C1CAB5, $C1CA66)
BattleGfxAnimationSkipUnlessHome:
    jsl BattleGfxSkipUnlessHome
    rts

; @routine C1:CABA BattleGfxAnimationSkipIfEC10
; WHAT IT DOES: Command $7D: door to the command that skips as many bytes as its operand
; says while $EC10 is not 0.
; HOW: A far call.
; WAITS: no.
; Entry: the high byte of A, always 0. Exit: A as the command leaves it.
    %at($C1CABA, $C1CA6B)
BattleGfxAnimationSkipIfEC10:
    jsl BattleGfxSkipIfEC10
    rts

; @routine C1:CABF BattleGfxAnimationPartyUp
; WHAT IT DOES: Command $79: door to the command that takes 4 from every member's shift at
; $61C9 and gives those who can move pose 4.
; HOW: A far call.
; WAITS: no.
; Entry: nothing. Exit: A as the command leaves it.
    %at($C1CABF, $C1CA70)
BattleGfxAnimationPartyUp:
    jsl BattleGfxPartyStepsDown
    rts

; @routine C1:CAC4 BattleGfxAnimationPartyDown
; WHAT IT DOES: Command $7A: door to the command that adds 4 to every member's shift at
; $61C9 and gives those who can move pose 3.
; HOW: A far call.
; WAITS: no.
; Entry: nothing. Exit: A as the command leaves it.
    %at($C1CAC4, $C1CA75)
BattleGfxAnimationPartyDown:
    jsl BattleGfxPartyStepsUp
    rts

; @routine C1:CAC9 BattleGfxAnimationPartyAbout
; WHAT IT DOES: Command $7B: door to the command that turns the whole party about.
; HOW: A far call.
; WAITS: no.
; Entry: nothing. Exit: A as the command leaves it.
    %at($C1CAC9, $C1CA7A)
BattleGfxAnimationPartyAbout:
    jsl BattleGfxTurnParty
    rts

; @routine C1:CACE BattleGfxAnimationSwapEnds
; WHAT IT DOES: Command $7C: door to the command that swaps the figure that strikes and
; the one that is struck, and their places.
; HOW: A far call.
; WAITS: no.
; Entry: nothing. Exit: A as the command leaves it.
    %at($C1CACE, $C1CA7F)
BattleGfxAnimationSwapEnds:
    jsl BattleGfxSwapEnds
    rts

; @routine C1:CAD3 BattleGfxAnimationBendLayer
; WHAT IT DOES: Command $76: door to the command that shifts the lines of the first
; animation layer more and more, up from where the blow begins.
; HOW: A far call.
; WAITS: no.
; Entry: nothing. Exit: A as the command leaves it.
    %at($C1CAD3, $C1CA84)
BattleGfxAnimationBendLayer:
    jsl BattleGfxBendLinesUpward
    rts

; @routine C1:CAD8 BattleGfxAnimationMemberCarried
; WHAT IT DOES: Command $77: door to the command that keeps a member's place and puts him
; 48 dots above where the blow begins.
; HOW: A far call.
; WAITS: no.
; Entry: the high byte of A, always 0. Exit: A as the command leaves it.
    %at($C1CAD8, $C1CA89)
BattleGfxAnimationMemberCarried:
    jsl BattleGfxCarryMember
    rts

; @routine C1:CADD BattleGfxAnimationMemberPutDown
; WHAT IT DOES: Command $78: door to the command that puts the member of command $77 back
; in his kept place.
; HOW: A far call.
; WAITS: no.
; Entry: the high byte of A, always 0. Exit: A as the command leaves it.
    %at($C1CADD, $C1CA8E)
BattleGfxAnimationMemberPutDown:
    jsl BattleGfxPutMemberDown
    rts

; @routine C1:CAE2 BattleGfxAnimationSwingDown
; WHAT IT DOES: Command $75: moves the animation up and down along a wave, with a picture
; that fits the part of the wave it is on.
; HOW: The slot's angle at $64E8, read within a half turn, picks what is added to the
; script's pictures: 1 in its first eighth, 2 in the next, 0 after that. Then the wave of
; that angle, by the operands' width and shift, is added to the step down, and the angle
; moves on by the second operand.
; WAITS: no.
; Entry: the high byte of A, always 0; 1, the step to the first operand. Exit: the new
; angle.
    %at($C1CAE2, $C1CA93)
BattleGfxAnimationSwingDown:
    ldx.w animation_slot
    lda.w slot_wave_angle,x
    ora.b #$80
    cmp.b #$90
    bcc .L1
    cmp.b #$A0
    bcc .L2
    tdc
    bra .L3
.L1:
    lda.b #$01
    bra .L3
.L2:
    lda.b #$02
.L3:
    sta.w slot_picture_added,x
    jsr.w BattleGfxAnimSwingValue
    rep #$20
    lda.w slot_offset_y,x
    clc
    adc.b display_scratch_10
    sta.w slot_offset_y,x
    tdc
    sep #$20
    jmp.w BattleGfxAnimSwingAdvance
