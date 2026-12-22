; Turning ordinary tiles and maps into mode 7 ones, for the march's ground and the shrinking picture.

; @routine F0:61FF CutsceneGroundLoad
; WHAT IT DOES: Builds the march's ground, a mode 7 picture, and puts it in video memory.
; HOW: Three blocks of 64 tiles from the field's map graphics are laid one after another at $7F:9800. The
; picture is made in two halves, 128 tiles each and the same map in both, and each is sent as 16 KB.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %cut_at($F061FF, $F061AA)
CutsceneGroundLoad:
    jsr.w CutsceneMarchGraphics
    rep #$21
    lda.l map_graphics_offsets+102
    adc.w #$DB00
    sta.b cutscene_source
    sep #$20
    lda.l map_graphics_offsets+104
    adc.b #$DF
    sta.b cutscene_source+2
    ldy.w #$9800
    sty.b cutscene_target
    lda.b #$7F
    sta.b cutscene_scratch_4
    ldy.w #$0800
    sty.b cutscene_scratch_5
    jsr.w CutsceneCopyWords
    rep #$21
    lda.l map_graphics_offsets+93
    adc.w #$E300
    sta.b cutscene_source
    sep #$20
    lda.l map_graphics_offsets+95
    adc.b #$DF
    sta.b cutscene_source+2
    ldy.w #$A000
    sty.b cutscene_target
    lda.b #$7F
    sta.b cutscene_scratch_4
    ldy.w #$0800
    sty.b cutscene_scratch_5
    jsr.w CutsceneCopyWords
    rep #$21
    lda.l map_graphics_offsets+96
    adc.w #$DB00
    sta.b cutscene_source
    sep #$20
    lda.l map_graphics_offsets+98
    adc.b #$DF
    sta.b cutscene_source+2
    ldy.w #$A800
    sty.b cutscene_target
    lda.b #$7F
    sta.b cutscene_scratch_4
    ldy.w #$0800
    sty.b cutscene_scratch_5
    jsr.w CutsceneCopyWords
    stz.b ground_tile_number
    stz.b ground_tile_number+1
    lda.b #$80
    sta.b cutscene_scratch_4
    ldx.w #$9800
    lda.b #$7F
    jsr.w CutsceneGroundTiles
    jsr.w CutsceneGroundLayMap
    ldy.w #$B800
    sty.b cutscene_source
    lda.b #$7F
    sta.b cutscene_source+2
    stz.b cutscene_scratch_4
    stz.b cutscene_scratch_4+1
    ldy.w #$4000
    sty.b cutscene_target
    ldy.w #$0000
    jsr.w CutsceneVideoCopy
    ldx.w #$0080
    stx.b ground_tile_number
    lda.b #$80
    sta.b cutscene_scratch_4
    ldx.w #$A800
    lda.b #$7F
    jsr.w CutsceneGroundTiles
    jsr.w CutsceneGroundLayMap
    ldy.w #$B800
    sty.b cutscene_source
    lda.b #$7F
    sta.b cutscene_source+2
    stz.b cutscene_scratch_4
    stz.b cutscene_scratch_4+1
    ldy.w #$4000
    sty.b cutscene_target
    ldy.w #$2000
    jsr.w CutsceneVideoCopy
    rts

; @routine F0:62CC CutsceneCopyWords
; WHAT IT DOES: Copies a block of memory.
; HOW: Word by word from the pointer at $E7 to the one at $EB, as many bytes as $EF says. The number has to
; be even and not 0.
; WAITS: no.
; Entry: $E7, $EB and $EF. Exit: nothing.
    %cut_at($F062CC, $F06277)
CutsceneCopyWords:
    rep #$20
    ldy.b zero_word
.L1:
    lda.b [cutscene_source],y
    sta.b [cutscene_target],y
    iny
    iny
    cpy.b cutscene_scratch_5
    bne .L1
    sep #$20
    rts

; @routine F0:62DD CutsceneGroundLayMap
; WHAT IT DOES: Lays the ground's map: eight pieces of 32 by 32 tiles, four across and two down.
; HOW: A table tells for each piece where in the unpacked maps it comes from and where it goes.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %cut_at($F062DD, $F06288)
CutsceneGroundLayMap:
    tdc
    tax
.L1:
    rep #$20
    lda.w ground_map_pieces,x
    tay
    inx
    inx
    lda.w ground_map_pieces,x
    sta.b cutscene_source
    inx
    inx
    sep #$20
    phx
    jsr.w CutsceneGroundLayPiece
    plx
    cpx.w #$0020
    bne .L1
    rts

; @routine F0:631B CutsceneGroundLayPiece
; WHAT IT DOES: Lays one piece of the ground's map, 32 by 32 tiles.
; HOW: The tile numbers go to every other byte, and each row starts a whole map row after the last.
; WAITS: no.
; Entry: where the piece starts, counted from $7F:0BC0; where it goes, counted from $7F:B800, in $E7.
; Exit: nothing.
    %cut_at($F0631B, $F062C6)
CutsceneGroundLayPiece:
    phb
    lda.b #$7F
    pha
    plb
    lda.b #$20
    sta.b cutscene_scratch_1
.L1:
    lda.b #$20
    sta.b cutscene_scratch_1+1
    ldx.b cutscene_source
.L2:
    lda.w march_ground_maps,y
    sta.w mode7_picture_words,x
    iny
    inx
    inx
    dec.b cutscene_scratch_1+1
    bne .L2
    rep #$21
    lda.b cutscene_source
    adc.w #$0100
    sta.b cutscene_source
    sep #$20
    dec.b cutscene_scratch_1
    bne .L1
    plb
    rts

; @routine F0:6348 CutsceneGroundTiles
; WHAT IT DOES: Turns tiles of 16 colours into mode 7 tiles, a byte to a dot, with a row of colours each.
; HOW: A table gives every tile its row of colours, which goes into bits 4 and 5 of each dot; colour 0
; stays 0, the see-through one. The dots go to every other byte of the picture words.
; WAITS: no.
; Entry: the bank and address of the tiles; the first tile's place in the table in $E4, the number of tiles
; in $ED. Exit: nothing.
    %cut_at($F06348, $F062F3)
CutsceneGroundTiles:
    sta.b cutscene_source+2
    stx.b cutscene_source
    phb
    lda.b #$7F
    pha
    plb
    tdc
    tax
.L1:
    lda.b #$08
    sta.b cutscene_pieces_left
.L2:
    rep #$20
    ldy.w #$0010
    lda.b [cutscene_source]
    sta.b cutscene_scratch_6
    lda.b [cutscene_source],y
    sta.b cutscene_scratch_5
    tdc
    sep #$20
    ldy.w #$0008
.L3:
    tdc
    asl.b cutscene_scratch_5+1
    rol a
    asl.b cutscene_scratch_5
    rol a
    asl.b cutscene_scratch_6+1
    rol a
    asl.b cutscene_scratch_6
    rol a
    and.b #$0F
    beq .L4
    sta.b cutscene_scratch_1
    phx
    ldx.b ground_tile_number
if !JP == 0
    lda.l ground_tile_colours,x
else
    lda.l ground_tile_colours_jp,x
endif
    plx
    asl a
    asl a
    asl a
    asl a
    and.b #$30
    ora.b cutscene_scratch_1
.L4:
    sta.w mode7_picture_words+1,x
    inx
    inx
    dey
    bne .L3
    ldy.b cutscene_source
    iny
    iny
    sty.b cutscene_source
    dec.b cutscene_pieces_left
    bne .L2
    rep #$20
    inc.b ground_tile_number
    lda.b cutscene_source
    clc
    adc.w #$0010
    sta.b cutscene_source
    tdc
    sep #$20
    dec.b cutscene_scratch_4
    bne .L1
    plb
    rts

; @routine F0:6BE5 CutsceneShrinkLoad
; WHAT IT DOES: Builds the shrinking picture and puts it in video memory.
; HOW: Unpacks tiles and map from D9:4E96 to $7F:0000, takes the first 62 tiles aside, turns 64 into mode 7
; tiles (the last two are whatever follows), lays the map over them and sends 8 KB.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %cut_at($F06BE5, $F06B71)
CutsceneShrinkLoad:
    ldy.w #$4E96
    sty.b cutscene_unpack_from
    lda.b #$D9
    sta.b cutscene_unpack_from+2
    ldy.w #$0000
    sty.b cutscene_unpack_to
    lda.b #$7F
    sta.b cutscene_unpack_to+2
    jsl BattleGfxUnpack
    ldy.w #$0000
    sty.b cutscene_source
    lda.b #$7F
    sta.b cutscene_source+2
    ldy.w #$9800
    sty.b cutscene_target
    lda.b #$7F
    sta.b cutscene_scratch_4
    ldy.w #$07C0
    sty.b cutscene_scratch_5
    jsr.w CutsceneCopyWords
    lda.b #$40
    sta.b cutscene_scratch_4
    ldx.w #$9800
    lda.b #$7F
    jsr.w CutsceneShrinkTiles
    jsr.w CutsceneShrinkLayMap
    ldy.w #$B800
    sty.b cutscene_source
    lda.b #$7F
    sta.b cutscene_source+2
    stz.b cutscene_scratch_4
    stz.b cutscene_scratch_4+1
    ldy.w #$2000
    sty.b cutscene_target
    ldy.w #$0000
    jsr.w CutsceneVideoCopy
    rts

; @routine F0:6C3D CutsceneShrinkLayMap
; WHAT IT DOES: Lays the shrinking picture's map: 32 tiles across and 10 down, in the upper left corner.
; HOW: Sets the tile numbers of 32 whole rows to 0 first. The map lies behind the tiles, at $7F:07C0.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %cut_at($F06C3D, $F06BC9)
CutsceneShrinkLayMap:
    phb
    lda.b #$7F
    pha
    plb
    tdc
    tax
.L1:
    sta.w mode7_picture_words,x
    inx
    inx
    cpx.w #$2000
    bne .L1
    tdc
    tay
    sty.b cutscene_source
    lda.b #$0A
    sta.b cutscene_scratch_1
.L2:
    lda.b #$20
    sta.b cutscene_scratch_1+1
    ldx.b cutscene_source
.L3:
    lda.w shrink_picture_map,y
    sta.w mode7_picture_words,x
    iny
    inx
    inx
    dec.b cutscene_scratch_1+1
    bne .L3
    rep #$21
    lda.b cutscene_source
    adc.w #$0100
    sta.b cutscene_source
    sep #$20
    dec.b cutscene_scratch_1
    bne .L2
    plb
    rts

; @routine F0:6C7A CutsceneShrinkTiles
; WHAT IT DOES: Turns tiles of 16 colours into mode 7 tiles, a byte to a dot.
; HOW: As for the ground, but all tiles use the first row of colours.
; WAITS: no.
; Entry: the bank and address of the tiles; the number of tiles in $ED. Exit: nothing.
    %cut_at($F06C7A, $F06C06)
CutsceneShrinkTiles:
    sta.b cutscene_source+2
    stx.b cutscene_source
    phb
    lda.b #$7F
    pha
    plb
    tdc
    tax
.L1:
    lda.b #$08
    sta.b cutscene_pieces_left
.L2:
    rep #$20
    ldy.w #$0010
    lda.b [cutscene_source]
    sta.b cutscene_scratch_6
    lda.b [cutscene_source],y
    sta.b cutscene_scratch_5
    tdc
    sep #$20
    ldy.w #$0008
.L3:
    tdc
    asl.b cutscene_scratch_5+1
    rol a
    asl.b cutscene_scratch_5
    rol a
    asl.b cutscene_scratch_6+1
    rol a
    asl.b cutscene_scratch_6
    rol a
    and.b #$0F
    beq .L4
.L4:
    sta.w mode7_picture_words+1,x
    inx
    inx
    dey
    bne .L3
    ldy.b cutscene_source
    iny
    iny
    sty.b cutscene_source
    dec.b cutscene_pieces_left
    bne .L2
    rep #$20
    lda.b cutscene_source
    clc
    adc.w #$0010
    sta.b cutscene_source
    tdc
    sep #$20
    dec.b cutscene_scratch_4
    bne .L1
    plb
    rts
