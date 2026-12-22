; Battle animations: making a range of colours lighter or darker step by step.

; @routine C1:EACE BattleGfxAnimStepColourAmounts
; WHAT IT DOES: Raises or lowers how much red, green and blue a range of colours is changed
; by.
; HOW: The parameter has bits 7, 6 and 5 for red, green and blue, bit 4 for lowering, and the
; step in its lower half. The first part picked is the one that is counted, kept from 0 to
; 31, and all parts picked get its value. With none picked the byte after the three is
; counted, and nothing keeps the outcome.
; WAITS: no.
; Entry: amounts: the three bytes, in bank $7E. Exit: $14, $16 and $18, red, green and blue.
    %at($C1EACE, $C1EA69)
BattleGfxAnimStepColourAmounts:
    stx.b display_scratch_6
    tdc
    tay
    lda.b [anim_script_at]
.L1:
    asl a
    bcs .L2
    iny
    cpy.w #$0003
    bne .L1
.L2:
    lda.b (display_scratch_6),y
    and.b #$1F
    sta.b display_scratch_1
    lda.b [anim_script_at]
    and.b #$10
    beq .L3
    lda.b [anim_script_at]
    and.b #$0F
    sta.b display_scratch_10
    lda.b display_scratch_1
    sec
    sbc.b display_scratch_10
    sta.b display_scratch_1
    and.b #$E0
    beq .L4
    stz.b display_scratch_1
    bra .L4
.L3:
    lda.b [anim_script_at]
    and.b #$0F
    clc
    adc.b display_scratch_1
    sta.b display_scratch_1
    and.b #$E0
    beq .L4
    lda.b #$1F
    sta.b display_scratch_1
.L4:
    lda.b [anim_script_at]
    and.b #$E0
    sta.b display_scratch_2
    lda.b [anim_script_at]
    bmi .L5
    lda.b (display_scratch_6)
    bra .L6
.L5:
    lda.b display_scratch_1
    sta.b (display_scratch_6)
.L6:
    sta.b display_scratch_3
    ldy.w #$0001
    lda.b [anim_script_at]
    and.b #$40
    bne .L7
    lda.b (display_scratch_6),y
    bra .L8
.L7:
    lda.b display_scratch_1
    sta.b (display_scratch_6),y
.L8:
    sta.b display_scratch_4
    iny
    lda.b [anim_script_at]
    and.b #$20
    bne .L9
    lda.b (display_scratch_6),y
    bra .L10
.L9:
    lda.b display_scratch_1
    sta.b (display_scratch_6),y
.L10:
    sta.b display_scratch_5
    rts

; @routine C1:EB48 BattleGfxAnimLightenColours
; WHAT IT DOES: Makes a range of the battle's colours from the original ones, lighter by the
; amounts given.
; HOW: C1:FC81 puts the amounts in the places they have in a colour, C1:FD13 adds them, each
; part at most 31. The original colours are at $7C00, those shown at $7E00.
; WAITS: no.
; Entry: $10, the offset of the first colour in bytes; $12, how many colours, 0 for 65536;
; $14, $16 and $18, the red, green and blue to add. Exit: 0.
    %at($C1EB48, $C1EAE3)
BattleGfxAnimLightenColours:
    stz.b display_scratch_3+1
    stz.b display_scratch_2+1
    rep #$20
    ldx.b display_scratch_1
    jsr.w BattleGfxSpreadColourLevels
.L1:
    lda.w battle_colours_kept,x
    jsr.w BattleGfxAddColour
    sta.w battle_colours,x
    inx
    inx
    dec.b display_scratch_2
    bne .L1
    tdc
    sep #$20
    rts

; @routine C1:EB66 BattleGfxAnimDarkenColours
; WHAT IT DOES: Makes a range of the battle's colours from the original ones, darker by the
; amounts given.
; HOW: As C1:EB48, with C1:FCAC, which takes the amounts away, each part at least to 0.
; WAITS: no.
; Entry: as for C1:EB48. Exit: 0.
    %at($C1EB66, $C1EB01)
BattleGfxAnimDarkenColours:
    stz.b display_scratch_3+1
    stz.b display_scratch_2+1
    rep #$20
    ldx.b display_scratch_1
    jsr.w BattleGfxSpreadColourLevels
.L1:
    lda.w battle_colours_kept,x
    jsr.w BattleGfxSubtractColour
    sta.w battle_colours,x
    inx
    inx
    dec.b display_scratch_2
    bne .L1
    tdc
    sep #$20
    rts
