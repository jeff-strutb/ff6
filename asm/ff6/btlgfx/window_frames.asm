; The frames of the battle's menu windows, drawn once and kept in video memory.

; @routine C1:5208 BattleGfxClearFrameMap
; WHAT IT DOES: Clears the map that window frames are drawn in.
; HOW: $300 bytes from $8D13 become the empty tile $0FF.
; WAITS: no.
; Entry: $0000 is zero. Exit: 0.
    %at($C15208, $C151EF)
BattleGfxClearFrameMap:
    rep #$20
    ldx.b zero_word
.L1:
    lda.w #$00FF
    sta.w frame_map,x
    inx
    inx
    cpx.w #$0300
    bne .L1
    tdc
    sep #$20
    rts

; @routine C1:5242 BattleGfxKeepReadyMaps
; WHAT IT DOES: Makes the three ready screen maps that the command window is swapped with.
; HOW: Keeps the map with the two main frames and the command frame as it is, draws the
; main frames and the narrower frame $0E over it for the second and $0D for the third.
; WAITS: no.
; Entry: nothing. Exit: 0.
    %at($C15242, $C15229)
BattleGfxKeepReadyMaps:
    tdc
    tax
    rep #$20
.L1:
    lda.w frame_map,x
    sta.w ready_map_usual,x
    inx
    inx
    cpx.w #$0200
    bne .L1
    sep #$20
    tdc
    jsr.w BattleGfxDrawFrame
    lda.b #$01
    jsr.w BattleGfxDrawFrame
    lda.b #$0E
    jsr.w BattleGfxDrawFrame
    tdc
    tax
    rep #$20
.L2:
    lda.w frame_map,x
    sta.w ready_map_short,x
    inx
    inx
    cpx.w #$0200
    bne .L2
    sep #$20
    tdc
    jsr.w BattleGfxDrawFrame
    lda.b #$01
    jsr.w BattleGfxDrawFrame
    lda.b #$0D
    jsr.w BattleGfxDrawFrame
    tdc
    tax
    rep #$20
.L3:
    lda.w frame_map,x
if !JP == 0
    sta.w ready_map_other,x
else
    sta.w frame_map+768,x
endif
    inx
    inx
    cpx.w #$0200
    bne .L3
    tdc
    sep #$20
    rts

; @routine C1:5299 BattleGfxDrawWindowFrames
; WHAT IT DOES: Draws the frames of all menu windows at the start of a battle and sends
; them to video memory.
; HOW: Draws in one map and sends it each time another frame is in it, so the later maps
; hold the earlier frames too where nothing covers them. The third has the pattern of the
; three Slot reels.
; WAITS: no; the display must be off.
; Entry: nothing. Exit: nothing.
    %at($C15299, $C15280)
BattleGfxDrawWindowFrames:
    jsr.w BattleGfxClearFrameMap
    tdc
    jsr.w BattleGfxDrawFrame
    lda.b #$01
    jsr.w BattleGfxDrawFrame
    tdc
    jsr.w BattleGfxSendFrameMap
    lda.b #$02
    jsr.w BattleGfxDrawFrame
    jsr.w BattleGfxKeepReadyMaps
    lda.b #$01
    jsr.w BattleGfxSendFrameMap
    lda.b #$03
    jsr.w BattleGfxDrawFrame
    jsr.w BattleGfxDrawReelFrames
    lda.b #$02
    jsr.w BattleGfxSendFrameMap
    lda.b #$04
    jsr.w BattleGfxDrawFrame
    lda.b #$03
    jsr.w BattleGfxSendFrameMap
    lda.b #$07
    jsr.w BattleGfxDrawFrame
    lda.b #$05
    jsr.w BattleGfxDrawFrameBehind
    lda.b #$04
    jsr.w BattleGfxSendFrameMap
    lda.b #$06
    jsr.w BattleGfxDrawFrame
    lda.b #$05
    jsr.w BattleGfxSendFrameMap
    lda.b #$08
    jsr.w BattleGfxDrawFrame
    lda.b #$06
    jsr.w BattleGfxSendFrameMap
    jsr.w BattleGfxClearFrameMap
    lda.b #$09
    jsr.w BattleGfxDrawFrame
    lda.b #$07
    jsr.w BattleGfxSendFrameMap
    jsr.w BattleGfxClearFrameMap
    lda.b #$0A
    jsr.w BattleGfxDrawFrame
    lda.b #$08
    jmp.w BattleGfxSendFrameMap

; @routine C1:530A BattleGfxDrawReelRow
; WHAT IT DOES: Draws one row of the background of the three Slot reels.
; HOW: Four tiles that follow each other, the same in each reel; the reels are five tiles
; apart.
; WAITS: no.
; Entry: A the first map word, X the row's offset in the map. Exit: nothing.
    %at($C1530A, $C152F1)
BattleGfxDrawReelRow:
    sta.w frame_map+82,x
    sta.w frame_map+92,x
    sta.w frame_map+102,x
    inc a
    sta.w frame_map+84,x
    sta.w frame_map+94,x
    sta.w frame_map+104,x
    inc a
    sta.w frame_map+86,x
    sta.w frame_map+96,x
    sta.w frame_map+106,x
    inc a
    sta.w frame_map+88,x
    sta.w frame_map+98,x
    sta.w frame_map+108,x
    rts

; @routine C1:5332 BattleGfxDrawReelFrames
; WHAT IT DOES: Draws the background of the three Slot reels, six rows.
; HOW: The last two rows are the first two turned upside down (bit 15 of the map word).
; WAITS: no.
; Entry: nothing. Exit: 0.
    %at($C15332, $C15319)
BattleGfxDrawReelFrames:
    tdc
    tax
    rep #$20
    ldx.w #$0000
    lda.w #$2A68
    jsr.w BattleGfxDrawReelRow
    ldx.w #$0040
    lda.w #$2A78
    jsr.w BattleGfxDrawReelRow
    ldx.w #$0080
    lda.w #$2A6C
    jsr.w BattleGfxDrawReelRow
    ldx.w #$00C0
    lda.w #$2A7C
    jsr.w BattleGfxDrawReelRow
    ldx.w #$0100
    lda.w #$AA78
    jsr.w BattleGfxDrawReelRow
    ldx.w #$0140
    lda.w #$AA68
    jsr.w BattleGfxDrawReelRow
    tdc
    sep #$20
    rts

; @routine C1:5370 BattleGfxSendFrameMap
; WHAT IT DOES: Sends the map with the window frames to one of its places in video memory.
; HOW: $200 bytes at once; C2:DD8C lists the places.
; WAITS: no; the display must be off.
; Entry: the place's number; the high byte of A is 0. Exit: $80, as the transfer leaves it.
    %at($C15370, $C15357)
BattleGfxSendFrameMap:
    asl a
    tax
    rep #$20
    lda.l frame_map_vram,x
    tay
    tdc
    sep #$20
    ldx.w #$0200
    stx.b battle_nmi_scratch_6
    ldx.w #ver($8D13,$8CE3)
    lda.b #$7E
    jmp.w BattleGfxSendToVideo

; @routine C1:5389 BattleGfxDrawFrameHighTiles
; WHAT IT DOES: Draws a window frame with the tiles from $80 on.
; HOW: Tile base $80, attributes $28.
; WAITS: no.
; Entry: the frame's number; the high byte of A is 0. Exit: the attributes.
    %at($C15389, $C15370)
BattleGfxDrawFrameHighTiles:
    asl a
    asl a
    tax
    lda.b #$80
    sta.b window_tile_base
    lda.b #$28
    bra BattleGfxDrawFrameWith

; @routine C1:5394 BattleGfxDrawFrameBehind
; WHAT IT DOES: Draws a window frame that other layers cover.
; HOW: Tile base 0, attributes $0A, those of the usual frame without the priority bit.
; WAITS: no.
; Entry: the frame's number; the high byte of A is 0. Exit: the attributes.
    %at($C15394, $C1537B)
BattleGfxDrawFrameBehind:
    stz.b window_tile_base
    asl a
    asl a
    tax
    lda.b #$0A
    bra BattleGfxDrawFrameWith

; @routine C1:539D BattleGfxDrawFrame
; WHAT IT DOES: Draws a window frame.
; HOW: Tile base 0, attributes $2A.
; WAITS: no.
; Entry: the frame's number; the high byte of A is 0. Exit: the attributes.
    %at($C1539D, $C15384)
BattleGfxDrawFrame:
    stz.b window_tile_base
    asl a
    asl a
    tax
    lda.b #$2A

; @routine C1:53A4 BattleGfxDrawFrameWith
; WHAT IT DOES: Draws a window frame of any size, its background with it.
; HOW: Takes width, height and place from C2:DD9E. Rows first, each from four tiles that
; repeat: the top edge, the background in four rows by turns, the bottom edge. The two
; sides then go over them, two tiles by turns, and the four corners last.
; WAITS: no.
; Entry: A the attributes, X the entry's offset; $007C is added to every tile number;
; $0000 is zero. Exit: the attributes.
    %at($C153A4, $C1538B)
BattleGfxDrawFrameWith:
    sta.w window_frame_attributes
    ldy.b zero_word
.L1:
    lda.l window_frame_list,x
    sta.w frame_width,y
    inx
    iny
    cpy.w #$0004
    bne .L1
    ldx.w frame_map_at
    stx.b display_scratch_1
    stz.b display_scratch_3
    lda.w frame_height
    dec a
    dec a
    sta.b display_scratch_2+1
    rep #$20
    lda.l frame_top
    sta.b display_scratch_10
    lda.l frame_top+2
    sta.b display_scratch_11
    tdc
    sep #$20
    lda.w frame_width
    sta.b display_scratch_2
    jsr.w BattleGfxFrameFillRow
    lda.b #$40
    jsr.w BattleGfxFrameMoveOn
.L2:
    lda.b display_scratch_3
    and.b #$0F
    tax
    rep #$20
    lda.l frame_pattern,x
    sta.b display_scratch_10
    lda.l frame_pattern+2,x
    sta.b display_scratch_11
    tdc
    sep #$20
    lda.w frame_width
    sta.b display_scratch_2
    jsr.w BattleGfxFrameFillRow
    lda.b display_scratch_3
    clc
    adc.b #$04
    sta.b display_scratch_3
    lda.b #$40
    jsr.w BattleGfxFrameMoveOn
    dec.b display_scratch_2+1
    bne .L2
    rep #$20
    lda.l frame_bottom
    sta.b display_scratch_10
    lda.l frame_bottom+2
    sta.b display_scratch_11
    tdc
    sep #$20
    lda.w frame_width
    sta.b display_scratch_2
    jsr.w BattleGfxFrameFillRow
    ldx.w frame_map_at
    stx.b display_scratch_1
    lda.w frame_height
    sta.b display_scratch_2
    lda.l frame_left
    sta.b display_scratch_10
    lda.l frame_left+1
    sta.b display_scratch_10+1
    ldy.b zero_word
    jsr.w BattleGfxFrameDrawSide
    ldx.w frame_map_at
    stx.b display_scratch_1
    lda.w frame_height
    sta.b display_scratch_2
    lda.l frame_right
    sta.b display_scratch_10
    lda.l frame_right+1
    sta.b display_scratch_10+1
    lda.w frame_width
    dec a
    asl a
    tay
    jsr.w BattleGfxFrameDrawSide
    ldx.w frame_map_at
    stx.b display_scratch_1
    ldy.b zero_word
    lda.l frame_corners
    jsr.w BattleGfxFramePutTile
    lda.w frame_width
    dec a
    asl a
    tay
    lda.l frame_corners+1
    jsr.w BattleGfxFramePutTile
    lda.w frame_height
    dec a
    rep #$20
    asl a
    asl a
    asl a
    asl a
    asl a
    asl a
    clc
    adc.w frame_map_at
    sta.b display_scratch_1
    tdc
    tay
    sep #$20
    lda.l frame_corners+2
    jsr.w BattleGfxFramePutTile
    lda.w frame_width
    dec a
    asl a
    tay
    lda.l frame_corners+3
    jsr.w BattleGfxFramePutTile
    rts
