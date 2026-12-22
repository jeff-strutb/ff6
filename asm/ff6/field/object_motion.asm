; Moving the objects by their speeds, once a frame, and choosing the picture
; that goes with it.

; @routine C0:573C ObjectMoveAll
; WHAT IT DOES: Moves every object on the list for this frame.
; HOW: Sets the loop's two counts, the place in the list at $DC and the
; number left at $DE, and goes into the loop.
; WAITS: no.
; Entry: A, whose high byte goes along. Exit: A as the last object left it.
    %at($C0573C, $C0573C)
ObjectMoveAll:
    stz.b object_list_place
    lda.b #$18
    sta.b object_list_left

; @routine C0:5742 ObjectMoveNext
; WHAT IT DOES: The head of the loop: is there still an object on the list?
; HOW: Compares the place at $DC with the list's length at $DD.
; WAITS: no.
; Entry: A, whose high byte goes along. Exit: A as the last object left it.
    %at($C05742, $C05742)
ObjectMoveNext:
    lda.b object_list_place
    cmp.b object_list_length

; @routine C0:5746 ObjectMoveIfListed
; WHAT IT DOES: Moves the object at this place, or goes past it when the list
; has ended.
; HOW: The branch that ends the comparison before it.
; WAITS: no.
; Entry: A the place in the list; carry set when that is past the end. Exit:
; A as the last object left it.
    %at($C05746, $C05746)
ObjectMoveIfListed:
    bcc ObjectMoveOne

; @routine C0:5748 ObjectMoveSkip
; WHAT IT DOES: Goes past a place with no object.
; HOW: A jump to the loop's end. The 24 rounds are made all the same.
; WAITS: no.
; Entry: A. Exit: A as the last object left it.
    %at($C05748, $C05748)
ObjectMoveSkip:
    jmp.w ObjectMoveLoopEnd

; @routine C0:574B ObjectMoveOne
; WHAT IT DOES: Moves one object by its speeds, lets a jump go on, chooses
; its picture, and stops it when it has come to a whole tile.
; HOW: The places are 24-bit, the low byte being a part of a pixel. The jump
; count at $0887 has its curve in the top two bits and runs down in the low
; six; the height it gives from C0:59AD goes to $086F. An object at a whole
; tile both ways has its speeds set to zero, a byte at a time.
; WAITS: no.
; Entry: A the place in the list. Exit: A as the last object left it.
    %at($C0574B, $C0574B)
ObjectMoveOne:
    tax
    rep #$20
    lda.w leader_object,x
    sta.b current_object
    tay
    lda.w object_speed_x,y
    bmi .L1
    lda.w object_x_part,y
    clc
    adc.w object_speed_x,y
    sta.w object_x_part,y
    sep #$20
    tdc
    adc.w object_x+1,y
    sta.w object_x+1,y
    rep #$20
    bra .L2
.L1:
    lda.w object_speed_x,y
    eor.b all_ones_word
    sta.b field_scratch_1
    lda.w object_x_part,y
    clc
    sbc.b field_scratch_1
    sta.w object_x_part,y
    sep #$20
    lda.w object_x+1,y
    sbc.b zero_word
    sta.w object_x+1,y
    rep #$20
.L2:
    lda.w object_speed_y,y
    bmi .L3
    lda.w object_y_part,y
    clc
    adc.w object_speed_y,y
    sta.w object_y_part,y
    sep #$20
    tdc
    adc.w object_y+1,y
    sta.w object_y+1,y
    bra .L4
.L3:
    lda.w object_speed_y,y
    eor.b all_ones_word
    sta.b field_scratch_1
    lda.w object_y_part,y
    clc
    sbc.b field_scratch_1
    sta.w object_y_part,y
    sep #$20
    lda.w object_y+1,y
    sbc.b zero_word
    sta.w object_y+1,y
.L4:
    tdc
    sep #$20
    lda.w object_jump_count,y
    and.b #$3F
    beq .L5
    lda.w object_jump_count,y
    tax
    dec a
    sta.w object_jump_count,y
    lda.l jump_curves,x
.L5:
    sta.w object_height,y
    jsr.w ObjectChoosePicture
    lda.w object_x_part,y
    bne ObjectMoveLoopEnd
    lda.w object_x,y
    and.b #$0F
    bne ObjectMoveLoopEnd
    lda.w object_y_part,y
    bne ObjectMoveLoopEnd
    lda.w object_y,y
    and.b #$0F
    bne ObjectMoveLoopEnd
    tdc
    sta.w object_speed_x,y
    sta.w object_speed_x+1,y
    sta.w object_speed_y,y
    sta.w object_speed_y+1,y

; @routine C0:5801 ObjectMoveLoopEnd
; WHAT IT DOES: Goes on to the next place in the list, 24 times in all.
; HOW: Two bytes on at $DC, one less at $DE.
; WAITS: no.
; Entry: A. Exit: A as it was on the last round.
    %at($C05801, $C05801)
ObjectMoveLoopEnd:
    inc.b object_list_place
    inc.b object_list_place
    dec.b object_list_left
    beq .L1
    jmp.w ObjectMoveNext
.L1:
    rts

; @routine C0:5839 ObjectChoosePicture
; WHAT IT DOES: Chooses the picture an object shows next: standing or walking
; to one of four sides, on a mount, or one that changes by the clock.
; HOW: Four pictures to a facing. On foot the step of the walk follows the
; place, changing every 8 pixels, from the table at C0:581D; only an object
; whose walking bit is set changes, and one that stands keeps what it has. On
; a slope tile, where both speeds are there, the frame count is used instead.
; Bits $60 of $0868 are the vehicle: $20 and $40 have their own table at
; C0:580D and show the first picture at rest, $60 always shows the standing
; one. The leader on a tile with $40 in $B9 (but not $FF) is shown from
; behind whatever the facing, as on a ladder. Objects with $20 in $088C go by
; the clock, at a rate that the vehicle bits give.
; WAITS: no.
; Entry: A, whose high byte takes part in the indexes and is 0 in the game; Y
; the object. Exit: A the picture, or the last thing looked at.
    %at($C05839, $C05839)
ObjectChoosePicture:
    lda.w object_draw_flags,y
    and.b #$20
    beq .L1
    jmp.w .L14
.L1:
    cpy.w leader_object
    bne .L2
    lda.b leader_tile_exits
    cmp.b #$FF
    beq .L2
    and.b #$40
    beq .L2
    tdc
    bra .L3
.L2:
    lda.w object_facing,y
.L3:
    asl a
    asl a
    sta.b field_scratch_1
    lda.w object_look,y
    and.b #$60
    beq .L4
    jmp.w .L10
.L4:
    lda.w object_look,y
    and.b #$01
    beq .L9
    lda.b leader_tile_floors
    and.b #$C0
    beq .L5
    ldx.w object_speed_x,y
    beq .L6
    ldx.w object_speed_y,y
    bne .L7
.L5:
    ldx.w object_speed_x,y
    beq .L6
    lda.w object_x,y
    lsr a
    lsr a
    lsr a
    bra .L8
.L6:
    ldx.w object_speed_y,y
    beq .L9
    lda.w object_y,y
    lsr a
    lsr a
    lsr a
    bra .L8
.L7:
    lda.b field_frame_count_2
    lsr a
    lsr a
    bra .L8
.L8:
    and.b #$03
    clc
    adc.b field_scratch_1
    tax
    lda.l walk_pictures,x
    sta.w object_pose,y
.L9:
    jmp.w .L22
.L10:
    cmp.b #$60
    beq .L13
    ldx.w object_speed_x,y
    beq .L11
    lda.w object_x,y
    lsr a
    lsr a
    lsr a
    bra .L12
.L11:
    ldx.w object_speed_y,y
    beq .L12
    lda.w object_y,y
    lsr a
    lsr a
    lsr a
.L12:
    and.b #$03
    clc
    adc.b field_scratch_1
    tax
    lda.l vehicle_pictures,x
    sta.w object_pose,y
    bra .L22
.L13:
    lda.b field_scratch_1
    tax
    lda.l walk_pictures,x
    sta.w object_pose,y
    bra .L22
.L14:
    lda.w object_look,y
    and.b #$60
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    tax
    lda.b field_frame_count
    lsr a
    lsr a
.L15:
    cpx.w #$0000
    beq .L16
    lsr a
    dex
    bra .L15
.L16:
    tax
    lda.w object_draw_flags,y
    and.b #$18
    bne .L17
    stz.b field_scratch_1+1
    bra .L21
.L17:
    cmp.b #$08
    bne .L19
    txa
    and.b #$01
    beq .L18
    lda.b #$40
.L18:
    sta.b field_scratch_1+1
    bra .L21
.L19:
    cmp.b #$10
    bne .L20
    txa
    and.b #$01
    sta.b field_scratch_1+1
    bra .L21
.L20:
    txa
    and.b #$03
    sta.b field_scratch_1+1
.L21:
    lda.w object_draw_flags,y
    and.b #$07
    tax
    lda.l clock_pictures,x
    clc
    adc.b field_scratch_1+1
    sta.w object_pose,y
.L22:
    rts
