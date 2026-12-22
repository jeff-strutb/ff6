; Map objects that start their event when a character stands next to them.

; @routine C0:730E ObjectCheckTouched
; WHAT IT DOES: For an object that acts when touched, looks whether a character stands on
; one of the four tiles next to it, and if so notes both for its event to start.
; HOW: Only when nothing else goes on: $59 clear, no event running (the event place is
; still CA:0000), no map change, no touch noted yet; and only for objects that are not
; characters. The four tiles (above, right, below, left) are looked up in the map of
; who stands where at $7E:2000, through pointers built at $1E. A number under $20 is a
; character. The object goes to $0562, the character to $0560, the side to $055F, and
; $055E becomes 1.
; WAITS: no.
; Entry: A, of which only the high byte lives on, and the object. Exit: A, and the
; object, which is the character's when one was found: the caller goes on with that one.
    %at($C0730E, $C0730E)
ObjectCheckTouched:
    lda.b field_menu_wanted
    bne .L1
    lda.w object_movement,y
    and.b #$40
    beq .L1
    ldx.b event_pointer
    cpx.w #$0000
    bne .L1
    lda.b event_pointer+2
    cmp.b #$CA
    bne .L1
    lda.b map_wanted
    bne .L1
    lda.w touch_state
    bne .L1
    cpy.w #$0290
    bcs .L2
.L1:
    rts
.L2:
    lda.w object_tile_x,y
    sta.b field_scratch_3
    sta.b field_scratch_5
    inc a
    and.b layer1_mask_x
    sta.b field_scratch_4
    lda.b field_scratch_3
    dec a
    and.b layer1_mask_x
    sta.b field_scratch_6
    lda.w object_tile_y,y
    clc
    adc.b #$20
    sta.b field_scratch_4+1
    sta.b field_scratch_6+1
    lda.w object_tile_y,y
    dec a
    and.b layer1_mask_y
    clc
    adc.b #$20
    sta.b field_scratch_3+1
    lda.w object_tile_y,y
    inc a
    and.b layer1_mask_y
    clc
    adc.b #$20
    sta.b field_scratch_5+1
    lda.b #$7E
    pha
    plb
    stz.b field_scratch_1+1
    lda.b (field_scratch_3)
    cmp.b #$20
    bcc .L3
    inc.b field_scratch_1+1
    lda.b (field_scratch_4)
    cmp.b #$20
    bcc .L3
    inc.b field_scratch_1+1
    lda.b (field_scratch_5)
    cmp.b #$20
    bcc .L3
    inc.b field_scratch_1+1
    lda.b (field_scratch_6)
    cmp.b #$20
    bcc .L3
    tdc
    pha
    plb
    rts
.L3:
    sta.b field_scratch_1
    tdc
    pha
    plb
    sty.w touch_object
    lda.b field_scratch_1
    tax
    ldy.w object_offsets,x
    sty.w touch_character
    lda.b field_scratch_1+1
    sta.w touch_side
    lda.b #$01
    sta.w touch_state
    rts

; @routine C0:73AC ObjectStartTouchEvent
; WHAT IT DOES: Starts the event of an object that a character touched: the screen sets
; off towards the character, the two turn to each other, and the object's event begins.
; HOW: Waits, a frame at a time, until the party's first object stands exactly on a tile.
; The way from the screen's middle to the character gives the scroll speeds of the three
; layers: the longer way goes at $200, the shorter at the share of it that the ways have;
; a way of under two tiles both across and down is left alone. The character faces
; against the side it was found on, the object towards it. The character's party becomes
; the active one (the old one is kept at $055D), both objects and the party's first one
; are held still, and the event place is the object's own offset plus CA:0000.
; WAITS: no.
; Entry: A, of which only the high byte lives on. Exit: A.
    %at($C073AC, $C073AC)
ObjectStartTouchEvent:
    lda.w touch_state
    cmp.b #$01
    bne .L1
    ldy.w leader_object
    lda.w object_x_part,y
    bne .L1
    lda.w object_x,y
    and.b #$0F
    bne .L1
    lda.w object_y_part,y
    bne .L1
    lda.w object_y,y
    and.b #$0F
    beq .L2
.L1:
    rts
.L2:
    lda.b #$02
    sta.w touch_state
    ldy.w touch_character
    rep #$20
    lda.w object_x,y
    lsr a
    lsr a
    lsr a
    lsr a
    sta.b field_scratch_7
    lda.w object_y,y
    lsr a
    lsr a
    lsr a
    lsr a
    sta.b field_scratch_8
    tdc
    sep #$20
    stz.b field_scratch_7+1
    stz.b field_scratch_8+1
    lda.b field_scratch_7
    sta.w pan_target_x
    sec
    sbc.w camera_tile_x
    bpl .L3
    inc.b field_scratch_7+1
    eor.b all_ones_word
    inc a
.L3:
    sta.b field_scratch_7
    lda.b field_scratch_8
    sta.w pan_target_y
    sec
    sbc.w camera_tile_y
    bpl .L4
    inc.b field_scratch_8+1
    eor.b all_ones_word
    inc a
.L4:
    sta.b field_scratch_8
    cmp.b #$02
    bcs .L5
    lda.b field_scratch_7
    cmp.b #$02
    bcs .L5
    jmp.w .L10
.L5:
    lda.b field_scratch_8
    cmp.b field_scratch_7
    bcs .L6
    rep #$20
    xba
    asl a
    sta.w WRDIVL
    tdc
    sep #$20
    lda.b field_scratch_7
    sta.w WRDIVB
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    ldx.w RDDIVL
    stx.w pan_speed_1_y
    ldx.w #$0200
    stx.w pan_speed_1_x
    bra .L7
.L6:
    lda.b field_scratch_7
    rep #$20
    xba
    asl a
    sta.w WRDIVL
    tdc
    sep #$20
    lda.b field_scratch_8
    sta.w WRDIVB
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    ldx.w RDDIVL
    stx.w pan_speed_1_x
    ldx.w #$0200
    stx.w pan_speed_1_y
.L7:
    lda.b field_scratch_7+1
    beq .L8
    rep #$20
    lda.w pan_speed_1_x
    eor.b all_ones_word
    inc a
    sta.w pan_speed_1_x
    tdc
    sep #$20
.L8:
    lda.b field_scratch_8+1
    beq .L9
    rep #$20
    lda.w pan_speed_1_y
    eor.b all_ones_word
    inc a
    sta.w pan_speed_1_y
    tdc
    sep #$20
.L9:
    ldx.w pan_speed_1_x
    stx.w pan_speed_2_x
    stx.w pan_speed_3_x
    ldx.w pan_speed_1_y
    stx.w pan_speed_2_y
    stx.w pan_speed_3_y
    ldx.b zero_word
    stx.w scroll_speed_1_x
    stx.w scroll_speed_1_y
    stx.w scroll_speed_2_x
    stx.w scroll_speed_2_y
    stx.w scroll_speed_3_x
    stx.w scroll_speed_3_y
.L10:
    lda.w object_facing,y
    asl a
    asl a
    asl a
    sta.b field_scratch_1
    lda.w object_look,y
    and.b #$E7
    ora.b field_scratch_1
    sta.w object_look,y
    lda.w touch_side
    clc
    adc.b #$02
    and.b #$03
    sta.w object_facing,y
    tax
    lda.l standing_pictures,x
    sta.w object_pose,y
    lda.w party_number
    sta.w party_to_restore
    lda.w object_flags,y
    and.b #$07
    sta.w party_number
    lda.w object_movement,y
    and.b #$F0
    ora.b #$04
    sta.w object_movement,y
    sta.w object_movement_kept,y
    ldy.w #$07D9
    sty.w party_objects+2
    sty.w party_objects+4
    sty.w party_objects+6
    ldy.w touch_object
    tdc
    sta.w object_wait,y
    lda.w touch_side
    sta.w object_facing,y
    tax
    lda.l standing_pictures,x
    sta.w object_pose,y
    lda.w object_movement,y
    sta.w object_movement_kept,y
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
    ldy.w leader_object
    lda.w object_movement,y
    sta.w object_movement_kept,y
    and.b #$F0
    ora.b #$04
    sta.w object_movement,y
    lda.b event_wait_for
    ora.b #$20
    sta.b event_wait_for
    lda.b #$01
    sta.w object_list_stale
    jsr.w MapNameCloseWindow
    rts
