; Names of acts that are not in the lists the battle texts can reach by a code.

; @routine C2:BB11 BattleGfxTextSpecialName
; WHAT IT DOES: Puts the name of an act into the text buffer at $57D5.
; HOW: The low half of the code picks the list: 0 the summoned Espers' acts, 1 the SwdTechs.
; WAITS: no.
; Entry: a the text code $80 or $81; its high byte, always 0, goes into the index. Exit: 0.
    %at($C2BB11, $C2BAB1)
BattleGfxTextSpecialName:
    and.b #$0F
    asl a
    tax
    jmp.w (BattleGfxSpecialNameTable,x)

; @routine C2:BB1C BattleGfxTextSwordtechName
; WHAT IT DOES: Puts the name of a SwdTech into the text buffer.
; HOW: The American version has names of up to 12 letters at CF:3C40, ended by $FF. The
; Japanese one has six letters for each in the saved game at $1CF8, and puts the code $1E,
; which begins a letter of two bytes, before every one.
; WAITS: no.
; Entry: $76 the display command, whose third byte is the number. Exit: 0.
    %at($C2BB1C, $C2BABC)
BattleGfxTextSwordtechName:
    ldy.w #$0002
    lda.b (display_command_pointer),y
    sta.b display_scratch_10
if !JP == 0
    lda.b #$0C
else
    lda.b #$06
endif
    sta.b display_scratch_11
    jsl BattleGfxMultiplyBytesFar
    ldx.b display_scratch_12
    tdc
    tay
if !JP
.J1:
    lda.b #$1E
    sta.w message_buffer,y
else
.L1:
    lda.l starting_technique_names,x
endif
if !JP
.L1:
    lda.l bank0(swordtech_names),x
else
    cmp.b #$FF
    beq .L2
    sta.w message_buffer,y
endif
if !JP
    sta.w message_buffer+1,y
endif
    inx
if !JP
    iny
endif
    iny
    cpy.w #$000C
if !JP == 0
    bne .L1
else
    bne .J1
endif
.L2:
    tdc
    sta.w message_buffer,y
    rtl

; @routine C2:BB46 BattleGfxTextSummonName
; WHAT IT DOES: Puts the name of a summoned Esper's act into the text buffer.
; HOW: Names of up to 10 letters (Japanese 9) at E6:FE8F, ended by $FF.
; WAITS: no.
; Entry: $76 the display command, whose third byte is the number. Exit: 0.
    %at($C2BB46, $C2BAE8)
BattleGfxTextSummonName:
    ldy.w #$0002
    lda.b (display_command_pointer),y
    sta.b display_scratch_10
if !JP == 0
    lda.b #$0A
else
    lda.b #$09
endif
    sta.b display_scratch_11
    jsl BattleGfxMultiplyBytesFar
    ldx.b display_scratch_12
    tdc
    tay
.L1:
    lda.l summon_act_names,x
    cmp.b #$FF
    beq .L2
    sta.w message_buffer,y
    inx
    iny
    cpy.w #ver($000A,$0009)
    bne .L1
.L2:
    tdc
    sta.w message_buffer,y
    rtl

; The jump table of BattleGfxTextSpecialName.
    %at($C2BB18, $C2BAB8)
BattleGfxSpecialNameTable:
    dw lo16(BattleGfxTextSummonName)
    dw lo16(BattleGfxTextSwordtechName)
