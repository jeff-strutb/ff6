; World map effects with puffs: the puffs of the beam scene, and the airship that flies away.

; @routine EE:53DC WorldBeamPuffsStart
; WHAT IT DOES: Starts the puffs that the beam scene leaves on the ground, and shows the first frame.
; HOW: Puts the shadow's two sprites off the screen, sets the sprites' size bits anew, empties all
; sixteen places and changes the effect's number to that of the running one ($16).
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($EE53DC, $EE53D6)
WorldBeamPuffsStart:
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
    ldx.w #$0000
    stx.w world_picture_work+12
.L1:
    tdc
    sta.w world_picture_records,x
    sta.w world_picture_records+5,x
    txa
    clc
    adc.b #$08
    tax
    cmp.b #$80
    bne .L1
    lda.b #$16
    sta.b world_picture_routines
    bra WorldBeamPuffsFrame

; @routine EE:540D WorldBeamPuffsStep
; WHAT IT DOES: The running effect's door in the table of effects.
; HOW: Saves the flags and the data bank and runs on into the frame's work.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($EE540D, $EE5407)
WorldBeamPuffsStep:
    php
    phb

; @routine EE:540F WorldBeamPuffsFrame
; WHAT IT DOES: One frame of the puffs where the beam meets the ground: they shrink, sink and drift
; to the side against the beam's way, and a new one starts at the beam's end.
; HOW: The set of five whose turn it is goes to sprite objects 0 to 4, the pictures by the table at
; EE:51A8. Bit 3 of $E9, which sweep the beam makes, picks 6 dots down and a drift to the left, or 4
; dots down and a drift to the right. A new puff starts 8 dots beside the beam's end ($B651, $B653),
; 8 to 15 dots above it, with a pace of 1 or 2 frames; the shared speed's low byte becomes 5 to 8.
; Three random bytes are read backwards from the place at $1F6D, which goes down by one each frame.
; WAITS: no.
; Entry: $B650 on, the beam's ends; bit 3 of $E9. Exit: nothing.
    %at($EE540F, $EE5409)
WorldBeamPuffsFrame:
    sep #$20
    lda.b #$7E
    pha
    plb
    ldy.w #$0000
    ldx.w world_picture_work+12
.L1:
    sep #$20
    tdc
    lda.w world_picture_records,x
    beq .L4
    lda.w world_picture_records+2,x
    dec a
    bne .L3
    lda.w world_picture_records,x
    inc a
    cmp.b #$07
    bcc .L2
    tdc
.L2:
    sta.w world_picture_records,x
    lda.w world_picture_records+1,x
.L3:
    sta.w world_picture_records+2,x
    lda.w world_picture_records,x
.L4:
    phx
    tax
    lda.l beam_puff_pictures,x
    plx
    sta.w world_picture_list,y
    lda.b world_scene_flags
    bit.b #$08
    bne .L5
    lda.w world_picture_records+3,x
    clc
    adc.b #$06
    sta.w world_picture_records+3,x
    sta.w world_picture_list+4,y
    bra .L6
.L5:
    lda.w world_picture_records+3,x
    clc
    adc.b #$04
    sta.w world_picture_records+3,x
    sta.w world_picture_list+4,y
.L6:
    rep #$20
    lda.b world_scene_flags
    bit.w #$0008
    bne .L7
    lda.w world_picture_records+4,x
    sec
    sbc.w world_picture_records+6
    sta.w world_picture_records+4,x
    sta.w world_picture_list+2,y
    bra .L8
.L7:
    clc
    lda.w world_picture_records+4,x
    adc.w world_picture_records+6
    sta.w world_picture_records+4,x
    sta.w world_picture_list+2,y
.L8:
    txa
    clc
    adc.w #$0008
    tax
    tya
    clc
    adc.w #$0008
    tay
    cmp.w #$0028
    beq .L9
    jmp.w .L1
.L9:
    ldy.w world_picture_work+12
    sep #$20
    lda.l bank0(field_random_index)
    dec a
    sta.l bank0(field_random_index)
    tax
    stx.b world_scratch_2
.L10:
    lda.w world_picture_records,y
    beq .L11
    tya
    clc
    adc.b #$08
    tay
    cmp.b #$28
    bne .L10
    bra .L14
.L11:
    dec.b world_scratch_2
    ldx.b world_scratch_2
    lda.l random_table,x
    and.b #$03
    clc
    adc.b #$05
    sta.w world_picture_records+6
    dec.b world_scratch_2
    ldx.b world_scratch_2
    lda.l random_table,x
    and.b #$01
    inc a
    sta.w world_picture_records+1,y
    sta.w world_picture_records+2,y
    dec.b world_scratch_2
    ldx.b world_scratch_2
    lda.l random_table,x
    and.b #$07
    clc
    adc.b #$07
    sta.b world_scratch_3
    lda.w world_picture_work+3
    sbc.b world_scratch_3
    sta.w world_picture_records+3,y
    rep #$20
    lda.b world_scene_flags
    bit.w #$0008
    bne .L12
    lda.w world_picture_work+1
    and.w #$00FF
    clc
    adc.w #$0008
    bra .L13
.L12:
    lda.w world_picture_work+1
    and.w #$00FF
    sec
    sbc.w #$0008
.L13:
    sta.w world_picture_records+4,y
    sep #$20
    lda.b #$01
    sta.w world_picture_records,y
.L14:
    lda.b #$28
    sec
    sbc.w world_picture_work+12
    sta.w world_picture_work+12
    plb
    plp
    rts

; @routine EE:552F WorldAirshipAwayStart
; WHAT IT DOES: Starts the effect of the airship that flies away over the horizon, and shows its
; first frame.
; HOW: Puts the shadow's two sprites off the screen, sets the sprites' size bits anew, then gives
; the airship its place (192, 128), a speed of 96/256 across and one dot a frame up, starts the
; picture and frame counters, empties the sixteen places for puffs and changes the effect's number
; to that of the running one ($18).
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($EE552F, $EE5529)
WorldAirshipAwayStart:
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
    ldx.w #$C000
    stx.w world_picture_work
    ldx.w #$8000
    stx.w world_picture_work+2
    ldx.w #$0060
    stx.w world_picture_work+4
    ldx.w #$FF00
    stx.w world_picture_work+6
    ldx.w #$0100
    stx.w world_picture_work+10
    ldx.w #$0000
    stx.w world_picture_work+12
    ldx.w #$0000
    stx.w world_picture_work+14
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
    lda.b #$18
    sta.b world_picture_routines
    bra WorldAirshipAwayFrame

; @routine EE:5584 WorldAirshipAwayStep
; WHAT IT DOES: The running effect's door in the table of effects.
; HOW: Saves the flags and the data bank and runs on into the frame's work.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($EE5584, $EE557E)
WorldAirshipAwayStep:
    php
    phb

; @routine EE:5586 WorldAirshipAwayFrame
; WHAT IT DOES: One frame of the airship that flies away: it sways about the middle of the screen
; for two seconds, then climbs off to the left while the ground under it goes faster.
; HOW: From frame $98 to $B7 of the clock at $B65E the flying speed at $26 is raised from $400 by $20
; a frame. The airship is sprite object 6, pictures $64 and $66, changed every 4 frames and from
; frame $98 on every 2. Its place at $B650 and $B652 is in 1/256 dots with speeds at $B654 and $B656;
; until frame $78 the speed down pulls it back to line 128, after that both speeds go steadily up
; and to the left. The puffs work as in the plume of the rising airship, but this effect takes only
; the first seven entries of the picture table at EE:5196, which are all 0, so none is seen. The
; comparison of the height with $7800 at the end decides nothing.
; WAITS: no.
; Entry: the effect's work RAM. Exit: nothing.
    %at($EE5586, $EE5580)
WorldAirshipAwayFrame:
    sep #$20
    lda.b #$7E
    pha
    plb
    rep #$20
    lda.w world_picture_work+14
    inc a
    sta.w world_picture_work+14
    cmp.w #$0098
    bcc .L1
    cmp.w #$00B8
    bcs .L1
    sec
    sbc.w #$0098
    asl a
    asl a
    asl a
    asl a
    asl a
    clc
    adc.w #$0400
    sta.b world_speed
.L1:
    sep #$20
    lda.w world_picture_work+11
    dec a
    bne .L3
    lda.w world_picture_work+10
    inc a
    inc a
    and.b #$02
    sta.w world_picture_work+10
    rep #$20
    lda.w world_picture_work+14
    cmp.w #$0098
    bcs .L2
    sep #$20
    lda.b #$04
    bra .L3
.L2:
    sep #$20
    lda.b #$02
.L3:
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
    lda.w world_picture_work
    adc.w world_picture_work+4
    sta.w world_picture_work
    lda.w world_picture_work+2
    clc
    adc.w world_picture_work+6
    sta.w world_picture_work+2
    lda.w world_picture_work+4
    sec
    sbc.w #$0001
    sta.w world_picture_work+4
    lda.w world_picture_work+14
    cmp.w #$0078
    bcs .L5
    lda.w world_picture_work+2
    cmp.w #$8000
    bcs .L4
    lda.w world_picture_work+6
    clc
    adc.w #$0005
    bra .L6
.L4:
    lda.w world_picture_work+6
    sec
    sbc.w #$0002
    bra .L6
.L5:
    lda.w world_picture_work+4
    sec
    sbc.w #$0003
    sta.w world_picture_work+4
    lda.w world_picture_work+6
    sec
    sbc.w #$0006
.L6:
    sta.w world_picture_work+6
    ldy.w #$0000
    ldx.w world_picture_work+12
.L7:
    sep #$20
    tdc
    lda.w world_picture_records,x
    beq .L10
    lda.w world_picture_records+2,x
    dec a
    bne .L9
    lda.w world_picture_records,x
    inc a
    cmp.b #$07
    bcc .L8
    lda.b #$00
.L8:
    sta.w world_picture_records,x
    lda.w world_picture_records+1,x
.L9:
    sta.w world_picture_records+2,x
    lda.w world_picture_records,x
.L10:
    phx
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
    bne .L7
    ldy.w world_picture_work+12
    sep #$20
    lda.l bank0(field_random_index)
    inc a
    sta.l bank0(field_random_index)
    tax
    stx.b world_scratch_2
.L11:
    lda.w world_picture_records,y
    beq .L12
    tya
    clc
    adc.b #$08
    tay
    cmp.b #$28
    bne .L11
    bra .L13
.L12:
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
.L13:
    lda.b #$28
    sec
    sbc.w world_picture_work+12
    sta.w world_picture_work+12
    rep #$20
    lda.w world_picture_work+2
    cmp.w #$7800
    bne .L14
.L14:
    plb
    plp
    rts
