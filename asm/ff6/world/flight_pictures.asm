; The pictures of flight seen from behind: the airship, its shadow and the left or right choice.

; @routine EE:440F WorldPictureAirship
; WHAT IT DOES: Shows the airship in flight from behind, with its shadow below and, when a choice
; of left or right is up, the arrow for the side that is chosen.
; HOW: Turning ($29) and climbing or sinking ($2D), each one way, the other or neither, give the
; place in the table at EE:4566; a two step beat that is quicker at speed is added. The height $30
; times $51 / 256 lifts the picture. The shadow is the third and fourth sprite, the right one
; mirrored; its tile goes by twos with the height and wavers with bits 2 and 3 of $C2. Bit 5 of
; $E7 puts both below the screen. The arrow is on the side of bit 7 of $1EB6, on line $FF less
; $85, so that it keeps with the horizon.
; WAITS: no.
; Entry: the flight's numbers. Exit: nothing.
    %at($EE440F, $EE4409)
WorldPictureAirship:
    php
    phb
    sep #$20
    lda.b #$00
    pha
    plb
    rep #$20
    lda.b world_turn_speed
    cmp.w #$00AA
    bpl .L1
    cmp.w #$FF56
    bmi .L2
    lda.w #$0001
    bra .L3
.L1:
    lda.w #$0009
    bra .L3
.L2:
    lda.w #$0005
.L3:
    sta.b world_scratch_1
    lda.b world_climb_speed
    cmp.w #$00AA
    bpl .L4
    cmp.w #$FF56
    bmi .L5
    lda.w #$0000
    bra .L6
.L4:
    lda.w #$0001
    bra .L6
.L5:
    lda.w #$0002
.L6:
    clc
    adc.b world_scratch_1
    tax
    sep #$20
    lda.b #$08
    sec
    sbc.b world_speed+1
    lsr a
    inc a
    sta.l world_picture_work+4
    lda.l world_picture_work+2
    dec a
    beq .L7
    sta.l world_picture_work+2
    bra .L8
.L7:
    lda.l world_picture_work
    dec a
    sta.l world_picture_work
    lda.l world_picture_work+4
    sta.l world_picture_work+2
.L8:
    lda.l world_picture_work
    and.b #$01
    clc
    adc.l world_airship_attitudes,x
    sta.l world_picture_list
    lda.b world_height+1
    sta.w WRMPYA
    lda.b #$51
    sta.w WRMPYB
    sec
    lda.b #$80
    sta.l world_picture_list+2
    sbc.w RDMPYH
    sta.l world_picture_list+4
    lda.b world_party_state
    bit.b #$20
    beq .L9
    lda.b #$F0
    sta.l world_picture_list+4
.L9:
    lda.b world_height+1
    sta.w WRMPYA
    lda.b #$10
    sta.w WRMPYB
    lda.b world_tile_properties
    and.b #$0C
    lsr a
    sta.b world_scratch_1
    lda.w RDMPYH
    and.b #$FE
    clc
    adc.b #$28
    sec
    sbc.b world_scratch_1
    sta.l world_sprites+10
    sta.l world_sprites+14
    lda.b #$74
    sta.l world_sprites+8
    lda.b #$7C
    sta.l world_sprites+12
    lda.b world_party_state
    bit.b #$20
    beq .L10
    lda.b #$F0
    bra .L11
.L10:
    lda.b #$C8
.L11:
    sta.l world_sprites+9
    sta.l world_sprites+13
    lda.b #$10
    sta.l world_sprites+11
    lda.b #$50
    sta.l world_sprites+15
    lda.b world_request_flags
    bit.b #$02
    bne .L12
    lda.b #$00
    sta.l world_picture_list+16
    bra .L17
.L12:
    lda.l world_picture_records+1
    inc a
    sta.l world_picture_records+1
    cmp.b #$04
    bcc .L14
    lda.b #$00
    sta.l world_picture_records+1
    lda.l world_picture_records
    inc a
    cmp.b #$04
    bcc .L13
    lda.b #$00
.L13:
    sta.l world_picture_records
.L14:
    lda.w event_flags+54
    bit.b #$80
    bne .L15
    lda.b #$98
    sta.l world_picture_list+18
    lda.l world_picture_records
    beq .L16
    clc
    adc.b #$3E
    bra .L16
.L15:
    lda.b #$60
    sta.l world_picture_list+18
    lda.l world_picture_records
    beq .L16
    clc
    adc.b #$41
.L16:
    sta.l world_picture_list+16
    lda.b #$FF
    sec
    sbc.b world_ground_lines_level
    sta.l world_picture_list+20
.L17:
    plb
    plp
    rts

; @routine EE:4A04 WorldPictureArrows
; WHAT IT DOES: Shows the choice of left or right without the airship: the moving arrow on the
; chosen side and a still picture on the other. Without a choice both are taken away.
; HOW: As the arrow in WorldPictureAirship; the still pictures are $6A and $6B.
; WAITS: no.
; Entry: bit 1 of $E8, bit 7 of $1EB6, the horizon $85. Exit: nothing.
    %at($EE4A04, $EE49FE)
WorldPictureArrows:
    php
    sep #$20
    lda.b world_request_flags
    bit.b #$02
    bne .L1
    lda.b #$00
    sta.l world_picture_list+16
    sta.l world_picture_list+24
    bra .L6
.L1:
    lda.l world_picture_records+1
    inc a
    sta.l world_picture_records+1
    cmp.b #$04
    bcc .L3
    lda.b #$00
    sta.l world_picture_records+1
    lda.l world_picture_records
    inc a
    cmp.b #$04
    bcc .L2
    lda.b #$00
.L2:
    sta.l world_picture_records
.L3:
    lda.w event_flags+54
    bit.b #$80
    bne .L4
    lda.b #$60
    sta.l world_picture_list+26
    lda.b #$6B
    sta.l world_picture_list+24
    lda.b #$98
    sta.l world_picture_list+18
    lda.l world_picture_records
    beq .L5
    clc
    adc.b #$3E
    bra .L5
.L4:
    lda.b #$98
    sta.l world_picture_list+26
    lda.b #$6A
    sta.l world_picture_list+24
    lda.b #$60
    sta.l world_picture_list+18
    lda.l world_picture_records
    beq .L5
    clc
    adc.b #$41
.L5:
    sta.l world_picture_list+16
    lda.b #$FF
    sec
    sbc.b world_ground_lines_level
    sta.l world_picture_list+20
    sta.l world_picture_list+28
.L6:
    plp
    rts

; @routine EE:4A8D WorldPictureFlierStart
; WHAT IT DOES: Brings in the flier that has colors of its own and no shadow, then shows it.
; HOW: Copies the 16 colors that the pointer at EE:B23C leads to into color group 10, hides the
; shadow's two sprites and puts WorldPictureFlier's number, 13, in its own place in $CA.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($EE4A8D, $EE4A87)
WorldPictureFlierStart:
    php
    phb
    sep #$20
    rep #$10
    lda.b #$7E
    pha
    plb
    lda.l world_flier_colors_pointer
    sta.b world_unpack_from
    lda.l world_flier_colors_pointer+1
    sta.b world_unpack_from+1
    lda.l world_flier_colors_pointer+2
    sta.b world_unpack_from+2
    lda.b #$01
    sta.l world_picture_records
    ldy.w #$0000
    rep #$20
.L1:
    lda.b [world_unpack_from],y
    sta.w world_sprite_colors+64,y
    iny
    iny
    cpy.w #$0020
    bne .L1
    sep #$20
    lda.b #$0D
    sta.l bank0(world_picture_routines)
    lda.b #$E0
    sta.l world_sprites+9
    sta.l world_sprites+13
    bra WorldPictureFlierDraw

; @routine EE:4AD4 WorldPictureFlier
; WHAT IT DOES: Shows the flier with colors of its own, each frame after the first.
; HOW: Saves what WorldPictureFlierDraw puts back and goes on into it.
; WAITS: no.
; Entry: the flight's numbers. Exit: nothing.
    %at($EE4AD4, $EE4ACE)
WorldPictureFlier:
    php
    phb

; @routine EE:4AD6 WorldPictureFlierDraw
; WHAT IT DOES: Chooses and places the flier's picture.
; HOW: Two pictures each for straight on ($4E), turning one way ($50) and the other ($52), changed
; by a beat that is quicker at speed. The height lifts it as it does the airship.
; WAITS: no.
; Entry: the flight's numbers. Exit: nothing.
    %at($EE4AD6, $EE4AD0)
WorldPictureFlierDraw:
    sep #$20
    tdc
    pha
    plb
    rep #$20
    lda.b world_turn_speed
    cmp.w #$00AA
    bpl .L1
    cmp.w #$FF56
    bmi .L2
    lda.w #$004E
    bra .L3
.L1:
    lda.w #$0050
    bra .L3
.L2:
    lda.w #$0052
.L3:
    sta.b world_scratch_1
    sep #$20
    lda.b #$0C
    sec
    sbc.b world_speed+1
    lsr a
    inc a
    sta.l world_picture_work+4
    lda.l world_picture_work+2
    dec a
    beq .L4
    sta.l world_picture_work+2
    bra .L5
.L4:
    lda.l world_picture_work
    dec a
    sta.l world_picture_work
    lda.l world_picture_work+4
    sta.l world_picture_work+2
.L5:
    lda.l world_picture_work
    and.b #$01
    clc
    adc.b world_scratch_1
    sta.l world_picture_list
    lda.b world_height+1
    sta.w WRMPYA
    lda.b #$51
    sta.w WRMPYB
    sec
    lda.b #$80
    sta.l world_picture_list+2
    sbc.w RDMPYH
    sta.l world_picture_list+4
    lda.b world_party_state
    bit.b #$20
    beq .L6
    lda.b #$F0
    sta.l world_picture_list+4
.L6:
    plb
    plp
    rts
