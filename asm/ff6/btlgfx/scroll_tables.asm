; The line by line scroll tables of the battle's layers, and the waves in them.

; @routine C1:07EA BattleGfxUpdateScrollTables
; WHAT IT DOES: Writes this frame's scrolling into the tables that HDMA sends line by
; line: the shaking of the screen, an animation's place, and the wave some battle
; backgrounds have.
; HOW: Only the first 32 or 64 lines of each table are written here, from unshifted
; copies. The shake at $64B0 moves the background, unless $62C1 holds it; the
; layer an animation is drawn on takes the animation's place at $64B4 instead, unless
; $62A9 says that it shakes too. Scroll table 6 has 32 such lines and table 8 has 64.
; With $6283 set the background gets a wave from the sine tables in place of the shake,
; moving on with the frame counter. $6197 asks for the second window's edges to be
; set back first, from the clean table at $9A1F.
; WAITS: no.
; Entry: the high byte of A, always 0, goes into $0045. Exit: nothing.
    %at($C107EA, $C107D2)
BattleGfxUpdateScrollTables:
    lda.w background_wave_on
    tax
    stx.b battle_nmi_scratch_13
    sep #$10
    rep #$20
    lda.w window_restore_asked
    beq .L2
    stz.w window_restore_asked
    tdc
    tax
.L1:
    lda.w effect_window_lines,x
    sta.w window_table_live+2,x
    lda.w effect_window_lines+152,x
    sta.w window_table_live+154,x
    lda.w effect_window_lines+304,x
    sta.w window_table_live+306,x
    lda.w effect_window_lines+456,x
    sta.w window_table_live+458,x
    inx
    inx
    inx
    inx
    cpx.b #$98
    bne .L1
.L2:
    stz.b battle_nmi_scratch_5
    tdc
    sep #$20
    tax
    lda.w scroll_table_choice
    and.b #$7F
    cmp.b #$06
    bne .L3
    inc.b battle_nmi_scratch_5
    bra .L4
.L3:
    cmp.b #$08
    bne .L4
    lda.b #$80
    sta.b battle_nmi_scratch_5+1
.L4:
    rep #$20
    lda.w shake_across
    sta.b battle_nmi_scratch_6
    lda.w shake_down
    sta.b battle_nmi_scratch_7
    lda.w scroll_table_choice
    and.w #$007F
    beq .L6
    lda.w layer1_shakes_along
    and.w #$00FF
    beq .L5
    lda.w shake_across
    sta.b battle_nmi_scratch_8
    sta.w scroll_table_a
    lda.w shake_down
    sta.b battle_nmi_scratch_9
    sta.w scroll_table_a+2
    bra .L6
.L5:
    lda.w animation_a_scroll_x
    sta.b battle_nmi_scratch_8
    sta.w scroll_table_a
    lda.w animation_a_scroll_y
    dec a
    sta.b battle_nmi_scratch_9
    sta.w scroll_table_a+2
.L6:
    lda.w background_shake_off
    and.w #$00FF
    beq .L7
    stz.b battle_nmi_scratch_6
    stz.b battle_nmi_scratch_7
.L7:
    lda.b battle_nmi_scratch_5
    bpl .L8
    lda.w layer1_line_shifts,x
    clc
    adc.b battle_nmi_scratch_8
    sta.w scroll_table_a,x
    lda.w layer1_line_shifts+2,x
    clc
    adc.b battle_nmi_scratch_9
    sta.w scroll_table_a+2,x
    lda.w layer1_line_shifts+64,x
    clc
    adc.b battle_nmi_scratch_8
    sta.w scroll_table_a+64,x
    lda.w layer1_line_shifts+66,x
    clc
    adc.b battle_nmi_scratch_9
    sta.w scroll_table_a+66,x
    lda.w layer1_line_shifts+128,x
    clc
    adc.b battle_nmi_scratch_8
    sta.w fall_speeds,x
    lda.w layer1_line_shifts+130,x
    clc
    adc.b battle_nmi_scratch_9
    sta.w fall_speeds+2,x
    lda.w layer1_line_shifts+192,x
    clc
    adc.b battle_nmi_scratch_8
    sta.w fall_speeds+64,x
    lda.w layer1_line_shifts+194,x
    clc
    adc.b battle_nmi_scratch_9
    sta.w fall_speeds+66,x
    bra .L9
.L8:
    beq .L9
    lda.w layer1_line_shifts,x
    clc
    adc.b battle_nmi_scratch_8
    sta.w scroll_table_a,x
    lda.w layer1_line_shifts+2,x
    clc
    adc.b battle_nmi_scratch_9
    sta.w scroll_table_a+2,x
    lda.w layer1_line_shifts+64,x
    clc
    adc.b battle_nmi_scratch_8
    sta.w scroll_table_a+64,x
    lda.w layer1_line_shifts+66,x
    clc
    adc.b battle_nmi_scratch_9
    sta.w scroll_table_a+66,x
.L9:
    lda.b battle_nmi_scratch_13
    bne .L10
    lda.w layer2_line_shifts,x
    clc
    adc.b battle_nmi_scratch_6
    sta.w scroll_table_b,x
    lda.w layer2_line_shifts+2,x
    clc
    adc.b battle_nmi_scratch_7
    sta.w scroll_table_b+2,x
    lda.w layer2_line_shifts+64,x
    clc
    adc.b battle_nmi_scratch_6
    sta.w scroll_table_b+64,x
    lda.w layer2_line_shifts+66,x
    clc
    adc.b battle_nmi_scratch_7
    sta.w scroll_table_b+66,x
.L10:
    inx
    inx
    inx
    inx
    cpx.b #$40
    beq .L11
    jmp.w .L7
.L11:
    tdc
    sep #$20
    tay
    lda.b battle_clock
    lsr a
    and.b #$3E
    tax
    lda.b battle_nmi_scratch_13
    beq .L18
    lda.w battle_background_shown
    cmp.b #$2E
    beq .L13
    cmp.b #$37
    bne .L15
    rep #$20
.L12:
    lda.w wave_tables+64,x
    sta.w scroll_table_b+2,y
    inx
    inx
    txa
    and.w #$003F
    tax
    iny
    iny
    iny
    iny
    cpy.b #$80
    bne .L12
    bra .L17
.L13:
    rep #$20
.L14:
    lda.w wave_tables+128,x
    sta.w scroll_table_b+2,y
    inx
    inx
    txa
    and.w #$003F
    tax
    iny
    iny
    iny
    iny
    cpy.b #$80
    bne .L14
    bra .L17
.L15:
    rep #$20
.L16:
    lda.w wave_tables+64,x
    sta.w scroll_table_b,y
    sta.w scroll_table_b+2,y
    inx
    inx
    txa
    and.w #$003F
    tax
    iny
    iny
    iny
    iny
    cpy.b #$80
    bne .L16
.L17:
    tdc
    sep #$20
.L18:
    rep #$10
    rts

; @routine C1:0D5C BattleGfxMakeWaveTables
; WHAT IT DOES: Makes the eight sine waves the display uses for ripples, heights 0 to 14
; in steps of 2.
; HOW: 32 words each, one after the other from $E7BF.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C10D5C, $C10D3F)
BattleGfxMakeWaveTables:
    ldx.w #ver($E7BF,$E78F)
    stz.b display_scratch_11
.L1:
    tdc
    jsr.w BattleGfxMakeWaveTable
    lda.b display_scratch_11
    clc
    adc.b #$02
    sta.b display_scratch_11
    rep #$20
    txa
    clc
    adc.w #$0040
    tax
    tdc
    sep #$20
    cpx.w #ver($E9BF,$E98F)
    bne .L1
    rts

; @routine C1:0D7D BattleGfxMakeWaveTable
; WHAT IT DOES: Makes one full sine wave of 32 words.
; HOW: The circle has 256 parts of two bytes each in the sine table. The wave starts a
; quarter of the way round, at part 64, and goes on by 8 parts (16 bytes) for each of
; the 64 bytes' words, which follow each other.
; WAITS: no.
; Entry: X where the table goes in bank $7E, $0024 the height. Exit: nothing.
    %at($C10D7D, $C10D60)
BattleGfxMakeWaveTable:
    lda.b #$10
    sta.b display_scratch_6
    lda.b #$40
    sta.b display_scratch_7
    stz.b display_scratch_7+1
    stz.b display_scratch_10
    bra BattleGfxWriteWave

; @routine C1:0D8B BattleGfxMakeWaveInPairs
; WHAT IT DOES: Makes a sine wave in every other word of a scroll table.
; HOW: Sets the flag for steps of four bytes and goes on in the common part.
; WAITS: no.
; Entry: A the angle it starts at, X where it goes in bank $7E, $001A the angle's step,
; $001C the table's size in bytes, $0024 the height. Exit: nothing.
    %at($C10D8B, $C10D6E)
BattleGfxMakeWaveInPairs:
    pha
    lda.b #$01
    sta.b display_scratch_10
    pla

; @routine C1:0D91 BattleGfxWriteWave
; WHAT IT DOES: Writes a sine wave into a table in bank $7E.
; HOW: Each word is the sine of the angle at $0016 times the height, less 2. $0022 says
; whether the words follow each other or every other one is skipped; the sine routine
; uses $0022 itself, so it is read once at the start. The place in the table loses its
; high byte at each call, so the size at $001C must not pass 256.
; WAITS: no.
; Entry: A the angle it starts at, X where it goes, $001A the angle's step, $001C the
; size in bytes, $0022 the flag, $0024 the height. Exit: nothing.
    %at($C10D91, $C10D74)
BattleGfxWriteWave:
    phx
    sta.b display_scratch_4
    stx.b display_scratch_1
    lda.b #$7E
    sta.b display_scratch_2
    stz.b display_scratch_6+1
    phb
    lda.b #$00
    pha
    plb
    tdc
    tay
    lda.b display_scratch_4
    rep #$20
    asl a
    sta.b display_scratch_4
    lda.b display_scratch_10
    and.w #$0001
    beq .L2
.L1:
    sep #$10
    jsr.w BattleGfxSineTimesByteForWaves
    rep #$10
    dec a
    dec a
    sta.b [display_scratch_1],y
    lda.b display_scratch_4
    clc
    adc.b display_scratch_6
    sta.b display_scratch_4
    iny
    iny
    iny
    iny
    cpy.b display_scratch_7
    bne .L1
    tdc
    rep #$10
    sep #$20
    plb
    plx
    rts
.L2:
    sep #$10
    jsr.w BattleGfxSineTimesByteForWaves
    rep #$10
    dec a
    dec a
    sta.b [display_scratch_1],y
    lda.b display_scratch_4
    clc
    adc.b display_scratch_6
    sta.b display_scratch_4
    iny
    iny
    cpy.b display_scratch_7
    bne .L2
    tdc
    rep #$10
    sep #$20
    plb
    plx
    rts

; @routine C1:0F00 BattleGfxFillScrollDown
; WHAT IT DOES: Sets the scrolling down of a whole scroll table to -1, its rest.
; HOW: The second word of each of the 151 lines from $43F5.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C10F00, $C10EE3)
BattleGfxFillScrollDown:
    rep #$20
    tdc
    tax
    lda.w #$FFFF
.L1:
    sta.w scroll_table_a+2,x
    inx
    inx
    inx
    inx
    cpx.w #$025C
    bne .L1
    tdc
    sep #$20
    rts
