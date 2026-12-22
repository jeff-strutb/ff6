; Choosing a target in battle: the cursor goes sideways from one group of figures to the next.

; @routine C1:7663 BattleGfxTargetLeftFormation0
; WHAT IT DOES: Cursor left from an enemy, first kind of formation: only to another enemy,
; as nobody of the party stands further left.
; HOW: The search among the enemies of the same group does it all.
; WAITS: no.
; Entry: the high byte of A is passed on. Exit: what the search hands back.
    %at($C17663, $C17607)
BattleGfxTargetLeftFormation0:
    jmp.w BattleGfxTargetEnemyLeft

; @routine C1:7666 BattleGfxTargetLeftFormation1
; WHAT IT DOES: Cursor left from an enemy, second kind of formation: to another enemy, or
; across to the party, which stands left of them.
; HOW: If no enemy is further left and the attack may change sides, the member who stands
; furthest right in group 1 is taken. If there is none the cursor stays in group 2.
; WAITS: no.
; Entry: the high byte of A is passed on.
; Exit: A the place in the group, or 2 when no member was taken; carry set when the search
; among the enemies or among the members found somebody.
    %at($C17666, $C1760A)
BattleGfxTargetLeftFormation1:
    jsr.w BattleGfxTargetEnemyLeft
    bcs .L1
    lda.w targeting_flags
    and.b #$02
    bne .L1
    lda.w column_masks+1
    and.w members_in_battle
    and.w members_targetable_a
    and.w members_targetable_b
    and.w members_targetable_c
    beq .L1
    dec.w target_group
    jsr.w BattleGfxFindFirstOfLeftMembers
    bcc .L1
    sta.w target_members
    stz.w target_enemies
    stz.w several_targets_chosen
    lda.b #$01
    sta.w target_group
    txa
    sta.w target_place
    rts
.L1:
    lda.b #$02
    sta.w target_group
    rts

; @routine C1:76A4 BattleGfxTargetLeftFormation2
; WHAT IT DOES: Cursor left from an enemy, third kind of formation, with enemies on both
; sides of the party: to another enemy of the group, else to the party, else to the enemies
; on the far side.
; HOW: From group 0 nothing is further left. The party is passed over when the attack may
; not change sides or when no member can be chosen.
; WAITS: no.
; Entry: the high byte of A is passed on.
; Exit: A the last value worked with, carry set when a new target was found.
    %at($C176A4, $C17648)
BattleGfxTargetLeftFormation2:
    jsr.w BattleGfxTargetEnemyLeft
    bcs .L2
    lda.w target_group
    beq .L2
    lda.w targeting_flags
    and.b #$02
    bne .L1
    lda.w column_masks+1
    and.w members_in_battle
    and.w members_targetable_a
    and.w members_targetable_b
    and.w members_targetable_c
    beq .L1
    jsr.w BattleGfxFindFirstOfLeftMembers
    bcc .L1
    sta.w target_members
    stz.w target_enemies
    stz.w several_targets_chosen
    lda.b #$01
    sta.w target_group
    txa
    sta.w target_place
    rts
.L1:
    lda.w column_masks
    and.b enemies_seen
    beq .L2
    jsr.w BattleGfxFindRightmostOfLeftEnemies
    bcc .L2
    sta.w target_enemies
    stz.w target_members
    stz.w several_targets_chosen
    stz.w target_group
    txa
    sta.w target_place
.L2:
    rts

; @routine C1:76FB BattleGfxTargetLeftFormation3
; WHAT IT DOES: Cursor left from an enemy, fourth kind of formation, with the party on both
; sides of the enemies: to another enemy, or to the members on the left.
; HOW: The same search as in the second kind, but the group is left as it is when nobody is
; found.
; WAITS: no.
; Entry: the high byte of A is passed on.
; Exit: A the last value worked with, carry set when a new target was found.
    %at($C176FB, $C1769F)
BattleGfxTargetLeftFormation3:
    jsr.w BattleGfxTargetEnemyLeft
    bcs .L1
    lda.w targeting_flags
    and.b #$02
    bne .L1
    lda.w column_masks+1
    and.w members_in_battle
    and.w members_targetable_a
    and.w members_targetable_b
    and.w members_targetable_c
    beq .L1
    jsr.w BattleGfxFindFirstOfLeftMembers
    bcc .L1
    sta.w target_members
    stz.w target_enemies
    stz.w several_targets_chosen
    lda.b #$01
    sta.w target_group
    txa
    sta.w target_place
.L1:
    rts

; @routine C1:7730 BattleGfxTargetLeft
; WHAT IT DOES: Left on the pad while a target is chosen.
; HOW: One table of routines for when the cursor is on the party (odd group), one for when it
; is on the enemies; the kind of formation picks the routine.
; WAITS: no.
; Entry: the high byte of A, always 0, goes into the index. Exit: what the routine hands back.
    %at($C17730, $C176D4)
BattleGfxTargetLeft:
    lda.w target_group
    and.b #$01
    beq .L1
    lda.w battle_formation_kind
    asl a
    tax
    jmp.w (BattleGfxTargetLeftPartyTable,x)
.L1:
    lda.w battle_formation_kind
    asl a
    tax
    jmp.w (BattleGfxTargetLeftEnemyTable,x)

; @routine C1:7747 BattleGfxTargetRight
; WHAT IT DOES: Right on the pad while a target is chosen.
; HOW: As for left, with the second half of each table.
; WAITS: no.
; Entry: the high byte of A, always 0, goes into the index. Exit: what the routine hands back.
    %at($C17747, $C176EB)
BattleGfxTargetRight:
    lda.w target_group
    and.b #$01
    beq .L1
    lda.w battle_formation_kind
    asl a
    tax
    jmp.w (BattleGfxTargetRightPartyTable,x)
.L1:
    lda.w battle_formation_kind
    asl a
    tax
    jmp.w (BattleGfxTargetRightEnemyTable,x)

; The jump table of BattleGfxTargetLeft.
    %at($C17425, $C173C9)
BattleGfxTargetLeftPartyTable:
    dw lo16(BattleGfxTargetLeftFromParty)
    dw lo16(BattleGfxTargetLeftFromPartyNone)
    dw lo16(BattleGfxTargetLeftFromParty)
    dw lo16(BattleGfxTargetLeftFromPartySplit)

; The jump table of BattleGfxTargetRight.
    %at($C1742D, $C173D1)
BattleGfxTargetRightPartyTable:
    dw lo16(BattleGfxTargetRightFromPartyNone)
    dw lo16(BattleGfxTargetRightFromParty)
    dw lo16(BattleGfxTargetRightFromParty)
    dw lo16(BattleGfxTargetRightFromPartySplit)

; The jump table of BattleGfxTargetLeft.
    %at($C17541, $C174E5)
BattleGfxTargetLeftEnemyTable:
    dw lo16(BattleGfxTargetLeftFormation0)
    dw lo16(BattleGfxTargetLeftFormation1)
    dw lo16(BattleGfxTargetLeftFormation2)
    dw lo16(BattleGfxTargetLeftFormation3)

; The jump table of BattleGfxTargetRight.
    %at($C17549, $C174ED)
BattleGfxTargetRightEnemyTable:
    dw lo16(BattleGfxTargetRightFromEnemies)
    dw lo16(BattleGfxTargetRightFromEnemiesNone)
    dw lo16(BattleGfxTargetRightFromEnemiesPincer)
    dw lo16(BattleGfxTargetRightFromEnemiesSplit)
