; What the battle sends to video memory, sprite memory and palettes in the vertical blank.

; @routine C1:0469 BattleGfxSendScreenRows
; WHAT IT DOES: Sends one of the ready made screen maps to video memory, one row of 32
; tiles a frame.
; HOW: $64B8 is the map's number, 0 for none; $64B9 counts the eight frames. The row
; comes from the frame counter at $0098, so the eight may start anywhere.
; WAITS: no.
; Entry: the high byte of A, always 0, goes into the index. Exit: the last value used.
    %at($C10469, $C10469)
BattleGfxSendScreenRows:
    lda.w ready_map_asked
    beq .L2
    lda.w ready_map_rows_left
    bne .L1
    lda.b #$08
    sta.w ready_map_rows_left
.L1:
    lda.b battle_frame_count
    and.b #$07
    asl a
    tax
    rep #$20
    lda.l ready_map_row_vram,x
    sta.l VMADDL
    phx
    lda.w ready_map_asked
    and.w #$00FF
    asl a
    tax
    lda.l ready_map_addresses,x
    plx
    clc
    adc.l map_row_offsets,x
    sta.l A1T7L
    lda.w #$0040
    sta.l DAS7L
    tdc
    sep #$20
    lda.b #$7E
    sta.l A1B7
    lda.b #$01
    sta.l DMAP7
    lda.b #$18
    sta.l BBAD7
    lda.b #$80
    sta.l MDMAEN
    dec.w ready_map_rows_left
    bne .L2
    stz.w ready_map_asked
.L2:
    rts

; @routine C1:04CA BattleGfxSendWindowRows
; WHAT IT DOES: Sends a drawn menu window to video memory, one row of 32 tiles a frame.
; HOW: $7BBB asks for it and is cleared after the eighth row, which is what everybody
; who draws a window looks at. $7BBE is the place in video memory, $7BC0 the one in work
; RAM, and the row again comes from the frame counter.
; WAITS: no.
; Entry: the high byte of A, always 0, goes into the index. Exit: the last value used.
    %at($C104CA, $C104CA)
BattleGfxSendWindowRows:
    lda.w window_send_asked
    beq .L2
    inc.w window_row_sent
    lda.w window_rows_left
    bne .L1
    lda.b #$08
    sta.w window_rows_left
.L1:
    lda.b battle_frame_count
    and.b #$07
    asl a
    tax
    rep #$20
    lda.w window_send_vram
    clc
    adc.l window_row_vram_steps,x
    tay
    lda.w window_send_from
    clc
    adc.l map_row_offsets,x
    tax
    lda.w #$0040
    sta.b battle_nmi_scratch_6
    tdc
    sep #$20
    lda.b #$7E
    jsr.w BattleGfxSendToVideo
    dec.w window_rows_left
    bne .L2
    stz.w window_send_asked
.L2:
    rts

; @routine C1:05A1 BattleGfxSendAnimationPicture
; WHAT IT DOES: Sends the next picture of a spell or attack animation to video memory,
; as a map of 16 by 16 tiles, and sets the scrolling that puts it at its place. Two
; animations can run, one on each of two layers.
; HOW: $7B15 and $7B21 say that a layer has something new. $60A7 and $60A8 leave the
; map out and set the scrolling alone. The picture fills a quarter of its layer's screen
; map; $62C8 and $62C9 pick the quarter and go back to the first afterwards. The second
; layer's scrolling goes in only while it uses scroll table 5.
; WAITS: no.
; Entry: the high byte of A, always 0, goes into the index. Exit: the last value used.
    %at($C105A1, $C10589)
BattleGfxSendAnimationPicture:
    lda.w layer1_map_asked
    beq .L2
    stz.w layer1_map_asked
    lda.w animation_a_keep_map
    bne .L1
    lda.w animation_a_map_quarter
    asl a
    tax
    rep #$20
    lda.l animation_a_vram,x
    sta.b battle_nmi_scratch_6
    tdc
    sep #$20
    stz.w animation_a_map_quarter
    lda.w layer1_map_from+2
    ldx.w layer1_map_from
    jsr.w BattleGfxSendHalfRows
.L1:
    rep #$20
    lda.w layer1_middle_x
    sec
    sbc.w layer1_map_x
    sta.w animation_a_scroll_x
    lda.w layer1_middle_y
    sec
    sbc.w layer1_map_y
    sta.w animation_a_scroll_y
    tdc
    sep #$20
.L2:
    lda.w layer3_map_asked
    beq .L8
    stz.w layer3_map_asked
    lda.w animation_b_keep_map
    bne .L7
    lda.w animation_b_map_quarter
    beq .L5
    cmp.b #$01
    beq .L4
    cmp.b #$02
    beq .L3
    ldy.w #$5610
    bra .L6
.L3:
    ldy.w #$5600
    bra .L6
.L4:
    ldy.w #$5410
    bra .L6
.L5:
    ldy.w #$5400
.L6:
    stz.w animation_b_map_quarter
    lda.w layer3_map_from+2
    ldx.w layer3_map_from
    sty.b battle_nmi_scratch_6
    jsr.w BattleGfxSendHalfRows
.L7:
    lda.w scroll_table_choice+2
    and.b #$7F
    cmp.b #$05
    bne .L8
    rep #$20
    lda.w layer3_middle_x
    sec
    sbc.w layer3_map_x
    sta.w scroll_table_c
    lda.w layer3_middle_y
    sec
    sbc.w layer3_map_y
    sta.w scroll_table_c+2
    tdc
    sep #$20
.L8:
    rts

; @routine C1:0640 BattleGfxSendTileStrip
; WHAT IT DOES: Sends 128 bytes from $60B3 to video memory when that was asked for.
; HOW: $6316 asks, $6317 is the place in video memory.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C10640, $C10628)
BattleGfxSendTileStrip:
    lda.w tile_strip_asked
    beq .L1
    stz.w tile_strip_asked
    ldx.w #$0080
    stx.b battle_nmi_scratch_6
    ldx.w #ver($60B3,$6083)
    lda.b #$7E
    ldy.w tile_strip_vram
    jmp.w BattleGfxSendToVideo
.L1:
    rts

; @routine C1:09DE BattleGfxSendFigureQuarter
; WHAT IT DOES: Sends a quarter of a tile block, twice 128 bytes, to video memory.
; HOW: The quarter picks its two sources and two places from the words at C2:D2C4. The
; channel's bank and mode are set by the caller.
; WAITS: no.
; Entry: the quarter, 0 to 3, in the low byte of A. Exit: $80.
    %at($C109DE, $C109C1)
BattleGfxSendFigureQuarter:
    asl a
    tax
    rep #$20
    lda.l tile_quarter_from_a,x
    sta.w A1T7L
    lda.l tile_quarter_vram_a,x
    sta.w VMADDL
    ldy.w #$0080
    sty.w DAS7L
    lda.w #$0080
    sta.w MDMAEN
    lda.l tile_quarter_from_b,x
    sta.w A1T7L
    lda.l tile_quarter_vram_b,x
    sta.w VMADDL
    sty.w DAS7L
    lda.w #$0080
    sep #$20
    sta.w MDMAEN
    rts

; @routine C1:0A16 BattleGfxSendFrame
; WHAT IT DOES: The transfers every frame starts with: screen off, the sprites, all 256
; colours, and this frame's share of the party's and the text's tiles.
; HOW: The sprite list at $0300; the colours in three pieces, $7E00 (80), $EC11 (48) and
; $7F00 (128). Unless $62BD says no, one of 32 pieces of 128 bytes of bank $7F goes by
; the frame counter, with a quarter of a tile block; $7BAD can ask for a second quarter
; at once. Then 64 bytes from $5FED, and last, when $64BB asks, four pieces of a picture
; in bank $D8.
; WAITS: no.
; Entry: nothing. Exit: 0.
    %at($C10A16, $C109F9)
BattleGfxSendFrame:
    tdc
    pha
    plb
    sta.w HDMAEN
    sta.w A1B7
    sta.w DASB7
    tay
    lda.w STAT78
    lda.b #$80
    sta.w INIDISP
    sty.w OAMADDL
    ldx.w #$0400
    stx.w DMAP7
    ldx.w #$0300
    stx.w A1T7L
    ldx.w #$0220
    stx.w DAS7L
    lda.b #$80
    sta.w MDMAEN
    tdc
    sta.w CGADD
    ldx.w #$2202
    stx.w DMAP7
    ldx.w #ver($7E00,$7DD0)
    stx.w A1T7L
    lda.b #$7E
    sta.w A1B7
    ldx.w #$00A0
    stx.w DAS7L
    lda.b #$80
    sta.w MDMAEN
    ldx.w #ver($EC11,$EBE1)
    stx.w A1T7L
    lda.b #$7E
    sta.w A1B7
    ldx.w #$0060
    stx.w DAS7L
    lda.b #$80
    sta.w MDMAEN
    ldx.w #ver($7F00,$7ED0)
    stx.w A1T7L
    lda.b #$7E
    sta.w A1B7
    ldx.w #$0100
    stx.w DAS7L
    lda.b #$80
    sta.w MDMAEN
    lda.b #$01
    sta.w DMAP7
    lda.b #$18
    sta.w BBAD7
    lda.l figure_transfers_off
    bne .L2
    lda.b battle_frame_count
    and.b #$1F
    asl a
    tax
    rep #$20
    lda.w #$0080
    sta.w DAS7L
    lda.l figure_piece_vram,x
    sta.w VMADDL
    lda.l figure_piece_from,x
    sta.w A1T7L
    tdc
    sep #$20
    lda.b #$7F
    sta.w A1B7
    lda.b #$80
    sta.w MDMAEN
    lda.b battle_frame_count
    and.b #$03
    sta.b battle_nmi_scratch_6
    jsr.w BattleGfxSendFigureQuarter
    lda.l picture_parts_asked
    bne .L2
    lda.l tile_quarter_asked
    bmi .L2
    cmp.b battle_nmi_scratch_6
    beq .L1
    jsr.w BattleGfxSendFigureQuarter
.L1:
    lda.b #$FF
    sta.l tile_quarter_asked
.L2:
    ldx.w #$0040
    stx.w DAS7L
    ldx.w #ver($5FED,$5FBD)
    stx.w A1T7L
    ldx.w #$4020
    stx.w VMADDL
    lda.b #$7E
    sta.w A1B7
    lda.b #$80
    sta.w MDMAEN
    lda.l picture_parts_asked
    beq .L3
    lda.b #$D8
    sta.w A1B7
    rep #$20
    ldy.w #$0080
    ldx.w #$0080
    lda.l picture_parts_from
    sta.w A1T7L
    lda.l picture_parts_vram
    sta.w VMADDL
    sty.w DAS7L
    stx.w MDMAEN
    lda.l picture_parts_from+2
    sta.w A1T7L
    lda.l picture_parts_vram+2
    sta.w VMADDL
    sty.w DAS7L
    stx.w MDMAEN
    lda.l picture_parts_from+4
    sta.w A1T7L
    lda.l picture_parts_vram+4
    sta.w VMADDL
    sty.w DAS7L
    stx.w MDMAEN
    lda.l picture_parts_from+6
    sta.w A1T7L
    lda.l picture_parts_vram+6
    sta.w VMADDL
    sty.w DAS7L
    stx.w MDMAEN
    tdc
    sep #$20
    sta.l picture_parts_asked
.L3:
    rts
