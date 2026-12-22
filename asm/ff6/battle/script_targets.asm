; Whom a monster's script means: the names for targets, worked out into bits at B8.

; @routine C2:1F25 BattleScriptTargets
; WHAT IT DOES: Works out whom a script's name for targets means.
; HOW: First B8 is filled with all characters and monsters there are. Without the carry
; the two routines at C2:5A4D and 5917 then take away those who cannot be aimed at. Names
; below $30 are characters by their number, $30 to $35 the monsters by their place, $36 to
; $4D pick a routine from the table at C2:2065. The original saves the caller's X on
; the way and gives it back; nothing depends on it, so 0 stands for it here.
; WAITS: no.
; Entry: whom, the name; actor; everybody, true to leave out nobody. Exit: true if there is anybody.
    %at($C21F25, $C21F20)
BattleScriptTargets:
    phx
    phy
    pha
    stz.b act_targets
    ldx.b #$06
.L1:
    lda.w battler_character,x
    bmi .L2
    lda.w battler_bit,x
    tsb.b act_targets
.L2:
    dex
    dex
    bpl .L1
    stz.b act_targets+1
    ldx.b #$0A
.L3:
    lda.w monster_number+1,x
    bmi .L4
    lda.w battler_bit+9,x
    tsb.b act_targets+1
.L4:
    dex
    dex
    bpl .L3
    bcs .L5
    jsr.w BattleTargetsStanding
    jsr.w BattleTargetsInReach
.L5:
    pla
    cmp.b #$30
    bcs .L8
    ldx.b #$06
.L6:
    cmp.w battler_character,x
    bne .L7
    lda.w battler_bit,x
    sta.b act_targets
    bra BattleTargetCharacters
.L7:
    dex
    dex
    bpl .L6
    bra BattleTargetNobody
.L8:
    cmp.b #$36
    bcs .L9
    sbc.b #$2F
    asl a
    tax
    lda.w monster_number+1,x
    bmi BattleTargetNobody
    lda.w battler_bit+9,x
    sta.b act_targets+1
    bra BattleTargetMonsters
.L9:
    sbc.b #$36
    asl a
    tax
    jmp.w (BattleScriptTargetTable,x)

; @routine C2:1F88 BattleTargetOneCharacter
; WHAT IT DOES: One character by chance ($44).
; HOW: Drops the monsters and picks one of the rest.
; WAITS: no.
; Entry: saved_y, saved_x. Exit: true if there is anybody.
    %at($C21F88, $C21F83)
BattleTargetOneCharacter:
    stz.b act_targets+1

; @routine C2:1F8A BattleTargetPickOne
; WHAT IT DOES: Leaves one of the battlers in B8, by chance.
; HOW: The pick itself is at C2:522A.
; WAITS: no.
; Entry: saved_y, saved_x. Exit: true if there is anybody.
    %at($C21F8A, $C21F85)
BattleTargetPickOne:
    rep #$20
    lda.b act_targets
    jsr.w BattlePickOneBit
    sta.b act_targets

; @routine C2:1F93 BattleTargetDone
; WHAT IT DOES: Ends the search: is there anybody in B8 ($46: everybody)?
; HOW: Reads both halves at once.
; WAITS: no.
; Entry: saved_y, saved_x. Exit: true if there is anybody.
    %at($C21F93, $C21F8E)
BattleTargetDone:
    rep #$20
    lda.b act_targets
    sep #$21
    bne .L1
    clc
.L1:
    ply
    plx
    rts

; @routine C2:1F9F BattleTargetNobody
; WHAT IT DOES: Nobody ($47).
; HOW: Empties both halves.
; WAITS: no.
; Entry: saved_y, saved_x. Exit: false.
    %at($C21F9F, $C21F9A)
BattleTargetNobody:
    stz.b act_targets

; @routine C2:1FA1 BattleTargetCharacters
; WHAT IT DOES: All characters ($43).
; HOW: Drops the monsters.
; WAITS: no.
; Entry: saved_y, saved_x. Exit: true if there is anybody.
    %at($C21FA1, $C21F9C)
BattleTargetCharacters:
    stz.b act_targets+1
    bra BattleTargetDone

; @routine C2:1FA5 BattleTargetOtherMonsters
; WHAT IT DOES: All monsters but the one who acts ($37).
; HOW: Takes the actor out, then as for all monsters.
; WAITS: no.
; Entry: actor; saved_y, saved_x. Exit: true if there is anybody.
    %at($C21FA5, $C21FA0)
BattleTargetOtherMonsters:
    jsr.w BattleTargetsWithoutActor

; @routine C2:1FA8 BattleTargetMonsters
; WHAT IT DOES: All monsters ($38).
; HOW: Drops the characters.
; WAITS: no.
; Entry: saved_y, saved_x. Exit: true if there is anybody.
    %at($C21FA8, $C21FA3)
BattleTargetMonsters:
    stz.b act_targets
    bra BattleTargetDone

; @routine C2:1FAC BattleTargetOneOtherMonster
; WHAT IT DOES: One monster by chance, not the one who acts ($39).
; HOW: Takes the actor out, then as for one monster.
; WAITS: no.
; Entry: actor; saved_y, saved_x. Exit: true if there is anybody.
    %at($C21FAC, $C21FA7)
BattleTargetOneOtherMonster:
    jsr.w BattleTargetsWithoutActor

; @routine C2:1FAF BattleTargetOneMonster
; WHAT IT DOES: One monster by chance ($3A).
; HOW: Drops the characters and picks one of the rest.
; WAITS: no.
; Entry: saved_y, saved_x. Exit: true if there is anybody.
    %at($C21FAF, $C21FAA)
BattleTargetOneMonster:
    stz.b act_targets
    bra BattleTargetPickOne

; @routine C2:1FB3 BattleTargetFallenCharacters
; WHAT IT DOES: All characters who have fallen ($3B).
; HOW: Gathers the wounded and drops the monsters.
; WAITS: no.
; Entry: saved_y, saved_x. Exit: true if there is anybody.
    %at($C21FB3, $C21FAE)
BattleTargetFallenCharacters:
    jsr.w BattleTargetsFallen
    bra BattleTargetCharacters

; @routine C2:1FB8 BattleTargetOneFallenCharacter
; WHAT IT DOES: One character who has fallen, by chance ($3C).
; HOW: Gathers the wounded, then as for one character.
; WAITS: no.
; Entry: saved_y, saved_x. Exit: true if there is anybody.
    %at($C21FB8, $C21FB3)
BattleTargetOneFallenCharacter:
    jsr.w BattleTargetsFallen
    bra BattleTargetOneCharacter

; @routine C2:1FBD BattleTargetFallenMonsters
; WHAT IT DOES: All monsters who have fallen ($3D).
; HOW: Gathers the wounded and drops the characters.
; WAITS: no.
; Entry: saved_y, saved_x. Exit: true if there is anybody.
    %at($C21FBD, $C21FB8)
BattleTargetFallenMonsters:
    jsr.w BattleTargetsFallen
    bra BattleTargetMonsters

; @routine C2:1FC2 BattleTargetOneFallenMonster
; WHAT IT DOES: One monster who has fallen, by chance ($3E).
; HOW: Gathers the wounded, then as for one monster.
; WAITS: no.
; Entry: saved_y, saved_x. Exit: true if there is anybody.
    %at($C21FC2, $C21FBD)
BattleTargetOneFallenMonster:
    jsr.w BattleTargetsFallen
    bra BattleTargetOneMonster

; @routine C2:1FC7 BattleTargetReflectingCharacters
; WHAT IT DOES: All characters who throw spells back ($3F).
; HOW: Gathers those with Reflect and drops the monsters.
; WAITS: no.
; Entry: saved_y, saved_x. Exit: true if there is anybody.
    %at($C21FC7, $C21FC2)
BattleTargetReflectingCharacters:
    jsr.w BattleTargetsReflecting

; @routine C2:1FCA BattleTargetToCharacters
; WHAT IT DOES: Goes on as for all characters.
; HOW: A step on the way that two others share.
; WAITS: no.
; Entry: saved_y, saved_x. Exit: true if there is anybody.
    %at($C21FCA, $C21FC5)
BattleTargetToCharacters:
    bra BattleTargetCharacters

; @routine C2:1FCC BattleTargetOneReflectingCharacter
; WHAT IT DOES: One character who throws spells back, by chance ($40).
; HOW: Gathers those with Reflect, then as for one character.
; WAITS: no.
; Entry: saved_y, saved_x. Exit: true if there is anybody.
    %at($C21FCC, $C21FC7)
BattleTargetOneReflectingCharacter:
    jsr.w BattleTargetsReflecting
    bra BattleTargetOneCharacter

; @routine C2:1FD1 BattleTargetReflectingMonsters
; WHAT IT DOES: All monsters who throw spells back ($41).
; HOW: Gathers those with Reflect and drops the characters.
; WAITS: no.
; Entry: saved_y, saved_x. Exit: true if there is anybody.
    %at($C21FD1, $C21FCC)
BattleTargetReflectingMonsters:
    jsr.w BattleTargetsReflecting
    bra BattleTargetMonsters

; @routine C2:1FD6 BattleTargetOneReflectingMonster
; WHAT IT DOES: One monster who throws spells back, by chance ($42).
; HOW: Gathers those with Reflect, then as for one monster.
; WAITS: no.
; Entry: saved_y, saved_x. Exit: true if there is anybody.
    %at($C21FD6, $C21FD1)
BattleTargetOneReflectingMonster:
    jsr.w BattleTargetsReflecting
    bra BattleTargetOneMonster

; @routine C2:1FDB BattleTargetAnyOthers
; WHAT IT DOES: Everybody but the one who acts, or just one of them ($4C).
; HOW: An even chance between the two.
; WAITS: no.
; Entry: actor; saved_y, saved_x. Exit: true if there is anybody.
    %at($C21FDB, $C21FD6)
BattleTargetAnyOthers:
    jsr.w BattleTargetsWithoutActor
    jsr.w BattleTossCoin
    bcc BattleTargetPickOne
    bra BattleTargetDone

; @routine C2:1FE5 BattleTargetLastAttacker
; WHAT IT DOES: The one noted for the actor at 32F5, once ($4D).
; HOW: The note is used up, and he only counts if he can still be aimed at (C2:5A4D).
; WAITS: no.
; Entry: actor; saved_y, saved_x. Exit: true if there is anybody.
    %at($C21FE5, $C21FE0)
BattleTargetLastAttacker:
    ldx.w marked_target,y
    bmi BattleTargetNobody
    lda.b #$FF
    sta.w marked_target,y
    rep #$20
    lda.w battler_bit,x
    sta.b act_targets
    jsr.w BattleTargetsStanding
    bra BattleTargetDone

; @routine C2:1FFB BattleTargetLastWhoHit
; WHAT IT DOES: The one who struck the actor last ($45).
; HOW: 32E0 has his number, 10 and more meaning nobody.
; WAITS: no.
; Entry: actor; saved_y, saved_x. Exit: true if there is anybody.
    %at($C21FFB, $C21FF6)
BattleTargetLastWhoHit:
    stz.b act_targets
    stz.b act_targets+1
    lda.w last_hit_by,y
    cmp.b #$0A
    bcs BattleTargetDone
    asl a
    tax
    rep #$20
    lda.w battler_bit,x
    sta.b act_targets
    bra BattleTargetDone

; @routine C2:2011 BattleTargetCharacterByPlace
; WHAT IT DOES: The character in one of the four places ($48 to $4B).
; HOW: The table's index less $24 is his slot; he must be in play.
; WAITS: no.
; Entry: index into the table; saved_y, saved_x. Exit: true if there is anybody.
    %at($C22011, $C2200C)
BattleTargetCharacterByPlace:
    txa
    sec
    sbc.b #$24
    tax
    lda.w fighter_marks,x
    lsr a
    bcc BattleTargetNobody
    lda.w battler_bit,x
    sta.b act_targets
    bra BattleTargetToCharacters

; @routine C2:2023 BattleTargetItself
; WHAT IT DOES: The one who acts ($36).
; HOW: His own bit.
; WAITS: no.
; Entry: actor; saved_y, saved_x. Exit: true.
    %at($C22023, $C2201E)
BattleTargetItself:
    rep #$20
    lda.w battler_bit,y
    sta.b act_targets
    jmp.w BattleTargetDone

; @routine C2:202D BattleTargetsWithoutActor
; WHAT IT DOES: Takes the one who acts out of the targets.
; HOW: Clears his bit in B8.
; WAITS: no.
; Entry: actor. Exit: nothing.
    %at($C2202D, $C22028)
BattleTargetsWithoutActor:
    php
    rep #$20
    lda.w battler_bit,y
    trb.b act_targets
    plp
    rts

; @routine C2:2037 BattleTargetsFallen
; WHAT IT DOES: Gathers everybody who has fallen.
; HOW: The wound state is bit 7 of 3EE4, read as the top bit of the word before it.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C22037, $C22032)
BattleTargetsFallen:
    php
    rep #$20
    stz.b act_targets
    ldx.b #$12
.L1:
    lda.w before_fighter_states,x
    bpl .L2
    lda.w battler_bit,x
    tsb.b act_targets
.L2:
    dex
    dex
    bpl .L1
    plp
    rts

; @routine C2:204E BattleTargetsReflecting
; WHAT IT DOES: Gathers everybody who throws spells back.
; HOW: The Reflect state is bit 7 of 3EF8, read as the top bit of the word before it.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C2204E, $C22049)
BattleTargetsReflecting:
    php
    rep #$20
    stz.b act_targets
    ldx.b #$12
.L1:
    lda.w fighter_states_1+19,x
    bpl .L2
    lda.w battler_bit,x
    tsb.b act_targets
.L2:
    dex
    dex
    bpl .L1
    plp
    rts

; The jump table of BattleScriptTargets.
    %at($C22065, $C22060)
BattleScriptTargetTable:
    dw lo16(BattleTargetItself)
    dw lo16(BattleTargetOtherMonsters)
    dw lo16(BattleTargetMonsters)
    dw lo16(BattleTargetOneOtherMonster)
    dw lo16(BattleTargetOneMonster)
    dw lo16(BattleTargetFallenCharacters)
    dw lo16(BattleTargetOneFallenCharacter)
    dw lo16(BattleTargetFallenMonsters)
    dw lo16(BattleTargetOneFallenMonster)
    dw lo16(BattleTargetReflectingCharacters)
    dw lo16(BattleTargetOneReflectingCharacter)
    dw lo16(BattleTargetReflectingMonsters)
    dw lo16(BattleTargetOneReflectingMonster)
    dw lo16(BattleTargetCharacters)
    dw lo16(BattleTargetOneCharacter)
    dw lo16(BattleTargetLastWhoHit)
    dw lo16(BattleTargetDone)
    dw lo16(BattleTargetNobody)
    dw lo16(BattleTargetCharacterByPlace)
    dw lo16(BattleTargetCharacterByPlace)
    dw lo16(BattleTargetCharacterByPlace)
    dw lo16(BattleTargetCharacterByPlace)
    dw lo16(BattleTargetAnyOthers)
    dw lo16(BattleTargetLastAttacker)
