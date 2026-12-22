; What the player's choice of window look and colours puts on the battle screen.

; @routine C1:400D BattleGfxFindWindowTiles
; WHAT IT DOES: Finds the tiles of the window look the player has chosen.
; HOW: $2F34 is cut down to the look's number, 0 to 7, which picks a 24-bit pointer at
; C1:3FDD. A look's tiles are $380 bytes.
; WAITS: no.
; Entry: the high byte of A, always 0, goes into the index.
; Exit: X the address, $12 its bank, $10 the size; A 0.
    %at($C1400D, $C13FD3)
BattleGfxFindWindowTiles:
    lda.w window_look
    and.b #$07
    sta.w window_look
    asl a
    clc
    adc.w window_look
    tax
    lda.l window_look_tiles+2,x
    sta.b display_scratch_2
    rep #$20
    lda.l window_look_tiles,x
    tax
    tdc
    sep #$20
    ldy.w #$0380
    sty.b display_scratch_1
    rts

; @routine C1:4031 BattleGfxQueueWindowTiles
; WHAT IT DOES: Sends the chosen window look's tiles to $0A00 in video memory while the
; display runs.
; HOW: Through the queued transfer.
; WAITS: for the vertical blanks the transfer takes.
; Entry: the high byte of A, always 0, goes into the index. Exit: nothing.
    %at($C14031, $C13FF7)
BattleGfxQueueWindowTiles:
    jsr.w BattleGfxFindWindowTiles
    ldy.w #$0A00
    lda.b display_scratch_2
    jmp.w BattleGfxSendInPieces

; @routine C1:403C BattleGfxLoadWindows
; WHAT IT DOES: Loads what the battle's windows and texts are drawn with: the chosen
; look's tiles, the small signs, the letters, and their colours.
; HOW: Tiles go straight to video memory, so the screen has to be off: the look at $4200, D2:F000
; at $4400, the letters C4:7FC0 at $5800. The look's seven colours are the player's own
; from the save, $1D57 on, made 8 of 32 steps lighter; the letters get his text colour
; $1D55. Then 21 letters picked at C1:3FC8 go to $4080 on, 16 bytes each into places of
; 32, so that the layers with 16 colours can show them.
; WAITS: no.
; Entry: the high byte of A, always 0, goes into the index. Exit: nothing.
    %at($C1403C, $C14002)
BattleGfxLoadWindows:
    jsr.w BattleGfxFindWindowTiles
    ldy.b display_scratch_1
    sty.b battle_nmi_scratch_6
    lda.b display_scratch_2
    ldy.w #$4200
    jsr.w BattleGfxSendToVideo
    ldx.w #$0800
    stx.b battle_nmi_scratch_6
    ldx.w #$F000
    ldy.w #$4400
    lda.b #$D2
    jsr.w BattleGfxSendToVideo
    ldx.w #$1000
    stx.b battle_nmi_scratch_6
    ldx.w #$7FC0
    ldy.w #$5800
    lda.b #$C4
    jsr.w BattleGfxSendToVideo
    lda.w window_look
    and.b #$07
    sta.w window_look
    asl a
    clc
    adc.w window_look
    tax
    lda.l window_look_colour_places+2,x
    sta.b battle_nmi_scratch_7
    rep #$20
    lda.l window_look_colour_places,x
    sta.b battle_nmi_scratch_6
    tdc
    tax
    tay
    lda.w #$0008
    sta.b battle_nmi_scratch_1
    jsr.w BattleGfxSpreadAmount
.L1:
    lda.b [battle_nmi_scratch_6],y
    jsr.w BattleGfxLightenColour
    sta.w window_look_colours,x
    iny
    iny
    inx
    inx
    cpx.w #$000E
    bne .L1
    tdc
    tax
.L2:
    lda.l letter_colours_start,x
    sta.w battle_colours,x
    lda.l letter_colours_start+16,x
    sta.w battle_colours+16,x
    inx
    inx
    cpx.w #$0010
    bne .L2
    lda.w text_colour_chosen
    sta.w battle_colours+6
    tdc
    sep #$20
    ldy.w #$4080
    tdc
    tax
.L3:
    lda.l window_letters,x
    phx
    rep #$20
    asl a
    asl a
    asl a
    asl a
    clc
    adc.w #$7FC0
    tax
    lda.w #$0010
    sta.b battle_nmi_scratch_6
    tdc
    sep #$20
    lda.b #$C4
    jsr.w BattleGfxSendToVideo
    plx
    rep #$20
    tya
    clc
    adc.w #$0010
    tay
    tdc
    sep #$20
    inx
    cpx.w #$0015
    bne .L3
    jsr.w BattleGfxLoadTextColours
    rts

; @routine C1:40FB BattleGfxLoadTextColours
; WHAT IT DOES: Loads the usual colours of the block at $7E28: 12 of them.
; HOW: From ED:62E8.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C140FB, $C140C1)
BattleGfxLoadTextColours:
    tdc
    tax
.L1:
    lda.l text_block_colours_start,x
    sta.w text_block_colours,x
    inx
    cpx.w #$0018
    bne .L1
    rts

; @routine C1:410B BattleGfxLoadGreys
; WHAT IT DOES: Loads eight greys, light to dark, into the colours at $7E50. Nothing
; calls it.
; HOW: From C1:414B, the colours the fades turn over and use.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C1410B, $C140D1)
BattleGfxLoadGreys:
    tdc
    tax
.L1:
    lda.l fade_greys,x
    sta.w grey_block_colours,x
    inx
    cpx.w #$0010
    bne .L1
    rts

; @routine C1:411B BattleGfxBlackGreys
; WHAT IT DOES: Makes the eight colours at $7E50 black.
; HOW: Sixteen bytes of 0.
; WAITS: no.
; Entry: nothing. Exit: A 0, carry set.
    %at($C1411B, $C140E1)
BattleGfxBlackGreys:
    tdc
    tax
.L1:
    sta.w grey_block_colours,x
    inx
    cpx.w #$0010
    bne .L1
    rts

; @routine C1:4127 BattleGfxLoadTurnedColours
; WHAT IT DOES: Puts the 12 colours at C1:4163, turned over, into the block at $7E28.
; Nothing calls it.
; HOW: Every bit of every colour turned over.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C14127, $C140ED)
BattleGfxLoadTurnedColours:
    tdc
    tax
    rep #$20
.L1:
    lda.l fade_text_colours,x
    eor.w #$FFFF
    sta.w text_block_colours,x
    inx
    inx
    cpx.w #$0018
    bne .L1
    tdc
    sep #$20
    rts

; @routine C1:4140 BattleGfxBlackTextColours
; WHAT IT DOES: Makes the colours at $7E28 black. Nothing calls it.
; HOW: Bytes of 0 up to the 24th. The index is not set to 0 first, so it only works if
; the caller did that; from past the end it would run through the whole bank.
; WAITS: no.
; Entry: X where to begin. Exit: nothing.
    %at($C14140, $C14106)
BattleGfxBlackTextColours:
    tdc
.L1:
    stz.w text_block_colours,x
    inx
    cpx.w #$0018
    bne .L1
    rts
