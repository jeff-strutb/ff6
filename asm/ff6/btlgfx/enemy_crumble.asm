; The enemy that is drawn from a battle background, and how it crumbles away.
; 
; Its picture is 16 by 16 tiles, $2000 bytes at $7E:AE3F, shown by sprites. To crumble, it
; gives up a few points of every tile at a time to an empty picture of the same size at
; $7F:C400, which the first layer shows at the same place and which slides down line by
; line. The bottom row starts, the others follow. While $9A is set, the interrupt sends both
; pictures to video memory without end, an eighth each frame.

; @routine C2:A88F BattleGfxSendCrumblePart
; WHAT IT DOES: Sends an eighth of the two pictures of a crumbling enemy to video memory.
; HOW: Only while $9A is set. The frame count picks one of eight parts of 2 KB: four of the
; sprites' picture in bank $7E, four of the layer's in $7F. C2:E4C3 has their places in
; video memory, C2:E4D3 the sources, C2:E4E3 the banks. DMA channel 7 does it.
; WAITS: no.
; Entry: the high byte of A, always 0, goes into the indexes. Exit: that byte with 0 below
; it when nothing is sent, else $0080.
    %at($C2A88F, $C2A88F)
BattleGfxSendCrumblePart:
    lda.b enemy_crumbling
    beq .L1
    lda.b battle_clock
    and.b #$07
    tax
    lda.l crumble_part_bank,x
    sta.l A1B7
    txa
    asl a
    tax
    rep #$20
    lda.l crumble_part_vram,x
    sta.l VMADDL
    lda.l crumble_part_from,x
    sta.l A1T7L
    lda.w #$0800
    sta.l DAS7L
    tdc
    sep #$20
    lda.b #$01
    sta.l DMAP7
    lda.b #$18
    sta.l BBAD7
    lda.b #$80
    sta.l MDMAEN
.L1:
    rtl

; @routine C2:A942 BattleGfxSinkCrumbling
; WHAT IT DOES: Moves the first enemy a line down, three times out of four, and the first
; layer with it, once the crumbling is under way.
; HOW: From step 12 of the 90 on. The counter $ECEE goes from 4 down; the time it runs out
; nothing moves.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C2A942, $C2A942)
BattleGfxSinkCrumbling:
    ldx.w crumble_step
    cpx.w #$000C
    bcc .L2
    dec.w crumble_sink_rest
    bne .L1
    lda.b #$04
    sta.w crumble_sink_rest
    rts
.L1:
    rep #$20
    dec.w animation_a_scroll_y
    inc.w enemy_top_y
    tdc
    sep #$20
.L2:
    rts

; @routine C2:A961 BattleGfxWaitWhileCrumbling
; WHAT IT DOES: Lets a number of frames pass, with the display's short step in each.
; HOW: The original jumps back to its own start.
; WAITS: for as many frames as the low byte of A says, 256 for 0.
; Entry: a the number; its high byte goes on to the frame step.
; Exit: the high byte from the last frame step, the low byte 0.
    %at($C2A961, $C2A961)
BattleGfxWaitWhileCrumbling:
    pha
    jsl BattleGfxFrameStepFar
    pla
    dec a
    bne BattleGfxWaitWhileCrumbling
    rts

; @routine C2:A96B BattleGfxEnemyCrumbles
; WHAT IT DOES: Lets the enemy that is drawn from a background crumble to dust and sink,
; then darkens the screen.
; HOW: See the head of this file. The first enemy's sprite palette becomes the layer's, a
; map of the 256 tiles goes to $4800 in video memory, the layer's picture is emptied, and
; row n is told to begin 4n steps after the bottom one. Each of the 90 steps takes four
; frames, in which the dust falls four lines and the whole sinks up to two, and then moves
; the next points over. At step $4A the sound program gets order $82. At the end the
; brightness $E9F9 is counted down, 16 frames for each level. $9A and $628B, which keeps the
; menus shut, stay set.
; WAITS: for some 500 frames, and 16 more for each level of brightness.
; Entry: nothing. Exit: nothing.
    %at($C2A96B, $C2A96B)
BattleGfxEnemyCrumbles:
    inc.b enemy_crumbling
    inc.w menus_forbidden
    ldx.w #$FFFF
    stx.w menu_queue_place
    stx.w menu_queue_place+2
    lda.b #$01
    sta.w crumble_sink_rest
    inc.w depth_order_ready
    lda.b #$16
    sta.w battle_main_layers
    tdc
    tax
.L1:
    lda.w enemy_palettes,x
    sta.w layer_palettes,x
    inx
    cpx.w #$0020
    bne .L1
    tdc
    tax
    phb
    lda.b #$7F
    pha
    plb
    rep #$20
.L2:
    stz.w layer1_frame_maps,x
    inx
    inx
    cpx.w #$1000
    bne .L2
    tdc
    tax
    lda.w #$2C00
    sta.b display_scratch_2
.L3:
    lda.w #$0010
    sta.b display_scratch_1
    lda.b display_scratch_2
.L4:
    sta.w layer1_frame_maps,x
    inx
    inx
    inc a
    dec.b display_scratch_1
    bne .L4
    sta.b display_scratch_2
    txa
    clc
    adc.w #$0020
    tax
    cpx.w #$0400
    bne .L3
    lda.w #$FFF0
    sta.l animation_a_scroll_x
    sta.l layer1_middle_x
    sta.l animation_a_scroll_y
    sta.l layer1_middle_y
    tdc
    sta.l layer1_map_x
    sta.l layer1_map_y
    sep #$20
    plb
    ldx.w #$1000
    stx.b display_scratch_1
    ldx.w #$C400
    ldy.w #$4800
    lda.b #$7F
    jsl BattleGfxSendInPiecesFar
    lda.w battle_mode_top
    and.b #$AF
    sta.w battle_mode_top
    lda.b #$4A
    sta.w battle_layer1_map_reg
    tdc
    tax
    stx.w crumble_step
    phb
    lda.b #$7F
    pha
    plb
    rep #$20
.L5:
    stz.w layer1_frame_maps,x
    inx
    inx
    cpx.w #$2000
    bne .L5
    tdc
    sep #$20
    plb
    tdc
    tax
.L6:
    sta.w crumble_row_wait,x
    stz.w crumble_row_stage,x
    clc
    adc.b #$04
    inx
    cpx.w #$0010
    bne .L6
    lda.b #$08
    jsr.w BattleGfxWaitWhileCrumbling
    lda.b #$17
    sta.w battle_main_layers
.L7:
    jsl BattleGfxFrameStepFar
    jsr.w BattleGfxSinkCrumbling
    jsr.w BattleGfxDustFallsLine
    jsl BattleGfxFrameStepFar
    jsr.w BattleGfxDustFallsLine
    jsl BattleGfxFrameStepFar
    jsr.w BattleGfxSinkCrumbling
    jsr.w BattleGfxDustFallsLine
    jsl BattleGfxFrameStepFar
    jsr.w BattleGfxDustFallsLine
    ldx.w #ver($CC3F,$CC0F)
    stx.b display_scratch_1
    ldx.w #$E200
    stx.b display_scratch_2
    lda.b #$7F
    sta.b display_scratch_3
    tdc
    tax
.L8:
    lda.w crumble_row_wait,x
    beq .L9
    dec.w crumble_row_wait,x
    bra .L11
.L9:
    lda.w crumble_row_stage,x
    cmp.b #$18
    bcs .L11
    asl a
    phx
    tax
    tdc
    tay
.L10:
    lda.l crumble_masks,x
    sta.w crumble_mask,y
    inx
    iny
    cpy.w #$0010
    bne .L10
    plx
    jsr.w BattleGfxCrumbleRow
    inc.w crumble_row_stage,x
.L11:
    rep #$20
    lda.b display_scratch_1
    sec
    sbc.w #$0200
    sta.b display_scratch_1
    lda.b display_scratch_2
    sec
    sbc.w #$0200
    sta.b display_scratch_2
    tdc
    sep #$20
    inx
    cpx.w #$0010
    bne .L8
    ldx.w crumble_step
    inx
    stx.w crumble_step
    cpx.w #$004A
    bne .L12
    phx
    inc.w sound_command_busy
    lda.b #$82
    sta.w sound_command
    lda.b #$C0
    sta.w sound_operand_1
    stz.w sound_operand_2
    jsl SoundDoorRequest
    stz.w sound_command_busy
    plx
.L12:
    cpx.w #$005A
    beq .L13
    jmp.w .L7
.L13:
    lda.b #$80
    jsr.w BattleGfxWaitWhileCrumbling
    lda.w battle_brightness
    beq .L15
.L14:
    lda.b #$10
    jsr.w BattleGfxWaitWhileCrumbling
    dec.w battle_brightness
    bne .L14
.L15:
    rtl

; @routine C2:AAF8 BattleGfxDustFallsLine
; WHAT IT DOES: Moves the picture at $7F:C400, 16 by 16 tiles, one line down.
; HOW: Column by column, each from its bottom tile up. In a tile, every word but the last
; moves on by one line; then the first line of both halves, which hold two bit planes each,
; comes from the last line of the tile above. The top tile takes it from the 512 bytes
; before the picture.
; WAITS: no.
; Entry: nothing. Exit: 0.
    %at($C2AAF8, $C2AAF8)
BattleGfxDustFallsLine:
    phb
    lda.b #$7F
    pha
    plb
    rep #$20
    tdc
    tax
    stz.b display_scratch_5
.L1:
    lda.w #$E200
    clc
    adc.b display_scratch_5
    sta.b display_scratch_1
    lda.w #$E00E
    clc
    adc.b display_scratch_5
    sta.b display_scratch_3
    lda.w #$0010
    sta.b display_scratch_4
.L2:
    lda.b display_scratch_1
    inc a
    inc a
    sta.b display_scratch_2
    ldy.w #$001C
.L3:
    lda.b (display_scratch_1),y
    sta.b (display_scratch_2),y
    dey
    dey
    bpl .L3
    lda.b (display_scratch_3)
    sta.b (display_scratch_1)
    ldy.w #$0010
    lda.b (display_scratch_3),y
    sta.b (display_scratch_1),y
    lda.b display_scratch_1
    sec
    sbc.w #$0200
    sta.b display_scratch_1
    lda.b display_scratch_3
    sec
    sbc.w #$0200
    sta.b display_scratch_3
    dec.b display_scratch_4
    bne .L2
    lda.b display_scratch_5
    clc
    adc.w #$0020
    sta.b display_scratch_5
    cmp.w #$0200
    bne .L1
    tdc
    sep #$20
    plb
    rts

; @routine C2:AB5A BattleGfxCrumbleRow
; WHAT IT DOES: Moves some points of a row of 16 tiles from one picture into another.
; HOW: The eight words at $ECDC are a mask for the lines of a half tile, the same for both
; halves and all tiles. Where it has 0, the bits of the row at $10 go into the row at $12
; and are cleared; where it has 1 they stay.
; WAITS: no.
; Entry: $10 a row in bank $7E, $12 a row with its bank. Exit: nothing. X is kept.
    %at($C2AB5A, $C2AB5A)
BattleGfxCrumbleRow:
    phx
    tdc
    tax
    tay
    rep #$20
.L1:
    lda.w crumble_mask,x
    eor.w #$FFFF
    sta.b display_scratch_6
    lda.b (display_scratch_1),y
    and.b display_scratch_6
    ora.b [display_scratch_2],y
    sta.b [display_scratch_2],y
    lda.b (display_scratch_1),y
    and.w crumble_mask,x
    sta.b (display_scratch_1),y
    inx
    inx
    txa
    and.w #$000F
    tax
    iny
    iny
    cpy.w #$0200
    bne .L1
    tdc
    sep #$20
    plx
    rts

; @routine C2:B532 BattleGfxEnemyFromBackground
; WHAT IT DOES: Gives enemy $106 its picture, which is made of the tiles and the map of
; battle background 50.
; HOW: The background's six bytes at E7:012C name two tile sets and a map. The map is
; unpacked to $7F:C400, and for its first 256 words the tile each names is copied to the
; enemies' picture at $AE3F: from the first set for numbers below $100, from the second,
; less $80, for the others. Any other enemy is left as it is.
; WAITS: no.
; Entry: x the enemy's place in the formation, times 2. Exit: 0.
    %at($C2B532, $C2B4D2)
BattleGfxEnemyFromBackground:
    rep #$20
    lda.w formation_enemy_numbers,x
    tax
    tdc
    sep #$20
    cpx.w #$0106
    beq .L1
    rtl
.L1:
    ldx.w #$012C
    stx.b display_scratch_12
    lda.l battle_background_records+3,x
    asl a
    tax
    lda.l background_map_addresses,x
    sta.b unpack_source
    lda.l background_map_addresses+1,x
    sta.b unpack_source+1
    lda.b #$E7
    sta.b unpack_source+2
    lda.b #$00
    sta.b unpack_target
    lda.b #$C4
    sta.b unpack_target+1
    lda.b #$7F
    sta.b unpack_target+2
    jsl BattleGfxUnpack
    ldx.b display_scratch_12
    lda.l battle_background_records,x
    and.b #$7F
    sta.b display_scratch_10
    asl a
    clc
    adc.b display_scratch_10
    tax
    lda.l background_tile_addresses,x
    sta.b unpack_source
    lda.l background_tile_addresses+1,x
    sta.b unpack_source+1
    lda.l background_tile_addresses+2,x
    sta.b unpack_source+2
    ldx.b display_scratch_12
    lda.l battle_background_records+2,x
    and.b #$7F
    sta.b display_scratch_10
    asl a
    clc
    adc.b display_scratch_10
    tax
    lda.l background_tile_addresses,x
    sta.b unpack_target
    lda.l background_tile_addresses+1,x
    sta.b unpack_target+1
    lda.l background_tile_addresses+2,x
    sta.b unpack_target+2
    rep #$20
    stz.b display_scratch_1
    tdc
    tax
.L2:
    lda.l layer1_frame_maps,x
    and.w #$01FF
    cmp.w #$0100
    bcc .L4
    and.w #$00FF
    sec
    sbc.w #$0080
    asl a
    asl a
    asl a
    asl a
    asl a
    tay
    phx
    lda.w #$0010
    sta.b display_scratch_2
    ldx.b display_scratch_1
.L3:
    lda.b [unpack_target],y
    sta.w tile_work_buffer,x
    iny
    iny
    inx
    inx
    dec.b display_scratch_2
    bne .L3
    bra .L6
.L4:
    asl a
    asl a
    asl a
    asl a
    asl a
    tay
    phx
    lda.w #$0010
    sta.b display_scratch_2
    ldx.b display_scratch_1
.L5:
    lda.b [unpack_source],y
    sta.w tile_work_buffer,x
    iny
    iny
    inx
    inx
    dec.b display_scratch_2
    bne .L5
.L6:
    stx.b display_scratch_1
    plx
    inx
    inx
    cpx.w #$0200
    bne .L2
    tdc
    sep #$20
    rtl
