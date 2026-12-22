; The battle's Slot command: three reels, stopped one after the other by A.

; @routine C1:7EE4 BattleGfxFirstReelSymbol
; WHAT IT DOES: The symbol the first reel shows.
; HOW: The reel's place divided by 16 leads into its table of 16 symbols, two bytes each.
; WAITS: no.
; Entry: A the reel's place; its high byte goes into the index. Exit: the symbol, carry clear.
    %at($C17EE4, $C17E80)
BattleGfxFirstReelSymbol:
    lsr a
    lsr a
    lsr a
    lsr a
    asl a
    tax
    lda.l slot_reels,x
    rts

; @routine C1:7EEF BattleGfxSecondReelSymbol
; WHAT IT DOES: The symbol the second reel shows.
; HOW: As the first, with its own table.
; WAITS: no.
; Entry: A the reel's place; its high byte goes into the index. Exit: the symbol.
    %at($C17EEF, $C17E8B)
BattleGfxSecondReelSymbol:
    lsr a
    lsr a
    lsr a
    lsr a
    asl a
    tax
    lda.l slot_reel_second,x
    rts

; @routine C1:7EFA BattleGfxThirdReelSymbol
; WHAT IT DOES: The symbol the third reel shows.
; HOW: As the first, with its own table.
; WAITS: no.
; Entry: A the reel's place; its high byte goes into the index. Exit: the symbol.
    %at($C17EFA, $C17E96)
BattleGfxThirdReelSymbol:
    lsr a
    lsr a
    lsr a
    lsr a
    asl a
    tax
    lda.l slot_reel_third,x
    rts

; @routine C1:7F05 BattleGfxSlotReels
; WHAT IT DOES: One frame of the Slot command: A stops the next reel or takes the outcome, B
; leaves as long as no reel has been stopped, and the reels turn.
; HOW: See the head of this file. A reel can only be asked to stop once the one before it
; stands. The three places go, with an offset, into the scroll table of the reels' window, four
; entries to a reel.
; WAITS: no.
; Entry: the high byte of A goes into indexes; the carry is handed back if nothing changes it.
; Exit: A the last value worked with, the carry of the last compare or subtraction.
    %at($C17F05, $C17EA1)
BattleGfxSlotReels:
    stz.w hand_cursors
    lda.w menu_close_asked
    beq .L1
    lda.b #$07
    sta.w menu_steps
    rts
.L1:
    lda.b battle_pad_repeating
    bpl .L8
    inc.b sound_chosen_asked
    lda.w slot_reel_asked
    bne .L4
    lda.w battle_options
    and.b #$04
    beq .L2
    jsr.w BattleGfxRandom
    ora.b #$3C
    bra .L3
.L2:
    jsr.w BattleGfxRandom
.L3:
    sta.w slot_luck
    inc.w slot_reel_asked
    bra .L8
.L4:
    lda.w slot_reel_asked+1
    bne .L9
    lda.w slot_reel_stopped
    bne .L5
    jmp.w .L14
.L5:
    lda.w slot_reel_place
    jsr.w BattleGfxFirstReelSymbol
    sta.w slot_wanted_second
    tax
    lda.l slot_luck_masks,x
    sta.b battle_nmi_scratch_6
    lda.w slot_luck
    and.b battle_nmi_scratch_6
    bne .L6
    lda.b #$04
    sta.w slot_slips_left
    bra .L7
.L6:
    lda.b #$FF
    sta.w slot_wanted_second
.L7:
    inc.w slot_reel_asked+1
.L8:
    bra .L14
.L9:
    lda.w slot_reel_asked+2
    bne .L13
    lda.w slot_reel_stopped+1
    beq .L14
    lda.w slot_reel_place
    jsr.w BattleGfxFirstReelSymbol
    sta.b battle_nmi_scratch_7
    lda.w slot_reel_place+1
    jsr.w BattleGfxSecondReelSymbol
    sta.b battle_nmi_scratch_8
    cmp.b battle_nmi_scratch_7
    bne .L11
    lda.b battle_nmi_scratch_7
    tax
    lda.l slot_luck_masks,x
    sta.b battle_nmi_scratch_6
    lda.w slot_luck
    and.b battle_nmi_scratch_6
    bne .L10
    lda.b #$04
    sta.w slot_slips_left
    lda.b battle_nmi_scratch_8
    bra .L12
.L10:
    lda.b battle_nmi_scratch_8
    ora.b #$80
    bra .L12
.L11:
    lda.b #$FF
.L12:
    sta.w slot_wanted_third
    inc.w slot_reel_asked+2
    bra .L14
.L13:
    lda.w slot_reel_stopped+2
    beq .L14
    lda.w slot_reel_place
    jsr.w BattleGfxFirstReelSymbol
    sta.b battle_nmi_scratch_6
    lda.w slot_reel_place+1
    jsr.w BattleGfxSecondReelSymbol
    sta.b battle_nmi_scratch_6+1
    lda.w slot_reel_place+2
    jsr.w BattleGfxThirdReelSymbol
    sta.b battle_nmi_scratch_7
    jsl BattleGfxSlotOutcome
    pha
    jsr.w BattleGfxCommandRecord
    pla
    sta.w command_records+2,y
    lda.w menu_member
    sta.w command_records,y
    inc.w command_records_filled
    inc.w menu_close_asked
    rts
.L14:
    lda.b battle_pad_new+1
    bpl .L15
    lda.w slot_reel_asked
    ora.w slot_reel_asked+1
    ora.w slot_reel_asked+2
    bne .L15
    inc.b sound_chosen_asked
    jmp.w BattleGfxStepShutSlots
.L15:
    lda.w slot_reel_place
    clc
    adc.b #$4C
    sta.w column_scroll_table+80
    sta.w column_scroll_table+82
if !JP == 0
    sta.w column_scroll_table+84
else
    sta.w jp_column_scroll_table+84
endif
if !JP == 0
    sta.w column_scroll_table+86
else
    sta.w jp_column_scroll_table+86
endif
    lda.w slot_reel_place+1
    clc
    adc.b #$4C
if !JP == 0
    sta.w column_scroll_table+90
else
    sta.w jp_column_scroll_table+90
endif
    sta.w column_scroll_table+92
    sta.w column_scroll_table+94
    sta.w column_scroll_table+96
    lda.w slot_reel_place+2
    clc
    adc.b #$4C
    sta.w column_scroll_table+100
    sta.w column_scroll_table+102
    sta.w column_scroll_table+104
    sta.w column_scroll_table+106
    lda.w slot_reel_stopped
    bne .L16
    lda.w slot_reel_place
    sec
    sbc.b #$04
    sta.w slot_reel_place
    lda.w slot_reel_asked
    beq .L16
    lda.w slot_reel_place
    and.b #$0F
    bne .L16
    inc.w slot_reel_stopped
.L16:
    lda.w slot_reel_stopped+1
    bne .L18
    lda.w slot_reel_place+1
    sec
    sbc.b #$04
    sta.w slot_reel_place+1
    lda.w slot_reel_asked+1
    beq .L18
    lda.w slot_reel_place+1
    and.b #$0F
    bne .L18
    lda.w slot_wanted_second
    cmp.b #$FF
    beq .L17
    lda.w slot_reel_place+1
    jsr.w BattleGfxSecondReelSymbol
    cmp.w slot_wanted_second
    beq .L17
    lda.w slot_slips_left
    beq .L17
    dec.w slot_slips_left
    bra .L18
.L17:
    inc.w slot_reel_stopped+1
.L18:
    lda.w slot_reel_stopped+2
    bne .L21
    lda.w slot_reel_place+2
    sec
    sbc.b #$04
    sta.w slot_reel_place+2
    lda.w slot_reel_asked+2
    beq .L21
    lda.w slot_reel_place+2
    and.b #$0F
    bne .L21
    lda.w slot_wanted_third
    cmp.b #$FF
    beq .L20
    and.b #$80
    bne .L19
    lda.w slot_reel_place+2
    jsr.w BattleGfxThirdReelSymbol
    cmp.w slot_wanted_third
    beq .L20
    lda.w slot_slips_left
    beq .L20
    dec.w slot_slips_left
    bra .L21
.L19:
    lda.w slot_reel_place+2
    jsr.w BattleGfxThirdReelSymbol
    sta.b battle_nmi_scratch_6
    lda.w slot_wanted_third
    and.b #$7F
    cmp.b battle_nmi_scratch_6
    beq .L21
.L20:
    inc.w slot_reel_stopped+2
.L21:
    rts
