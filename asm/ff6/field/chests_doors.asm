; Chests the party opens with the A button, and doors that open as it walks at them.

; @routine C0:4B83 FieldOpenChest
; WHAT IT DOES: When the party faces a closed chest and A is pressed, opens
; it: gives the gold or the item, or sets the monsters, and starts the event
; that shows what was found.
; HOW: Nothing happens while one of the busy marks $BA, $59 and $84 is set,
; while an event runs, or from under a bridge. The place faced is the
; leader's own plus the step of C0:4D0F and C0:4D13, wrapped at the map's
; size, and no object may stand there. The map's chests are five bytes each at ED:8634, found
; through the pointers at ED:82F4: x, y, the flag's number with the kind in
; the high bits, and the contents. A chest whose flag is set is empty.
;   Kind $80 is gold in hundreds, held to 9,999,999; $40 an item; $20
; monsters; anything else is an empty chest. Bit $10 is looked at and makes
; no difference. The event is CA:0010, CA:0008, CA:0040 or CA:0014, run on an
; empty event stack. If the tile there is $13, the closed chest, the open one
; is put in its place and sound $A6 played, else sound $1B.
; WAITS: no.
; Entry: A, whose high byte takes part in one index and is 0 in the game.
; Exit: A, the last thing looked at, or $80 after a chest was opened.
    %at($C04B83, $C04B83)
FieldOpenChest:
    lda.b dialog_window_state
    bne .L2
    lda.b field_menu_wanted
    bne .L2
    lda.b map_wanted
    bne .L2
    ldy.b event_pointer
    cpy.w #$0000
    bne .L2
    lda.b event_pointer+2
    cmp.b #$CA
    bne .L2
    lda.b leader_tile_floors
    and.b #$04
    beq .L1
    lda.b party_level
    cmp.b #$02
    beq .L2
.L1:
    lda.b pad_pressed_low
    bpl .L2
    ldy.w leader_object
    lda.w object_facing,y
    tax
    lda.w object_tile_x,y
    clc
    adc.l other_facing_step_x,x
    and.b layer1_mask_x
    sta.b field_scratch_pointer
    lda.w object_tile_y,y
    clc
    adc.l other_facing_step_y,x
    and.b layer1_mask_y
    sta.b field_scratch_pointer+1
    ldx.b field_scratch_pointer
    lda.l object_on_tile,x
    bmi .L3
.L2:
    rts
.L3:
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
    beq .L2
.L4:
    lda.l map_chests,x
    cmp.b field_scratch_pointer
    bne .L5
    lda.l map_chests+1,x
    cmp.b field_scratch_pointer+1
    beq .L6
.L5:
    inx
    inx
    inx
    inx
    inx
    cpx.b field_scratch_3
    bne .L4
    rts
.L6:
    rep #$20
    lda.l map_chests+4,x
    sta.b field_scratch_1
    lda.l map_chests+2,x
    sta.b field_scratch_3
    and.w #$0007
    tax
    lda.b field_scratch_3
    and.w #$01FF
    lsr a
    lsr a
    lsr a
    tay
    tdc
    sep #$20
    lda.w chest_flags,y
    and.l bit_table,x
    bne .L2
    lda.w chest_flags,y
    ora.l bit_table,x
    sta.w chest_flags,y
    lda.b field_scratch_3+1
    bpl .L8
    lda.b field_scratch_1
    sta.w WRMPYA
    lda.b #$64
    sta.w WRMPYB
    nop
    nop
    nop
    ldy.w RDMPYL
    sty.b field_scratch_5
    stz.b field_scratch_6
    rep #$21
    tya
    adc.w party_money
    sta.w party_money
    tdc
    sep #$20
    adc.w party_money+2
    sta.w party_money+2
    cmp.b #$98
    bcc .L7
    ldx.w party_money
    cpx.w #$967F
    bcc .L7
    ldx.w #$967F
    stx.w party_money
    lda.b #$98
    sta.w party_money+2
.L7:
    jsr.w FieldMoneyToDigits
    ldx.w #$0010
    bra .L12
.L8:
    lda.b field_scratch_3+1
    and.b #$40
    beq .L9
    lda.b field_scratch_1
    sta.w dialog_item
    jsr.w FieldAddItem
    ldx.w #$0008
    bra .L12
.L9:
    lda.b field_scratch_3+1
    and.b #$20
    beq .L10
    lda.b field_scratch_1
    sta.w treasure_battle_group
    ldx.w #$0040
    bra .L12
.L10:
    lda.b field_scratch_3+1
    and.b #$10
    beq .L11
.L11:
    ldx.w #$0014
.L12:
    stx.b event_pointer
    stx.w event_stack_begin
    lda.b #$CA
    sta.b event_pointer+2
    sta.w event_stack_begin+2
    ldx.w #$0000
    stx.w event_stack_return
    lda.b #$CA
    sta.w event_stack_return+2
    lda.b #$01
    sta.w event_stack_repeats+3
    ldx.w #$0003
    stx.b event_stack_depth
    ldy.w leader_object
    lda.w object_movement,y
    sta.w object_movement_kept,y
    lda.b #$04
    sta.w object_movement,y
    jsr.w MapNameCloseWindow
    ldx.b field_scratch_pointer
    lda.l layer1_layout,x
    cmp.b #$13
    bne .L13
    stx.b tile_block_x
    ldx.w #$4D0C
    stx.b tile_block_data
    lda.b #$C0
    sta.b tile_block_data+2
    ldx.w #$0000
    stx.b field_scratch_pointer
    lda.b #$04
    sta.w layer1_redraw_stage
    jsr.w MapPutTileBlock
    lda.b #$A6
    jsr.w FieldPlayEffect
    rts
.L13:
    lda.b #$1B
    jsr.w FieldPlayEffect
    rts

; @routine C0:4D17 FieldRedrawOpenDoors
; WHAT IT DOES: Puts the open doors back into the map when it is loaded
; again, as after a battle.
; HOW: Goes through the list of opened doors at $1129, two bytes each, $1127
; long. The tile at a door's place in the map tells which of the three kinds
; it is: $05, $07 or the wide one for anything else.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C04D17, $C04D17)
FieldRedrawOpenDoors:
    ldy.b zero_word
.L1:
    cpy.w open_doors_length
    beq .L5
    phy
    ldx.w open_doors,y
    stx.b tile_block_x
    lda.l layer1_layout,x
    cmp.b #$05
    bne .L2
    ldx.w #$4E06
    bra .L4
.L2:
    cmp.b #$07
    bne .L3
    ldx.w #$4E0A
    bra .L4
.L3:
    ldx.w #$4E0E
.L4:
    stx.b tile_block_data
    lda.b #$C0
    sta.b tile_block_data+2
    ldx.w #$0000
    stx.b field_scratch_pointer
    jsr.w MapPutTileBlock
    ply
    iny
    iny
    bra .L1
.L5:
    rts

; @routine C0:4D51 FieldOpenDoorAhead
; WHAT IT DOES: Opens a door the party walks up or down against. The step
; itself is not made this time.
; HOW: Doors open only to a leader who faces up or down and is not under a
; bridge. The tile ahead must be $15, $17 or $1C and its properties must say
; door ($20), and not solid ($F7). The place where the open door goes in is
; the door's upper left corner. If an object stands there nothing happens.
; Else the place goes on the list at $1129, the open door into the map, and
; sound $2C is played. When the list's 24 places are used up the count stays,
; so each further door takes the last place.
; WAITS: no.
; Entry: Y the leader's object. Exit: Z clear and A 1 when a door opened, Y
; then as the drawing left it; else Z set, A 0 and Y as it came.
    %at($C04D51, $C04D51)
FieldOpenDoorAhead:
    lda.b leader_tile_floors
    and.b #$04
    beq .L2
    lda.b party_level
    cmp.b #$02
    bne .L2
.L1:
    jmp.w .L9
.L2:
    lda.w object_facing,y
    lsr a
    bcs .L1
    bne .L3
    lda.b leader_tile_y
    dec a
    dec a
    sta.b tile_block_y
    lda.b tiles_round_leader+4
    bra .L4
.L3:
    lda.b leader_tile_y
    sta.b tile_block_y
    lda.b tiles_round_leader+10
.L4:
    cmp.b #$15
    bne .L5
    lda.l tile_floors+21
    cmp.b #$F7
    beq .L1
    and.b #$20
    beq .L1
    lda.b leader_tile_x
    sta.b tile_block_x
    ldx.w #$4E06
    bra .L7
.L5:
    cmp.b #$17
    bne .L6
    lda.l tile_floors+23
    cmp.b #$F7
    beq .L9
    and.b #$20
    beq .L9
    lda.b leader_tile_x
    sta.b tile_block_x
    ldx.w #$4E0A
    bra .L7
.L6:
    cmp.b #$1C
    bne .L9
    lda.l tile_floors+28
    cmp.b #$F7
    beq .L9
    and.b #$20
    beq .L9
    lda.b leader_tile_x
    dec a
    sta.b tile_block_x
    ldx.w #$4E0E
.L7:
    stx.b tile_block_data
    lda.b tile_block_y
    inc a
    xba
    lda.b leader_tile_x
    tax
    tdc
    lda.l object_on_tile,x
    cmp.b #$FF
    bne .L9
    rep #$21
    ldx.w open_doors_length
    lda.b tile_block_x
    sta.w open_doors,x
    inx
    inx
    cpx.w #$0030
    bcs .L8
    stx.w open_doors_length
.L8:
    tdc
    sep #$20
    lda.b #$C0
    sta.b tile_block_data+2
    ldx.w #$0000
    stx.b field_scratch_pointer
    lda.b #$04
    sta.w layer1_redraw_stage
    jsr.w MapPutTileBlock
    lda.b #$2C
    jsr.w FieldPlayEffect
    lda.b #$01
    rts
.L9:
    tdc
    rts
