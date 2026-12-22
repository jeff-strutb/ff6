; Battle animations: waves running through the lines of the background layers.

; @routine C1:ED99 BattleGfxAnimRunWaves
; WHAT IT DOES: Script command: writes the layers' waves into their line tables and moves
; them on by one step.
; HOW: The parameter's bits 2, 1 and 0 name layers 1, 2 and 3, bit 7 the waves down and
; bit 6 the waves across. Layer 3's table holds whole scroll values, so its own scroll is
; added to the wave; the other two get theirs added elsewhere.
; WAITS: no.
; Entry: acc: high byte 0. Exit: A as the last test or step leaves it, and the slot.
    %at($C1ED99, $C1ED34)
BattleGfxAnimRunWaves:
    lda.b [anim_script_at]
    and.b #$04
    beq .L2
    lda.b [anim_script_at]
    bpl .L1
    lda.w layer1_wave_height+1
    sta.b display_scratch_11
    lda.w layer1_wave_speed+1
    sta.b display_scratch_3
    lda.w layer1_wave_start+1
    sta.b display_scratch_4
    ldx.w #ver($63B2,$6382)
    stx.b display_scratch_1
    jsr.w BattleGfxAnimWriteWave
    lda.w layer1_wave_start+1
    clc
    adc.w layer1_wave_speed+1
    sta.w layer1_wave_start+1
.L1:
    lda.b [anim_script_at]
    and.b #$40
    beq .L2
    lda.w layer1_wave_height
    sta.b display_scratch_11
    lda.w layer1_wave_speed
    sta.b display_scratch_3
    lda.w layer1_wave_start
    sta.b display_scratch_4
if !JP == 0
    ldx.w #$63B0
else
    ldx.w #lo16(BattleGfxRowTextWrite)
endif
    stx.b display_scratch_1
    jsr.w BattleGfxAnimWriteWave
    lda.w layer1_wave_start
    clc
    adc.w layer1_wave_speed
    sta.w layer1_wave_start
.L2:
    lda.b [anim_script_at]
    and.b #$02
    beq .L4
    lda.b [anim_script_at]
    bpl .L3
    lda.w layer2_wave_height+1
    sta.b display_scratch_11
    lda.w layer2_wave_speed+1
    sta.b display_scratch_3
    lda.w layer2_wave_start+1
    sta.b display_scratch_4
    ldx.w #ver($6332,$6302)
    stx.b display_scratch_1
    jsr.w BattleGfxAnimWriteWave
    lda.w layer2_wave_start+1
    clc
    adc.w layer2_wave_speed+1
    sta.w layer2_wave_start+1
.L3:
    lda.b [anim_script_at]
    and.b #$40
    beq .L4
    lda.w layer2_wave_height
    sta.b display_scratch_11
    lda.w layer2_wave_speed
    sta.b display_scratch_3
    lda.w layer2_wave_start
    sta.b display_scratch_4
    ldx.w #ver($6330,$6300)
    stx.b display_scratch_1
    jsr.w BattleGfxAnimWriteWave
    lda.w layer2_wave_start
    clc
    adc.w layer2_wave_speed
    sta.w layer2_wave_start
.L4:
    lda.b [anim_script_at]
    and.b #$01
    beq .L6
    lda.b [anim_script_at]
    bpl .L5
    lda.w layer3_wave_height+1
    sta.b display_scratch_11
    lda.w layer3_wave_speed+1
    sta.b display_scratch_3
    lda.w layer3_wave_start+1
    sta.b display_scratch_4
    ldx.w #$4AF7
    stx.b display_scratch_1
    rep #$20
    lda.w layer3_middle_y
    sec
    sbc.w layer3_map_y
    sta.b display_scratch_5
    tdc
    sep #$20
    jsr.w BattleGfxAnimWriteWaveWithScroll
    lda.w layer3_wave_start+1
    clc
    adc.w layer3_wave_speed+1
    sta.w layer3_wave_start+1
.L5:
    lda.b [anim_script_at]
    and.b #$40
    beq .L6
    lda.w layer3_wave_height
    sta.b display_scratch_11
    lda.w layer3_wave_speed
    sta.b display_scratch_3
    lda.w layer3_wave_start
    sta.b display_scratch_4
    ldx.w #$4AF5
    stx.b display_scratch_1
    rep #$20
    lda.w layer3_middle_x
    sec
    sbc.w layer3_map_x
    sta.b display_scratch_5
    tdc
    sep #$20
    jsr.w BattleGfxAnimWriteWaveWithScroll
    lda.w layer3_wave_start
    clc
    adc.w layer3_wave_speed
    sta.w layer3_wave_start
.L6:
    ldx.w animation_slot
    rts

; @routine C1:EEAF BattleGfxAnimSetWaves
; WHAT IT DOES: Script command: chooses the height and the speed of the layers' waves.
; HOW: First parameter: bits 7, 6 and 5 for layers 1, 2 and 3, the speed in the low five.
; Second: bit 7 for the wave down, bit 6 for the one across, the height in the low six, of
; which only bits 1 to 3 count.
; WAITS: no.
; Entry: nothing. Exit: the slot.
    %at($C1EEAF, $C1EE4A)
BattleGfxAnimSetWaves:
    ldy.w #$0001
    lda.b [anim_script_at]
    bpl .L2
    lda.b [anim_script_at],y
    bpl .L1
    and.b #$3F
    sta.w layer1_wave_height+1
    lda.b [anim_script_at]
    and.b #$1F
    sta.w layer1_wave_speed+1
.L1:
    lda.b [anim_script_at],y
    and.b #$40
    beq .L2
    lda.b [anim_script_at],y
    and.b #$3F
    sta.w layer1_wave_height
    lda.b [anim_script_at]
    and.b #$1F
    sta.w layer1_wave_speed
.L2:
    lda.b [anim_script_at]
    and.b #$40
    beq .L4
    lda.b [anim_script_at],y
    bpl .L3
    and.b #$3F
    sta.w layer2_wave_height+1
    lda.b [anim_script_at]
    and.b #$1F
    sta.w layer2_wave_speed+1
.L3:
    lda.b [anim_script_at],y
    and.b #$40
    beq .L4
    lda.b [anim_script_at],y
    and.b #$3F
    sta.w layer2_wave_height
    lda.b [anim_script_at]
    and.b #$1F
    sta.w layer2_wave_speed
.L4:
    lda.b [anim_script_at]
    and.b #$20
    beq .L6
    lda.b [anim_script_at],y
    bpl .L5
    and.b #$3F
    sta.w layer3_wave_height+1
    lda.b [anim_script_at]
    and.b #$1F
    sta.w layer3_wave_speed+1
.L5:
    lda.b [anim_script_at],y
    and.b #$40
    beq .L6
    lda.b [anim_script_at],y
    and.b #$3F
    sta.w layer3_wave_height
    lda.b [anim_script_at]
    and.b #$1F
    sta.w layer3_wave_speed
.L6:
    ldy.b anim_script_at
    iny
    sty.b anim_script_at
    ldx.w animation_slot
    rts

; @routine C1:EF47 BattleGfxAnimWriteWave
; WHAT IT DOES: Writes one turn of a wave into every line of a layer's table.
; HOW: 32 words from the wave's table, round and round, into every other word of the 32
; entries. The count runs down at $12.
; WAITS: no.
; Entry: acc: high byte 0; the height at $24, the start at $16, the address of the first
; word to write at $10. Exit: 0.
    %at($C1EF47, $C1EEE2)
BattleGfxAnimWriteWave:
    lda.b display_scratch_11
    and.b #$0E
    tax
    rep #$20
    lda.l wave_table_places,x
    sta.b display_scratch_10
    lda.b display_scratch_4
    and.w #$00FF
    asl a
    and.w #$003F
    tay
    lda.w #$0020
    sta.b display_scratch_2
    ldx.b display_scratch_1
.L1:
    lda.b (display_scratch_10),y
    sta.w zero_word,x
    inx
    inx
    inx
    inx
    iny
    iny
    tya
    and.w #$003F
    tay
    dec.b display_scratch_2
    bne .L1
    tdc
    sep #$20
    rts

; @routine C1:EF7D BattleGfxAnimWriteWaveWithScroll
; WHAT IT DOES: Writes one turn of a wave into a layer's line table, with a scroll value
; added to every line.
; HOW: As the routine before, but for the word at $18 that is added.
; WAITS: no.
; Entry: acc: high byte 0; the height at $24, the start at $16, the scroll at $18, the
; address of the first word to write at $10. Exit: 0.
    %at($C1EF7D, $C1EF18)
BattleGfxAnimWriteWaveWithScroll:
    lda.b display_scratch_11
    and.b #$0E
    tax
    rep #$20
    lda.l wave_table_places,x
    sta.b display_scratch_10
    lda.b display_scratch_4
    and.w #$00FF
    asl a
    and.w #$003F
    tay
    lda.w #$0020
    sta.b display_scratch_2
    ldx.b display_scratch_1
.L1:
    lda.b (display_scratch_10),y
    clc
    adc.b display_scratch_5
    sta.w zero_word,x
    inx
    inx
    inx
    inx
    iny
    iny
    tya
    and.w #$003F
    tay
    dec.b display_scratch_2
    bne .L1
    tdc
    sep #$20
    rts

; @routine C1:EFB6 BattleGfxAnimChooseScrollTable
; WHAT IT DOES: Script command: chooses the scroll table one of the layers is drawn by.
; HOW: The parameter's top two bits are the layer, 0 to 2 (3 counts as 2), the rest the
; table's number. The frame routine sees that bit 7 is clear and sets the channel up.
; WAITS: no.
; Entry: nothing. Exit: the slot.
    %at($C1EFB6, $C1EF51)
BattleGfxAnimChooseScrollTable:
    ldx.w animation_slot
    lda.b [anim_script_at]
    and.b #$C0
    bne .L1
    lda.b [anim_script_at]
    and.b #$3F
    sta.w scroll_table_choice
    rts
.L1:
    cmp.b #$40
    bne .L2
    lda.b [anim_script_at]
    and.b #$3F
    sta.w scroll_table_choice+1
    rts
.L2:
    lda.b [anim_script_at]
    and.b #$3F
    sta.w scroll_table_choice+2
    rts
