; Choosing a target in battle: the first one, before the cursor is moved.

; @routine C1:7768 BattleGfxOpenBlitzInput
; WHAT IT DOES: The Blitz command was chosen: gets the button input ready.
; HOW: Empties the 32 places of the input and what goes with it, sets the targeting to the
; one who acts, and goes on to the input's menu state instead of the target cursor's.
; WAITS: no.
; Entry: nothing. Exit: A the menu state gone to, with the carry set.
    %at($C17768, $C1770C)
BattleGfxOpenBlitzInput:
    ldx.b battle_pad_bare
    stx.w blitz_press_before
    lda.b #$FF
    sta.w blitz_press_time
    stz.w blitz_pad_let_go
    tdc
    tax
.L1:
    stz.w blitz_presses,x
    inx
    cpx.w #$0020
    bne .L1
    stz.w blitz_press_count
    stz.w blitz_entered
    lda.b #$02
    sta.w targeting_flags
    lda.b #$3D
    bra BattleGfxChooseFirstTarget

; @routine C1:778F BattleGfxOpenFightTargets
; WHAT IT DOES: The Fight command was chosen: goes on to its target.
; HOW: Clears $2F41, which the other commands leave set, and runs on.
; WAITS: no.
; Entry: the high byte of A and the carry are passed through. Exit: A and the carry as C1:7794.
    %at($C1778F, $C17733)
BattleGfxOpenFightTargets:
    stz.w battle_menu_open

; @routine C1:7792 BattleGfxOpenTargets
; WHAT IT DOES: Goes from a menu to the target cursor.
; HOW: Runs on into C1:7794 with the target cursor's menu state.
; WAITS: no.
; Entry: the carry and the high byte of A are passed through; $7A84 the targeting flags.
; Exit: as C1:7794.
    %at($C17792, $C17736)
BattleGfxOpenTargets:
    lda.b #$38

; @routine C1:7794 BattleGfxChooseFirstTarget
; WHAT IT DOES: Sets the targets the cursor starts on, by the targeting flags of what was
; chosen, and moves on to the menu state that lets the player change them.
; HOW: Roulette, and flags of $02 alone, start on the one who acts. Both sides at once, a whole
; side, one group, or one figure follow from bits 2, 3 and 6. A single enemy is looked for in
; the left group first, then in the right one, whose answer is taken even if it found nobody.
; $7A83 keeps the state to come back to. With bit 4 the player gets no say, and $7B7F is 0 again.
; WAITS: no.
; Entry: low byte of A the menu state to go to; the carry and the high byte are passed through.
; Exit: low byte of A the same state; the carry as the searches leave it.
    %at($C17794, $C17738)
BattleGfxChooseFirstTarget:
    pha
    inc.w targets_first_set
    lda.w menu_steps
    sta.w step_after_targets
    stz.w target_members
    stz.w target_enemies
    stz.w several_targets_chosen
    stz.w target_group
    stz.w target_place
    stz.w roulette_slowing
    stz.w roulette_count
    stz.w roulette_resting
    lda.w targeting_flags
    bmi .L1
    sta.b battle_nmi_scratch_6
    cmp.b #$02
    bne .L2
.L1:
    ldx.w menu_member
    lda.l figure_bits,x
    sta.w target_members
    jmp.w .L15
.L2:
    lda.b battle_nmi_scratch_6
    and.b #$0C
    cmp.b #$0C
    bne .L4
    lda.b battle_nmi_scratch_6
    and.b #$40
    beq .L3
    lda.b enemies_seen
    sta.w target_enemies
    inc.w several_targets_chosen
    jmp.w .L15
.L3:
    lda.w members_in_battle
    and.w members_targetable_a
    and.w members_targetable_b
    and.w members_targetable_c
    sta.w target_members
    inc.w several_targets_chosen
    jmp.w .L15
.L4:
    cmp.b #$04
    bne .L5
    lda.w members_in_battle
    and.w members_targetable_a
    and.w members_targetable_b
    and.w members_targetable_c
    sta.w target_members
    lda.b enemies_seen
    sta.w target_enemies
    inc.w several_targets_chosen
    jmp.w .L15
.L5:
    lda.b battle_nmi_scratch_6
    and.b #$0C
    cmp.b #$08
    bne .L10
    lda.b battle_nmi_scratch_6
    and.b #$40
    bne .L8
    tdc
    tax
    lda.w menu_member
.L6:
    cmp.w column_2_party,x
    beq .L7
    inx
    cpx.w #$0004
    bne .L6
    lda.w members_in_battle
    and.w members_targetable_a
    and.w members_targetable_b
    and.w members_targetable_c
    and.w column_masks+3
    sta.w target_members
    inc.w several_targets_chosen
    lda.b #$03
    sta.w target_group
    jmp.w .L15
.L7:
    lda.w members_in_battle
    and.w members_targetable_a
    and.w members_targetable_b
    and.w members_targetable_c
    and.w column_masks+1
    sta.w target_members
    inc.w several_targets_chosen
    lda.b #$01
    sta.w target_group
    jmp.w .L15
.L8:
    lda.b enemies_seen
    and.w column_masks
    beq .L9
    sta.w target_enemies
    inc.w several_targets_chosen
    stz.w target_group
    jmp.w .L15
.L9:
    lda.b enemies_seen
    and.w column_masks+2
    sta.w target_enemies
    inc.w several_targets_chosen
    lda.b #$02
    sta.w target_group
    jmp.w .L15
.L10:
    lda.b battle_nmi_scratch_6
    and.b #$40
    bne .L13
    tdc
    tax
    lda.w menu_member
.L11:
    cmp.w column_2_party,x
    beq .L12
    inx
    cpx.w #$0004
    bne .L11
    ldx.w menu_member
    lda.l figure_bits,x
    sta.w target_members
    lda.b #$03
    sta.w target_group
    txa
    sta.w target_place
    jmp.w .L15
.L12:
    ldx.w menu_member
    lda.l figure_bits,x
    sta.w target_members
    lda.b #$01
    sta.w target_group
    txa
    sta.w target_place
    jmp.w .L15
.L13:
    jsr.w BattleGfxFindRightmostOfLeftEnemies
    bcs .L14
    jsr.w BattleGfxFindLeftmostOfRightEnemies
    sta.w target_enemies
    lda.b #$02
    sta.w target_group
    txa
    sta.w target_place
    jmp.w .L15
.L14:
    sta.w target_enemies
    stz.w target_group
    txa
    sta.w target_place
    jmp.w .L15
.L15:
    lda.w targeting_flags
    and.b #$10
    beq .L16
    stz.w several_targets_chosen
.L16:
    pla
    sta.w menu_steps
    rts
