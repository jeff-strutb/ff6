; Who acts in a scene: stepping back to his place, turning to his target, flashing.

; @routine C1:99C0 BattleGfxStepBack
; WHAT IT DOES: Walks the party members who had stepped forward back to their places.
; HOW: Those with a mark in $61AE are out. If one still looks the way he stepped, he is
; turned about first. Then 8 frames of 3 dots, or 24 frames of 1 dot when $64BA is 1 (the
; number comes from C1:99BE), away from the way he had looked when stepping out ($61B2).
; At the end he is turned forward again and the marks, step and pose bytes are cleared
; for all four.
; WAITS: yes, for each frame of the walk.
; Entry: nothing. Exit: $80, the last record's end.
    %at($C199C0, $C19971)
BattleGfxStepBack:
    tdc
    tax
    stx.w enemy_has_flashed
    stx.w enemy_has_flashed+2
    stx.w enemy_has_flashed+4
    tay
.L1:
    lda.w member_stepped_out,x
    beq .L2
    lda.w member_facing_right,x
    cmp.w member_step_facing,x
    bne .L2
    lda.w member_flips,y
    eor.b #$40
    sta.w member_flips,y
.L2:
    tya
    clc
    adc.b #$20
    tay
    inx
    cpx.w #$0004
    bne .L1
    lda.w party_in_armour
    tax
    lda.l step_back_frames,x
    sta.w step_back_frames_left
.L3:
    jsr.w BattleGfxFrameStep
    tdc
    tay
.L4:
    lda.w member_stepped_out,y
    beq .L10
    tya
    asl a
    asl a
    asl a
    asl a
    asl a
    tax
    phy
    lda.w party_in_armour
    bne .L7
    lda.w member_step_facing,y
    beq .L5
    ldy.w #$FFFD
    bra .L6
.L5:
    ldy.w #$0003
.L6:
    bra .L9
.L7:
    lda.b #$01
    sta.w armour_walk,y
    lda.w member_step_facing,y
    beq .L8
    ldy.w #$FFFF
    bra .L9
.L8:
    ldy.w #$0001
.L9:
    sty.b display_scratch_1
    stz.w member_forced_pose,x
    lda.b #$04
    sta.w member_asked_pose_row,x
    rep #$20
    lda.w member_shift_x_b,x
    clc
    adc.b display_scratch_1
    sta.w member_shift_x_b,x
    tdc
    sep #$20
    ply
.L10:
    iny
    cpy.w #$0004
    bne .L4
    dec.w step_back_frames_left
    bne .L3
    tdc
    tax
    tay
.L11:
    lda.w member_stepped_out,x
    beq .L13
    stz.w armour_walk,x
    lda.w member_facing_right,x
    cmp.w member_step_facing,x
    bne .L12
    lda.w member_flips,y
    eor.b #$40
    sta.w member_flips,y
.L12:
    stz.w member_stepped_out,x
    tdc
    sta.w member_asked_pose_row,y
    dec a
    sta.w member_step_facing,x
.L13:
    tdc
    sta.w member_float_held,y
    tya
    clc
    adc.b #$20
    tay
    stz.w member_has_acted,x
    inx
    cpx.w #$0004
    bne .L11
    rts

; @routine C1:9A8C BattleGfxTurnMember
; WHAT IT DOES: Turns a party member's sprites the other way round.
; HOW: Changes the mirror bit in his display record.
; WAITS: no.
; Entry: the member in the low byte; the high byte is 0. Exit: nothing.
    %at($C19A8C, $C19A3D)
BattleGfxTurnMember:
    asl a
    asl a
    asl a
    asl a
    asl a
    tax
    lda.w member_flips,x
    eor.b #$40
    sta.w member_flips,x
    rts

; @routine C1:9A9B BattleGfxFindActorFar
; WHAT IT DOES: Finds who acts, for callers in the other bank.
; HOW: A far door to the routine of this bank.
; WAITS: no.
; Entry: only the high byte of `kept` counts, it is handed on. Exit: the actor, bit 7 set for an enemy.
    %at($C19A9B, $C19A4C)
BattleGfxFindActorFar:
    jsr.w BattleGfxWhoActs
    rtl

; @routine C1:9A9F BattleGfxReadyActor
; WHAT IT DOES: Gets the battler who is about to act ready: he turns to his target, and
; an enemy flashes twice before his first action in a scene.
; HOW: Actor in $0010, first target in $0012, bit 7 of either for an enemy. The middles
; of the two on the screen say which way to look; it is looked at only when one belongs to
; the party and the other does not. Member: $7B10 is 1 when he looks right, and his
; sprites are mirrored with it; unless he is out of his place already it is also kept in
; $61B2. Enemy: bit 0 of $80F3. $618B remembers which enemies have flashed; the flash is
; sprite palette 3, made black with one white colour, for 4 frames twice.
; WAITS: yes, 16 frames when an enemy flashes, else no.
; Entry: only the high byte of `kept` counts, 0. Exit: the last byte looked at.
    %at($C19A9F, $C19A50)
BattleGfxReadyActor:
    jsr.w BattleGfxResetAnimationState
    jsr.w BattleGfxWhoIsAimedAt
    jsr.w BattleGfxWhoActs
    lda.b display_scratch_1
    bmi .L4
    and.b #$03
    tay
    asl a
    asl a
    asl a
    asl a
    asl a
    tax
    lda.w aimed_members
    ora.w aimed_enemies
    beq .L2
    lda.w action_not_counted
    bne .L2
    inc a
    sta.w member_has_acted,y
    sta.w member_float_held,x
    lda.b display_scratch_2
    bpl .L2
    and.b #$7F
    sec
    sbc.b #$04
    asl a
    tax
    lda.b display_scratch_1
    asl a
    tay
    rep #$20
    lda.w member_middle_x,y
    and.w #$01FF
    sta.b display_scratch_11
    lda.w enemy_middle_x,x
    and.w #$01FF
    sta.b display_scratch_10
    tdc
    sep #$20
    lda.b display_scratch_1
    tay
    lda.w member_facing_right,y
    beq .L1
    ldx.b display_scratch_11
    cpx.b display_scratch_10
    bcc .L2
    tdc
    sta.w member_facing_right,y
    lda.b display_scratch_1
    jsr.w BattleGfxTurnMember
    bra .L2
.L1:
    ldx.b display_scratch_10
    cpx.b display_scratch_11
    bcc .L2
    lda.b #$01
    sta.w member_facing_right,y
    lda.b display_scratch_1
    jsr.w BattleGfxTurnMember
.L2:
    lda.w member_stepped_out,y
    bne .L3
    lda.w member_facing_right,y
    sta.w member_step_facing,y
.L3:
    rts
.L4:
    lda.b display_scratch_1
    and.b #$7F
    sec
    sbc.b #$04
    asl a
    tax
    lda.w aimed_members
    ora.w aimed_enemies
    beq .L7
    lda.b display_scratch_2
    bmi .L7
    and.b #$03
    asl a
    tay
    rep #$20
    lda.w member_middle_x,y
    sta.b display_scratch_11
    lda.w enemy_middle_x,x
    sta.b display_scratch_10
    tdc
    sep #$20
    lda.w enemy_facing,x
    and.b #$01
    beq .L5
    ldy.b display_scratch_11
    cpy.b display_scratch_10
    bcc .L7
    bra .L6
.L5:
    ldy.b display_scratch_10
    cpy.b display_scratch_11
    bcc .L7
.L6:
    lda.w enemy_facing,x
    eor.b #$01
    sta.w enemy_facing,x
.L7:
    txa
    lsr a
    tax
    lda.w enemy_has_flashed,x
    bne .L8
    inc.w enemy_has_flashed,x
    jsr.w BattleGfxMakeFlashColours
    ldy.w #$0001
    lda.b (display_action_pointer),y
    and.b #$7F
    sec
    sbc.b #$04
    asl a
    tax
    lda.w enemy_sprite_flags,x
    sta.w flashing_enemy_palette
    lda.b #$06
    jsr.w BattleGfxShowEnemyPalette
    lda.w flashing_enemy_palette
    jsr.w BattleGfxShowEnemyPalette
    lda.b #$06
    jsr.w BattleGfxShowEnemyPalette
    lda.w flashing_enemy_palette
    jsr.w BattleGfxShowEnemyPalette
.L8:
    rts

; @routine C1:9B9E BattleGfxShowEnemyPalette
; WHAT IT DOES: Gives an enemy another sprite palette and leaves it so for 4 frames.
; HOW: Changes the palette bits of the enemy's flags in $80DB.
; WAITS: yes, 4 frames.
; Entry: palette bits (twice the palette's number) in the low byte, twice the enemy's
; number. Exit: 0 in the low byte.
    %at($C19B9E, $C19B4F)
BattleGfxShowEnemyPalette:
    sta.b display_scratch_1
    lda.w enemy_sprite_flags,x
    and.b #$F1
    ora.b display_scratch_1
    sta.w enemy_sprite_flags,x
    lda.b #$04
    jmp.w BattleGfxWaitFrames

; @routine C1:9BAF BattleGfxWaitFramesFar
; WHAT IT DOES: Waits a number of frames, for callers in the other bank.
; HOW: A far door to the routine of this bank.
; WAITS: yes, that many frames.
; Entry: the number in the low byte. Exit: 0 in the low byte.
    %at($C19BAF, $C19B60)
BattleGfxWaitFramesFar:
    jsr.w BattleGfxWaitFrames
    rtl

; @routine C1:9BB3 BattleGfxWaitFrames
; WHAT IT DOES: Waits a number of frames while the display goes on.
; HOW: Runs the frame step that many times; 0 returns at once.
; WAITS: yes, that many frames.
; Entry: the number in the low byte. Exit: 0 in the low byte, the frame step's high byte.
    %at($C19BB3, $C19B64)
BattleGfxWaitFrames:
    cmp.b #$00
    beq .L1
    pha
    phx
    jsr.w BattleGfxFrameStep
    plx
    pla
    dec a
    bne BattleGfxWaitFrames
.L1:
    rts

; @routine C1:9BC2 BattleGfxMakeFlashColours
; WHAT IT DOES: Makes sprite palette 3 the one an enemy flashes with.
; HOW: All 16 colours black, then colour 1 white.
; WAITS: no.
; Entry: nothing. Exit: 0.
    %at($C19BC2, $C19B73)
BattleGfxMakeFlashColours:
    tdc
    tax
.L1:
    stz.w animation_palette_half_a,x
    inx
    cpx.w #$0020
    bne .L1
    ldx.w #$FFFF
    stx.w animation_palette_half_a+2
    rts
