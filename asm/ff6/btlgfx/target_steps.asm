; The target cursor up and down: member by member in the party, to the nearest among enemies.

; @routine C1:7341 BattleGfxNextPlace
; WHAT IT DOES: Moves the cursor one place on among the party.
; HOW: Four places to a group; after the last comes the first of the party's other group.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C17341, $C172E5)
BattleGfxNextPlace:
    lda.w target_place
    inc a
    and.b #$03
    sta.w target_place
    bne .L1
    lda.w target_group
    inc a
    inc a
    and.b #$03
    sta.w target_group
.L1:
    rts

; @routine C1:7357 BattleGfxPreviousPlace
; WHAT IT DOES: Moves the cursor one place back among the party.
; HOW: Before the first comes the last of the party's other group.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C17357, $C172FB)
BattleGfxPreviousPlace:
    lda.w target_place
    dec a
    and.b #$03
    sta.w target_place
    cmp.b #$03
    bne .L1
    lda.w target_group
    dec a
    dec a
    and.b #$03
    sta.w target_group
.L1:
    rts

; @routine C1:736F BattleGfxFigureAtCursor
; WHAT IT DOES: Tells which figure stands at the cursor's place.
; HOW: Four lists of six at $7A86, one for each group.
; WAITS: no.
; Entry: a, high byte (0 in use) goes into indexes. Exit: a, the figure's number, $FF for none;
; y, the group; c, set if the sum of list and place went over 255; n, top bit of a.
    %at($C1736F, $C17313)
BattleGfxFigureAtCursor:
    lda.w target_group
    tay
    tax
    lda.l target_group_lists,x
    clc
    adc.w target_place
    tax
    lda.w target_groups,x
    rts

; @routine C1:7381 BattleGfxTargetUp
; WHAT IT DOES: The target cursor goes up.
; HOW: Among the party to the member before, going round; among enemies to the nearest one
; above, or nowhere.
; WAITS: no.
; Entry: a, high byte (0 in use) goes into indexes. Exit: a, the bit of who is chosen, or $FF for
; no enemy above; c, set in that case.
    %at($C17381, $C17325)
BattleGfxTargetUp:
    lda.w target_group
    and.b #$01
    beq .L2
.L1:
    jsr.w BattleGfxPreviousPlace
    jsr.w BattleGfxFigureAtCursor
    bmi .L1
    tax
    lda.w column_masks,y
    and.l figure_bits,x
    and.w members_in_battle
    and.w members_targetable_a
    and.w members_targetable_b
    and.w members_targetable_c
    beq .L1
    sta.w target_members
    stz.w target_enemies
    stz.w several_targets_chosen
    rts
.L2:
    jsr.w BattleGfxNearestAbove
    lda.b nearest_place
    cmp.b #$FF
    beq .L3
    sta.w target_place
    jsr.w BattleGfxFigureAtCursor
    tax
    lda.w column_masks,y
    and.b enemies_seen
    and.l figure_bits,x
    sta.w target_enemies
    stz.w target_members
    stz.w several_targets_chosen
.L3:
    rts

; @routine C1:73D3 BattleGfxTargetDown
; WHAT IT DOES: The target cursor goes down.
; HOW: Among the party to the next member, going round; among enemies to the nearest one
; below, or nowhere.
; WAITS: no.
; Entry: a, high byte (0 in use) goes into indexes. Exit: a, the bit of who is chosen, or $FF for
; no enemy below; c, set in that case.
    %at($C173D3, $C17377)
BattleGfxTargetDown:
    lda.w target_group
    and.b #$01
    beq .L2
.L1:
    jsr.w BattleGfxNextPlace
    jsr.w BattleGfxFigureAtCursor
    bmi .L1
    tax
    lda.w column_masks,y
    and.l figure_bits,x
    and.w members_in_battle
    and.w members_targetable_a
    and.w members_targetable_b
    and.w members_targetable_c
    beq .L1
    sta.w target_members
    stz.w target_enemies
    stz.w several_targets_chosen
    rts
.L2:
    jsr.w BattleGfxNearestBelow
    lda.b nearest_place
    cmp.b #$FF
    beq .L3
    sta.w target_place
    jsr.w BattleGfxFigureAtCursor
    tax
    lda.w column_masks,y
    and.b enemies_seen
    and.l figure_bits,x
    sta.w target_enemies
    stz.w target_members
    stz.w several_targets_chosen
.L3:
    rts
