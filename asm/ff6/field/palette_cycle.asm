; Colours that move by themselves on a map: water that flows, lamps that glow.

; @routine C0:8D17 MapPaletteCycleLoad
; WHAT IT DOES: Sets up the two moving groups of colours that the map asks for.
; HOW: The map's $053A, less one, picks 12 bytes at C0:9825, six for each group;
; they go into its record in another order and the two counters start at 0. With
; $053A at 0 nothing is set up.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C08D17, $C08C4C)
MapPaletteCycleLoad:
    lda.w map_palette_cycle
    bne .L1
    rts
.L1:
    dec a
    sta.w WRMPYA
    lda.b #$0C
    sta.w WRMPYB
    nop
    nop
    nop
    ldx.w RDMPYL
    ldy.b zero_word
.L2:
    lda.l palette_cycle_table,x
    sta.w palette_cycle_kind,y
    lda.l palette_cycle_table+1,x
    sta.w palette_cycle_speed,y
    lda.l palette_cycle_table+2,x
    sta.w palette_cycle_start,y
    lda.l palette_cycle_table+3,x
    sta.w palette_cycle_length,y
    lda.l palette_cycle_table+4,x
    sta.w palette_cycle_source,y
    lda.l palette_cycle_table+5,x
    sta.w palette_cycle_source+1,y
    lda.b #$00
    sta.w palette_cycle_frames,y
    sta.w palette_cycle_step,y
    rep #$21
    txa
    adc.w #$0006
    tax
    tdc
    sep #$20
    tya
    clc
    adc.b #$08
    tay
    cmp.b #$10
    bne .L2
    rts

; @routine C0:8D74 MapPaletteCycleStep
; WHAT IT DOES: Each frame, moves the map's two groups of colours on.
; HOW: By the group's kind: 0 only counts; 1 turns the colours round by one
; place each time the count of steps is full; 2 copies the step's colours from
; ROM; 3 darkens the colours by the step's share. Kinds 2 and 3 do it every
; frame, whether the step changed or not.
; WAITS: no.
; Entry: A's high byte, zero in practice, reaches the indexes. Exit: nothing.
    %at($C08D74, $C08CA9)
MapPaletteCycleStep:
    lda.w map_palette_cycle
    beq .L6
    ldy.b zero_word
.L1:
    lda.w palette_cycle_kind,y
    bmi .L5
    and.b #$F0
    lsr a
    lsr a
    lsr a
    lsr a
    bne .L2
    jsr.w MapPaletteCycleCount
    cmp.b #$00
    bne .L5
    jmp.w .L5
.L2:
    dec a
    bne .L3
    jsr.w MapPaletteCycleCount
    cmp.b #$00
    bne .L5
    jsr.w MapPaletteRotate
    jmp.w .L5
.L3:
    dec a
    bne .L4
    jsr.w MapPaletteCycleCount
    phy
    jsr.w MapPaletteCopyFrame
    ply
    jmp.w .L5
.L4:
    dec a
    bne .L5
    jsr.w MapPaletteCycleCount
    phy
    jsr.w MapPaletteGlow
    ply
.L5:
    tya
    clc
    adc.b #$08
    tay
    cmp.b #$10
    beq .L6
    jmp.w .L1
.L6:
    rts

; @routine C0:8DC8 MapPaletteCycleCount
; WHAT IT DOES: Counts a frame for one group of colours and tells when it has
; been through all its steps.
; HOW: The frame count goes back to 0 at the frames of a step and the step moves
; on; the step goes back to 0 at the number of steps.
; WAITS: no.
; Entry: A's high byte is only handed back, Y the group's record.
; Exit: 0 when the steps start over, else 1 with A's high byte as it was.
    %at($C08DC8, $C08CFD)
MapPaletteCycleCount:
    lda.w palette_cycle_frames,y
    inc a
    sta.w palette_cycle_frames,y
    cmp.w palette_cycle_speed,y
    bne .L1
    lda.b #$00
    sta.w palette_cycle_frames,y
    lda.w palette_cycle_step,y
    inc a
    sta.w palette_cycle_step,y
    lda.w palette_cycle_kind,y
    and.b #$0F
    cmp.w palette_cycle_step,y
    bne .L1
    tdc
    sta.w palette_cycle_step,y
    rts
.L1:
    lda.b #$01
    rts

; @routine C0:8E04 MapPaletteGlow
; WHAT IT DOES: Darkens a group of colours by the present step's share, so that
; over the steps they glow and dim.
; HOW: C0:8DF2 has the shares, in 256ths: up from $70 to $F0 and down again.
; Each channel of the untouched palette at $7E:7200 is multiplied by it, and the
; colour put together at $7E:7400. $1E and $1F are scratch.
; WAITS: no.
; Entry: A's high byte, zero in practice, reaches the indexes; Y the group's
; record. Exit: 0.
    %at($C08E04, $C08D39)
MapPaletteGlow:
    lda.w palette_cycle_step,y
    tax
    lda.l palette_glow_shares,x
    sta.w WRMPYA
    lda.w palette_cycle_start,y
    tax
    lda.w palette_cycle_length,y
    inc a
    inc a
    tay
.L1:
    lda.l background_colours_kept,x
    and.b #$1F
    sta.w WRMPYB
    nop
    nop
    nop
    lda.w RDMPYH
    and.b #$1F
    sta.b field_scratch_3
    lda.l background_colours_kept+1,x
    and.b #$7C
    sta.w WRMPYB
    nop
    nop
    nop
    lda.w RDMPYH
    and.b #$7C
    sta.b field_scratch_3+1
    rep #$20
    lda.l background_colours_kept,x
    and.w #$03E0
    lsr a
    lsr a
    sep #$20
    sta.w WRMPYB
    nop
    nop
    nop
    lda.w RDMPYH
    and.b #$F8
    rep #$20
    asl a
    asl a
    ora.b field_scratch_3
    sta.l background_colours,x
    tdc
    sep #$20
    inx
    inx
    dey
    dey
    bne .L1
    rts

; @routine C0:8E6B MapPaletteCopyFrame
; WHAT IT DOES: Copies the present step's colours of a group from ROM.
; HOW: The colours of the steps lie 32 bytes apart in E6:F200, from the group's
; own start on; they go to $7E:7400 through the pointer at $2A.
; WAITS: no.
; Entry: A's high byte, zero in practice, reaches the step; Y the group's
; record. Exit: 0.
    %at($C08E6B, $C08DA0)
MapPaletteCopyFrame:
    lda.w palette_cycle_start,y
    clc
    adc.b #$00
    sta.b field_scratch_pointer
    lda.b #$74
    sta.b field_scratch_pointer+1
    lda.b #$7E
    sta.b field_scratch_pointer+2
    lda.w palette_cycle_step,y
    rep #$20
    asl a
    asl a
    asl a
    asl a
    asl a
    clc
    adc.w palette_cycle_source,y
    tax
    tdc
    sep #$20
    lda.w palette_cycle_length,y
    tay
    iny
    iny
    rep #$20
.L1:
    lda.l palette_cycle_colors,x
    sta.b [field_scratch_pointer]
    inc.b field_scratch_pointer
    inc.b field_scratch_pointer
    inx
    inx
    dey
    dey
    bne .L1
    tdc
    sep #$20
    rts

; @routine C0:8EA9 MapPaletteRotate
; WHAT IT DOES: Turns a group of colours round by one place.
; HOW: The first colour at $7E:7400 is kept at $1E, the others move down by one,
; and it goes in last; $20 is the last one's place.
; WAITS: no.
; Entry: A's high byte, zero in practice, reaches the index; Y the group's
; record. Exit: 0.
    %at($C08EA9, $C08DDE)
MapPaletteRotate:
    lda.w palette_cycle_start,y
    tax
    clc
    adc.w palette_cycle_length,y
    sta.b field_scratch_4
    stz.b field_scratch_4+1
    rep #$20
    lda.l background_colours,x
    sta.b field_scratch_3
.L1:
    lda.l background_colours+2,x
    sta.l background_colours,x
    inx
    inx
    cpx.b field_scratch_4
    bne .L1
    lda.b field_scratch_3
    sta.l background_colours,x
    tdc
    sep #$20
    rts
