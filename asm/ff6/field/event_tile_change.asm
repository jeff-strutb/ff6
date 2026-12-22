; Event commands that change the map's tiles, and the one that says where the way back leads.

; @routine C0:AC0B EventSetParentMap
; WHAT IT DOES: Event command $6C: sets the map, position and facing that an exit
; marked "back to where the party came from" leads to.
; HOW: Six bytes: the command, the map word, the position word, the facing.
; WAITS: no.
; Entry: acc, whose high byte goes on; the command's operands at $EB.
; Exit: what the event loop hands back.
    %at($C0AC0B, $C0AB40)
EventSetParentMap:
    ldy.b event_parameters
    sty.w parent_map
    ldy.b event_parameters+2
    sty.w parent_map_place
    lda.b event_parameters+4
    sta.w parent_map_facing
    lda.b #$06
    jmp.w EventNextCommand

; @routine C0:AC1F EventShowTileChanges
; WHAT IT DOES: Event command $75: shows the tile changes that were made out of sight.
; HOW: Each layer waiting at step 5 goes on to step 4, from which the field loop
; draws it. The event stops here for this frame; the next command waits until the
; layers are drawn.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C0AC1F, $C0AB54)
EventShowTileChanges:
    lda.w layer1_redraw_stage
    cmp.b #$05
    bne .L1
    dec a
    sta.w layer1_redraw_stage
.L1:
    lda.w layer2_redraw_stage
    cmp.b #$05
    bne .L2
    dec a
    sta.w layer2_redraw_stage
.L2:
    lda.w layer3_redraw_stage
    cmp.b #$05
    bne .L3
    dec a
    sta.w layer3_redraw_stage
.L3:
    lda.b #$01
    jmp.w EventPassCommand

; @routine C0:AC45 EventChangeTilesNow
; WHAT IT DOES: Event command $73: changes a block of the map's tiles and has it drawn at once.
; HOW: Sets the layer's redraw step to 4 first, so that the common part leaves it so.
; WAITS: no.
; Entry: the command's operands at $EB. Exit: as EventChangeTiles.
    %at($C0AC45, $C0AB7A)
EventChangeTilesNow:
    lda.b event_parameters+1
    and.b #$C0
    bne .L1
    lda.b #$04
    sta.w layer1_redraw_stage
    bra EventChangeTiles
.L1:
    cmp.b #$40
    bne .L2
    lda.b #$04
    sta.w layer2_redraw_stage
    bra EventChangeTiles
.L2:
    lda.b #$04
    sta.w layer3_redraw_stage

; @routine C0:AC62 EventChangeTiles
; WHAT IT DOES: Event command $74: changes a block of the map's tiles; it is drawn when
; command $75 says so (or at once, when it came by way of $73).
; HOW: The command is five bytes (column, row with the layer in its top bits, width,
; height) with width times height tiles behind it. The pointer at $8C is set to the
; width, the script moves on past the tiles, and the copier gets the layer as the
; offset of its map, $4000 for each, in $2A. The multiplier's answer is read after two
; nops, just in time.
; WAITS: no.
; Entry: the command's operands at $EB.
; Exit: what the copier hands back; the event stops for this frame.
    %at($C0AC62, $C0AB97)
EventChangeTiles:
    lda.b event_parameters+1
    and.b #$C0
    bne .L1
    lda.w layer1_redraw_stage
    cmp.b #$04
    beq .L3
    lda.b #$05
    sta.w layer1_redraw_stage
    bra .L3
.L1:
    cmp.b #$40
    bne .L2
    lda.w layer2_redraw_stage
    cmp.b #$04
    beq .L3
    lda.b #$05
    sta.w layer2_redraw_stage
    bra .L3
.L2:
    lda.w layer3_redraw_stage
    cmp.b #$04
    beq .L3
    lda.b #$05
    sta.w layer3_redraw_stage
.L3:
    lda.b event_parameters
    sta.b tile_block_x
    lda.b event_parameters+1
    and.b #$3F
    sta.b tile_block_y
    rep #$21
    lda.b event_pointer
    adc.w #$0003
    sta.b tile_block_data
    sep #$20
    lda.b event_pointer+2
    adc.b #$00
    sta.b tile_block_data+2
    lda.b event_parameters+2
    sta.w WRMPYA
    lda.b event_parameters+3
    sta.w WRMPYB
    nop
    nop
    rep #$21
    lda.w RDMPYL
    adc.w #$0002
    adc.b tile_block_data
    sta.b event_pointer
    sep #$20
    lda.b tile_block_data+2
    adc.b #$00
    sta.b event_pointer+2
    tdc
    lda.b event_parameters+1
    and.b #$C0
    bne .L4
    ldx.w #$0000
    stx.b field_scratch_pointer
    jmp.w MapPutTileBlock
.L4:
    bmi .L5
    ldx.w #$4000
    stx.b field_scratch_pointer
    jmp.w MapPutTileBlock
.L5:
    ldx.w #$8000
    stx.b field_scratch_pointer
    jmp.w MapPutTileBlock
