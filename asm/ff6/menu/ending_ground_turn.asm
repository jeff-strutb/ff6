; The turned and tilted ground of the ending: mode 7 tables, one set of numbers for every two lines.

; @routine C3:DDD2 EndingGroundTables
; WHAT IT DOES: Works out the mode 7 tables that show the ground turned by an angle and seen at a
; slant.
; HOW: The angle's cosine and sine go to $CB and $C9, without sign and halved, and with sign to $EB
; and $ED. From the last pair of lines up, both are divided by the high byte of a distance that
; starts at $C5 and shrinks by $C7 each step. The cosines go to the table at $0602, the sines
; to $07C4 and their negatives to $0986, each number twice. The hardware divider has its few
; cycles between the last write and the read.
; WAITS: no.
; Entry: the angle at $C3, 256 to a turn; the distance at $C5; its step at $C7. Exit: nothing.
    %at($C3DDD2, $C3ED22)
EndingGroundTables:
    phb
    lda.b #$00
    pha
    plb
    rep #$20
    lda.b ending_ground_angle
    jsr.w EndingCosine
    sta.b menu_scratch_byte_1
    sta.b menu_scratch_address_2
    lda.b menu_scratch_byte_1
    bpl .L1
    eor.w #$FFFF
    inc a
.L1:
    sta.b menu_scratch_byte_1
    lsr a
    sta.b ending_ground_cosine
    lda.b ending_ground_angle
    jsr.w EndingSine
    sta.b menu_scratch_byte_1
    sta.b menu_scratch_bank_2
    lda.b menu_scratch_byte_1
    bpl .L2
    eor.w #$FFFF
    inc a
.L2:
    sta.b menu_scratch_byte_1
    lsr a
    sta.b ending_ground_sine
    ldy.w #ver($01BE,$01C0)
    lda.b ending_ground_distance
    sta.b menu_scratch_address_1
.L3:
    lda.b ending_ground_cosine
    sta.w WRDIVL
    sep #$20
    lda.b menu_scratch_address_1+1
    sta.w WRDIVB
    nop
    nop
    nop
    nop
    nop
    rep #$20
    lda.b menu_scratch_address_2
    bpl .L4
    lda.w RDDIVL
    eor.w #$FFFF
    inc a
    bra .L5
.L4:
    lda.w RDDIVL
.L5:
    sta.w ending_ground_cosines,y
    sta.w ending_ground_cosines+2,y
    lda.b ending_ground_sine
    sta.w WRDIVL
    sep #$20
    lda.b menu_scratch_address_1+1
    sta.w WRDIVB
    nop
    nop
    rep #$20
    lda.b menu_scratch_address_1
    sec
    sbc.b ending_ground_step
    sta.b menu_scratch_address_1
    lda.b menu_scratch_bank_2
    bpl .L6
    lda.w RDDIVL
    eor.w #$FFFF
    inc a
    bra .L7
.L6:
    lda.w RDDIVL
.L7:
    sta.w ending_ground_sines,y
    sta.w ending_ground_sines+2,y
    eor.w #$FFFF
    inc a
    sta.w ending_ground_sines_negative,y
    sta.w ending_ground_sines_negative+2,y
    dey
    dey
    dey
    dey
    bpl .L3
    sep #$20
    plb
    rts

; @routine C3:DE76 EndingCosine
; WHAT IT DOES: Gives the cosine of an angle.
; HOW: The sine a quarter turn further on.
; WAITS: no.
; Entry: A is the angle, 256 to a turn. Exit: A is the cosine, a signed fraction of $7FFF.
    %at($C3DE76, $C3EDC6)
EndingCosine:
    clc
    adc.w #$0040

; @routine C3:DE7A EndingSine
; WHAT IT DOES: Gives the sine of an angle.
; HOW: From a table of 256 words.
; WAITS: no.
; Entry: A is the angle, 256 to a turn. Exit: A is the sine, a signed
; fraction of $7FFF.
    %at($C3DE7A, $C3EDCA)
EndingSine:
    and.w #$00FF
    asl a
    tax
    lda.l sine_words,x
    rts
