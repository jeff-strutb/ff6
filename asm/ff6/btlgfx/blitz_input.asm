; Entering a Blitz: the buttons pressed, and which Blitz they make.

; @routine C1:6F8D BattleGfxFindBlitz
; WHAT IT DOES: Finds which Blitz the buttons pressed make.
; HOW: Each of the eight has twelve bytes at C4:7A40: codes of what to press, and at 11 twice
; how many. The codes are made into button masks at $EA1E. A press fits if it has any
; button of the mask, so a slanting way takes also either of its straight ones. "Yes" may
; come together with the last press or as the one after it.
; WAITS: no.
; Entry: a, high byte (0 in use) goes into the first round's indexes; $E9FE, the presses.
; Exit: a, the Blitz, 0 to 7, or $FF for none.
    %at($C16F8D, $C16F31)
BattleGfxFindBlitz:
    stz.b battle_nmi_scratch_6
.L1:
    lda.b battle_nmi_scratch_6
    tax
    lda.l blitz_code_offsets,x
    tax
    lda.l blitz_codes+11,x
    dec a
    dec a
    rep #$20
    sta.b battle_nmi_scratch_7
    tdc
    tay
.L2:
    lda.l blitz_codes,x
    and.w #$00FF
    asl a
    phx
    tax
    lda.l blitz_button_masks,x
    sta.w blitz_wanted,y
    plx
    iny
    iny
    inx
    cpy.w #$0014
    bne .L2
    tdc
    tay
.L3:
    lda.w blitz_wanted,y
    sta.b battle_nmi_scratch_1
    lda.w blitz_presses,y
    and.b battle_nmi_scratch_1
    beq .L5
    iny
    iny
    cpy.b battle_nmi_scratch_7
    bne .L3
    lda.w enemies_coming,y
    and.w #$0080
    bne .L4
    lda.w blitz_presses,y
    and.w #$0080
    beq .L5
.L4:
    tdc
    sep #$20
    lda.b battle_nmi_scratch_6
    rts
.L5:
    tdc
    sep #$20
    inc.b battle_nmi_scratch_6
    lda.b battle_nmi_scratch_6
    cmp.b #$08
    bne .L1
    lda.b #$FF
    rts

; @routine C1:6FF5 BattleGfxStepEnterBlitz
; WHAT IT DOES: The menu's step while a Blitz is being entered, once a frame: keeps the
; presses until "yes" ends the entering or "no" gives it up.
; HOW: What is pressed is kept when it differs from the frame before, one word each in a ring
; of 16. After 64 frames with nothing new the first word is emptied, so that the entry can no
; longer be right. With "yes" the Blitz goes into the command record, $FF when the presses
; make none.
; WAITS: no.
; Entry: a, high byte (0 in use) goes into an index; c, passes through. Exit: a, the last value
; worked with; c, as the last compare or shift leaves it.
    %at($C16FF5, $C16F99)
BattleGfxStepEnterBlitz:
    lda.w menu_close_asked
    beq .L1
    jmp.w .L6
.L1:
    ldx.b battle_pad_bare
    beq .L2
    ldx.b battle_pad_bare
    cpx.w blitz_press_before
    beq .L3
    lda.b #$40
    sta.w blitz_press_time
    lda.w blitz_press_count
    and.b #$0F
    asl a
    tax
    inc.w blitz_press_count
    rep #$20
    lda.b battle_pad_bare
    sta.w blitz_press_before
    ora.w blitz_presses,x
    sta.w blitz_presses,x
    tdc
    sep #$20
    bra .L3
.L2:
    stx.w blitz_press_before
    lda.b #$01
    sta.w blitz_pad_let_go
.L3:
    dec.w blitz_press_time
    bne .L4
    tdc
    tax
    stx.w blitz_presses
.L4:
    lda.w battle_pad_pressed
    bpl .L5
    inc.b sound_chosen_asked
    jsr.w BattleGfxFindBlitz
    sta.w blitz_entered
    jsr.w BattleGfxCommandRecord
    lda.w blitz_entered
    sta.w command_records+2,y
    lda.w target_members
    sta.w command_records+3,y
    lda.w target_enemies
    sta.w command_records+4,y
    lda.w menu_member
    sta.w command_records,y
    stz.w target_members
    stz.w target_enemies
    stz.w several_targets_chosen
    lda.w step_after_targets
    sta.w menu_steps
    inc.w menu_close_asked
    inc.w command_records_filled
    rts
.L5:
    lda.w battle_pad_pressed+1
    bpl .L7
    inc.b sound_chosen_asked
.L6:
    stz.w target_members
    stz.w target_enemies
    stz.w several_targets_chosen
    lda.w step_after_targets
    sta.w menu_steps
    stz.w first_target_taken
.L7:
    rts
