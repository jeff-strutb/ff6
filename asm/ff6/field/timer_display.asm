; The countdown shown on the map: its digits and their tiles.

; @routine C0:6A04 FieldTimerDraw
; WHAT IT DOES: Shows the first timer as minutes and seconds at the lower right
; of the screen, if the timer is one that is shown.
; HOW: Bit 6 of the timer's flags says whether it is shown. The count is in frames;
; the hardware divides it by 60, 10, 6 and 10 for the four digits, kept at $1A to
; $1D from the tens of minutes down. Five sprites: four digits and the colon.
; WAITS: no.
; Entry: a, only its high byte counts (high byte of the index into the digit
; tiles). Exit: nothing.
    %at($C06A04, $C06A04)
FieldTimerDraw:
    lda.w timer_1_flags
    and.b #$40
    bne .L1
    rts
.L1:
    ldx.w timer_1_frames
    stx.w WRDIVL
    lda.b #$3C
    sta.w WRDIVB
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    ldx.w RDDIVL
    stx.w WRDIVL
    lda.b #$0A
    sta.w WRDIVB
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    lda.w RDMPYL
    sta.b field_scratch_2+1
    ldx.w RDDIVL
    stx.w WRDIVL
    lda.b #$06
    sta.w WRDIVB
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    lda.w RDMPYL
    sta.b field_scratch_2
    ldx.w RDDIVL
    stx.w WRDIVL
    lda.b #$0A
    sta.w WRDIVB
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    lda.w RDMPYL
    sta.b field_scratch_1+1
    lda.w RDDIVL
    sta.b field_scratch_1
    lda.b #$CC
    sta.w sprite_table+13
    sta.w sprite_table+17
    sta.w sprite_table+21
    sta.w sprite_table+25
    sta.w sprite_table+29
    lda.b #$C8
    sta.w sprite_table+12
    lda.b #$D0
    sta.w sprite_table+16
    lda.b #$D8
    sta.w sprite_table+28
    lda.b #$E0
    sta.w sprite_table+20
    lda.b #$E8
    sta.w sprite_table+24
    lda.b #$31
    sta.w sprite_table+15
    sta.w sprite_table+19
    sta.w sprite_table+23
    sta.w sprite_table+27
    sta.w sprite_table+31
    lda.b #$84
    sta.w sprite_table+30
    lda.b field_scratch_1
    tax
    lda.l timer_digit_tiles,x
    sta.w sprite_table+14
    lda.b field_scratch_1+1
    tax
    lda.l timer_digit_tiles,x
    sta.w sprite_table+18
    lda.b field_scratch_2
    tax
    lda.l timer_digit_tiles,x
    sta.w sprite_table+22
    lda.b field_scratch_2+1
    tax
    lda.l timer_digit_tiles,x
    sta.w sprite_table+26
    rts

; @routine C0:6ADB FieldTimerLoadDigits
; WHAT IT DOES: Puts the tiles of the timer's digits and colon in video memory,
; on maps whose flags ask for them.
; HOW: Bit 7 of the map's flags at $0521 asks. The digits come from the small
; font, whose letters have two bit planes; the other two are sent as zero, and
; so is the next tile, as each digit is the upper left quarter of a 16 by 16
; sprite. Digits 0 to 7 fill a row of 16 tiles, a blank row stands below, and
; 8, 9 and the colon start the next. The last run of zeros ends 24 words short of
; the end of the fourth quarter of that space.
; WAITS: no; the screen has to be off.
; Entry: nothing. Exit: nothing.
    %at($C06ADB, $C06ADB)
FieldTimerLoadDigits:
    lda.w map_flags
    bmi .L1
    rts
.L1:
    lda.b #$80
    sta.w VMAIN
    ldx.w #$7600
    stx.w VMADDL
    ldx.b zero_word
.L2:
    lda.l small_font_digits,x
    eor.l small_font_digits+1,x
    sta.w VMDATAL
    lda.l small_font_digits+1,x
    sta.w VMDATAH
    lda.l small_font_digits+2,x
    eor.l small_font_digits+3,x
    sta.w VMDATAL
    lda.l small_font_digits+3,x
    sta.w VMDATAH
    lda.l small_font_digits+4,x
    eor.l small_font_digits+5,x
    sta.w VMDATAL
    lda.l small_font_digits+5,x
    sta.w VMDATAH
    lda.l small_font_digits+6,x
    eor.l small_font_digits+7,x
    sta.w VMDATAL
    lda.l small_font_digits+7,x
    sta.w VMDATAH
    lda.l small_font_digits+8,x
    eor.l small_font_digits+9,x
    sta.w VMDATAL
    lda.l small_font_digits+9,x
    sta.w VMDATAH
    lda.l small_font_digits+10,x
    eor.l small_font_digits+11,x
    sta.w VMDATAL
    lda.l small_font_digits+11,x
    sta.w VMDATAH
    lda.l small_font_digits+12,x
    eor.l small_font_digits+13,x
    sta.w VMDATAL
    lda.l small_font_digits+13,x
    sta.w VMDATAH
    lda.l small_font_digits+14,x
    eor.l small_font_digits+15,x
    sta.w VMDATAL
    lda.l small_font_digits+15,x
    sta.w VMDATAH
    ldy.w #$0018
.L3:
    stz.w VMDATAL
    stz.w VMDATAH
    dey
    bne .L3
    rep #$21
    txa
    adc.w #$0010
    tax
    tdc
    sep #$20
    cpx.w #$0080
    beq .L4
    jmp.w .L2
.L4:
    ldy.w #$0100
.L5:
    stz.w VMDATAL
    stz.w VMDATAH
    dey
    bne .L5
.L6:
    lda.l small_font_digits,x
    eor.l small_font_digits+1,x
    sta.w VMDATAL
    lda.l small_font_digits+1,x
    sta.w VMDATAH
    lda.l small_font_digits+2,x
    eor.l small_font_digits+3,x
    sta.w VMDATAL
    lda.l small_font_digits+3,x
    sta.w VMDATAH
    lda.l small_font_digits+4,x
    eor.l small_font_digits+5,x
    sta.w VMDATAL
    lda.l small_font_digits+5,x
    sta.w VMDATAH
    lda.l small_font_digits+6,x
    eor.l small_font_digits+7,x
    sta.w VMDATAL
    lda.l small_font_digits+7,x
    sta.w VMDATAH
    lda.l small_font_digits+8,x
    eor.l small_font_digits+9,x
    sta.w VMDATAL
    lda.l small_font_digits+9,x
    sta.w VMDATAH
    lda.l small_font_digits+10,x
    eor.l small_font_digits+11,x
    sta.w VMDATAL
    lda.l small_font_digits+11,x
    sta.w VMDATAH
    lda.l small_font_digits+12,x
    eor.l small_font_digits+13,x
    sta.w VMDATAL
    lda.l small_font_digits+13,x
    sta.w VMDATAH
    lda.l small_font_digits+14,x
    eor.l small_font_digits+15,x
    sta.w VMDATAL
    lda.l small_font_digits+15,x
    sta.w VMDATAH
    ldy.w #$0018
.L7:
    stz.w VMDATAL
    stz.w VMDATAH
    dey
    bne .L7
    rep #$21
    txa
    adc.w #$0010
    tax
    tdc
    sep #$20
    cpx.w #$00A0
    beq .L8
    jmp.w .L6
.L8:
    lda.l small_font_colon
    eor.l small_font_colon+1
    sta.w VMDATAL
    lda.l small_font_colon+1
    sta.w VMDATAH
    lda.l small_font_colon+2
    eor.l small_font_colon+3
    sta.w VMDATAL
    lda.l small_font_colon+3
    sta.w VMDATAH
    lda.l small_font_colon+4
    eor.l small_font_colon+5
    sta.w VMDATAL
    lda.l small_font_colon+5
    sta.w VMDATAH
    lda.l small_font_colon+6
    eor.l small_font_colon+7
    sta.w VMDATAL
    lda.l small_font_colon+7
    sta.w VMDATAH
    lda.l small_font_colon+8
    eor.l small_font_colon+9
    sta.w VMDATAL
    lda.l small_font_colon+9
    sta.w VMDATAH
    lda.l small_font_colon+10
    eor.l small_font_colon+11
    sta.w VMDATAL
    lda.l small_font_colon+11
    sta.w VMDATAH
    lda.l small_font_colon+12
    eor.l small_font_colon+13
    sta.w VMDATAL
    lda.l small_font_colon+13
    sta.w VMDATAH
    lda.l small_font_colon+14
    eor.l small_font_colon+15
    sta.w VMDATAL
    lda.l small_font_colon+15
    sta.w VMDATAH
    ldy.w #$01A0
.L9:
    stz.w VMDATAL
    stz.w VMDATAH
    dey
    bne .L9
    rts
