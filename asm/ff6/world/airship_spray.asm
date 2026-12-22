; The scene in which the airship comes up out of its spray and flies away over the horizon.

; @routine EE:4F26 WorldPictureSprayStart
; WHAT IT DOES: Sets up the scene of the airship that climbs out of its spray and shows its first
; frame.
; HOW: Hides the shadow's sprites, sets the sprite sizes, puts the airship at $80 across and $A7
; down, clears the stage of 16 drops, and puts WorldPictureSpray's number, 15, in $CA.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($EE4F26, $EE4F20)
WorldPictureSprayStart:
    php
    phb
    sep #$20
    rep #$10
    lda.b #$7E
    pha
    plb
    lda.b #$E0
    sta.w world_sprites+9
    sta.w world_sprites+13
    jsr.w WorldSpriteSizesFlight
    ldx.w #$8000
    stx.w world_picture_work
    ldx.w #$A700
    stx.w world_picture_work+2
    ldx.w #$0100
    stx.w world_picture_work+10
    ldx.w #$0000
    stx.w world_picture_work+12
    ldx.w #$0000
.L1:
    tdc
    sta.w world_picture_records,x
    txa
    clc
    adc.b #$08
    tax
    cmp.b #$80
    bne .L1
    lda.b #$0F
    sta.b world_picture_routines
    bra WorldPictureSprayDraw

; @routine EE:4F69 WorldPictureSpray
; WHAT IT DOES: Shows the airship climbing out of its spray, each frame after the first.
; HOW: Saves what WorldPictureSprayDraw puts back and goes on into it.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($EE4F69, $EE4F63)
WorldPictureSpray:
    php
    phb

; @routine EE:4F6B WorldPictureSprayDraw
; WHAT IT DOES: One frame of the airship that climbs from the bottom to the middle of the screen
; with spray flying from below it; at the top of the climb the next routine takes over.
; HOW: The airship (list entry 6, pictures $64 and $66 for four frames each) goes up an eighth of
; a line a frame. Below line $90 a splash is under it (entry 5, from picture $67, by how deep it
; is). Ten drops, eight bytes each from $B660: stage, frames to a stage, frames left, place down,
; place across (a word), and a speed. They are done five at a time in turn, $B65C being 0 or $28,
; and shown as the entries 0 to 4 with a picture from EE:5196 by the airship's height and the
; stage. One resting drop is started each frame from three random bytes; the place in the random
; table itself ($1F6D) moves by one.
; Bugs: the speed is written to and read from the first drop's place without the index, so all
; drops fly at the speed of the newest. And the search for a resting drop ends only at $28, so the
; second five search on past the tenth drop, round the byte, and may start one that is not shown.
; WAITS: no.
; Entry: $B650 to $B6DF as WorldPictureSprayStart sets them. Exit: nothing.
    %at($EE4F6B, $EE4F65)
WorldPictureSprayDraw:
    sep #$20
    lda.b #$7E
    pha
    plb
    lda.w world_picture_work+11
    dec a
    bne .L1
    lda.w world_picture_work+10
    inc a
    inc a
    and.b #$02
    sta.w world_picture_work+10
    lda.b #$04
.L1:
    sta.w world_picture_work+11
    lda.w world_picture_work+1
    sta.w world_picture_list+50
    lda.w world_picture_work+3
    sta.w world_picture_list+52
    lda.b #$64
    clc
    adc.w world_picture_work+10
    sta.w world_picture_list+48
    rep #$21
    lda.w world_picture_work+2
    sbc.w #$001F
    cmp.w #$7800
    bcs .L2
    lda.w #$7800
.L2:
    sta.w world_picture_work+2
    sep #$21
    xba
    sbc.b #$90
    bcs .L3
    tdc
    bra .L4
.L3:
    lsr a
    lsr a
    lsr a
    clc
    adc.b #$67
.L4:
    sta.w world_picture_work+4
    lda.w world_picture_work+3
    sec
    sbc.b #$78
    and.b #$F8
    lsr a
    sta.b world_scratch_1
    lsr a
    clc
    adc.b world_scratch_1
    sta.w world_picture_work+6
    lda.b #$A7
    sec
    sbc.w world_picture_work+3
    sbc.b #$14
    sta.w world_picture_work+8
    lda.w world_picture_work+1
    sta.w world_picture_list+42
    lda.b #$90
    sta.w world_picture_list+44
    lda.w world_picture_work+4
    sta.w world_picture_list+40
    ldy.w #$0000
    ldx.w world_picture_work+12
.L5:
    sep #$20
    tdc
    lda.w world_picture_records,x
    beq .L8
    lda.w world_picture_records+2,x
    dec a
    bne .L7
    lda.w world_picture_records,x
    inc a
    cmp.b #$07
    bcc .L6
    lda.b #$00
.L6:
    sta.w world_picture_records,x
    lda.w world_picture_records+1,x
.L7:
    sta.w world_picture_records+2,x
    lda.w world_picture_records,x
.L8:
    phx
    clc
    adc.w world_picture_work+6
    tax
    lda.l world_spray_pictures,x
    plx
    sta.w world_picture_list,y
    lda.w world_picture_records+3,x
    sta.w world_picture_list+4,y
    rep #$21
    lda.w world_picture_records+4,x
    adc.w world_picture_records+6
    sta.w world_picture_records+4,x
    sta.w world_picture_list+2,y
    txa
    clc
    adc.w #$0008
    tax
    tya
    clc
    adc.w #$0008
    tay
    cmp.w #$0028
    bne .L5
    ldy.w world_picture_work+12
    sep #$20
    lda.l bank0(field_random_index)
    inc a
    sta.l bank0(field_random_index)
    tax
    stx.b world_scratch_2
.L9:
    lda.w world_picture_records,y
    beq .L10
    tya
    clc
    adc.b #$08
    tay
    cmp.b #$28
    bne .L9
    bra .L11
.L10:
    inc.b world_scratch_2
    ldx.b world_scratch_2
    lda.l random_table,x
    and.b #$03
    clc
    adc.b #$06
    sta.w world_picture_records+6
    inc.b world_scratch_2
    ldx.b world_scratch_2
    lda.l random_table,x
    and.b #$01
    inc a
    sta.w world_picture_records+1,y
    sta.w world_picture_records+2,y
    inc.b world_scratch_2
    ldx.b world_scratch_2
    lda.l random_table,x
    and.b #$07
    clc
    adc.b #$8C
    sta.w world_picture_records+3,y
    lda.w world_picture_work+1
    clc
    adc.w world_picture_work+8
    sta.w world_picture_records+4,y
    lda.b #$01
    sta.w world_picture_records,y
.L11:
    lda.b #$28
    sec
    sbc.w world_picture_work+12
    sta.w world_picture_work+12
    rep #$20
    lda.w world_picture_work+2
    cmp.w #$7800
    bne .L12
    stz.w world_picture_work+12
    stz.w world_picture_work+4
    stz.w world_picture_work+6
    stz.w world_picture_work+8
    lda.w #$0014
    sta.l bank0(world_picture_routines)
.L12:
    plb
    plp
    rts

; @routine EE:50D6 WorldPictureFlyAway
; WHAT IT DOES: Shows the airship drifting to the right, slower at the start and the end, and then
; shooting off to the left and up, ever faster.
; HOW: The place across is 24 bits, $B658 over $B650. $B65C goes from 2 to 180 by twos: the sine of
; that many degrees times $C0 / 256 is added to it. From then on the speeds $B654 across and $B656
; up are taken off and grow by $11 and $5 a frame (by $10 and $4 when the subtraction before them
; borrowed). The two pictures take turns every six frames, then every two. The airship is entry 6
; of the list; the high byte of its place across lets it leave the screen.
; WAITS: no.
; Entry: $B650 to $B65D as the climb leaves them. Exit: nothing.
    %at($EE50D6, $EE50D0)
WorldPictureFlyAway:
    php
    phb
    sep #$20
    lda.b #$7E
    pha
    plb
    rep #$20
    tdc
    lda.w world_picture_work+12
    cmp.w #$00B4
    bcs .L1
    inc a
    inc a
    sta.w world_picture_work+12
.L1:
    tax
    sep #$20
    lda.l world_sine_table,x
    sta.l WRMPYA
    lda.b #$C0
    sta.l WRMPYB
    nop
    nop
    nop
    lda.l RDMPYH
    sta.b world_scratch_1
    stz.b world_scratch_1+1
    rep #$21
    lda.w world_picture_work
    adc.b world_scratch_1
    sta.w world_picture_work
    lda.w world_picture_work+8
    adc.w #$0000
    sta.w world_picture_work+8
    lda.w world_picture_work+12
    cmp.w #$00B4
    bne .L2
    rep #$20
    sec
    lda.w world_picture_work
    sbc.w world_picture_work+4
    sta.w world_picture_work
    lda.w world_picture_work+8
    sbc.w #$0000
    sta.w world_picture_work+8
    lda.w world_picture_work+4
    adc.w #$0010
    sta.w world_picture_work+4
    lda.w world_picture_work+2
    sec
    sbc.w world_picture_work+6
    sta.w world_picture_work+2
    lda.w world_picture_work+6
    adc.w #$0004
    sta.w world_picture_work+6
.L2:
    sep #$20
    lda.w world_picture_work+11
    dec a
    bne .L4
    lda.w world_picture_work+10
    inc a
    inc a
    and.b #$02
    sta.w world_picture_work+10
    lda.w world_picture_work+12
    cmp.b #$B4
    beq .L3
    lda.b #$06
    bra .L4
.L3:
    lda.b #$02
.L4:
    sta.w world_picture_work+11
    lda.w world_picture_work+1
    sta.w world_picture_list+50
    lda.w world_picture_work+8
    sta.w world_picture_list+51
    lda.w world_picture_work+3
    sta.w world_picture_list+52
    lda.b #$64
    clc
    adc.w world_picture_work+10
    sta.w world_picture_list+48
    plb
    plp
    rts
