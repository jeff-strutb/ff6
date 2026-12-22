; Sending the pictures of walking people to video memory.

; @routine C0:677B ObjectSendPictures
; WHAT IT DOES: Sends the present poses of six of the 24 objects that own a piece
; of video memory; four calls in a row do them all.
; HOW: The frame counter's low two bits pick the quarter. Each object has a
; number of 12 bytes to a pose, and its six pieces go to two rows of video
; memory, four to the first and two to the second, $100 words on. A slot that
; holds the empty object ($07B0) is passed over. Every write to the transfer
; switch is 16 bits wide and so also clears the switch of the line by line
; transfers.
; WAITS: no; it has to be called in the vertical blank.
; Entry: a, only its high byte counts (high byte of two table indexes).
; Exit: 0.
    %at($C0677B, $C0677B)
ObjectSendPictures:
    stz.w HDMAEN
    lda.b #$41
    sta.w DMAP0
    lda.b #$80
    sta.w VMAIN
    lda.b #$18
    sta.w BBAD0
    lda.b object_frame_count
    and.b #$03
    tax
    lda.l frame_first_slot,x
    sta.b tile_slot_sent
    stz.b tile_slot_sent+1
    txa
    asl a
    tax
    rep #$20
    lda.l tile_place_quarters,x
    sta.b tile_slot_place_offset
    lda.w #$0006
    sta.b tile_slots_left
.L1:
    stz.w MDMAEN
    ldx.b tile_slot_sent
    ldy.w tile_slot_objects,x
    cpy.w #$07B0
    bne .L2
    jmp.w .L3
.L2:
    lda.w object_picture_set,y
    and.w #$00FF
    asl a
    tax
    lda.l picture_set_low,x
    sta.b vblank_scratch_1
    lda.l picture_set_bank,x
    sta.b vblank_scratch_2
    ldx.b tile_slot_place_offset
    lda.l tile_slot_places,x
    sta.w VMADDL
    clc
    adc.w #$0100
    sta.b pose_second_row_vram
    lda.w object_pose_drawn,y
    and.w #$003F
    asl a
    asl a
    sta.b pose_list_offset
    asl a
    clc
    adc.b pose_list_offset
    tax
    ldy.w #$0001
    lda.l pose_pieces,x
    clc
    adc.b vblank_scratch_1
    sta.w A1T0L
    tdc
    adc.b vblank_scratch_2
    sta.w A1B0
    sty.w MDMAEN
    lda.l pose_pieces+2,x
    clc
    adc.b vblank_scratch_1
    sta.w A1T0L
    tdc
    adc.b vblank_scratch_2
    sta.w A1B0
    sty.w MDMAEN
    lda.l pose_pieces+8,x
    clc
    adc.b vblank_scratch_1
    sta.w A1T0L
    tdc
    adc.b vblank_scratch_2
    sta.w A1B0
    sty.w MDMAEN
    lda.l pose_pieces+10,x
    clc
    adc.b vblank_scratch_1
    sta.w A1T0L
    tdc
    adc.b vblank_scratch_2
    sta.w A1B0
    sty.w MDMAEN
    lda.b pose_second_row_vram
    sta.w VMADDL
    lda.l pose_pieces+4,x
    clc
    adc.b vblank_scratch_1
    sta.w A1T0L
    tdc
    adc.b vblank_scratch_2
    sta.w A1B0
    sty.w MDMAEN
    lda.l pose_pieces+6,x
    clc
    adc.b vblank_scratch_1
    sta.w A1T0L
    tdc
    adc.b vblank_scratch_2
    sta.w A1B0
    sty.w MDMAEN
.L3:
    inc.b tile_slot_place_offset
    inc.b tile_slot_place_offset
    inc.b tile_slot_sent
    inc.b tile_slot_sent
    dec.b tile_slots_left
    beq .L4
    jmp.w .L1
.L4:
    tdc
    sep #$20
    rts

; @routine C0:6879 ObjectSendOnePose
; WHAT IT DOES: Sends one pose of the person whose picture set is at $11FB to a
; given place in video memory.
; HOW: The same tables as for the objects of the map, but the six pieces go one
; after another, in the order the pose lists them.
; WAITS: no; the screen has to be off or in the vertical blank.
; Entry: the pose in the low six bits; the video memory address in words.
; Exit: nothing.
    %at($C06879, $C06879)
ObjectSendOnePose:
    stz.w HDMAEN
    stx.w VMADDL
    rep #$20
    and.w #$003F
    asl a
    asl a
    sta.b pose_list_offset
    asl a
    clc
    adc.b pose_list_offset
    sta.b pose_list_offset
    lda.w world_leader_pictures
    and.w #$00FF
    asl a
    tax
    lda.l picture_set_low,x
    sta.b vblank_scratch_1
    lda.l picture_set_bank,x
    sta.b vblank_scratch_2
    tdc
    sep #$20
    stz.w MDMAEN
    lda.b #$41
    sta.w DMAP0
    lda.b #$80
    sta.w VMAIN
    lda.b #$18
    sta.w BBAD0
    rep #$20
    ldx.b pose_list_offset
    ldy.w #$0001
    lda.l pose_pieces,x
    clc
    adc.b vblank_scratch_1
    sta.w A1T0L
    tdc
    adc.b vblank_scratch_2
    sta.w A1B0
    sty.w MDMAEN
    lda.l pose_pieces+2,x
    clc
    adc.b vblank_scratch_1
    sta.w A1T0L
    tdc
    adc.b vblank_scratch_2
    sta.w A1B0
    sty.w MDMAEN
    lda.l pose_pieces+4,x
    clc
    adc.b vblank_scratch_1
    sta.w A1T0L
    tdc
    adc.b vblank_scratch_2
    sta.w A1B0
    sty.w MDMAEN
    lda.l pose_pieces+6,x
    clc
    adc.b vblank_scratch_1
    sta.w A1T0L
    tdc
    adc.b vblank_scratch_2
    sta.w A1B0
    sty.w MDMAEN
    lda.l pose_pieces+8,x
    clc
    adc.b vblank_scratch_1
    sta.w A1T0L
    tdc
    adc.b vblank_scratch_2
    sta.w A1B0
    sty.w MDMAEN
    lda.l pose_pieces+10,x
    clc
    adc.b vblank_scratch_1
    sta.w A1T0L
    tdc
    adc.b vblank_scratch_2
    sta.w A1B0
    sty.w MDMAEN
    tdc
    sep #$20
    rts
