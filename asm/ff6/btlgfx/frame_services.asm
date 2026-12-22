; Small things the battle display needs from the frame: its end, the pad, other banks.

; @routine C1:1A24 BattleGfxWaitFrame
; WHAT IT DOES: Waits until the battle's frame interrupt has done its work once.
; HOW: Raises $0047, which the interrupt clears.
; WAITS: for the vertical blank.
; Entry: nothing. Exit: nothing.
    %at($C11A24, $C119FC)
BattleGfxWaitFrame:
    inc.b battle_frame_wait
.L1:
    lda.b battle_frame_wait
    bne .L1
    rts

; @routine C1:1B85 BattleGfxReadPad
; WHAT IT DOES: Reads the pad for the battle's menus, once a frame.
; HOW: The menu program reads it; $0201 tells it whose command menu is open, so that a
; second player's characters answer to the second pad. The two words it leaves at $0004
; and $000A change places. $6268 gets the buttons of the first word (A, B, X, Y, L, R,
; Select, Start) only in the frame they go down, against $6266 from the frame before, and
; the four directions as they are.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C11B85, $C11B5D)
BattleGfxReadPad:
    phb
    tdc
    pha
    plb
    lda.l menu_member
    and.b #$03
    sta.l bank0(menu_operand)
    jsl MenuDoorButtonsMember
    plb
    ldx.b battle_pad_repeating
    phx
    ldx.b battle_pad_bare
    stx.b battle_pad_repeating
    plx
    stx.b battle_pad_bare
    stx.w battle_pad_pressed
    rep #$20
    lda.w battle_pad_before
    eor.w #$FFFF
    and.w battle_pad_pressed
    and.w #$F0F0
    sta.w battle_pad_pressed
    txa
    and.w #$0F0F
    ora.w battle_pad_pressed
    sta.w battle_pad_pressed
    stx.w battle_pad_before
    tdc
    sep #$20
    rts

; @routine C1:1BC7 BattleGfxDrawRoundWindow
; WHAT IT DOES: Calls C2:D8DD, which works out the lines of a round window for an
; animation, from its size at $9613.
; HOW: A far call, for callers in this bank.
; WAITS: no.
; Entry: nothing. Exit: what C2:D8DD hands back.
    %at($C11BC7, $C11B9F)
BattleGfxDrawRoundWindow:
    jsl BattleGfxRoundWindowFar
    rts

; @routine C1:1BCC BattleGfxDrawTriangleWindow
; WHAT IT DOES: Calls C2:DA6D, which works out the lines of a three cornered window for an
; animation, from its corners at $615B, $615D and $615F.
; HOW: A far call, for callers in this bank.
; WAITS: no.
; Entry: nothing. Exit: what C2:DA6D hands back.
    %at($C11BCC, $C11BA4)
BattleGfxDrawTriangleWindow:
    jsl BattleGfxTriangleWindowFar
    rts
