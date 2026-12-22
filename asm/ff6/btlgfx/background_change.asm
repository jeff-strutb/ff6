; Changing the battle background in the middle of a battle.

; @routine C1:BAC3 BattleGfxChangeBackgroundFar
; WHAT IT DOES: Door to the background change for callers in other banks.
; HOW: Calls it.
; WAITS: for the frames of the two fades.
; Entry: the new background's number. Exit: the high byte of A, the low one 0.
    %at($C1BAC3, $C1BA74)
BattleGfxChangeBackgroundFar:
    jsr.w BattleGfxChangeBackground
    rtl

; @routine C1:BAC7 BattleGfxChangeBackground
; WHAT IT DOES: Fades the battle background out, puts another in its place and fades it
; in.
; HOW: Sixteen frames that take 0, 2, 4 up to 30 off each colour, the load, and fifteen
; frames that take 30 down to 2 off. The colours are worked out from the clean copy at
; $7C00. The number goes to $ECB8 and the shake of the screen is put back to 0.
; WAITS: for a frame at each step, and for what the load waits for.
; Entry: the new background's number. Exit: the high byte of A, the low one 0.
    %at($C1BAC7, $C1BA78)
BattleGfxChangeBackground:
    pha
    jsr.w BattleGfxKeepColours
    lda.b #$00
.L1:
    pha
    sta.b display_scratch_3
    sta.b display_scratch_4
    sta.b display_scratch_5
    jsr.w BattleGfxAnimDarkenBackground
    jsr.w BattleGfxFrameStep
    pla
    inc a
    inc a
    cmp.b #$20
    bne .L1
    pla
    pha
    jsr.w BattleGfxLoadOtherBackground
    pla
    sta.w battle_background_shown
    tdc
    tax
    stx.w shake_across
    stx.w shake_down
    lda.b #$1E
.L2:
    pha
    sta.b display_scratch_3
    sta.b display_scratch_4
    sta.b display_scratch_5
    jsr.w BattleGfxAnimDarkenBackground
    jsr.w BattleGfxFrameStep
    pla
    dec a
    dec a
    bne .L2
    rts
