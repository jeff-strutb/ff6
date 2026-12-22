; The stars that fly past on the game's last screen: 128 sprites, four bytes of each table a star.

; @routine E5:F98E EndingStarStart
; WHAT IT DOES: Starts one star of the last screen near the middle, with its place, its speed and
; its nearness taken at random.
; HOW: Three bytes of the random table: the first by a counter that goes up by one a star, each
; of the others at the place the one before it names. From them: speed across 0 to 7, place across
; $60 to $9F; speed down 1 to 7, place down $60 to $7F; nearness 0 to 63 and how fast it grows, 1
; to 15. A star with a speed of 4 or more and a growth under 7 grows twice as fast from half the
; nearness. The interrupt moves the star away from the middle, and shows a bigger tile the nearer
; it is. The table is reached through words, whose high bytes $0501 and $0503 are taken as they
; are: $0503 is never set here, so what the map left there picks the bytes.
; WAITS: no.
; Entry: the star, 4 to $200 in fours. Exit: nothing.
    %at($E5F98E, $E5F98E)
EndingStarStart:
    ldx.b the_end_random_place
    inc.b the_end_random_place
    lda.l random_table,x
    sta.b the_end_random_number
    and.b #$07
    sta.b the_end_scratch
    sta.w the_end_star_speed_x,y
    lda.b the_end_random_number
    and.b #$3F
    clc
    adc.b #$60
    sta.w the_end_star_x,y
    ldx.b the_end_random_number
    lda.l random_table,x
    sta.b the_end_random_number
    and.b #$07
    bne .L1
    inc a
.L1:
    sta.w the_end_star_speed_y,y
    ora.b the_end_scratch
    sta.b the_end_star_speeds
    lda.b the_end_random_number
    and.b #$1F
    clc
    adc.b #$60
    sta.w the_end_star_y,y
    ldx.b the_end_random_number
    lda.l random_table,x
    and.b #$3F
    sta.w the_end_star_nearness,y
    and.b #$0F
    bne .L2
    inc a
.L2:
    sta.w the_end_star_growth,y
    lda.b the_end_star_speeds
    cmp.b #$04
    bcc .L3
    lda.w the_end_star_growth,y
    cmp.b #$07
    bcs .L3
    asl a
    sta.w the_end_star_growth,y
    lda.w the_end_star_nearness,y
    lsr a
    sta.w the_end_star_nearness,y
    bra .L3
    %at($E5FA06, $E5FA06)
.L3:
    lda.b #$1F
    sta.w the_end_star_tile,y
    lda.b #$38
    sta.w the_end_star_look,y
    lda.b #$00
    sta.w the_end_star_stage,y
    rts

; @routine E5:FA16 EndingStarsRenew
; WHAT IT DOES: Starts afresh every star of the last screen that has left it.
; HOW: Goes through the 128 stars from the last to the first; the interrupt puts $FF in the speed
; across of one that is gone.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($E5FA16, $E5FA16)
EndingStarsRenew:
    ldy.w #$0200
.L1:
    lda.w the_end_star_speed_x,y
    bpl .L2
    jsr.w EndingStarStart
.L2:
    dey
    dey
    dey
    dey
    bne .L1
    rts
