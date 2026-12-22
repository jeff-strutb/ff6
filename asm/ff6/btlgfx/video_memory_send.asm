; Sending work RAM to video memory, at once or through the frame interrupt.

; @routine C1:17A5 BattleGfxFillMapTile1EE
; WHAT IT DOES: Fills part of a tilemap in video memory with empty tile $1EE.
; HOW: Word by word, with the screen off.
; WAITS: no.
; Entry: X is the place in video memory, Y how many words. Exit: nothing.
    %at($C117A5, $C1177D)
BattleGfxFillMapTile1EE:
    phb
    lda.b #$00
    pha
    plb
    stx.w VMADDL
    rep #$20
    lda.w #$01EE
.L1:
    sta.w VMDATAL
    dey
    bne .L1
    tdc
    sep #$20
    plb
    rts

; @routine C1:1916 BattleGfxFillMapTile0EE
; WHAT IT DOES: Fills part of a tilemap in video memory with empty tile $0EE.
; HOW: Leaves the tile at $0010 and goes on in C1:192F.
; WAITS: no.
; Entry: X is the place in video memory, Y how many words. Exit: nothing.
    %at($C11916, $C118EE)
BattleGfxFillMapTile0EE:
    phx
    ldx.w #$00EE
    stx.b display_scratch_1
    plx
    bra BattleGfxFillMap

; @routine C1:191F BattleGfxFillMapTile2EE
; WHAT IT DOES: Fills part of a tilemap in video memory with empty tile $2EE.
; HOW: Leaves the tile at $0010 and goes on in C1:192F.
; WAITS: no.
; Entry: X is the place in video memory, Y how many words. Exit: nothing.
    %at($C1191F, $C118F7)
BattleGfxFillMapTile2EE:
    phx
    ldx.w #$02EE
    stx.b display_scratch_1
    plx
    bra BattleGfxFillMap

; @routine C1:1928 BattleGfxFillMapTile1EEByScratch
; WHAT IT DOES: The same as C1:17A5, by way of C1:192F. Nothing is known to call it.
; HOW: Leaves the tile at $0010 and runs on into C1:192F.
; WAITS: no.
; Entry: X is the place in video memory, Y how many words. Exit: nothing.
    %at($C11928, $C11900)
BattleGfxFillMapTile1EEByScratch:
    phx
    ldx.w #$01EE
    stx.b display_scratch_1
    plx

; @routine C1:192F BattleGfxFillMap
; WHAT IT DOES: Fills part of a tilemap in video memory with the tile word at $0010.
; HOW: Word by word, with the screen off.
; WAITS: no.
; Entry: X is the place in video memory, Y how many words. Exit: nothing.
    %at($C1192F, $C11907)
BattleGfxFillMap:
    phb
    lda.b #$00
    pha
    plb
    stx.w VMADDL
    rep #$20
    lda.b display_scratch_1
.L1:
    sta.w VMDATAL
    dey
    bne .L1
    tdc
    sep #$20
    plb
    rts

; @routine C1:1946 BattleGfxClearVideoMemory
; WHAT IT DOES: Clears part of video memory.
; HOW: DMA from a zero word in ROM, just behind the routine, that is sent over and over.
; WAITS: no.
; Entry: X is how many bytes, Y the place in video memory. Exit: nothing.
    %at($C11946, $C1191E)
BattleGfxClearVideoMemory:
    phb
    lda.b #$00
    pha
    plb
    sty.w VMADDL
    stx.w DAS7L
    ldx.w #ver($196D,$1945)
    stx.w A1T7L
    lda.b #$09
    sta.w DMAP7
    lda.b #$18
    sta.w BBAD7
    lda.b #$C1
    sta.w A1B7
    lda.b #$80
    sta.w MDMAEN
    plb
    rts

; @routine C1:196F BattleGfxSendWaitingPiece
; WHAT IT DOES: The interrupt's half of a long transfer: sends the piece that waits.
; HOW: $8000 says that there is one; clearing it lets C1:198D go on with the next.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C1196F, $C11947)
BattleGfxSendWaitingPiece:
    lda.w video_piece_waiting
    beq .L1
    ldx.w video_piece_bytes
    stx.b battle_nmi_scratch_6
    ldx.w video_piece_from
    ldy.w video_piece_vram
    lda.w video_piece_bank
    jsr.w BattleGfxSendToVideo
    stz.w video_piece_waiting
.L1:
    rts

; @routine C1:1989 BattleGfxSendInPiecesFar
; WHAT IT DOES: Sends a block to video memory over several frames, for callers in other
; banks.
; HOW: Calls C1:198D.
; WAITS: for frames, as C1:198D does.
; Entry: as C1:198D. Exit: nothing.
    %at($C11989, $C11961)
BattleGfxSendInPiecesFar:
    jsr.w BattleGfxSendInPieces
    rtl

; @routine C1:198D BattleGfxSendInPieces
; WHAT IT DOES: Sends a block to video memory while the battle stays on the screen, 1024
; bytes in each vertical blank.
; HOW: Waits for its turn, then sets out one piece after another at $8001 (source), $8004
; (place in video memory) and $8006 (length) and lets the interrupt send it. $8008 is what
; is left, $800A is raised with the last piece. A length of 0 is not caught: it would send
; a whole bank.
; WAITS: runs a frame step for each piece, and before that while another block is on its
; way.
; Entry: the source's bank in the low byte of A, its address in X, the place in video
; memory in Y, the length in bytes at $0010. Exit: 1.
    %at($C1198D, $C11965)
BattleGfxSendInPieces:
    phx
    phy
    pha
    ldx.b display_scratch_1
    phx
.L1:
    lda.w video_piece_waiting
    beq .L2
    jsr.w BattleGfxFrameStep
    bra .L1
.L2:
    plx
    stx.w video_bytes_left
    pla
    sta.w video_piece_bank
    ply
    sty.w video_piece_vram
    plx
    stx.w video_piece_from
    stz.w video_last_piece
.L3:
    rep #$20
    lda.w video_bytes_left
    cmp.w #$0400
    beq .L4
    bcc .L4
    lda.w #$0400
    sta.w video_piece_bytes
    bra .L5
.L4:
    sta.w video_piece_bytes
    inc.w video_last_piece
.L5:
    tdc
    sep #$20
    inc.w video_piece_waiting
.L6:
    jsr.w BattleGfxFrameStep
    lda.w video_piece_waiting
    bne .L6
    rep #$20
    lda.w video_piece_from
    clc
    adc.w #$0400
    sta.w video_piece_from
    lda.w video_piece_vram
    clc
    adc.w #$0200
    sta.w video_piece_vram
    lda.w video_bytes_left
    sec
    sbc.w #$0400
    sta.w video_bytes_left
    tdc
    sep #$20
    lda.w video_last_piece
    beq .L3
    rts

; @routine C1:1A2B BattleGfxSendToVideo
; WHAT IT DOES: Sends a block to video memory at once.
; HOW: DMA on channel 7. Only for the vertical blank, or with the screen off.
; WAITS: no.
; Entry: the source's bank in A, its address in X, the place in video memory in Y, the
; length in bytes at $0036. Exit: nothing.
    %at($C11A2B, $C11A03)
BattleGfxSendToVideo:
    phb
    pha
    lda.b #$00
    pha
    plb
    pla
    sty.w VMADDL
    stx.w A1T7L
    sta.w A1B7
    lda.b #$01
    sta.w DMAP7
    lda.b #$18
    sta.w BBAD7
    ldx.b battle_nmi_scratch_6
    stx.w DAS7L
    lda.b #$80
    sta.w MDMAEN
    plb
    rts

; @routine C1:1A51 BattleGfxSendHalfRows
; WHAT IT DOES: Sends a picture 16 tiles wide and 16 high to a quarter of a tilemap.
; HOW: Sixteen rows of 32 bytes by DMA, one below the other. The source runs on by itself,
; and only the low byte of the length is set again: the DMA before left the high one 0.
; $0038 counts the rows.
; WAITS: no.
; Entry: the source's bank in A, its address in X, the place in video memory at $0036.
; Exit: 0.
    %at($C11A51, $C11A29)
BattleGfxSendHalfRows:
    phb
    pha
    lda.b #$00
    pha
    plb
    pla
    stx.w A1T7L
    sta.w A1B7
    lda.b #$01
    sta.w DMAP7
    lda.b #$18
    sta.w BBAD7
    rep #$20
    sep #$10
    ldy.b #$20
    ldx.b #$80
    lda.w #$0010
    sta.b battle_nmi_scratch_7
    lda.b battle_nmi_scratch_6
.L1:
    sta.w VMADDL
    sty.w DAS7L
    stx.w MDMAEN
    clc
    adc.w #$0020
    dec.b battle_nmi_scratch_7
    bne .L1
    tdc
    sep #$20
    rep #$10
    plb
    rts
