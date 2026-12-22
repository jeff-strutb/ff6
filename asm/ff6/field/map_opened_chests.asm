; Showing the chests that were opened before as open when a map comes up.

; @routine C0:15D7 MapOpenEmptiedChests
; WHAT IT DOES: Swaps the closed chest tile for the open one wherever this
; map's treasure has already been taken.
; HOW: The map's treasures are a run of five-byte entries: the tile's place
; (x, y), then a word whose low nine bits number the treasure's bit at $1E40.
; Where the bit is set and layer 1 has tile $13, it becomes $12.
; WAITS: no.
; Entry: the map at $82, its layer 1 at $7F:0000. Exit: nothing.
    %at($C015D7, $C015D7)
MapOpenEmptiedChests:
    rep #$20
    lda.b map_number
    asl a
    tax
    lda.l map_chest_offsets+2,x
    sta.b field_scratch_3
    lda.l map_chest_offsets,x
    tax
    tdc
    sep #$20
    cpx.b field_scratch_3
    beq .L3
.L1:
    rep #$20
    lda.l map_chests,x
    sta.b field_scratch_pointer
    lda.l map_chests+1,x
    sta.b field_scratch_pointer+1
    phx
    lda.l map_chests+2,x
    and.w #$01FF
    lsr a
    lsr a
    lsr a
    tay
    lda.l map_chests+2,x
    and.w #$0007
    tax
    tdc
    sep #$20
    lda.w chest_flags,y
    and.l bit_table,x
    beq .L2
    ldx.b field_scratch_pointer
    lda.l layer1_layout,x
    cmp.b #$13
    bne .L2
    lda.b #$12
    sta.l layer1_layout,x
.L2:
    plx
    inx
    inx
    inx
    inx
    inx
    cpx.b field_scratch_3
    bne .L1
.L3:
    rts
