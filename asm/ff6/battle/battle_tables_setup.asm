; Before the first turn: what the party has learned, laid out for the battle menus.

; @routine C2:580C BattleLearnedListsSetup
; WHAT IT DOES: Counts the sword skills and the blitzes known and lists the dances and
; the rages.
; HOW: The skills known are bits: $1CF7 sword skills, whose highest number is kept at
; $2020; $1D28 blitzes, counted at $3A80; $1D4C dances, listed at $267E with $FF for one
; not known; $1D2C, 32 bytes, rages. The numbers of the rages known are sent through the
; work RAM port to $257E one after the other and counted at $3A9A. Rage 255 is never
; looked at.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C2580C, $C257F4)
BattleLearnedListsSetup:
    tdc
    lda.w sword_techniques_known
    jsr.w BattleCountBits
    dex
    stx.w swordtechs_beyond_first
    tdc
    lda.w blitzes_known
    jsr.w BattleCountBits
    stx.w blitz_count
    lda.w dances_known
    sta.b battle_scratch_1
    ldx.b #$07
.L1:
    asl.b battle_scratch_1
    lda.b #$FF
    bcc .L2
    txa
.L2:
    sta.w dance_list,x
    dex
    bpl .L1
    rep #$20
    lda.w #$257E
    sta.l WMADDL
    sep #$20
    tdc
    tay
    tax
    sta.l WMADDH
.L3:
    bit.b #$07
    bne .L4
    pha
    lda.w rages_known,x
    sta.b battle_scratch_1
    inx
    pla
.L4:
    lsr.b battle_scratch_1
    bcc .L5
    inc.w rage_count
    sta.l WMDATA
.L5:
    inc a
    cmp.b #$FF
    bne .L3
    rts
