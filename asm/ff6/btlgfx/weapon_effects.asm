; What a weapon's animation needs of the screen: colour arithmetic, and echoes that trail
; behind it.

; @routine C1:C239 BattleGfxFillColourArithmetic
; WHAT IT DOES: Gives the lines of the battle picture one setting of the colour
; arithmetic, and picks the layers on the second screen.
; HOW: The HDMA table at $8993 has four bytes a line, the second and third being CGWSEL
; and CGADSUB. Lines 0 to 150 get the word at $10 there, in six runs of 25 lines and one
; line more. $898E is the TS value of the same lines.
; WAITS: no.
; Entry: the layers on the second screen; the two registers' values at $10. Exit: the
; layers.
    %at($C1C239, $C1C1EA)
BattleGfxFillColourArithmetic:
    pha
    rep #$20
    tdc
    tax
    lda.b display_scratch_1
.L1:
    sta.w colour_math_lines,x
    sta.w fixed_colour_lines+98,x
    sta.w fixed_colour_lines+198,x
    sta.w fixed_colour_lines+298,x
    sta.w fixed_colour_lines+398,x
    sta.w fixed_colour_lines+498,x
    inx
    inx
    inx
    inx
    cpx.w #$0064
    bne .L1
    sta.w fixed_colour_lines+598
    tdc
    sep #$20
    pla
    sta.w battle_sub_layers
    rts

; @routine C1:C266 BattleGfxSetUpWeaponEffect
; WHAT IT DOES: Sets the screen up for the kind of effect the weapon has.
; HOW: Bits 0 to 6 of $6270 are the kind, 0 to 4, for the jump table at C1:C270.
; WAITS: no.
; Entry: the high byte of A, always 0. Exit: nothing.
    %at($C1C266, $C1C217)
BattleGfxSetUpWeaponEffect:
    lda.w weapon_effect_kind
    and.b #$7F
    asl a
    tax
    jmp.w (BattleGfxWeaponEffectTable,x)

; @routine C1:C27A BattleGfxWeaponPlain
; WHAT IT DOES: Weapon effect 2: nothing special.
; HOW: Two passes, and the colour arithmetic as it is.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C1C27A, $C1C22B)
BattleGfxWeaponPlain:
    lda.b #$02
    sta.w effect_records_enemy
    sta.w effect_records_member
    rts

; @routine C1:C283 BattleGfxWeaponShineThrough
; WHAT IT DOES: Weapon effect 0: the first layer, with the hit on it, is added to what is
; behind.
; HOW: Colour arithmetic on layer 1 with the second screen, on which are the background
; and the sprites.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C1C283, $C1C234)
BattleGfxWeaponShineThrough:
    ldx.w #$0102
    stx.b display_scratch_1
    lda.b #$12
    jsr.w BattleGfxFillColourArithmetic
    lda.b #$02
    sta.w effect_records_enemy
    sta.w effect_records_member
    rts

; @routine C1:C296 BattleGfxWeaponHitEchoes
; WHAT IT DOES: Weapon effect 1: two echoes trail behind the hit, for a thrown weapon that
; flies from one figure to the other.
; HOW: The hit's slot, named by $7AF6, is copied into the next two, which start 2 and 4
; frames later. When a member strikes a member the picture is mirrored first. In a battle
; with the party on both sides ($201F is 3), members 0 and 1 on one and 2 and 3 on the
; other, it is mirrored only when both stand on the same side.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C1C296, $C1C247)
BattleGfxWeaponHitEchoes:
    ldx.w animation_slot
    ldy.w #$0010
    lda.w slot_owner,x
    bmi .L3
    lda.w slot_target,x
    bmi .L3
    lda.w battle_formation_kind
    cmp.b #$03
    bne .L2
    lda.w slot_owner,x
    cmp.b #$02
    bcc .L1
    lda.w slot_target,x
    cmp.b #$02
    bcc .L3
    bra .L2
.L1:
    lda.w slot_target,x
    cmp.b #$02
    bcc .L2
    bra .L3
.L2:
    lda.w slot_facing,x
    eor.b #$40
    sta.w slot_facing,x
.L3:
    lda.w slot_picture_shown,x
    sta.w slot_1_picture_shown,x
    sta.w slot_2_picture_shown,x
    lda.w slot_kind,x
    sta.w slot_1_kind,x
    sta.w slot_2_kind,x
    lda.w slot_start_x,x
    sta.w slot_1_start_x,x
    sta.w slot_2_start_x,x
    lda.w slot_offset_x,x
    sta.w slot_1_offset_x,x
    sta.w slot_2_offset_x,x
    inx
    dey
    bne .L3
    ldx.w animation_slot
    lda.w slot_countdown,x
    inc a
    inc a
    sta.w slot_1_countdown,x
    inc a
    inc a
    sta.w slot_2_countdown,x
    lda.b #$05
    sta.w effect_records_enemy
    sta.w effect_records_member
    rts

; @routine C1:C30F BattleGfxWeaponSwingEchoes
; WHAT IT DOES: Weapon effect 3: two echoes trail behind the swing, and the second layer
; is added to the sprites behind it.
; HOW: The first slot of the figure that strikes is copied into the next two, which start
; 2 and 4 frames later. Colour arithmetic on layer 2, with the sprites on the second
; screen.
; WAITS: no.
; Entry: the high byte of A, always 0. Exit: nothing.
    %at($C1C30F, $C1C2C0)
BattleGfxWeaponSwingEchoes:
    jsr.w BattleGfxWhoActs
    lda.b display_scratch_1
    and.b #$7F
    asl a
    tax
    rep #$20
    lda.l battler_slots,x
    tax
    phx
    ldy.w #$0008
.L1:
    lda.w slot_picture_shown,x
    sta.w slot_1_picture_shown,x
    sta.w slot_2_picture_shown,x
    lda.w slot_kind,x
    sta.w slot_1_kind,x
    sta.w slot_2_kind,x
    lda.w slot_start_x,x
    sta.w slot_1_start_x,x
    sta.w slot_2_start_x,x
    lda.w slot_offset_x,x
    sta.w slot_1_offset_x,x
    sta.w slot_2_offset_x,x
    inx
    inx
    dey
    bne .L1
    tdc
    sep #$20
    plx
    lda.w slot_countdown,x
    inc a
    inc a
    sta.w slot_1_countdown,x
    inc a
    inc a
    sta.w slot_2_countdown,x
    ldx.w #$0202
    stx.b display_scratch_1
    lda.b #$10
    jsr.w BattleGfxFillColourArithmetic
    lda.b #$05
    sta.w effect_records_enemy
    sta.w effect_records_member
    rts

; @routine C1:C370 BattleGfxWeaponOverSprites
; WHAT IT DOES: Weapon effect 4: the second layer is added to the sprites behind it.
; HOW: Colour arithmetic on layer 2, with the sprites on the second screen.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C1C370, $C1C321)
BattleGfxWeaponOverSprites:
    ldx.w #$0202
    stx.b display_scratch_1
    lda.b #$10
    jsr.w BattleGfxFillColourArithmetic
    lda.b #$02
    sta.w effect_records_enemy
    sta.w effect_records_member
    rts

; The jump table of BattleGfxSetUpWeaponEffect.
    %at($C1C270, $C1C221)
BattleGfxWeaponEffectTable:
    dw lo16(BattleGfxWeaponShineThrough)
    dw lo16(BattleGfxWeaponHitEchoes)
    dw lo16(BattleGfxWeaponPlain)
    dw lo16(BattleGfxWeaponSwingEchoes)
    dw lo16(BattleGfxWeaponOverSprites)
