; Choosing a target in battle: the first figure of a group in the order the figures stand.

; @routine C1:791F BattleGfxFindRightmostOfLeftEnemies
; WHAT IT DOES: Finds the enemy who stands furthest right in the left group of enemies.
; HOW: Hands the list of enemies from the right to the search in group 0.
; WAITS: no.
; Entry: nothing. Exit: as C1:796D.
    %at($C1791F, $C178C3)
BattleGfxFindRightmostOfLeftEnemies:
    ldx.w #ver($7AA4,$7A74)
    jmp.w BattleGfxFindInLeftEnemies

; @routine C1:7931 BattleGfxFindLeftmostOfRightEnemies
; WHAT IT DOES: Finds the enemy who stands furthest left in the right group of enemies.
; HOW: Hands the list of enemies from the left to the search in group 2.
; WAITS: no.
; Entry: nothing. Exit: as C1:7999.
    %at($C17931, $C178D5)
BattleGfxFindLeftmostOfRightEnemies:
    ldx.w #ver($7A9E,$7A6E)
    jmp.w BattleGfxFindInRightEnemies

; @routine C1:7937 BattleGfxFindRightmostOfRightEnemies
; WHAT IT DOES: Finds the enemy who stands furthest right in the right group of enemies.
; HOW: Hands the list of enemies from the right to the search in group 2.
; WAITS: no.
; Entry: nothing. Exit: as C1:7999.
    %at($C17937, $C178DB)
BattleGfxFindRightmostOfRightEnemies:
    ldx.w #ver($7AA4,$7A74)
    jmp.w BattleGfxFindInRightEnemies

; @routine C1:793D BattleGfxFindFirstOfLeftMembers
; WHAT IT DOES: Finds the first member in the left group of the party.
; HOW: Hands the list of members in their order to the search in group 1.
; WAITS: no.
; Entry: nothing. Exit: as C1:79C5.
    %at($C1793D, $C178E1)
BattleGfxFindFirstOfLeftMembers:
    ldx.w #ver($7AC2,$7A92)
    jmp.w BattleGfxFindInLeftMembers

; @routine C1:7955 BattleGfxFindFirstOfRightMembers
; WHAT IT DOES: Finds the first member in the right group of the party.
; HOW: Hands the list of members in their order to the search in group 3.
; WAITS: no.
; Entry: nothing. Exit: as C1:79FD.
    %at($C17955, $C178F9)
BattleGfxFindFirstOfRightMembers:
    ldx.w #ver($7AC2,$7A92)
    jmp.w BattleGfxFindInRightMembers

; @routine C1:796D BattleGfxFindInLeftEnemies
; WHAT IT DOES: The first enemy of a list who is in group 0 and there to be chosen.
; HOW: For each number in the list looks through the six places of the group at $7A86, and
; tests the enemy's bit in $0092.
; WAITS: no.
; Entry: X the list, in bank $7E.
; Exit: carry set: A the enemy's bit, X its place in the group. Carry clear: nobody.
    %at($C1796D, $C17911)
BattleGfxFindInLeftEnemies:
    stx.b battle_nmi_scratch_8
    tdc
    tay
.L1:
    tdc
    tax
    lda.b (battle_nmi_scratch_8),y
    bmi .L4
.L2:
    cmp.w target_groups,x
    beq .L5
.L3:
    inx
    cpx.w #$0006
    bne .L2
.L4:
    iny
    cpy.w #$0006
    bne .L1
    clc
    rts
.L5:
    stx.b battle_nmi_scratch_6
    tax
    lda.b enemies_seen
    and.l figure_bits,x
    beq .L3
    ldx.b battle_nmi_scratch_6
    sec
    rts

; @routine C1:7999 BattleGfxFindInRightEnemies
; WHAT IT DOES: The first enemy of a list who is in group 2 and there to be chosen.
; HOW: As C1:796D, with the group at $7A92.
; WAITS: no.
; Entry: X the list, in bank $7E. Exit: as C1:796D.
    %at($C17999, $C1793D)
BattleGfxFindInRightEnemies:
    stx.b battle_nmi_scratch_8
    tdc
    tay
.L1:
    tdc
    tax
    lda.b (battle_nmi_scratch_8),y
    bmi .L4
.L2:
    cmp.w column_3_enemies,x
    beq .L5
.L3:
    inx
    cpx.w #$0006
    bne .L2
.L4:
    iny
    cpy.w #$0006
    bne .L1
    clc
    rts
.L5:
    stx.b battle_nmi_scratch_6
    tax
    lda.b enemies_seen
    and.l figure_bits,x
    beq .L3
    ldx.b battle_nmi_scratch_6
    sec
    rts

; @routine C1:79C5 BattleGfxFindInLeftMembers
; WHAT IT DOES: The first member of a list who is in group 1 and may be chosen.
; HOW: As C1:796D, with the group at $7A8C and the members' four masks. It also shifts $0038
; left at each step, which nothing uses.
; WAITS: no.
; Entry: X the list, in bank $7E.
; Exit: carry set: A the member's bit, X the place in the group. Carry clear: nobody.
    %at($C179C5, $C17969)
BattleGfxFindInLeftMembers:
    stx.b battle_nmi_scratch_8
    tdc
    tay
.L1:
    tdc
    tax
    lda.b (battle_nmi_scratch_8),y
    bmi .L4
.L2:
    cmp.w column_2_party,x
    beq .L5
.L3:
    asl.b battle_nmi_scratch_7
    inx
    cpx.w #$0006
    bne .L2
.L4:
    iny
    cpy.w #$0006
    bne .L1
    clc
    rts
.L5:
    stx.b battle_nmi_scratch_6
    tax
    lda.w members_in_battle
    and.w members_targetable_a
    and.w members_targetable_b
    and.w members_targetable_c
    and.l figure_bits,x
    beq .L3
    ldx.b battle_nmi_scratch_6
    sec
    rts

; @routine C1:79FD BattleGfxFindInRightMembers
; WHAT IT DOES: The first member of a list who is in group 3 and may be chosen.
; HOW: As C1:79C5, with the group at $7A98 and without the shift.
; WAITS: no.
; Entry: X the list, in bank $7E. Exit: as C1:79C5.
    %at($C179FD, $C179A1)
BattleGfxFindInRightMembers:
    stx.b battle_nmi_scratch_8
    tdc
    tay
.L1:
    tdc
    tax
    lda.b (battle_nmi_scratch_8),y
    bmi .L4
.L2:
    cmp.w column_4_party,x
    beq .L5
.L3:
    inx
    cpx.w #$0006
    bne .L2
.L4:
    iny
    cpy.w #$0006
    bne .L1
    clc
    rts
.L5:
    stx.b battle_nmi_scratch_6
    tax
    lda.w members_in_battle
    and.w members_targetable_a
    and.w members_targetable_b
    and.w members_targetable_c
    and.l figure_bits,x
    beq .L3
    ldx.b battle_nmi_scratch_6
    sec
    rts
