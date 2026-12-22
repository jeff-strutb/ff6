; World map effect: the airship shakes and sinks while pieces fly off it.

; @routine EE:51C1 WorldBreakupStart
; WHAT IT DOES: Starts the effect of the shaking airship that loses pieces, and shows its first frame.
; HOW: Copies the sprite palette at $7E:E1C0 over the one at $7E:E140, sets the effect's counters,
; empties the first six places for pieces and changes the effect's number to that of the running one
; ($11). The picture turn at $B650 is left as it is found.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($EE51C1, $EE51BB)
WorldBreakupStart:
    php
    phb
    sep #$20
    lda.b #$7E
    pha
    plb
    rep #$30
    ldx.w #$0000
.L1:
    lda.w world_sprite_colors+192,x
    sta.w world_sprite_colors+64,x
    inx
    inx
    cpx.w #$0020
    bne .L1
    tdc
    sta.w world_picture_work+12
    sep #$20
    lda.b #$0A
    sta.w world_picture_work+2
    tdc
    sta.w world_picture_work+8
    sta.w world_picture_work+9
    sta.w world_picture_work+4
    lda.b #$02
    sta.w world_picture_work+6
    lda.b #$59
    sta.w world_picture_work+11
    ldx.w #$0000
.L2:
    tdc
    sta.w world_picture_records,x
    txa
    clc
    adc.b #$08
    tax
    cpx.w #$0030
    bne .L2
    lda.b #$11
    sta.b world_picture_routines
    bra WorldBreakupFrame

; @routine EE:5211 WorldBreakupStep
; WHAT IT DOES: The running effect's door in the table of effects.
; HOW: Saves the flags and the data bank and runs on into the frame's work.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($EE5211, $EE520B)
WorldBreakupStep:
    php
    phb

; @routine EE:5213 WorldBreakupFrame
; WHAT IT DOES: One frame of the airship that shakes and sinks: moves it, moves the pieces that fly
; off, and starts a new piece when there is room and chance has it.
; HOW: Every third frame the height goes down by 1/8 dot and a new jolt of -1 to 2 dots each way is
; read from the ROM at C5:0000, which serves as chance; the airship is sprite object 6 at 128 plus
; the jolt across. Its two pictures change every eight frames. The five pieces go to objects 0 to 4,
; and each frame another one is written first, so that they take turns at being in front. A piece
; falls 3 dots a frame and goes through pictures $5B to $5E. The place tried for a new piece is two
; behind the one now first; by an original slip a first piece of 1 gives place 4 as well, not 3, so
; place 3 is never filled.
; WAITS: no.
; Entry: the effect's work RAM. Exit: nothing.
    %at($EE5213, $EE520D)
WorldBreakupFrame:
    sep #$20
    lda.b #$7E
    pha
    plb
    lda.w world_picture_work+6
    dec a
    bne .L1
    rep #$20
    lda.w world_picture_work+10
    clc
    adc.w #$0020
    sta.w world_picture_work+10
    lda.w world_picture_work+4
    tax
    inc a
    inc a
    sta.w world_picture_work+4
    sep #$20
    lda.l sound_program_start,x
    and.b #$03
    sec
    sbc.b #$01
    sta.w world_picture_work+8
    lda.l sound_program_start+1,x
    and.b #$03
    sec
    sbc.b #$01
    sta.w world_picture_work+9
    lda.b #$03
.L1:
    sta.w world_picture_work+6
    lda.w world_picture_work+2
    dec a
    beq .L2
    sta.w world_picture_work+2
    bra .L3
.L2:
    lda.w world_picture_work
    dec a
    sta.w world_picture_work
    lda.b #$08
    sta.w world_picture_work+2
.L3:
    lda.w world_picture_work
    and.b #$01
    inc a
    sta.w world_picture_list+48
    lda.w world_picture_work+8
    clc
    adc.b #$80
    sta.w world_picture_list+50
    lda.w world_picture_work+9
    clc
    adc.w world_picture_work+11
    sta.w world_picture_list+52
    ldy.w #$0000
    tdc
    lda.w world_picture_work+12
    tax
.L4:
    sep #$20
    lda.w world_picture_records,x
    beq .L7
    lda.w world_picture_records+2,x
    dec a
    bne .L6
    lda.w world_picture_records,x
    inc a
    cmp.b #$5F
    bcc .L5
    lda.b #$00
.L5:
    sta.w world_picture_records,x
    lda.w world_picture_records+1,x
.L6:
    sta.w world_picture_records+2,x
    lda.w world_picture_records,x
.L7:
    sta.w world_picture_list,y
    lda.w world_picture_records+7,x
    clc
    adc.b #$03
    sta.w world_picture_records+7,x
    sta.w world_picture_list+4,y
    rep #$21
    lda.w world_picture_records+3,x
    adc.w world_picture_records+5,x
    sta.w world_picture_records+5,x
    sep #$20
    xba
    sta.w world_picture_list+2,y
    rep #$21
    txa
    adc.w #$0008
    cmp.w #$0028
    bcc .L8
    tdc
.L8:
    tax
    tya
    clc
    adc.w #$0008
    tay
    cmp.w #$0028
    bne .L4
    lda.w world_picture_work+12
    clc
    adc.w #$0008
    cmp.w #$0028
    bcc .L9
    tdc
.L9:
    sta.w world_picture_work+12
    tax
    txa
    sec
    sbc.w #$0010
    bpl .L10
    lda.w #$0020
.L10:
    tay
    sep #$20
    lda.w world_picture_records,y
    bne .L11
    ldx.w world_picture_work+4
    lda.l battle_program_start,x
    cmp.b #$20
    bcc .L11
    lda.b #$5B
    sta.w world_picture_records,y
    lda.l world_program_start,x
    and.b #$03
    inc a
    sta.w world_picture_records+1,y
    sta.w world_picture_records+2,y
    ldx.w world_picture_work+4
    rep #$20
    lda.l btlgfx_program_start,x
    and.w #$01FF
    sta.b world_scratch_1
    lda.w #$0100
    sbc.b world_scratch_1
    sta.w world_picture_records+3,y
    lda.w #$8400
    sta.w world_picture_records+5,y
    sep #$20
    lda.w world_picture_list+52
    sta.w world_picture_records+7,y
.L11:
    plb
    plp
    rts
