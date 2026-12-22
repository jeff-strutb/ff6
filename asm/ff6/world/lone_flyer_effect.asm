; World map effect: a figure of its own flies in the airship's place, without a shadow.

; @routine EE:5354 WorldLoneFlyerStart
; WHAT IT DOES: Starts the effect in which another flying figure stands where the airship would be,
; and shows its first frame.
; HOW: Changes the effect's number to that of the running one ($13), puts the two sprites of the
; shadow off the screen, copies the fifth palette of the table at E6:8000 to $7E:E140 and starts
; the picture counters at 0 and 1.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($EE5354, $EE534E)
WorldLoneFlyerStart:
    phb
    php
    sep #$20
    lda.b #$E6
    pha
    plb
    lda.b #$13
    sta.l bank0(world_picture_routines)
    lda.b #$E0
    sta.l world_sprites+9
    sta.l world_sprites+13
    ldy.w #$0080
    ldx.w #$0000
    rep #$20
.L1:
    lda.w object_colour_sets,y
    sta.l world_sprite_colors+64,x
    iny
    iny
    inx
    inx
    cpx.w #$0020
    bne .L1
    lda.w #$0000
    sta.l world_picture_records
    lda.w #$0001
    sta.l world_picture_records+2
    bra WorldLoneFlyerFrame

; @routine EE:5394 WorldLoneFlyerStep
; WHAT IT DOES: The running effect's door in the table of effects.
; HOW: Saves the data bank and the flags and runs on into the frame's work.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($EE5394, $EE538E)
WorldLoneFlyerStep:
    phb
    php

; @routine EE:5396 WorldLoneFlyerFrame
; WHAT IT DOES: One frame of the lone flying figure: its picture and its place on the screen.
; HOW: The picture changes every third frame through the four of the table at EE:5350 ($5F, $60,
; $61, $60). The figure is sprite object 0, in the middle of the screen, and stands higher by
; $51/256 of the altitude's high byte, as the airship does.
; WAITS: no.
; Entry: $B660 picture turn, $B662 frames left, $30 altitude. Exit: nothing.
    %at($EE5396, $EE5390)
WorldLoneFlyerFrame:
    sep #$20
    tdc
    pha
    plb
    lda.l world_picture_records+2
    dec a
    bne .L1
    lda.l world_picture_records
    inc a
    and.b #$03
    sta.l world_picture_records
    lda.b #$03
.L1:
    sta.l world_picture_records+2
    tdc
    lda.l world_picture_records
    tax
    lda.l lone_flyer_pictures,x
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
    plp
    plb
    rts
