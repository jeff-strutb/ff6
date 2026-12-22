; The party speaking to, or examining, whatever stands before it.

; @routine C0:46F4 FieldPartyTalk
; WHAT IT DOES: If button A was just pressed and the party is free to act,
; starts the event of the person or thing on the tile in front of it, also
; from the far side of a counter.
; HOW: Free to act means: the screen is fully bright, no map change or menu
; is due, no event is running, the player moves the party and no dialogue
; window is up. The object map at $2000 has each tile's object number times 2;
; the hardware's division of the party's offset by 41, started early, gives
; the party's own, which does not count. If nobody is there, or their levels
; do not meet, and the tile has a counter's properties, the tile beyond it is
; looked at, without a look at levels. The object found turns towards the
; party, unless it keeps its facing, and its old facing is kept in two bits
; of $0868. Then the event pointer is set to its script, for the
; event code to start, and both are handed over to the event.
; An original slip: when an object was found but its level did not
; meet, the step over the counter goes the way that object faces, not the way
; the party does.
; WAITS: no.
; Entry: a, only its high byte counts; it is 0. Exit: A as the path taken
; leaves it.
    %at($C046F4, $C046F4)
FieldPartyTalk:
    lda.b fade_brightness
    cmp.b #$F0
    bne .L1
    lda.b field_menu_wanted
    bne .L1
    lda.b map_wanted
    bne .L1
    ldy.w leader_object
    sty.w WRDIVL
    lda.b #$29
    sta.w WRDIVB
    ldx.b event_pointer
    cpx.w #$0000
    bne .L1
    lda.b event_pointer+2
    cmp.b #$CA
    bne .L1
    lda.w object_movement,y
    and.b #$0F
    cmp.b #$02
    bne .L1
    lda.b dialog_window_state
    bne .L1
    lda.b pad_pressed_low
    bmi .L2
.L1:
    rts
.L2:
    lda.w object_facing,y
    inc a
    jsr.w ObjectTileAhead
    ldx.b field_scratch_3
    lda.l object_on_tile,x
    bmi .L6
    lsr a
    cmp.w RDDIVL
    beq .L6
    asl a
    tax
    ldy.w object_offsets,x
    lda.w object_movement,y
    and.b #$40
    bne .L1
    lda.b leader_tile_floors
    and.b #$07
    cmp.b #$01
    beq .L3
    cmp.b #$02
    beq .L4
    cmp.b #$03
    beq .L5
    lda.b party_level
    cmp.w object_level,y
    beq .L8
    cmp.b #$01
    bne .L6
    lda.w object_level,y
    and.b #$04
    bne .L8
    bra .L6
.L3:
    lda.w object_level,y
    and.b #$07
    cmp.b #$02
    beq .L6
    bra .L8
.L4:
    lda.w object_level,y
    and.b #$02
    bne .L8
    bra .L6
.L5:
    lda.w object_level,y
    and.b #$04
    bne .L6
    bra .L8
.L6:
    ldx.b field_scratch_3
    lda.l layer1_layout,x
    tax
    lda.l tile_floors,x
    cmp.b #$F7
    beq .L1
    and.b #$07
    cmp.b #$07
    bne .L1
    lda.w object_facing,y
    tax
    lda.b field_scratch_3
    clc
    adc.l counter_step_x,x
    and.b layer1_mask_x
    sta.b field_scratch_3
    lda.b field_scratch_3+1
    clc
    adc.l counter_step_y,x
    and.b layer1_mask_y
    sta.b field_scratch_3+1
    ldx.b field_scratch_3
    lda.l object_on_tile,x
    bmi .L7
    tax
    ldy.w object_offsets,x
    bra .L8
.L7:
    rts
.L8:
    lda.w object_movement,y
    and.b #$0F
    cmp.b #$04
    beq .L7
    sta.w object_movement_kept,y
    ldy.b current_object
    lda.w object_facing,y
    inc a
    inc a
    and.b #$03
    sta.b field_scratch_1
    ldy.w object_offsets,x
    lda.w object_facing,y
    asl a
    asl a
    asl a
    sta.b field_scratch_1+1
    lda.w object_look,y
    and.b #$E7
    ora.b field_scratch_1+1
    sta.w object_look,y
    lda.w object_movement,y
    and.b #$20
    bne .L9
    lda.b field_scratch_1
    sta.w object_facing,y
    tax
    lda.l standing_pictures,x
    sta.w object_pose,y
.L9:
    lda.w object_movement,y
    and.b #$F0
    ora.b #$04
    sta.w object_movement,y
    lda.w object_event,y
    sta.b event_pointer
    sta.w event_stack_begin
    lda.w object_event+1,y
    sta.b event_pointer+1
    sta.w event_stack_begin+1
    lda.w object_event+2,y
    clc
    adc.b #$CA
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
    ldy.b current_object
    lda.w object_movement,y
    sta.w object_movement_kept,y
    lda.b #$04
    sta.w object_movement,y
    jsr.w MapNameCloseWindow
    rts
