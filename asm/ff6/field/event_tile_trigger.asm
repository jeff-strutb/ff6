; The scripts that start when the party steps on a tile.

; @routine C0:BC6F FieldTileTriggerStartEvent
; WHAT IT DOES: Starts the script that belongs to the tile the party has stepped on, if there is one.
; HOW: Bank C4 opens with one word for each map, the offset of the map's list; the next
; map's word is the list's end. An entry is five bytes: column, row, and a script address
; whose bank counts from $CA. On a hit the interpreter's stack is set up with one level
; that returns to CA:0000, the idle script, the leader is stopped and put under the
; script's control, and $078E is set, for the test of doors that comes after.
; WAITS: no.
; Entry: nothing. Exit: the accumulator: 0, or what the last call leaves.
    %at($C0BC6F, $C0BBA4)
FieldTileTriggerStartEvent:
    lda.b map_wanted
    bne .L2
    lda.b field_menu_wanted
    bne .L2
    ldy.w leader_object
    lda.w object_x,y
    and.b #$0F
    bne .L2
    lda.w object_x_part,y
    bne .L2
    lda.w object_y,y
    and.b #$0F
    bne .L2
    lda.w object_y_part,y
    bne .L2
    ldx.b event_pointer
    cpx.w #$0000
    bne .L2
    lda.b event_pointer+2
    cmp.b #$CA
    bne .L2
    lda.w object_movement,y
    and.b #$0F
    cmp.b #$02
    bne .L2
    rep #$20
    lda.b map_number
    asl a
    tax
    lda.l map_trigger_lists+2,x
    sta.b field_scratch_3
    lda.l map_trigger_lists,x
    cmp.b field_scratch_3
    beq .L2
    tax
.L1:
    lda.l map_trigger_lists,x
    cmp.b leader_tile_x
    beq .L3
    txa
    clc
    adc.w #$0005
    tax
    cpx.b field_scratch_3
    bne .L1
.L2:
    tdc
    sep #$20
    rts
.L3:
    lda.l map_trigger_lists+2,x
    sta.b event_pointer
    sta.w event_stack_begin
    tdc
    sta.w object_speed_x,y
    sta.w object_speed_y,y
    sep #$20
    sta.w object_direction,y
    lda.b #$01
    sta.w tile_event_started
    lda.l map_trigger_lists+4,x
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
    lda.w object_movement,y
    sta.w object_movement_kept,y
    lda.b #$04
    sta.w object_movement,y
    jsr.w ScrollFollowObject
    jsr.w MapNameCloseWindow
    rts
