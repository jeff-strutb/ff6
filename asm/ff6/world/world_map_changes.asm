; What events have changed on the world map: pieces of the map, and colours.

; @routine EE:942F WorldApplyMapChanges
; WHAT IT DOES: Puts the changes that the story has made to the world into the freshly unpacked
; map.
; HOW: The table of three-byte pointers at EEB260 gives, for the world at $1F64, a list of pairs:
; an event bit, counted from $1E80, and the offset of a piece of map. The list ends where the next
; world's begins. Each piece whose bit is set is laid over the map, 256 tiles a row. The offsets
; of both worlds count from the first world's list. The top bit of an event number is ignored.
; WAITS: no.
; Entry: the map at $7F:0000, the world, 0 or 1, in $1F64. Exit: nothing.
    %at($EE942F, $EE9429)
WorldApplyMapChanges:
    phb
    php
    sep #$30
    lda.l bank0(map_number_with_flags)
    asl a
    clc
    adc.l bank0(map_number_with_flags)
    tax
    lda.l world_map_change_lists,x
    sta.b world_scratch_long_1
    lda.l world_map_change_lists+1,x
    sta.b world_scratch_long_1+1
    lda.l world_map_change_lists+2,x
    sta.b world_scratch_long_1+2
    pha
    plb
    rep #$30
    lda.l world_map_change_lists+3,x
    sec
    sbc.l world_map_change_lists,x
    sta.b world_loop_count_1
    ldy.w #$0000
.L1:
    rep #$20
    lda.b [world_scratch_long_1],y
    iny
    iny
    sta.b world_scratch_2
    and.w #$0007
    tax
    lda.l world_bit_masks,x
    sta.b world_scratch_3
    lda.b world_scratch_2
    and.w #$7FFF
    lsr a
    lsr a
    lsr a
    tax
    sep #$20
    lda.l bank0(event_flags),x
    and.b world_scratch_3
    beq .L4
    phy
    rep #$21
    lda.b [world_scratch_long_1],y
    adc.l world_map_change_lists
    tay
    lda.w world_direct_page,y
    tax
    sep #$20
    lda.w world_direct_page+2,y
    lsr a
    lsr a
    lsr a
    lsr a
    sta.b world_loop_count_2
    lda.w world_direct_page+2,y
    and.b #$0F
    sta.b world_loop_count_2+1
    sep #$20
.L2:
    lda.b world_loop_count_2
    sta.b world_scratch_4
    stx.b world_scratch_5
.L3:
    lda.w world_direct_page+3,y
    sta.l world_map,x
    iny
    inx
    dec.b world_scratch_4
    bne .L3
    rep #$21
    lda.b world_scratch_5
    adc.w #$0100
    tax
    sep #$20
    dec.b world_loop_count_2+1
    bne .L2
    ply
.L4:
    iny
    iny
    cpy.b world_loop_count_1
    bne .L1
    plp
    plb
    rts

; @routine EE:9AF1 WorldApplyColourChange
; WHAT IT DOES: In the first world, once event bit $9E is set, gives three colours of a sprite
; palette the value of a fourth, so that what they draw can no longer be told apart.
; HOW: If $1F64 is 0 and bit 6 of $1E93 is set, colour 1 of sprite palette 5 at $7E:E1A2 goes over
; colours 6, 7 and 8.
; WAITS: no.
; Entry: the palettes at $7E:E000. Exit: nothing.
    %at($EE9AF1, $EE9AE8)
WorldApplyColourChange:
    php
    sep #$20
    lda.w map_number_with_flags
    bne .L1
    lda.w event_flags+19
    bit.b #$40
    beq .L1
    rep #$20
    lda.l world_sprite_colors+162
    sta.l world_sprite_colors+172
    sta.l world_sprite_colors+174
    sta.l world_sprite_colors+176
.L1:
    plp
    rts
