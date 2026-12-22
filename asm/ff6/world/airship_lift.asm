; The airship seen while it leaves the ground, comes down, and passes from one view to the other.

; @routine EE:4BBA WorldPictureAirshipRise
; WHAT IT DOES: Shows the airship starting its propellers and rising straight up off the screen.
; HOW: The two pictures take turns, each time a frame sooner, from $B668 frames down to one. Only
; then does it rise: the speed $B662 grows by $20 / 256 of a line each frame, and its whole lines
; are taken off the place $B660, which stops at 8 above the top.
; WAITS: no.
; Entry: $B660 to $B669 set up. Exit: nothing.
    %at($EE4BBA, $EE4BB4)
WorldPictureAirshipRise:
    php
    rep #$20
    lda.w map_number_with_flags
    and.w #$01FF
    beq .L1
    lda.w #$0064
    sta.b world_scratch_2
    lda.w #$0002
    sta.b world_scratch_3
    bra .L2
.L1:
    lda.w #$0047
    sta.b world_scratch_2
    lda.w #$0006
    sta.b world_scratch_3
.L2:
    lda.l world_picture_records+4
    dec a
    bne .L6
    lda.l world_picture_records+6
    beq .L3
    tdc
    bra .L4
.L3:
    lda.b world_scratch_3
.L4:
    sta.l world_picture_records+6
    lda.l world_picture_records+8
    cmp.w #$0002
    bcc .L5
    dec a
    sta.l world_picture_records+8
.L5:
    lda.l world_picture_records+8
.L6:
    sta.l world_picture_records+4
    lda.l world_picture_records+8
    cmp.w #$0002
    bcc .L7
    lda.l world_picture_records
    bra .L8
.L7:
    lda.l world_picture_records+3
    and.w #$00FF
    sta.b world_scratch_1
    lda.l world_picture_records+2
    clc
    adc.w #$0020
    sta.l world_picture_records+2
    lda.l world_picture_records
    sec
    sbc.b world_scratch_1
    sta.l world_picture_records
    cmp.w #$FFF8
    bpl .L8
    lda.w #$FFF8
    sta.l world_picture_records
.L8:
    sep #$20
    sta.l world_picture_list+4
    lda.b #$75
    sta.l world_picture_list+2
    lda.b world_scratch_2
    clc
    adc.l world_picture_records+6
    sta.l world_picture_list
    plp
    rts

; @routine EE:4C5B WorldPictureAirshipDropIn
; WHAT IT DOES: Shows the airship from behind coming down from the top to the middle of the
; screen, where the routine for flight takes over.
; HOW: The speed $B662 falls by $20 / 256 of a line each frame and its whole lines are added to
; the place $B660. At line $80 routine 1 is set; the place itself is not cut, only what is shown.
; WAITS: no.
; Entry: $B660 to $B667 set up. Exit: nothing.
    %at($EE4C5B, $EE4C55)
WorldPictureAirshipDropIn:
    php
    rep #$20
    lda.l world_picture_records+4
    dec a
    bne .L3
    lda.l world_picture_records+6
    beq .L1
    tdc
    bra .L2
.L1:
    lda.w #$0001
.L2:
    sta.l world_picture_records+6
    lda.w #$0005
.L3:
    sta.l world_picture_records+4
    lda.l world_picture_records+2
    sec
    sbc.w #$0020
    sta.l world_picture_records+2
    lda.l world_picture_records+3
    and.w #$00FF
    sta.b world_scratch_1
    lda.l world_picture_records
    clc
    adc.b world_scratch_1
    sta.l world_picture_records
    cmp.w #$0080
    bmi .L4
    lda.w #$0001
    sta.b world_picture_routines
    lda.w #$0080
.L4:
    sep #$20
    sta.l world_picture_list+4
    lda.b #$80
    sta.l world_picture_list+2
    lda.b #$01
    clc
    adc.l world_picture_records+6
    sta.l world_picture_list
    plp
    rts

; @routine EE:4CC2 WorldPictureAirshipLiftOut
; WHAT IT DOES: Shows the airship from behind rising off the top of the screen, after which the
; routine for landing takes over.
; HOW: The speed $B662 grows by $20 / 256 of a line each frame and its whole lines are taken off
; the place $B660. Eight lines above the top routine 9 is set, with a first speed of $0640.
; Original bug: in that last frame the low byte of the new speed is taken for the place down, so
; the airship is put at line $40 once instead of above the screen.
; WAITS: no.
; Entry: $B660 to $B667 set up. Exit: nothing.
    %at($EE4CC2, $EE4CBC)
WorldPictureAirshipLiftOut:
    php
    rep #$20
    lda.l world_picture_records+4
    dec a
    bne .L3
    lda.l world_picture_records+6
    beq .L1
    tdc
    bra .L2
.L1:
    lda.w #$0001
.L2:
    sta.l world_picture_records+6
    lda.w #$0005
.L3:
    sta.l world_picture_records+4
    lda.l world_picture_records+3
    and.w #$00FF
    sta.b world_scratch_1
    lda.l world_picture_records+2
    clc
    adc.w #$0020
    sta.l world_picture_records+2
    lda.l world_picture_records
    sec
    sbc.b world_scratch_1
    sta.l world_picture_records
    cmp.w #$FFF8
    bpl .L4
    lda.w #$FFF8
    sta.l world_picture_records
    lda.w #$0009
    sta.b world_picture_routines
    lda.w #$0640
    sta.l world_picture_records+2
.L4:
    sep #$20
    sta.l world_picture_list+4
    lda.b #$80
    sta.l world_picture_list+2
    lda.b #$01
    clc
    adc.l world_picture_records+6
    sta.l world_picture_list
    plp
    rts

; @routine EE:4D34 WorldPictureAirshipLand
; WHAT IT DOES: Shows the airship coming down on the map from above, its propellers running down,
; after which the routine for the party on foot takes over.
; HOW: The place $B660 is in 256ths of a line. The speed $B662 is added after it has lost 8, until
; it is below 16; what is shown stops at line $78, the place itself is not cut. The two pictures
; take turns a frame later each time, up to 19 frames, and from 15 on only the first is shown. At
; 17 routine 3 is set.
; WAITS: no.
; Entry: $B660 to $B669 set up. Exit: nothing.
    %at($EE4D34, $EE4D2E)
WorldPictureAirshipLand:
    php
    rep #$20
    lda.w map_number_with_flags
    and.w #$01FF
    beq .L1
    lda.w #$0064
    sta.b world_scratch_2
    lda.w #$0002
    sta.b world_scratch_3
    bra .L2
.L1:
    lda.w #$0047
    sta.b world_scratch_2
    lda.w #$0006
    sta.b world_scratch_3
.L2:
    lda.l world_picture_records+4
    dec a
    bne .L7
    lda.l world_picture_records+6
    beq .L3
    tdc
    bra .L5
.L3:
    lda.l world_picture_records+8
    cmp.w #$000F
    bcs .L4
    lda.b world_scratch_3
    bra .L5
.L4:
    tdc
.L5:
    sta.l world_picture_records+6
    lda.l world_picture_records+8
    cmp.w #$0013
    bcs .L6
    inc a
    sta.l world_picture_records+8
.L6:
    lda.l world_picture_records+8
.L7:
    sta.l world_picture_records+4
    lda.l world_picture_records+2
    cmp.w #$0010
    bpl .L8
    lda.l world_picture_records
    bra .L9
.L8:
    lda.l world_picture_records+2
    sec
    sbc.w #$0008
    sta.l world_picture_records+2
    lda.l world_picture_records+2
    clc
    adc.l world_picture_records
    sta.l world_picture_records
    cmp.w #$7800
    bmi .L9
    lda.w #$7800
.L9:
    sep #$20
    xba
    sta.l world_picture_list+4
    lda.b #$75
    sta.l world_picture_list+2
    lda.b world_scratch_2
    clc
    adc.l world_picture_records+6
    sta.l world_picture_list
    lda.l world_picture_records+8
    cmp.b #$11
    bne .L10
    lda.b #$03
    sta.b world_picture_routines
.L10:
    plp
    rts
