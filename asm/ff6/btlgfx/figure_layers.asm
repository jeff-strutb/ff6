; Which figures an animation passes in front of and which it passes behind.

; @routine C1:C383 BattleGfxFiguresOverFar
; WHAT IT DOES: Door to BattleGfxFiguresOver for callers in other banks.
; HOW: Calls it.
; WAITS: no.
; Entry: nothing. Exit: $31.
    %at($C1C383, $C1C334)
BattleGfxFiguresOverFar:
    jsr.w BattleGfxFiguresOver
    rtl

; @routine C1:C387 BattleGfxFiguresOver
; WHAT IT DOES: Puts every figure over all the layers.
; HOW: Sprite priority 3 for the four members and the six enemies.
; WAITS: no.
; Entry: nothing. Exit: $31.
    %at($C1C387, $C1C338)
BattleGfxFiguresOver:
    lda.b #$30
    sta.w member_priority
    sta.w member_1_priority
    sta.w member_2_priority
    sta.w member_3_priority
    tdc
    tax
    lda.b #$31
.L1:
    sta.w enemy_layer,x
    inx
    inx
    cpx.w #$000C
    bne .L1
    rts

; @routine C1:C3A4 BattleGfxFiguresAboveUnderFar
; WHAT IT DOES: Door to BattleGfxFiguresAboveUnder for callers in other banks.
; HOW: Calls it.
; WAITS: no.
; Entry: a line of the screen. Exit: nothing.
    %at($C1C3A4, $C1C355)
BattleGfxFiguresAboveUnderFar:
    jsr.w BattleGfxFiguresAboveUnder
    rtl

; @routine C1:C3A8 BattleGfxFiguresAboveUnder
; WHAT IT DOES: Puts the figures that stand farther back than a line of the screen under
; the animation's layer.
; HOW: Those whose feet are above the line get sprite priority 2; the others are left as
; they are.
; WAITS: no.
; Entry: the line. Exit: nothing.
    %at($C1C3A8, $C1C359)
BattleGfxFiguresAboveUnder:
    stx.b display_scratch_1
    tdc
    tax
    tay
    rep #$20
.L1:
    lda.w member_feet_y,x
    cmp.b display_scratch_1
    bcs .L2
    sep #$20
    lda.b #$20
    sta.w member_priority,y
    tdc
    rep #$20
.L2:
    tya
    clc
    adc.w #$0020
    tay
    inx
    inx
    cpx.w #$0008
    bne .L1
    tdc
    tax
.L3:
    lda.w enemy_feet_y,x
    cmp.b display_scratch_1
    bcs .L4
    sep #$20
    lda.b #$21
    sta.w enemy_layer,x
    rep #$20
.L4:
    inx
    inx
    cpx.w #$000C
    bne .L3
    tdc
    sep #$20
    rts

; @routine C1:C3EA BattleGfxFiguresFromUnderFar
; WHAT IT DOES: Door to BattleGfxFiguresFromUnder for callers in other banks.
; HOW: Calls it.
; WAITS: no.
; Entry: the figure. Exit: nothing.
    %at($C1C3EA, $C1C39B)
BattleGfxFiguresFromUnderFar:
    jsr.w BattleGfxFiguresFromUnder
    rtl

; @routine C1:C3EE BattleGfxTargetUnderFar
; WHAT IT DOES: Door to BattleGfxTargetUnder for callers in other banks.
; HOW: Calls it.
; WAITS: no.
; Entry: the high byte of A, always 0. Exit: as BattleGfxTargetUnder.
    %at($C1C3EE, $C1C39F)
BattleGfxTargetUnderFar:
    jsr.w BattleGfxTargetUnder
    rtl

; @routine C1:C3F2 BattleGfxTargetUnder
; WHAT IT DOES: Puts the figure that is struck, and all that stand nearer than it, under
; the animation's layer.
; HOW: Finds the figure, which goes to $12, and hands it to BattleGfxFiguresFromUnder.
; WAITS: no.
; Entry: the high byte of A, always 0. Exit: the high byte of A 0, the low one the last
; attribute written; no caller uses the low one.
    %at($C1C3F2, $C1C3A3)
BattleGfxTargetUnder:
    jsr.w BattleGfxPickTarget
    lda.b display_scratch_2

; @routine C1:C3F7 BattleGfxFiguresFromUnder
; WHAT IT DOES: Puts a figure, and all that stand nearer than it, under the animation's
; layer.
; HOW: The list at $7A1F has the ten figures by the line their feet are on, farthest
; first: the line, then the figure, members 0 to 3 and enemies 4 to 9. From the wanted
; figure to the list's end each gets sprite priority 2.
; WAITS: no.
; Entry: the figure, bit 7 not looked at. Exit: nothing.
    %at($C1C3F7, $C1C3A8)
BattleGfxFiguresFromUnder:
    and.b #$7F
    ldx.w #$0000
.L1:
    cmp.w figures_by_depth+2,x
    beq .L2
    inx
    inx
    inx
    inx
    cpx.w #$0028
    bne .L1
    rts
.L2:
    lda.w figures_by_depth+2,x
    cmp.b #$04
    bcc .L3
    sec
    sbc.b #$04
    and.b #$07
    asl a
    tay
    lda.b #$21
    sta.w enemy_layer,y
    bra .L4
.L3:
    asl a
    asl a
    asl a
    asl a
    asl a
    tay
    lda.b #$20
    sta.w member_priority,y
.L4:
    inx
    inx
    inx
    inx
    cpx.w #$0028
    bne .L2
    rts
