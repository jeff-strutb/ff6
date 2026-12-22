; The battle background's colours: three palettes at $7EA0, copied every frame to $EC11,
; where some backgrounds then let a few of them go round or move the picture.

; @routine C2:AF21 BattleGfxLoadBackgroundColours
; WHAT IT DOES: Script command: gives the background one of two sets of three palettes.
; HOW: Operand 0 takes the set at C2:E288, 1 the one at C2:E2E8. Any other takes the second
; one time in eight and changes nothing the other times.
; WAITS: no.
; Entry: the high byte of A is handed back when nothing changes.
; Exit: 0, or that byte with the random number below it.
    %at($C2AF21, $C2AEC1)
BattleGfxLoadBackgroundColours:
    ldy.b anim_script_at
    iny
    sty.b anim_script_at
    lda.b [anim_script_at]
    beq .L4
    cmp.b #$01
    beq .L1
    jsr.w BattleGfxLookRandom
    and.b #$07
    bne .L3
.L1:
    rep #$20
    tdc
    tax
.L2:
    lda.l background_colours_b,x
    sta.w background_palettes,x
    inx
    inx
    cpx.w #$0060
    bne .L2
    tdc
    sep #$20
.L3:
    rtl
.L4:
    rep #$20
    tdc
    tax
.L5:
    lda.l background_colours_a,x
    sta.w background_palettes,x
    inx
    inx
    cpx.w #$0060
    bne .L5
    tdc
    sep #$20
    rtl

; @routine C2:B13D BattleGfxBackgroundStill
; WHAT IT DOES: The frame's work for a background that does not move: none.
; HOW: A return.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C2B13D, $C2B0DD)
BattleGfxBackgroundStill:
    rtl

; @routine C2:B14E BattleGfxBackground54Sways
; WHAT IT DOES: The frame's work for background 54: while an enemy crumbles, lets the first
; enemy and the first layer tremble sideways.
; HOW: While $9A is set. A list of eight steps at C2:B13E, by the frame count, gives 0 to 2
; points, which are put on 16 for the enemy and on -16 for the layer's scroll.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C2B14E, $C2B0EE)
BattleGfxBackground54Sways:
    lda.b enemy_crumbling
    beq .L1
    lda.b battle_clock
    and.w #$0007
    asl a
    tax
    lda.l crumble_tremble,x
    pha
    clc
    adc.w #$FFF0
    sta.l animation_a_scroll_x
    pla
    clc
    adc.w #$0010
    sta.w enemy_left_x
    tdc
.L1:
    rtl

; @routine C2:B170 BattleGfxBackground46Colours
; WHAT IT DOES: The frame's work for background 46: lets colours 1 to 8 of its first and
; third palette go round.
; HOW: Writes each eight twice in a row, then takes eight from a place that moves on by one
; every eight frames.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C2B170, $C2B110)
BattleGfxBackground46Colours:
    tdc
    tax
.L1:
    lda.w background_colours_now+2,x
    sta.w cycled_colours,x
    sta.w cycled_colours+16,x
    lda.w background_colours_now+66,x
    sta.w cycled_colours+32,x
    sta.w cycled_colours+48,x
    inx
    inx
    cpx.w #$0010
    bne .L1
    lda.b battle_clock
    lsr a
    lsr a
    lsr a
    and.w #$0007
    asl a
    tax
    tdc
    tay
.L2:
    lda.w cycled_colours,x
    sta.w background_colours_now+2,y
    lda.w cycled_colours+32,x
    sta.w background_colours_now+66,y
    iny
    iny
    inx
    inx
    cpy.w #$0010
    bne .L2
    rtl

; @routine C2:B1AD BattleGfxBackground7Scrolls
; WHAT IT DOES: The frame's work for background 7: scrolls it by 6 lines, always the same way.
; HOW: Adds 6 to the scroll at $64B2.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C2B1AD, $C2B14D)
BattleGfxBackground7Scrolls:
    lda.w shake_down
    clc
    adc.w #$0006
    sta.w shake_down
    rtl

; @routine C2:B1B8 BattleGfxBackgroundRunsPast
; WHAT IT DOES: The frame's work for backgrounds 15 and 33: lets them run past sideways.
; HOW: Takes 4 from the scroll at $64B0.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C2B1B8, $C2B158)
BattleGfxBackgroundRunsPast:
    lda.w shake_across
    sec
    sbc.w #$0004
    sta.w shake_across
    rtl

; @routine C2:B1C3 BattleGfxBackground44Rattles
; WHAT IT DOES: The frame's work for background 44: runs past sideways twice as fast, and
; rattles up and down.
; HOW: Takes 8 from the scroll at $64B0; a random number picks 0 to -3 from C2:B0C5 for the
; one at $64B2.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C2B1C3, $C2B163)
BattleGfxBackground44Rattles:
    lda.w shake_across
    sec
    sbc.w #$0008
    sta.w shake_across
    sep #$20
    jsr.w BattleGfxLookRandom
    rep #$20
    and.w #$0003
    asl a
    tax
    lda.l background_rattle,x
    sta.w shake_down
    rtl

; @routine C2:B1E1 BattleGfxBackground31Scrolls
; WHAT IT DOES: The frame's work for background 31: scrolls it by 6 lines and lets colours 1
; to 8 of its first palette go round.
; HOW: Writes the eight twice in a row, then takes eight from a place that moves on by one
; every four frames.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C2B1E1, $C2B181)
BattleGfxBackground31Scrolls:
    tdc
    tax
.L1:
    lda.w background_colours_now+2,x
    sta.w cycled_colours,x
    sta.w cycled_colours+16,x
    inx
    inx
    cpx.w #$0010
    bne .L1
    lda.w shake_down
    clc
    adc.w #$0006
    sta.w shake_down
    lda.b battle_clock
    lsr a
    lsr a
    and.w #$0007
    asl a
    tax
    tdc
    tay
.L2:
    lda.w cycled_colours,x
    sta.w background_colours_now+2,y
    iny
    iny
    inx
    inx
    cpy.w #$0010
    bne .L2
    rtl

; @routine C2:B218 BattleGfxBackground13Colours
; WHAT IT DOES: The frame's work for background 13: lets colours 1 to 4 and 5 to 8 of its
; first palette go round, each four by themselves.
; HOW: Writes each four twice in a row, then takes four from a place that moves back by one
; every eight frames.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C2B218, $C2B1B8)
BattleGfxBackground13Colours:
    tdc
    tax
.L1:
    lda.w background_colours_now+2,x
    sta.w cycled_colours,x
    sta.w cycled_colours+8,x
    lda.w background_colours_now+10,x
    sta.w cycled_colours+16,x
    sta.w cycled_colours+24,x
    inx
    inx
    cpx.w #$0008
    bne .L1
    lda.b battle_clock
    lsr a
    lsr a
    lsr a
    and.w #$0003
    eor.w #$0003
    asl a
    tax
    tdc
    tay
.L2:
    lda.w cycled_colours,x
    sta.w background_colours_now+2,y
    lda.w cycled_colours+16,x
    sta.w background_colours_now+10,y
    iny
    iny
    inx
    inx
    cpy.w #$0008
    bne .L2
    rtl

; @routine C2:B258 BattleGfxBackgroundFrame
; WHAT IT DOES: Puts out the background's colours for the frame and does what the background
; has of its own each frame.
; HOW: Copies the three palettes from $7EA0 to $EC11, then goes through a table by the
; background's number at $ECB8.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C2B258, $C2B1F8)
BattleGfxBackgroundFrame:
    sep #$10
    tdc
    tax
.L1:
    lda.w background_palettes,x
    sta.w background_colours_now,x
    lda.w background_palettes+32,x
    sta.w background_colours_now+32,x
    lda.w background_palettes+64,x
    sta.w background_colours_now+64,x
    inx
    inx
    cpx.b #$20
    bne .L1
    rep #$10
    lda.w battle_background_shown
    and.w #$003F
    asl a
    tax
    jmp.w (BattleGfxBackgroundFrameTable,x)

; @routine C2:B442 BattleGfxColoursToOneTint
; WHAT IT DOES: Takes the colour out of a stretch of the battle's palettes and leaves shades
; of yellow, as bright as the colours were.
; HOW: A third of the sum of red, green and blue becomes both the red and the green; blue
; goes to 0. The hardware divides.
; WAITS: no.
; Entry: $18 the first byte at $7E00 to change, $1A the one after the last. Exit: 0.
    %at($C2B442, $C2B3E2)
BattleGfxColoursToOneTint:
    ldx.b display_scratch_5
    rep #$20
.L1:
    lda.w battle_colours,x
    sta.b display_scratch_1
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    sta.b display_scratch_2
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    and.w #$001F
    sta.b display_scratch_3
    lda.b display_scratch_1
    and.w #$001F
    clc
    adc.b display_scratch_3
    sta.b display_scratch_3
    lda.b display_scratch_2
    and.w #$001F
    clc
    adc.b display_scratch_3
    sta.l WRDIVL
    sep #$20
    lda.b #$03
    sta.l WRDIVB
    tdc
    rep #$20
    nop
    nop
    nop
    nop
    nop
    nop
    lda.l RDDIVL
    sta.b display_scratch_1
    asl a
    asl a
    asl a
    asl a
    asl a
    ora.b display_scratch_1
    sta.w battle_colours,x
    inx
    inx
    cpx.b display_scratch_6
    bne .L1
    tdc
    sep #$20
    rtl

; The jump table of BattleGfxBackgroundFrame.
    %at($C2B0CD, $C2B06D)
BattleGfxBackgroundFrameTable:
    dw lo16(BattleGfxBackgroundStill)
    dw lo16(BattleGfxBackgroundStill)
    dw lo16(BattleGfxBackgroundStill)
    dw lo16(BattleGfxBackgroundStill)
    dw lo16(BattleGfxBackgroundStill)
    dw lo16(BattleGfxBackgroundStill)
    dw lo16(BattleGfxBackgroundStill)
    dw lo16(BattleGfxBackground7Scrolls)
    dw lo16(BattleGfxBackgroundStill)
    dw lo16(BattleGfxBackgroundStill)
    dw lo16(BattleGfxBackgroundStill)
    dw lo16(BattleGfxBackgroundStill)
    dw lo16(BattleGfxBackgroundStill)
    dw lo16(BattleGfxBackground13Colours)
    dw lo16(BattleGfxBackgroundStill)
    dw lo16(BattleGfxBackgroundRunsPast)
    dw lo16(BattleGfxBackgroundStill)
    dw lo16(BattleGfxBackgroundStill)
    dw lo16(BattleGfxBackgroundStill)
    dw lo16(BattleGfxBackgroundStill)
    dw lo16(BattleGfxBackgroundStill)
    dw lo16(BattleGfxBackgroundStill)
    dw lo16(BattleGfxBackgroundStill)
    dw lo16(BattleGfxBackgroundStill)
    dw lo16(BattleGfxBackgroundStill)
    dw lo16(BattleGfxBackgroundStill)
    dw lo16(BattleGfxBackgroundStill)
    dw lo16(BattleGfxBackgroundStill)
    dw lo16(BattleGfxBackgroundStill)
    dw lo16(BattleGfxBackgroundStill)
    dw lo16(BattleGfxBackgroundStill)
    dw lo16(BattleGfxBackground31Scrolls)
    dw lo16(BattleGfxBackgroundStill)
    dw lo16(BattleGfxBackgroundRunsPast)
    dw lo16(BattleGfxBackgroundStill)
    dw lo16(BattleGfxBackgroundStill)
    dw lo16(BattleGfxBackgroundStill)
    dw lo16(BattleGfxBackgroundStill)
    dw lo16(BattleGfxBackgroundStill)
    dw lo16(BattleGfxBackgroundStill)
    dw lo16(BattleGfxBackgroundStill)
    dw lo16(BattleGfxBackgroundStill)
    dw lo16(BattleGfxBackgroundStill)
    dw lo16(BattleGfxBackgroundStill)
    dw lo16(BattleGfxBackground44Rattles)
    dw lo16(BattleGfxBackgroundStill)
    dw lo16(BattleGfxBackground46Colours)
    dw lo16(BattleGfxBackgroundStill)
    dw lo16(BattleGfxBackgroundStill)
    dw lo16(BattleGfxBackgroundStill)
    dw lo16(BattleGfxBackgroundStill)
    dw lo16(BattleGfxBackgroundStill)
    dw lo16(BattleGfxBackgroundStill)
    dw lo16(BattleGfxBackgroundStill)
    dw lo16(BattleGfxBackground54Sways)
    dw lo16(BattleGfxBackgroundStill)
