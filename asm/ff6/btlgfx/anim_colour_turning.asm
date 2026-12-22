; Battle animations: colours that go round in a row.

; @routine C1:F165 BattleGfxTurnColoursDown
; WHAT IT DOES: Moves a row of colours one place down; the first becomes the last.
; HOW: The first is kept aside while each takes the next one's place. The count at $24
; runs down to 0; a row of one colour would run round through all of 65,536 steps.
; WAITS: no.
; Entry: acc: high byte 0; the first colour at $22, how many at $24, the palette in the
; upper half of $28. Exit: 0.
    %at($C1F165, $C1F100)
BattleGfxTurnColoursDown:
    phx
    asl.b display_scratch_10
    stz.b display_scratch_10+1
    lda.b display_scratch_10
    tax
    stz.b display_scratch_11+1
    rep #$20
    lda.b display_scratch_13
    and.w #$00F0
    asl a
    sta.b display_scratch_13
    txa
    clc
    adc.b display_scratch_13
    tax
    dec.b display_scratch_11
    lda.w battle_colours,x
    pha
    lda.w battle_colours_kept,x
    pha
.L1:
    lda.w battle_colours+2,x
    sta.w battle_colours,x
    lda.w battle_colours_kept+2,x
    sta.w battle_colours_kept,x
    inx
    inx
    dec.b display_scratch_11
    bne .L1
    pla
    sta.w battle_colours_kept,x
    pla
    sta.w battle_colours,x
    tdc
    sep #$20
    plx
    rts

; @routine C1:F1A7 BattleGfxTurnColoursUp
; WHAT IT DOES: Moves a row of colours one place up; the last becomes the first.
; HOW: As the routine before, from the last colour down.
; WAITS: no.
; Entry: acc: high byte 0; the first colour at $22, how many at $24, the palette in the
; upper half of $28. Exit: 0.
    %at($C1F1A7, $C1F142)
BattleGfxTurnColoursUp:
    phx
    asl.b display_scratch_10
    stz.b display_scratch_10+1
    dec.b display_scratch_11
    lda.b display_scratch_11
    asl a
    clc
    adc.b display_scratch_10
    tax
    stz.b display_scratch_11+1
    rep #$20
    lda.b display_scratch_13
    and.w #$00F0
    asl a
    sta.b display_scratch_13
    txa
    clc
    adc.b display_scratch_13
    tax
    lda.w battle_colours,x
    pha
    lda.w battle_colours_kept,x
    pha
.L1:
    lda.w last_sprite_palette_clean+30,x
    sta.w battle_colours,x
    lda.w menu_jobs+14,x
    sta.w battle_colours_kept,x
    dex
    dex
    dec.b display_scratch_11
    bne .L1
    pla
    sta.w battle_colours_kept,x
    pla
    sta.w battle_colours,x
    tdc
    sep #$20
    plx
    rts

; @routine C1:F1ED BattleGfxAnimTurnCounter
; WHAT IT DOES: Finds the counter that belongs to a turning row of colours.
; HOW: The second parameter's upper half, the palette's number.
; WAITS: no.
; Entry: acc: high byte 0. Exit: the counter's number.
    %at($C1F1ED, $C1F188)
BattleGfxAnimTurnCounter:
    ldy.w #$0001
    lda.b [anim_script_at],y
    lsr a
    lsr a
    lsr a
    lsr a
    tax
    rts

; @routine C1:F1F8 BattleGfxAnimTurnColoursUp
; WHAT IT DOES: Script command: turns a row of colours one place up when it is time to.
; HOW: The palette's counter goes down by one each time; the step is taken when it has
; reached 0, and the counter starts again.
; WAITS: no.
; Entry: acc: high byte 0. Exit: the counter as it was found or set, and the slot.
    %at($C1F1F8, $C1F193)
BattleGfxAnimTurnColoursUp:
    jsr.w BattleGfxAnimTurnCounter
    lda.w colour_turn_frames,x
    bne .L1
    lda.b [anim_script_at]
    and.b #$F0
    lsr a
    lsr a
    lsr a
    lsr a
    sta.b display_scratch_10
    lda.b [anim_script_at]
    and.b #$0F
    sta.b display_scratch_11
    ldy.w #$0001
    lda.b [anim_script_at],y
    sta.b display_scratch_13
    jsr.w BattleGfxTurnColoursUp
    ldy.w #$0001
    lda.b [anim_script_at],y
    and.b #$0F
    sta.w colour_turn_frames,x
.L1:
    dec.w colour_turn_frames,x
    ldy.b anim_script_at
    iny
    sty.b anim_script_at
    ldx.w animation_slot
    rts

; @routine C1:F230 BattleGfxAnimTurnColoursDown
; WHAT IT DOES: Script command: turns a row of colours one place down when it is time to.
; HOW: As the command before, the other way round.
; WAITS: no.
; Entry: acc: high byte 0. Exit: the counter as it was found or set, and the slot.
    %at($C1F230, $C1F1CB)
BattleGfxAnimTurnColoursDown:
    jsr.w BattleGfxAnimTurnCounter
    lda.w colour_turn_frames,x
    bne .L1
    lda.b [anim_script_at]
    and.b #$F0
    lsr a
    lsr a
    lsr a
    lsr a
    sta.b display_scratch_10
    lda.b [anim_script_at]
    and.b #$0F
    sta.b display_scratch_11
    ldy.w #$0001
    lda.b [anim_script_at],y
    sta.b display_scratch_13
    jsr.w BattleGfxTurnColoursDown
    ldy.w #$0001
    lda.b [anim_script_at],y
    and.b #$0F
    sta.w colour_turn_frames,x
.L1:
    dec.w colour_turn_frames,x
    ldy.b anim_script_at
    iny
    sty.b anim_script_at
    ldx.w animation_slot
    rts
