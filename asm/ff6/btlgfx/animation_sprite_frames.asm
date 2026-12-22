; The sprite lists of animations, one for each frame and each way to look.

; @routine C1:A030 BattleGfxClearFrameLists
; WHAT IT DOES: Empties the sprite lists of an animation's frames.
; HOW: Fills both sets of lists, plain and mirrored, with end marks ($FF).
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C1A030, $C19FE1)
BattleGfxClearFrameLists:
    rep #$20
    tdc
    tax
    lda.w #$FFFF
.L1:
    sta.w frame_lists_plain,x
    sta.w frame_lists_mirrored,x
    inx
    inx
    cpx.w #$0A80
    bne .L1
    tdc
    sep #$20
    rts

; @routine C1:A048 BattleGfxListWeaponFrames
; WHAT IT DOES: Makes the lists of the six shared sprite animations a weapon needs.
; HOW: Numbers 1 to 6 of the table at C1:A053.
; WAITS: no.
; Entry: the high byte of `kept` is 0. Exit: nothing.
    %at($C1A048, $C19FF9)
BattleGfxListWeaponFrames:
    lda.b #$01
.L1:
    jsr.w BattleGfxListSharedFrames
    inc a
    cmp.b #$07
    bne .L1
    rts

; @routine C1:A07D BattleGfxListSharedFrames
; WHAT IT DOES: Makes the sprite lists of one of the shared animations $42 to $48.
; HOW: C1:A053 has six bytes for each: the animation's number, where its plain lists go
; and where the mirrored ones go.
; WAITS: no.
; Entry: number in the table, 0 to 6; the high byte is 0. Exit: the same number.
    %at($C1A07D, $C1A02E)
BattleGfxListSharedFrames:
    pha
    asl a
    sta.b display_scratch_2
    asl a
    clc
    adc.b display_scratch_2
    tax
    rep #$20
    lda.l shared_frames,x
    pha
    lda.l shared_frames+2,x
    sta.b display_scratch_3
    lda.l shared_frames+4,x
    sta.b display_scratch_7
    plx
    tdc
    sep #$20
    jsr.w BattleGfxReadAnimationHeader
    lda.b #$D1
    sta.b display_scratch_2
    jsr.w BattleGfxListFrames
    pla
    rts

; @routine C1:A0A9 BattleGfxListSpellFrames
; WHAT IT DOES: Makes the lists of the two shared sprite animations a spell or skill needs.
; HOW: Numbers 0 and 6 of the table.
; WAITS: no.
; Entry: nothing. Exit: 6.
    %at($C1A0A9, $C1A05A)
BattleGfxListSpellFrames:
    tdc
    jsr.w BattleGfxListSharedFrames
    lda.b #$06
    jmp.w BattleGfxListSharedFrames

; @routine C1:A0B2 BattleGfxListOwnFrames
; WHAT IT DOES: Makes the sprite lists of the animation's own frames.
; HOW: Empties the lists and goes on into the common part, with the plain ones to go to
; $7E:CE3F and the mirrored ones to $7E:D8BF.
; WAITS: no.
; Entry: the animation's header in $7AEA. Exit: 0.
    %at($C1A0B2, $C1A063)
BattleGfxListOwnFrames:
    jsr.w BattleGfxClearFrameLists
    lda.b #$D1
    sta.b display_scratch_2
    ldx.w #ver($CE3F,$CE0F)
    stx.b display_scratch_3
    ldx.w #ver($D8BF,$D88F)
    stx.b display_scratch_7

; @routine C1:A0C3 BattleGfxListFrames
; WHAT IT DOES: Turns an animation's frames from their packed form into sprite lists, one
; looking each way.
; HOW: A frame's packed list goes from its pointer in D4:DF3C to the next frame's, two
; bytes a sprite in bank $D1: column and row, then the tile (low three bits its column in
; the sheet, next three its row) with the two mirror bits on top. Two $FF bytes end a
; frame early. A sprite takes four bytes in the lists: x, y, tile, mirror bits. Places are
; counted from the frame's middle, 8 dots for each tile of its size; for the mirrored
; list x is turned round and moved by a sprite's width. $FF ends each list, and the lists
; are $54 bytes apart.
; WAITS: no.
; Entry: $7AEA the header, $0012 the bank, $0014 and $001C where the lists go. Exit: 0.
    %at($C1A0C3, $C1A074)
BattleGfxListFrames:
    lda.w frames_and_tiles
    and.b #$3F
    sta.w frames_and_tiles
    lda.w frame_size
    asl a
    asl a
    asl a
    sta.b display_scratch_5
    lda.w frame_size+1
    asl a
    asl a
    asl a
    sta.b display_scratch_5+1
.L1:
    rep #$20
    lda.w first_frame
    asl a
    tax
    lda.l frame_pointers,x
    sta.b display_scratch_1
    lda.l frame_pointers+2,x
    sta.b display_scratch_6
    tdc
    sep #$20
    tay
.L2:
    ldx.b display_scratch_1
    cpx.b display_scratch_6
    beq .L5
    lda.b [display_scratch_1]
    cmp.b #$FF
    beq .L4
.L3:
    and.b #$F0
    sta.b display_scratch_10
    sec
    sbc.b display_scratch_5
    sta.b (display_scratch_3),y
    lda.b display_scratch_10
    eor.b #$FF
    inc a
    sec
    sbc.b #$10
    clc
    adc.b display_scratch_5
    sta.b (display_scratch_7),y
    iny
    lda.b [display_scratch_1]
    and.b #$0F
    asl a
    asl a
    asl a
    asl a
    sec
    sbc.b display_scratch_5+1
    sta.b (display_scratch_3),y
    sta.b (display_scratch_7),y
    iny
    ldx.b display_scratch_1
    inx
    stx.b display_scratch_1
    lda.b [display_scratch_1]
    and.b #$07
    asl a
    sta.b display_scratch_4
    lda.b [display_scratch_1]
    and.b #$38
    asl a
    asl a
    clc
    adc.b display_scratch_4
    sta.b (display_scratch_3),y
    sta.b (display_scratch_7),y
    iny
    lda.b [display_scratch_1]
    and.b #$C0
    sta.b (display_scratch_3),y
    eor.b #$40
    sta.b (display_scratch_7),y
    iny
    ldx.b display_scratch_1
    inx
    stx.b display_scratch_1
    jmp.w .L2
.L4:
    phy
    ldy.w #$0001
    lda.b [display_scratch_1],y
    ply
    cmp.b #$FF
    beq .L5
    lda.b #$FF
    bra .L3
.L5:
    lda.b #$FF
    sta.b (display_scratch_3),y
    sta.b (display_scratch_7),y
    rep #$20
    lda.b display_scratch_3
    clc
    adc.w #$0054
    sta.b display_scratch_3
    lda.b display_scratch_7
    clc
    adc.w #$0054
    sta.b display_scratch_7
    inc.w first_frame
    tdc
    sep #$20
    dec.w frames_and_tiles
    beq .L6
    jmp.w .L1
.L6:
    rts

; @routine C1:A188 BattleGfxReadAnimationHeader
; WHAT IT DOES: Reads the six byte header of an animation's pictures.
; HOW: From D4:D000 to $7AEA: the number of frames with the kind of tiles in the top two
; bits, the list of tiles, the first frame's number (a word), the width and the height in
; tiles.
; WAITS: no.
; Entry: the animation's number; bit 15 does not count. Exit: 0.
    %at($C1A188, $C1A139)
BattleGfxReadAnimationHeader:
    rep #$20
    txa
    and.w #$7FFF
    asl a
    sta.w frames_and_tiles
    asl a
    clc
    adc.w frames_and_tiles
    tax
    tdc
    tay
.L1:
    lda.l animation_headers,x
    sta.w frames_and_tiles,y
    inx
    inx
    iny
    iny
    cpy.w #$0006
    bne .L1
    tdc
    sep #$20
    rts
