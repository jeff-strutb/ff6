; Loading the cutscenes' shared graphics: unpacking them and sending them to video memory.

; @routine F0:78FA CutsceneTitleGraphics
; WHAT IT DOES: Loads all graphics and maps of the title scene, the first entry, into video memory.
; HOW: Unpacks the shared block, then sends its pieces one by one. Maps get a number added that sets
; their palette and first tile. The tiles for $3000 come straight from the ROM: the entry at DF:DAE1 is
; their distance from DF:DB00. The places in the unpacked block, and some sizes, are not the
; same in the two versions.
; WAITS: no.
; Entry: the screen is off. Exit: nothing.
    %cut_at($F078FA, $F07894)
CutsceneTitleGraphics:
    jsr.w CutsceneGraphicsUnpack
    ldy.w #$7930
    sty.b cutscene_source
    lda.b #$7F
    sta.b cutscene_source+2
    ldy.w #ver($0200,$01C0)
    sty.b cutscene_target
    ldy.w #$1400
    sty.b cutscene_scratch_4
    ldy.w #$1900
    jsr.w CutsceneVideoCopy
    ldy.w #ver($7B30,$7AF0)
    sty.b cutscene_source
    lda.b #$7F
    sta.b cutscene_source+2
    ldy.w #$06B0
    sty.b cutscene_target
    stz.b cutscene_scratch_4
    stz.b cutscene_scratch_4+1
    ldy.w #$2000
    jsr.w CutsceneVideoCopy
    ldy.w #ver($81E0,$81A0)
    sty.b cutscene_source
    lda.b #$7F
    sta.b cutscene_source+2
    ldy.w #ver($0200,$01C0)
    sty.b cutscene_target
    ldy.w #$0080
    sty.b cutscene_scratch_4
    ldy.w #$1100
    jsr.w CutsceneVideoCopy
    ldy.w #$1BC0
    sty.b cutscene_source
    lda.b #$7F
    sta.b cutscene_source+2
    ldy.w #$1800
    sty.b cutscene_target
    stz.b cutscene_scratch_4
    stz.b cutscene_scratch_4+1
    ldy.w #$0000
    jsr.w CutsceneVideoCopy
    ldy.w #$33C0
    sty.b cutscene_source
    lda.b #$7F
    sta.b cutscene_source+2
    ldy.w #$4200
    sty.b cutscene_target
    stz.b cutscene_scratch_4
    stz.b cutscene_scratch_4+1
    ldy.w #$4000
    jsr.w CutsceneVideoCopy
    tdc
    tax
    rep #$20
    lda.l map_graphics_offsets+225,x
    clc
    adc.w #$DB00
    sta.b cutscene_source
    inx
    inx
    sep #$20
    lda.l map_graphics_offsets+225,x
    adc.b #$DF
    sta.b cutscene_source+2
    ldy.w #$2000
    sty.b cutscene_target
    stz.b cutscene_scratch_4
    stz.b cutscene_scratch_4+1
    ldy.w #$3000
    jsr.w CutsceneVideoCopy
    ldy.w #ver($83E0,$8360)
    sty.b cutscene_source
    lda.b #$7F
    sta.b cutscene_source+2
    ldy.w #$0800
    sty.b cutscene_target
    stz.b cutscene_scratch_4
    stz.b cutscene_scratch_4+1
    ldy.w #$2800
    jsr.w CutsceneVideoCopy
    jsr.w CutsceneMapSidesFill
    ldy.w #ver($8BE0,$8B60)
    sty.b cutscene_source
    lda.b #$7F
    sta.b cutscene_source+2
    ldy.w #ver($0200,$0140)
    sty.b cutscene_target
    ldy.w #ver($0777,$0780)
    sty.b cutscene_scratch_4
    ldy.w #$0500
    jsr.w CutsceneVideoCopy
    ldy.w #ver($8DE0,$8CE0)
    sty.b cutscene_source
    lda.b #$7F
    sta.b cutscene_source+2
    ldy.w #ver($1110,$0C00)
    sty.b cutscene_target
    stz.b cutscene_scratch_4
    stz.b cutscene_scratch_4+1
    ldy.w #ver($6770,$6800)
    jsr.w CutsceneVideoCopy
    ldy.w #ver($9EF0,$98E0)
    sty.b cutscene_source
    lda.b #$7F
    sta.b cutscene_source+2
    ldy.w #ver($0FB8,$1160)
    sty.b cutscene_target
    ldy.w #$7000
    jsr.w CutsceneVideoCopy
    rts

; @routine F0:7A01 CutsceneGraphicsUnpack
; WHAT IT DOES: Unpacks the cutscenes' shared graphics from D8:F000 to $7F:0000.
; HOW: Hands the unpacker its two 24-bit pointers at $F3 and $F6.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %cut_at($F07A01, $F0799B)
CutsceneGraphicsUnpack:
    ldy.w #$F000
    sty.b cutscene_unpack_from
    lda.b #$D8
    sta.b cutscene_unpack_from+2
    ldy.w #$0000
    sty.b cutscene_unpack_to
    lda.b #$7F
    sta.b cutscene_unpack_to+2
    jsl BattleGfxUnpack
    rts

; @routine F0:7A18 CutsceneVideoCopy
; WHAT IT DOES: Copies a block to video memory, with a number added to each word.
; HOW: Word by word through the port. The size must be even and not 0.
; WAITS: no.
; Entry: Y is the place in video memory; $E7 the block's 24-bit address, $EB its size in bytes, $ED
; the number. Exit: nothing.
    %cut_at($F07A18, $F079B2)
CutsceneVideoCopy:
    rep #$20
    tya
    sta.l VMADDL
    tdc
    tay
.L1:
    lda.b [cutscene_source],y
    clc
    adc.b cutscene_scratch_4
    sta.l VMDATAL
    iny
    iny
    cpy.b cutscene_target
    bne .L1
    sep #$20
    rts

; @routine F0:7A33 CutsceneMapSidesFill
; WHAT IT DOES: Fills the second and the fourth screen of the first layer's map with one tile.
; HOW: At $0400 and $0C00 in video memory.
; WAITS: no.
; Entry: the screen is off. Exit: nothing.
    %cut_at($F07A33, $F079CD)
CutsceneMapSidesFill:
    rep #$20
    lda.w #$0400
    sta.l VMADDL
    jsr.w CutsceneMapScreenFill
    lda.w #$0C00
    sta.l VMADDL
    jsr.w CutsceneMapScreenFill
    sep #$20
    rts

; @routine F0:7A4C CutsceneMapScreenFill
; WHAT IT DOES: Fills one screen of a map, 32 by 32, with one tile.
; HOW: The same word $400 times; the word is not the same in the two versions.
; WAITS: no.
; Entry: the place in video memory is set. Exit: nothing.
    %cut_at($F07A4C, $F079E6)
CutsceneMapScreenFill:
    tdc
    tay
    lda.w #ver($0777,$0787)
.L1:
    sta.l VMDATAL
    iny
    cpy.w #$0400
    bne .L1
    rts

; @routine F0:7AA8 CutsceneMarchGraphics
; WHAT IT DOES: Loads the shared graphics that the march with the credits, the second entry, uses.
; HOW: Unpacks the shared block, keeps $400 bytes of it at $7F:B000 for later, and sends three pieces
; of tiles and a map to video memory. The map's first 17 rows are then filled over with one tile.
; WAITS: no.
; Entry: the screen is off. Exit: nothing.
    %cut_at($F07AA8, $F07A4A)
CutsceneMarchGraphics:
    jsr.w CutsceneGraphicsUnpack
    ldy.w #$0940
    sty.b cutscene_source
    lda.b #$7F
    sta.b cutscene_source+2
    ldy.w #$B000
    sty.b cutscene_target
    lda.b #$7F
    sta.b cutscene_scratch_4
    ldy.w #$0400
    sty.b cutscene_scratch_5
    jsr.w CutsceneCopyWords
    ldy.w #$0000
    sty.b cutscene_source
    lda.b #$7F
    sta.b cutscene_source+2
    ldy.w #$0940
    sty.b cutscene_target
    stz.b cutscene_scratch_4
    stz.b cutscene_scratch_4+1
    ldy.w #$6400
    jsr.w CutsceneVideoCopy
    ldy.w #$53C0
    sty.b cutscene_source
    lda.b #$7F
    sta.b cutscene_source+2
    ldy.w #$2200
    sty.b cutscene_target
    stz.b cutscene_scratch_4
    stz.b cutscene_scratch_4+1
    ldy.w #$4000
    jsr.w CutsceneVideoCopy
    ldy.w #$23C0
    sty.b cutscene_source
    lda.b #$7F
    sta.b cutscene_source+2
    ldy.w #$0800
    sty.b cutscene_target
    ldy.w #$2000
    sty.b cutscene_scratch_4
    ldy.w #$7C00
    jsr.w CutsceneVideoCopy
    jsr.w CutsceneMapTopFill
    ldy.w #$75C0
    sty.b cutscene_source
    lda.b #$7F
    sta.b cutscene_source+2
    ldy.w #$0370
    sty.b cutscene_target
    stz.b cutscene_scratch_4
    stz.b cutscene_scratch_4+1
    ldy.w #$7000
    jsr.w CutsceneVideoCopy
    rts

; @routine F0:7B2A CutsceneMapTopFill
; WHAT IT DOES: Fills the first 17 rows of the map at $7C00 with one tile.
; HOW: The word $3E87, $220 times, over what was just sent there.
; WAITS: no.
; Entry: the screen is off. Exit: nothing.
    %cut_at($F07B2A, $F07ACC)
CutsceneMapTopFill:
    rep #$20
    lda.w #$7C00
    sta.l VMADDL
    ldx.w #$0220
    lda.w #$3E87
.L1:
    sta.l VMDATAL
    dex
    bne .L1
    sep #$20
    rts
