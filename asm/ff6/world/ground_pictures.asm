; The pictures of travel on the ground: on foot, on a chocobo, and the airship that stands by.

; @routine EE:4606 WorldPictureChocobo
; WHAT IT DOES: Shows the party riding a chocobo, seen from behind.
; HOW: The picture is $13 to $18 in a round while it runs, longer each the slower it goes (7 less
; four times the speed's high part), and $25 when it stands. Six are added for turning one way,
; twelve for the other. While it turns the speed counts as 0. It stands at $80 across, $B8 down.
; WAITS: no.
; Entry: $29 turning, $26 speed. Exit: nothing.
    %at($EE4606, $EE4600)
WorldPictureChocobo:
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
    lda.w #$0000
    bra .L3
.L1:
    lda.w #$0006
    bra .L3
.L2:
    lda.w #$000C
.L3:
    sta.b world_scratch_2
    lda.b world_turn_speed
    bne .L4
    lda.b world_speed
    bne .L5
    lda.w #$0025
    sta.l world_picture_work
    sep #$20
    bra .L7
.L4:
    lda.w #$0000
.L5:
    asl a
    asl a
    sta.b world_scratch_1
    sep #$20
    lda.b #$07
    sec
    sbc.b world_scratch_1+1
    sta.l world_picture_work+4
    lda.l world_picture_work+2
    dec a
    bmi .L6
    sta.l world_picture_work+2
    bra .L8
.L6:
    lda.l world_picture_work
    inc a
    cmp.b #$19
    bcc .L7
    lda.b #$13
.L7:
    sta.l world_picture_work
    lda.l world_picture_work
    clc
    adc.b world_scratch_2
    sta.l world_picture_list
    lda.l world_picture_work+4
    sta.l world_picture_work+2
.L8:
    lda.b #$B8
    sta.l world_picture_list+4
    lda.b #$80
    sta.l world_picture_list+2
    plb
    plp
    rts

; @routine EE:468E WorldPictureOnFoot
; WHAT IT DOES: Shows the party's leader on foot, and the airship where it was left, if near.
; HOW: Bit 3 of $E7 says that the leader walks: the step is moved on by the pace $F3 and the pose
; chosen anew; else the last pose stays. The airship is there if bit 1 of $1EB7 is set, at the
; square $1F62, $1F63. It has to be from 122 dots above to 55 below the party; the table at
; EE:4952 gives the line of the screen for that, and the distance across is spread by the line.
; One picture for each 60 lines, from $45, or from $62 when the map's number is not 0 (the second
; world and its airship). Last the leader's 16 colors are copied to two color groups.
; Bug: when the airship is not shown the second byte of its place across is cleared, not the
; second byte of its number, which stays as it is (always 0 here).
; WAITS: no.
; Entry: the party's place $34 and $38. Exit: nothing.
    %at($EE468E, $EE4688)
WorldPictureOnFoot:
    php
    phb
    sep #$30
    lda.b world_party_state
    bit.b #$08
    bne .L1
    jsr.w WorldFigureShow
    bra .L3
.L1:
    lda.b #$02
    sta.l world_picture_work+3
    lda.l world_picture_work+2
    clc
    adc.b world_walk_speed
    cmp.b #$80
    bcc .L2
    lda.l world_picture_work
    inc a
    and.b #$03
    sta.l world_picture_work
    lda.b #$00
.L2:
    sta.l world_picture_work+2
    jsr.w WorldFigurePose
.L3:
    rep #$30
    lda.w map_number_with_flags
    and.w #$01FF
    beq .L4
    lda.w #$001D
    sta.b world_scratch_7
    bra .L5
.L4:
    stz.b world_scratch_7
.L5:
    lda.w event_flags+55
    bit.w #$0002
    bne .L6
    jmp.w .L12
.L6:
    lda.w world_airship_place+1
    and.w #$00FF
    asl a
    asl a
    asl a
    asl a
    sec
    sbc.b world_place_y
    cmp.w #$FF86
    bpl .L7
    jmp.w .L12
.L7:
    cmp.w #$0038
    bmi .L8
    jmp.w .L12
.L8:
    clc
    adc.w #$007A
    tax
    lda.l world_line_of_distance,x
    and.w #$00FF
    sta.b world_scratch_1
    stz.b world_scratch_5
    lda.w world_airship_place
    and.w #$00FF
    asl a
    asl a
    asl a
    asl a
    sec
    sbc.b world_place_x
    sbc.w #$0008
    bpl .L9
    dec.b world_scratch_5
    eor.w #$FFFF
    inc a
.L9:
    sta.b world_scratch_2
    sep #$20
    sta.w WRMPYA
    lda.b #$C7
    sta.w WRMPYB
    nop
    nop
    nop
    ldx.w RDMPYL
    stx.b world_scratch_long_1
    lda.b world_scratch_1
    sta.w WRMPYA
    lda.b world_scratch_long_1
    sta.w WRMPYB
    nop
    nop
    lda.b world_scratch_long_1+1
    ldx.w RDMPYL
    stx.b world_scratch_long_1
    sta.w WRMPYB
    rep #$21
    lda.b world_scratch_long_1+1
    and.w #$00FF
    adc.w RDMPYL
    sta.w WRDIVL
    sep #$20
    lda.b #$EB
    sta.w WRDIVB
    nop
    nop
    nop
    nop
    nop
    nop
    rep #$21
    lda.w RDDIVL
    and.w #$00FF
    adc.b world_scratch_2
    cmp.w #$00A0
    bcs .L12
    ldx.b world_scratch_5
    bpl .L10
    eor.w #$FFFF
    inc a
.L10:
    clc
    adc.w #$0080
    sta.l world_picture_list+10
    sep #$20
    lda.b world_scratch_1
    sec
    sbc.b #$08
    sta.l world_picture_list+12
    lda.b world_scratch_1
    ldy.w #$FFFF
.L11:
    iny
    sec
    sbc.b #$3C
    bcs .L11
    tya
    adc.b #$45
    adc.b world_scratch_7
    sta.l world_picture_list+8
    bra .L13
.L12:
    sep #$20
    tdc
    sta.l world_picture_list+8
    sta.l world_picture_list+11
.L13:
    sep #$30
    lda.b #$E6
    pha
    plb
    lda.b #$00
    xba
    lda.l bank0(world_leader_colors)
    and.b #$07
    asl a
    asl a
    asl a
    asl a
    asl a
    tay
    ldx.b #$00
    rep #$20
.L14:
    lda.w object_colour_sets,y
    sta.l world_sprite_colors,x
    sta.l world_sprite_colors+128,x
    iny
    iny
    inx
    inx
    cpx.b #$20
    bne .L14
    plb
    plp
    rts

; @routine EE:47E3 WorldFigurePose
; WHAT IT DOES: Chooses the leader's pose from the way it faces and the step of its walk, and
; shows it.
; HOW: Four poses to each of the four ways in the table at EE:4842; the pose goes to $F7. Goes on
; into WorldFigureShow.
; WAITS: no.
; Entry: $F6 the way, $B650 the step. Exit: nothing.
    %at($EE47E3, $EE47DD)
WorldFigurePose:
    lda.b world_party_facing
    asl a
    asl a
    clc
    adc.l world_picture_work
    tax
    lda.l world_walk_poses,x
    sta.b world_leader_pose

; @routine EE:47F3 WorldFigureShow
; WHAT IT DOES: Puts the leader's figure in the middle of the screen in the pose $F7.
; HOW: The pose's two table entries give one of four pictures from $26. Bit 4 of $E7 takes the
; four pictures after those. Bit 5 of $E7 puts the figure below the screen.
; WAITS: no.
; Entry: $F7 the pose. Exit: nothing.
    %at($EE47F3, $EE47ED)
WorldFigureShow:
    lda.b world_leader_pose
    tax
    lda.l world_pose_first_half,x
    bne .L2
    lda.l world_pose_second_half,x
    bne .L1
    lda.b #$26
    bra .L4
.L1:
    lda.b #$27
    bra .L4
.L2:
    lda.l world_pose_second_half,x
    bne .L3
    lda.b #$28
    bra .L4
.L3:
    lda.b #$29
.L4:
    sta.b world_scratch_5
    lda.b world_party_state
    bit.b #$10
    bne .L5
    lda.b world_scratch_5
    bra .L6
.L5:
    lda.b world_scratch_5
    clc
    adc.b #$04
.L6:
    sta.l world_picture_list
    lda.b #$80
    sta.l world_picture_list+2
    lda.b world_party_state
    bit.b #$20
    bne .L7
    lda.b #$80
    bra .L8
.L7:
    lda.b #$F8
.L8:
    sta.l world_picture_list+4
    rts

; @routine EE:4B57 WorldPictureOnFootTwoStep
; WHAT IT DOES: Shows a figure that walks with two pictures for each way, in the middle of the
; screen.
; HOW: The step is moved on by the pace $F3. The picture is $37 plus twice the way it faces plus
; the step. Its colors are the fifth group of the field's sprite colors.
; WAITS: no.
; Entry: $F6 the way, $F3 the pace. Exit: nothing.
    %at($EE4B57, $EE4B51)
WorldPictureOnFootTwoStep:
    phb
    php
    sep #$30
    lda.b #$02
    sta.l world_picture_work+3
    lda.l world_picture_work+2
    clc
    adc.b world_walk_speed
    cmp.b #$80
    bcc .L1
    lda.l world_picture_work
    inc a
    and.b #$01
    sta.l world_picture_work
    lda.b #$00
.L1:
    sta.l world_picture_work+2
    lda.b world_party_facing
    asl a
    clc
    adc.l world_picture_work
    adc.b #$37
    sta.l world_picture_list
    lda.b #$80
    sta.l world_picture_list+2
    lda.b #$80
    sta.l world_picture_list+4
    lda.b #$E6
    pha
    plb
    lda.b #$00
    xba
    ldy.b #$80
    ldx.b #$00
    rep #$20
.L2:
    lda.w object_colour_sets,y
    sta.l world_sprite_colors,x
    sta.l world_sprite_colors+128,x
    iny
    iny
    inx
    inx
    cpx.b #$20
    bne .L2
    plp
    plb
    rts

; @routine EE:4DE8 WorldPictureLeap
; WHAT IT DOES: Shows a figure that falls away to the left while the airship hovers, then shakes
; and sinks off the screen to the right; the end hands over to the routine that shows nothing.
; HOW: $B66C counts the frames. The figure falls a line faster each frame and goes left by one,
; until it is $B8 down; its pose is $0F for 9 frames, $09 up to the 16th, then $01. From frame $20
; the airship shows the last of five pictures (EE:4DE3), from frame $30 the first four in turn
; while it goes down two lines a frame and right by $60 / 256; at line $F0 routine 11 takes over.
; At frame $28 the sound program gets command $18 with $D9 and $80. The leader's colors are copied
; to one color group.
; WAITS: no.
; Entry: $B660 to $B66F set up. Exit: nothing.
    %at($EE4DE8, $EE4DE2)
WorldPictureLeap:
    php
    phb
    sep #$20
    lda.l world_picture_records+12
    cmp.b #$28
    bne .L1
    lda.b #$80
    sta.w APUIO2
    lda.b #$D9
    sta.w APUIO1
    lda.b #$18
    sta.w APUIO0
.L1:
    rep #$20
    lda.l world_picture_records+12
    cmp.w #$0020
    bcc .L3
    cmp.w #$0030
    bcs .L2
    lda.w #$0004
    sta.l world_picture_records+2
    bra .L3
.L2:
    lda.l world_picture_records+2
    inc a
    and.w #$0003
    sta.l world_picture_records+2
    lda.l world_picture_records+14
    clc
    adc.w #$0060
    sta.l world_picture_records+14
    lda.l world_picture_records
    inc a
    inc a
    sta.l world_picture_records
    cmp.w #$00F0
    bmi .L3
    lda.w #$000B
    sta.b world_picture_routines
.L3:
    lda.l world_picture_records+8
    cmp.w #$00B8
    bcs .L4
    clc
    adc.l world_picture_records+6
    sta.l world_picture_records+8
    lda.l world_picture_records+6
    inc a
    sta.l world_picture_records+6
    lda.l world_picture_records+10
    dec a
    sta.l world_picture_records+10
.L4:
    lda.l world_picture_records+12
    cmp.w #$0009
    bcs .L5
    lda.w #$000F
    bra .L7
.L5:
    cmp.w #$0010
    bcs .L6
    lda.w #$0009
    bra .L7
.L6:
    lda.w #$0001
.L7:
    sep #$20
    sta.b world_leader_pose
    lda.l world_picture_records
    sta.l world_picture_list+4
    lda.l world_picture_records+15
    sta.l world_picture_list+2
    lda.l world_picture_records+2
    tax
    lda.l world_leap_airship_pictures,x
    sta.l world_picture_list
    lda.l world_picture_records+10
    sta.l world_picture_list+10
    lda.l world_picture_records+8
    sta.l world_picture_list+12
    tdc
    lda.b world_leader_pose
    tax
    lda.l world_pose_first_half,x
    bne .L9
    lda.l world_pose_second_half,x
    bne .L8
    lda.b #$26
    bra .L11
.L8:
    lda.b #$27
    bra .L11
.L9:
    lda.l world_pose_second_half,x
    bne .L10
    lda.b #$28
    bra .L11
.L10:
    lda.b #$29
.L11:
    sta.l world_picture_list+8
    rep #$20
    lda.l world_picture_records+12
    inc a
    sta.l world_picture_records+12
    sep #$30
    lda.b #$E6
    pha
    plb
    lda.b #$00
    xba
    lda.l bank0(world_leader_colors)
    and.b #$07
    asl a
    asl a
    asl a
    asl a
    asl a
    tay
    ldx.b #$00
    rep #$20
.L12:
    lda.w object_colour_sets,y
    sta.l world_sprite_colors,x
    iny
    iny
    inx
    inx
    cpx.b #$20
    bne .L12
    plb
    plp
    rts
