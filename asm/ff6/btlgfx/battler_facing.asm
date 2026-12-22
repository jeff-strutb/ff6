; Which way the figures on the screen look, told to the battle program.

; @routine C2:B41A BattleGfxReportFacing
; WHAT IT DOES: Writes down for the battle program which way every member and enemy looks.
; HOW: $2F50 gets a bit for each member from $7B10. $2F51 gets one for each enemy: its bit
; at $80F3, turned over unless the one at $617E is set. The last figures go in first, so
; that bit 0 is figure 0.
; WAITS: no.
; Entry: nothing. Exit: the first enemy's value without its lowest bit.
    %at($C2B41A, $C2B3BA)
BattleGfxReportFacing:
    tdc
    tax
    stx.w members_facing_bits
    ldx.w #$0003
.L1:
    lda.w member_facing_right,x
    lsr a
    rol.w members_facing_bits
    dex
    bpl .L1
    tdc
    tax
    ldx.w #$000A
.L2:
    lda.w enemy_facing,x
    eor.w enemy_mirror_now,x
    eor.b #$01
    lsr a
    rol.w enemies_facing_bits
    dex
    dex
    bpl .L2
    rtl
