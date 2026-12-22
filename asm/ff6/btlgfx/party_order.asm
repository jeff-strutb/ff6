; Battle scene commands that make a character come or go. The operand is the character's number,
; with bit 7 set when he goes. $8F points into the scene's script.

; @routine C2:BA27 BattleGfxFindSceneCharacter
; WHAT IT DOES: Finds which member of the party the character of a scene command is.
; HOW: Compares the operand without its bit 7 with the characters' numbers at $2EC6, 32
; bytes apart, and counts at $12.
; WAITS: no.
; Entry: nothing. Exit: true if he is there, with the member at $12 and A his number; else
; A is $80. Y is 1, the operand's place.
    %at($C2BA27, $C2B9C7)
BattleGfxFindSceneCharacter:
    ldy.w #$0001
    lda.b [scene_script_pointer],y
    and.b #$7F
    sta.b display_scratch_1
    stz.b display_scratch_2
    tdc
    tax
.L1:
    lda.b display_scratch_1
    cmp.w member_character,x
    beq .L2
    inc.b display_scratch_2
    txa
    clc
    adc.b #$20
    tax
    cpx.w #$0080
    bne .L1
    clc
    rts
.L2:
    sec
    rts

; @routine C2:BA4B BattleGfxSceneListCharacter
; WHAT IT DOES: Scene command: puts a character into the party window's list or takes him out.
; HOW: The list at $64D6 is worked over by way of $14, and the drawn names at $5B95 are
; blanked. Nothing changes in the list if he is not in the party, or is listed already, or is
; to go and is not listed.
; WAITS: no.
; Entry: nothing. Exit: 0.
    %at($C2BA4B, $C2B9EB)
BattleGfxSceneListCharacter:
    jsr.w BattleGfxFindSceneCharacter
    bcc .L2
    lda.b [scene_script_pointer],y
    bpl .L4
    ldx.w party_window_order
    stx.b display_scratch_3
    ldx.w party_window_order+2
    stx.b display_scratch_4
    tdc
    tax
    lda.b display_scratch_2
.L1:
    cmp.w party_window_order,x
    beq .L3
    inx
    cpx.w #$0004
    bne .L1
.L2:
    jmp.w .L11
.L3:
    lda.b #$FF
    sta.w display_scratch_3,x
    ldx.w #$FFFF
    stx.w party_window_order
    stx.w party_window_order+2
    jmp.w .L8
.L4:
    tdc
    tax
    lda.b display_scratch_2
.L5:
    cmp.w party_window_order,x
    beq .L11
    inx
    cpx.w #$0004
    bne .L5
    ldx.w #$FFFF
    phx
    stx.b display_scratch_3
    stx.b display_scratch_4
    tdc
    tax
.L6:
    lda.w party_window_order,x
    bmi .L7
    tay
    sta.w display_scratch_3,y
.L7:
    inx
    cpx.w #$0004
    bne .L6
    lda.b display_scratch_2
    tay
    sta.w display_scratch_3,y
    plx
    stx.w party_window_order
    stx.w party_window_order+2
.L8:
    tdc
    tax
    tay
.L9:
    lda.w display_scratch_3,y
    bmi .L10
    sta.w party_window_order,x
    inx
.L10:
    iny
    cpy.w #$0004
    bne .L9
.L11:
    ldx.b scene_script_pointer
    inx
    stx.b scene_script_pointer
    tdc
    tax
    rep #$20
    lda.w #$21FF
.L12:
    sta.w drawn_party_names,x
    inx
    inx
    cpx.w #$0070
    bne .L12
    tdc
    sep #$20
    rtl

; @routine C2:BAE2 BattleGfxSceneShowCharacter
; WHAT IT DOES: Scene command: asks for a character to be shown in the battle or to be taken
; away.
; HOW: The member's bit, from C1:1A01, goes into $2F4E for coming, or into $2F4C for going,
; and then his byte at $4001 becomes $FF as well. Nothing is done if he is not in the party.
; WAITS: no.
; Entry: nothing. Exit: the last value.
    %at($C2BAE2, $C2BA82)
BattleGfxSceneShowCharacter:
    jsr.w BattleGfxFindSceneCharacter
    bcc .L2
    lda.b display_scratch_2
    tax
    lda.l number_bits,x
    sta.b display_scratch_2
    lda.b [scene_script_pointer],y
    bmi .L1
    lda.w members_to_come
    ora.b display_scratch_2
    sta.w members_to_come
    bra .L2
.L1:
    lda.w members_to_leave
    ora.b display_scratch_2
    sta.w members_to_leave
    lda.b #$FF
    sta.w menu_queue_place,x
.L2:
    ldx.b scene_script_pointer
    inx
    stx.b scene_script_pointer
    rtl
