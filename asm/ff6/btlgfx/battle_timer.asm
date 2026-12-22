; The event timer as it is shown in a battle: minutes and seconds in five tiles.

; @routine C2:B8F3 BattleGfxDivideWords
; WHAT IT DOES: Divides one 16-bit number by another.
; HOW: Bit by bit, as on paper: the dividend moves up through $32, and whenever the divisor
; fits it is taken off there and a 1 goes into the quotient. The dividend is used up. The
; carry that comes in ends in its top bit and changes nothing else. If either number is 0
; both results are 0.
; WAITS: no.
; Entry: $2C the dividend, $2E the divisor, c the carry.
; Exit: $30 the quotient, $32 the remainder; the carry as given if a number was 0, else false.
    %at($C2B8F3, $C2B893)
BattleGfxDivideWords:
    phx
    rep #$20
    stz.b battle_nmi_scratch_3
    stz.b battle_nmi_scratch_4
    lda.b battle_nmi_scratch_1
    beq .L3
    lda.b battle_nmi_scratch_2
    beq .L3
    ldx.w #$0010
.L1:
    rol.b battle_nmi_scratch_1
    rol.b battle_nmi_scratch_4
    lda.b battle_nmi_scratch_4
    sec
    sbc.b battle_nmi_scratch_2
    sta.b battle_nmi_scratch_4
    bcs .L2
    lda.b battle_nmi_scratch_4
    adc.b battle_nmi_scratch_2
    sta.b battle_nmi_scratch_4
    clc
.L2:
    rol.b battle_nmi_scratch_3
    dex
    bne .L1
.L3:
    lda.w #$0000
    sep #$20
    plx
    rts

; @routine C2:B925 BattleGfxDrawTimer
; WHAT IT DOES: Works out the five tiles of the event timer, once a second.
; HOW: Only if bit 6 of $ECEF says that the timer is shown. $628F counts 60 frames down in
; between, which with the frame of the drawing makes 61. The timer's frames at $1189 are
; divided by 60 and again by 60. A minute's first digit is left blank when it is 0.
; WAITS: no.
; Entry: the carry goes into the first division, where it has no effect. Exit: nothing.
    %at($C2B925, $C2B8C5)
BattleGfxDrawTimer:
    lda.w battle_timer_flags
    and.b #$40
    bne .L1
    rtl
.L1:
    lda.w battle_timer_wait
    beq .L2
    dec.w battle_timer_wait
    rtl
.L2:
    lda.b #$3C
    sta.w battle_timer_wait
    lda.l bank0(timer_1_frames)
    sta.b battle_nmi_scratch_1
    lda.l bank0(timer_1_frames)+1
    sta.b battle_nmi_scratch_1+1
    ldx.w #$003C
    stx.b battle_nmi_scratch_2
    jsr.w BattleGfxDivideWords
    ldx.b battle_nmi_scratch_3
    stx.b battle_nmi_scratch_1
    ldx.w #$003C
    stx.b battle_nmi_scratch_2
    jsr.w BattleGfxDivideWords
    tdc
    tax
    lda.b battle_nmi_scratch_3
.L3:
    sec
    sbc.b #$0A
    bcc .L4
    inx
    bra .L3
.L4:
    clc
if !JP == 0
    adc.b #$BE
else
    adc.b #$5D
endif
    sta.w battle_timer_tiles+2
    txa
    bne .L5
    lda.b #$FF
    bra .L6
.L5:
    clc
if !JP == 0
    adc.b #$B4
else
    adc.b #$53
endif
.L6:
    sta.w battle_timer_tiles
    tdc
    tax
    lda.b battle_nmi_scratch_4
.L7:
    sec
    sbc.b #$0A
    bcc .L8
    inx
    bra .L7
.L8:
    clc
if !JP == 0
    adc.b #$BE
else
    adc.b #$5D
endif
    sta.w battle_timer_tiles+8
    txa
    clc
if !JP == 0
    adc.b #$B4
else
    adc.b #$53
endif
    sta.w battle_timer_tiles+6
if !JP == 0
    lda.b #$C1
else
    lda.b #$CF
endif
    sta.w battle_timer_tiles+4
    rtl
