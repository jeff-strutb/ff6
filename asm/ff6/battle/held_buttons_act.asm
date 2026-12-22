; An act that held buttons bring on.

; @routine C2:643E BattleHeldButtonsAct
; WHAT IT DOES: Once in a battle, queues command $24 while SELECT and up are held.
; HOW: Only if the player's colour for text at $1D55 is $7BDE; bit 1 of $3A96 notes that
; it was done. The targets are $FF05, all monsters and party members 0 and 2, and the
; act is battler 0's. Nothing calls it.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C2643E, $C26426)
BattleHeldButtonsAct:
    rep #$20
    lda.w text_colour_chosen
    cmp.w #$7BDE
    sep #$20
    bne .L1
    lda.l JOY1H
    cmp.b #$28
    bne .L1
    lda.b #$02
    tsb.w held_buttons_done
    bne .L1
    lda.b #$FF
    sta.b act_targets+1
    lda.b #$05
    sta.b act_targets
    ldx.b #$00
    lda.b #$24
    jsr.w BattleActNow
.L1:
    rts
