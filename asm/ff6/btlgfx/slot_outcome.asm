; What the three reels of the Slot command add up to.

; @routine C2:B4A3 BattleGfxSlotOutcome
; WHAT IT DOES: Tells what came up on the three reels.
; HOW: Three alike count as their symbol plus 1. Symbols 0, 0 and 2 count as 0, everything
; else as 7.
; WAITS: no.
; Entry: $36, $37 and $38 the symbols; the high byte of A goes on.
; Exit: the outcome below that byte; for outcome 0 the high byte is 0 too.
    %at($C2B4A3, $C2B443)
BattleGfxSlotOutcome:
    lda.b battle_nmi_scratch_6
    cmp.b battle_nmi_scratch_6+1
    bne .L1
    cmp.b battle_nmi_scratch_7
    bne .L1
    inc a
    rtl
.L1:
    ora.b battle_nmi_scratch_6+1
    bne .L2
    lda.b battle_nmi_scratch_7
    cmp.b #$02
    bne .L2
    tdc
    rtl
.L2:
    lda.b #$07
    rtl
