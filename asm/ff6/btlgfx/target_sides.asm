; The target cursor sideways: from the party to the enemies, and right among the enemies.

; @routine C1:7435 BattleGfxTargetRightFromPartyNone
; WHAT IT DOES: Cursor right from a member, first kind of formation: nothing, as the party
; stands furthest right.
; HOW: Returns.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C17435, $C173D9)
BattleGfxTargetRightFromPartyNone:
    rts

; @routine C1:7436 BattleGfxTargetRightFromParty
; WHAT IT DOES: Cursor right from a member, second and third kind of formation: to the
; enemies on the right.
; HOW: Goes to group 2 and takes the enemy furthest left there, if the command may change
; sides. Else the cursor stays in group 1.
; WAITS: no.
; Entry: a, high byte passes through; c, too. Exit: a, the place in the group, or 1 if nobody
; was taken; c, set if an enemy was taken, clear if none was found.
    %at($C17436, $C173DA)
BattleGfxTargetRightFromParty:
    lda.w targeting_flags
    and.b #$02
    bne .L1
    lda.w column_masks+2
    and.b enemies_seen
    beq .L1
    inc.w target_group
    jsr.w BattleGfxFindLeftmostOfRightEnemies
    bcc .L1
    sta.w target_enemies
    stz.w target_members
    stz.w several_targets_chosen
    txa
    sta.w target_place
    rts
.L1:
    lda.b #$01
    sta.w target_group
    rts

; @routine C1:7460 BattleGfxTargetRightFromPartySplit
; WHAT IT DOES: Cursor right from a member, fourth kind of formation, with the party on both
; sides: to the enemies between, or to the members on the right.
; HOW: From group 3 nothing is further right. The enemies are passed over when the command
; may not change sides or none can be seen; an attempt at them that finds nobody does not
; go on to the members. If nobody is taken the cursor stays in group 1.
; WAITS: no.
; Entry: a, high byte passes through. Exit: a, the place in the group, or the group stayed in;
; c, set if somebody was taken and in group 3.
    %at($C17460, $C17404)
BattleGfxTargetRightFromPartySplit:
    lda.w target_group
    cmp.b #$03
    beq .L3
    lda.w targeting_flags
    and.b #$02
    bne .L1
    lda.w column_masks+2
    and.b enemies_seen
    beq .L1
    lda.b #$02
    sta.w target_group
    jsr.w BattleGfxFindLeftmostOfRightEnemies
    bcc .L2
    sta.w target_enemies
    stz.w target_members
    stz.w several_targets_chosen
    txa
    sta.w target_place
    rts
.L1:
    lda.w column_masks+3
    and.w members_in_battle
    and.w members_targetable_a
    and.w members_targetable_b
    and.w members_targetable_c
    beq .L2
    lda.b #$03
    sta.w target_group
    jsr.w BattleGfxFindFirstOfRightMembers
    bcc .L2
    sta.w target_members
    stz.w target_enemies
    stz.w several_targets_chosen
    txa
    sta.w target_place
    rts
.L2:
    lda.b #$01
    sta.w target_group
.L3:
    rts

; @routine C1:74BC BattleGfxTargetLeftFromParty
; WHAT IT DOES: Cursor left from a member, first and third kind of formation: to the enemies
; on the left.
; HOW: Goes to group 0 and takes the enemy furthest right there, if the command may change
; sides. Else the cursor stays in group 1.
; WAITS: no.
; Entry: a, high byte passes through; c, too. Exit: a, the place in the group, or 1 if nobody
; was taken; c, set if an enemy was taken, clear if none was found.
    %at($C174BC, $C17460)
BattleGfxTargetLeftFromParty:
    lda.w targeting_flags
    and.b #$02
    bne .L1
    lda.w column_masks
    and.b enemies_seen
    beq .L1
    dec.w target_group
    jsr.w BattleGfxFindRightmostOfLeftEnemies
    bcc .L1
    sta.w target_enemies
    stz.w target_members
    stz.w several_targets_chosen
    txa
    sta.w target_place
    rts
.L1:
    lda.b #$01
    sta.w target_group
    rts

; @routine C1:74E6 BattleGfxTargetLeftFromPartyNone
; WHAT IT DOES: Cursor left from a member, second kind of formation: nothing, as the party
; stands furthest left.
; HOW: Returns.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C174E6, $C1748A)
BattleGfxTargetLeftFromPartyNone:
    rts

; @routine C1:74E7 BattleGfxTargetLeftFromPartySplit
; WHAT IT DOES: Cursor left from a member, fourth kind of formation, with the party on both
; sides: to the enemies between, or to the members on the left.
; HOW: From group 1 nothing is further left. The enemies are passed over when the command
; may not change sides or none can be seen; an attempt at them that finds nobody does not
; go on to the members. If nobody is taken the cursor stays in group 3.
; WAITS: no.
; Entry: a, high byte passes through. Exit: a, the place in the group, or the group stayed in;
; c, set if somebody was taken, and as the compare with group 1 leaves it if nobody could be.
    %at($C174E7, $C1748B)
BattleGfxTargetLeftFromPartySplit:
    lda.w target_group
    cmp.b #$01
    beq .L3
    lda.w targeting_flags
    and.b #$02
    bne .L1
    lda.w column_masks+2
    and.b enemies_seen
    beq .L1
    dec.w target_group
    jsr.w BattleGfxFindRightmostOfRightEnemies
    bcc .L2
    sta.w target_enemies
    stz.w target_members
    stz.w several_targets_chosen
    txa
    sta.w target_place
    rts
.L1:
    lda.w column_masks+1
    and.w members_in_battle
    and.w members_targetable_a
    and.w members_targetable_b
    and.w members_targetable_c
    beq .L2
    lda.b #$01
    sta.w target_group
    jsr.w BattleGfxFindFirstOfLeftMembers
    bcc .L2
    sta.w target_members
    stz.w target_enemies
    stz.w several_targets_chosen
    txa
    sta.w target_place
    rts
.L2:
    lda.b #$03
    sta.w target_group
.L3:
    rts

; @routine C1:7551 BattleGfxTargetEnemyRight
; WHAT IT DOES: The cursor goes right to the nearest enemy of the same group.
; HOW: Looks for it and takes it if there is one.
; WAITS: no.
; Entry: a, high byte (0 in use) goes into indexes. Exit: a, the enemy's bit, or $FF for none; c,
; set if there was one.
    %at($C17551, $C174F5)
BattleGfxTargetEnemyRight:
    jsr.w BattleGfxNearestRight
    lda.b nearest_place
    cmp.b #$FF
    beq .L1
    sta.w target_place
    jsr.w BattleGfxFigureAtCursor
    tax
    lda.w column_masks,y
    and.l figure_bits,x
    and.b enemies_seen
    sta.w target_enemies
    stz.w target_members
    stz.w several_targets_chosen
    sec
    rts
.L1:
    clc
    rts

; @routine C1:7577 BattleGfxTargetEnemyLeft
; WHAT IT DOES: The cursor goes left to the nearest enemy of the same group.
; HOW: Looks for it and takes it if there is one.
; WAITS: no.
; Entry: a, high byte (0 in use) goes into indexes. Exit: a, the enemy's bit, or $FF for none; c,
; set if there was one.
    %at($C17577, $C1751B)
BattleGfxTargetEnemyLeft:
    jsr.w BattleGfxNearestLeft
    lda.b nearest_place
    cmp.b #$FF
    beq .L1
    sta.w target_place
    jsr.w BattleGfxFigureAtCursor
    tax
    lda.w column_masks,y
    and.l figure_bits,x
    and.b enemies_seen
    sta.w target_enemies
    stz.w target_members
    stz.w several_targets_chosen
    sec
    rts
.L1:
    clc
    rts

; @routine C1:759D BattleGfxTargetRightFromEnemiesNone
; WHAT IT DOES: Cursor right from an enemy, second kind of formation: only to another enemy,
; as nobody of the party stands further right.
; HOW: The search in the same group does it all.
; WAITS: no.
; Entry: a, high byte (0 in use) goes into indexes. Exit: what the search hands back.
    %at($C1759D, $C17541)
BattleGfxTargetRightFromEnemiesNone:
    jmp.w BattleGfxTargetEnemyRight

; @routine C1:75A0 BattleGfxTargetRightFromEnemies
; WHAT IT DOES: Cursor right from an enemy, first kind of formation: to another enemy, else
; to the party on the right.
; HOW: The party only if the command may change sides and somebody can be chosen.
; WAITS: no.
; Entry: a, high byte (0 in use) goes into indexes. Exit: a, the last value worked with; c, set if
; somebody was taken.
    %at($C175A0, $C17544)
BattleGfxTargetRightFromEnemies:
    jsr.w BattleGfxTargetEnemyRight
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

; @routine C1:75D5 BattleGfxTargetRightFromEnemiesPincer
; WHAT IT DOES: Cursor right from an enemy, third kind of formation, with enemies on both
; sides of the party: to another enemy of the group, else to the party, else to the enemies
; on the far side.
; HOW: From group 2 nothing is further right. The party is passed over when the command may
; not change sides or nobody can be chosen.
; WAITS: no.
; Entry: a, high byte (0 in use) goes into indexes. Exit: a, the last value worked with; c, set if
; somebody was taken.
    %at($C175D5, $C17579)
BattleGfxTargetRightFromEnemiesPincer:
    jsr.w BattleGfxTargetEnemyRight
    bcs .L2
    lda.w target_group
    bne .L2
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
    lda.w column_masks+2
    and.b enemies_seen
    beq .L2
    jsr.w BattleGfxFindLeftmostOfRightEnemies
    bcc .L2
    sta.w target_enemies
    stz.w target_members
    stz.w several_targets_chosen
    txa
    sta.w target_place
    lda.b #$02
    sta.w target_group
.L2:
    rts

; @routine C1:762E BattleGfxTargetRightFromEnemiesSplit
; WHAT IT DOES: Cursor right from an enemy, fourth kind of formation, with the party on both
; sides: to another enemy, else to the members on the right.
; HOW: The members only if the command may change sides and somebody can be chosen.
; WAITS: no.
; Entry: a, high byte (0 in use) goes into indexes. Exit: a, the last value worked with; c, set if
; somebody was taken.
    %at($C1762E, $C175D2)
BattleGfxTargetRightFromEnemiesSplit:
    jsr.w BattleGfxTargetEnemyRight
    bcs .L1
    lda.w targeting_flags
    and.b #$02
    bne .L1
    lda.w column_masks+3
    and.w members_in_battle
    and.w members_targetable_a
    and.w members_targetable_b
    and.w members_targetable_c
    beq .L1
    jsr.w BattleGfxFindFirstOfRightMembers
    bcc .L1
    sta.w target_members
    stz.w target_enemies
    stz.w several_targets_chosen
    lda.b #$03
    sta.w target_group
    txa
    sta.w target_place
.L1:
    rts
