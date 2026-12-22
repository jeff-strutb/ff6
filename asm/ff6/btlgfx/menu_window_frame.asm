; The frame and the ground of a battle menu window, tile by tile.

; @routine C1:54AA BattleGfxFrameMoveOn
; WHAT IT DOES: Moves the place where the window is being drawn on by some bytes, mostly
; one row of tiles.
; HOW: Adds A to the pointer at $0010.
; WAITS: no.
; Entry: how many bytes. Exit: 0.
    %at($C154AA, $C15491)
BattleGfxFrameMoveOn:
    rep #$20
    clc
    adc.b display_scratch_1
    sta.b display_scratch_1
    tdc
    sep #$20
    rts

; @routine C1:54B5 BattleGfxFrameFillRow
; WHAT IT DOES: Draws one row of a window's ground from its left edge on.
; HOW: The ground is a pattern four tiles wide, whose tile numbers lie at $0022. $0012
; counts the tiles, and is 0 at the end.
; WAITS: no.
; Entry: $0010 where the row starts, $0012 how many tiles. Exit: the place in the
; pattern that would come next.
    %at($C154B5, $C1549C)
BattleGfxFrameFillRow:
    tdc
    tax
    tay
    sep #$10
.L1:
    lda.b display_scratch_10,x
    jsr.w BattleGfxFramePutTile
    txa
    inc a
    and.b #$03
    tax
    dec.b display_scratch_2
    bne .L1
    rep #$10
    rts

; @routine C1:54CB BattleGfxFrameDrawSide
; WHAT IT DOES: Draws one upright side of a window's frame from the top down.
; HOW: Two tiles at $0022 take turns, one to a row. $007C is added to every tile number
; and $7BAE is the second byte of every tile.
; WAITS: no.
; Entry: the side's offset from the window's corner; $0010 the corner, $0012 how many
; rows. Exit: which of the two tiles would come next.
    %at($C154CB, $C154B2)
BattleGfxFrameDrawSide:
    tdc
    tax
.L1:
    lda.b display_scratch_10,x
    clc
    adc.b window_tile_base
    sta.b (display_scratch_1),y
    iny
    lda.w window_frame_attributes
    sta.b (display_scratch_1),y
    iny
    rep #$20
    tya
    clc
    adc.w #$003E
    tay
    tdc
    sep #$20
    txa
    inc a
    and.b #$01
    tax
    dec.b display_scratch_2
    bne .L1
    rts

; @routine C1:54F0 BattleGfxFramePutTile
; WHAT IT DOES: Puts one tile of a window's frame or ground into the tilemap.
; HOW: The tile number plus $007C, then $7BAE as its second byte. Filling a row, the offset has
; eight bits; drawing a frame's corners it has sixteen, and nothing is handed back.
; WAITS: no.
; Entry: the tile and its offset from $0010. Exit: the offset of the next tile, cut to
; eight bits.
    %at($C154F0, $C154D7)
BattleGfxFramePutTile:
    clc
    adc.b window_tile_base
    sta.b (display_scratch_1),y
    iny
    lda.w window_frame_attributes
    sta.b (display_scratch_1),y
    iny
    rts
