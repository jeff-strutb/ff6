; Each frame's round of the map objects: who may start a new step, and by what way of moving.

; @routine C0:7578 ObjectMoveSome
; WHAT IT DOES: Handles the moves of six objects of the list; four frames go round it all.
; HOW: The frame count's low two bits pick the start from a table (0, 12, 24 or 36, as the
; list has words), then the round begins.
; WAITS: no.
; Entry: A, whose high byte is part of the table's index (0 in the game). Exit: A.
    %at($C07578, $C07578)
ObjectMoveSome:
    lda.b object_frame_count
    and.b #$03
    tax
    lda.l object_quarter_starts,x
    sta.b object_list_place
    lda.b #$06
    sta.b object_list_left

; @routine C0:7587 ObjectHandleOne
; WHAT IT DOES: Lets one object of the list start its next step, if it has finished the last.
; HOW: Skips what lies past the list's end and objects between two tiles. Then the map of
; who stands where is put right: its own mark is taken off, its tile worked out anew, the
; height of the ground noted, and the mark set again. Hidden objects set none, and neither
; does the first object under the player's control while $B8 bit 2 is set and $B2 is 2.
; Its number is its offset divided by $29. Objects that take up no tile leave all that out.
; Then its way of moving decides: script, player, random or held; the party's first object
; with any other way is treated as held. When a character was found touching the object,
; the rest is done for that character in its place.
; WAITS: no.
; Entry: the place in the list at $DC. Exit: A.
    %at($C07587, $C07587)
ObjectHandleOne:
    tdc
    sep #$20
    lda.b object_list_place
    tax
    ldy.w leader_object,x
    sty.b current_object
    cmp.b object_list_length
    bcc .L2
.L1:
    jmp.w ObjectHandleNext
.L2:
    lda.w object_x_part,y
    bne .L1
    lda.w object_x,y
    and.b #$0F
    bne .L1
    lda.w object_y_part,y
    bne .L1
    lda.w object_y,y
    and.b #$0F
    bne .L1
    lda.w object_movement,y
    bmi .L7
    lda.w object_look,y
    and.b #$E0
    cmp.b #$80
    beq .L7
    lda.w object_draw_flags,y
    and.b #$C0
    bne .L7
    cpy.w #$07B0
    beq .L8
    ldx.w object_tile_x,y
    sty.w WRDIVL
    lda.b #$29
    sta.w WRDIVB
    pha
    pla
    pha
    pla
    lda.w RDDIVL
    asl a
    cmp.l object_on_tile,x
    bne .L3
    lda.b #$FF
    sta.l object_on_tile,x
.L3:
    lda.w object_flags,y
    bpl .L8
    jsr.w ObjectFindTile
    ldx.w object_tile_x,y
    lda.l layer1_layout,x
    tax
    lda.l tile_floors,x
    and.b #$03
    sta.w object_level,y
    lda.b object_list_place
    bne .L6
    lda.w object_movement,y
    and.b #$0F
    cmp.b #$02
    bne .L6
    lda.b leader_tile_floors
    and.b #$04
    beq .L4
    lda.b party_level
    cmp.b #$02
    beq .L5
.L4:
    ldx.w object_tile_x,y
    lda.w RDDIVL
    asl a
    sta.l object_on_tile,x
.L5:
    bra .L8
.L6:
    ldx.w object_tile_x,y
    lda.w RDDIVL
    asl a
    sta.l object_on_tile,x
.L7:
    jsr.w ObjectRaiseLayer
    jsr.w ObjectCheckTouched
.L8:
    lda.w object_movement,y
    and.b #$0F
    dec a
    bne .L9
    jmp.w ObjectMoveScript
.L9:
    dec a
    bne .L10
    jmp.w ObjectMovePlayer
.L10:
    dec a
    beq ObjectMoveRandom
    dec a
    beq ObjectMoveHeld
    cpy.w leader_object
    beq ObjectMoveHeld

; @routine C0:7656 ObjectHandleNext
; WHAT IT DOES: Goes on to the next object of this frame's six.
; HOW: Steps the place in the list and counts down; after the last one the round is over.
; WAITS: no.
; Entry: A, handed on. Exit: A.
    %at($C07656, $C07656)
ObjectHandleNext:
    inc.b object_list_place
    inc.b object_list_place
    dec.b object_list_left
    beq .L1
    jmp.w ObjectHandleOne
.L1:
    rts

; @routine C0:7662 ObjectMoveRandom
; WHAT IT DOES: The turn of an object that wanders about.
; HOW: One try at a random step, then the next object.
; WAITS: no.
; Entry: A and the object. Exit: A.
    %at($C07662, $C07662)
ObjectMoveRandom:
    jsr.w ObjectWanderStep
    bra ObjectHandleNext

; @routine C0:7667 ObjectMoveHeld
; WHAT IT DOES: The turn of an object that is held still: it stops, and once no event runs
; any more it gets its own way of moving back.
; HOW: Speed zero. If the event place is CA:0000 again, the way kept at $087D returns;
; but the first object of the active party always goes under the player's control, and any
; other object that was under it gets none. An object that comes back to its own way turns
; as it stood before the event, by the direction kept in bits 3 and 4 of $0868, unless
; bit 5 of $087C forbids it.
; WAITS: no.
; Entry: the object. Exit: A.
    %at($C07667, $C07667)
ObjectMoveHeld:
    rep #$20
    tdc
    sta.w object_speed_x,y
    sta.w object_speed_y,y
    sep #$20
    lda.b event_pointer
    cmp.b #$00
    bne .L5
    lda.b event_pointer+1
    cmp.b #$00
    bne .L5
    lda.b event_pointer+2
    cmp.b #$CA
    bne .L5
    lda.w object_movement_kept,y
    cpy.w leader_object
    bne .L1
    lda.w object_flags,y
    and.b #$07
    cmp.w party_number
    bne .L1
    lda.b #$02
    bra .L4
.L1:
    lda.w object_movement_kept,y
    and.b #$0F
    cmp.b #$02
    bne .L2
    lda.b #$00
    bra .L4
.L2:
    sta.b field_scratch_1
    lda.w object_movement,y
    and.b #$F0
    ora.b field_scratch_1
    sta.w object_movement,y
    lda.w object_movement,y
    and.b #$20
    bne .L3
    lda.w object_look,y
    and.b #$18
    lsr a
    lsr a
    lsr a
    sta.w object_facing,y
    tax
    lda.l standing_pictures,x
    sta.w object_pose,y
.L3:
    bra ObjectHandleNext
.L4:
    sta.b field_scratch_1
    lda.w object_movement,y
    and.b #$F0
    ora.b field_scratch_1
    sta.w object_movement,y
.L5:
    jmp.w ObjectHandleNext

; @routine C0:76DE ObjectMovePlayer
; WHAT IT DOES: The turn of the object under the player's control.
; HOW: Hands over to the walking code, unless the top bit of $1EB9 takes control away.
; WAITS: no.
; Entry: A, of which only the high byte lives on. Exit: A.
    %at($C076DE, $C076DE)
ObjectMovePlayer:
    lda.w event_flags+57
    bmi .L1
    jsr.w FieldPartyControl
.L1:
    jmp.w ObjectHandleNext

; @routine C0:7BB1 ObjectWanderStep
; WHAT IT DOES: Tries one step in a random direction; if the way is not free the object stands.
; HOW: The step needs an empty tile ahead, a kind of ground with bit 7 of its second byte
; set, and the right height: from height 1 onto kinds 1 and 4, from others onto kind 2
; alone. The tile ahead is taken at once, by the object's doubled number (its offset
; divided by $29), then direction, facing and speed are set.
; WAITS: no.
; Entry: A, of which only the high byte lives on, and the object. Exit: A.
    %at($C07BB1, $C07BB1)
ObjectWanderStep:
    jsr.w FieldRandom
    and.b #$03
    inc a
    sta.b step_direction
    jsr.w ObjectTileAhead
    ldx.b field_scratch_3
    lda.l object_on_tile,x
    bpl .L3
    lda.l layer1_layout,x
    tax
    lda.l tile_exits,x
    bpl .L3
    lda.w object_level,y
    dec a
    bne .L1
    lda.l tile_floors,x
    and.b #$07
    cmp.b #$01
    beq .L2
    lda.l tile_floors,x
    and.b #$07
    cmp.b #$04
    beq .L2
    bra .L3
.L1:
    lda.l tile_floors,x
    and.b #$07
    cmp.b #$02
    bne .L3
.L2:
    jsr.w ObjectLowerLayer
    sty.w WRDIVL
    lda.b #$29
    sta.w WRDIVB
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    lda.w RDDIVL
    asl a
    ldx.b field_scratch_3
    sta.l object_on_tile,x
    lda.b step_direction
    sta.w object_direction,y
    dec a
    sta.w object_facing,y
    jsr.w ObjectSetSpeed
    rts
.L3:
    tdc
    sta.w object_speed_x,y
    sta.w object_speed_x+1,y
    sta.w object_speed_y,y
    sta.w object_speed_y+1,y
    rts
