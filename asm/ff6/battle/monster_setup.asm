; Bringing the monsters of a formation into the battle's tables.

; @routine C2:2C30 BattleLoadMonster
; WHAT IT DOES: Sets up one monster: its script, name, points, figures, guards and states.
; HOW: Most comes from the 32 byte record at CF:0000. Monsters with the same eight letter name are listed
; under one number, that of the last of them. Points are left alone when $3A46 has its top bit; in battle
; $1CF the hit points kept in $3EBE, if any, are the monster's. Its stamina is 16 and half the high byte
; of its hit points, 40 at most. The figure its blows grow with is 56 to 63 at random. If it is one
; that strikes first, bit 7 of $B1 is set.
; WAITS: no.
; Entry: the monster's number, its slot, 8 to $12. Exit: the slot.
    %at($C22C30, $C22C2B)
BattleLoadMonster:
    phx
    php
    rep #$30
    sta.w monster_number_by_slot,y
    sta.w rage_monster,y
    jsr.w BattleFindMonsterScripts
    asl a
    asl a
    pha
    tax
    lda.l monster_loot,x
    sta.w rare_loot,y
    pla
    asl a
    pha
    phx
    phy
    tax
    lda.w monster_number_by_slot,y
    sta.w shared_name_monster,y
    tdc
    tay
.L1:
    lda.l monster_names,x
    sta.w states_held_1,y
    inx
    inx
    iny
    iny
    cpy.w #$0008
    bcc .L1
    ldy.w #$0012
.L2:
    lda.w monster_number_by_slot,y
    bmi .L5
    phy
    asl a
    asl a
    asl a
    tax
    tdc
    tay
.L3:
    lda.w states_held_1,y
    cmp.l monster_names,x
    clc
    bne .L4
    inx
    inx
    iny
    iny
    cpy.w #$0008
    bcc .L3
.L4:
    ply
    bcc .L5
    lda.b 1,s
    tax
    lda.w monster_number_by_slot,y
    sta.w shared_name_monster,x
    bra .L6
.L5:
    dey
    dey
    cpy.w #$0008
    bcs .L2
.L6:
    ply
    plx
    pla
    asl a
    asl a
    tax
    lda.l monster_records+5,x
    sta.w fighter_defences,y
    lda.l monster_records+12,x
    sta.w battler_experience,y
    lda.l monster_records+14,x
    sta.w battler_money,y
    lda.w aim_exceptions
    bmi .L7
    lda.l monster_records+10,x
    sta.w fighter_mp,y
    sta.w fighter_mp_most,y
    lda.l monster_records+8,x
    sta.w fighter_hp,y
    sta.w fighter_hp_most,y
    lda.w first_battle
    cmp.w #$01CF
    bne .L7
    sty.w hp_kept_monster
    lda.w script_variables+14
    beq .L7
    sta.w fighter_hp,y
.L7:
    sep #$21
    lda.w fighter_hp_most+1,y
    lsr a
    cmp.b #$19
    bcc .L8
    lda.b #$17
.L8:
    adc.b #$10
    sta.w fighter_stamina,y
    lda.l monster_records+1,x
    sta.w weapon_power,y
    lda.l monster_records+26,x
    sta.w weapon_held,y
    lda.l monster_records+3,x
    jsr.w BattleTurnGuardOver
    sta.w evasion_let_through,y
    lda.l monster_records+4,x
    jsr.w BattleTurnGuardOver
    sta.w magic_let_through,y
    lda.l monster_records+2,x
    sta.w weapon_hit_rate,y
    lda.l monster_records+16,x
    sta.w fighter_level,y
    lda.l monster_records,x
    sta.w fighter_speed,y
    lda.l monster_records+7,x
    jsr.w BattleHalfAsMuchAgain
    sta.w fighter_magic,y
    lda.l monster_records+30,x
    and.b #$82
    ora.w battler_act_marks,y
    sta.w battler_act_marks,y
    lda.l monster_records+19,x
    sta.w monster_traits,y
    jsr.w BattleLoadMonsterNature
    ldx.w rage_monster,y
    lda.l monster_attack_looks,x
    sta.w special_attack_picture,y
    sep #$10
    jsr.w BattleHoldMonsterBack
    tdc
    ror a
    tsb.b battle_marks
    jsr.w BattleRandomByte
    and.b #$07
    clc
    adc.b #$38
    sta.w fighter_strength,y
    tyx
    jsr.w BattleSetDeathAndPoisonGuards
    plp
    plx
    rts

; @routine C2:2D71 BattleFindMonsterScripts
; WHAT IT DOES: Finds the scripts a monster, or a guest who fights by one, goes by.
; HOW: A table of 16-bit offsets at CF:8400 leads to the main script, which goes to $3254. It is stepped
; through to its end mark $FF; unless the next byte is $FF too, a second script follows, for when the
; monster is attacked, and goes to $3268.
; WAITS: no.
; Entry: the monster's number, the slot. Exit: nothing.
    %at($C22D71, $C22D6C)
BattleFindMonsterScripts:
    phx
    pha
    php
    rep #$20
    asl a
    tax
    lda.l monster_script_offsets,x
    sta.w script_start,y
    tax
    sep #$20
.L1:
    jsr.w BattleScriptSkipPart
    inc a
    bne .L1
    lda.l monster_scripts,x
    inc a
    beq .L2
    rep #$20
    txa
    sta.w answer_script_start,y
.L2:
    plp
    pla
    plx
    rts

; @routine C2:2D99 BattleHoldMonsterBack
; WHAT IT DOES: The next routine for a caller who has the monster in Y.
; HOW: Moves it to X and keeps X.
; WAITS: no.
; Entry: the fighter. Exit: true when the monster is one that strikes first.
    %at($C22D99, $C22D94)
BattleHoldMonsterBack:
    phx
    tyx
    jsr.w BattleQueueFirstStrike
    plx
    rts

; @routine C2:2DA0 BattleQueueFirstStrike
; WHAT IT DOES: Lets a monster that always strikes first act before anyone else.
; HOW: Only for one with bit 1 of $3C80 that is there (bit 0 of $3AA0): its gauge is emptied, its own wait
; is set to $FF, bit 3 of $3AA0 marks it as waiting for its turn, and it goes into the queue at $3720.
; WAITS: no.
; Entry: the fighter. Exit: true when it was queued.
    %at($C22DA0, $C22D9B)
BattleQueueFirstStrike:
    clc
    lda.w monster_traits,x
    bit.b #$02
    beq .L1
    lda.w fighter_marks,x
    bit.b #$01
    beq .L1
    ora.b #$08
    sta.w fighter_marks,x
    stz.w fighter_gauge,x
    lda.b #$FF
    sta.w turn_wait,x
    jsr.w BattleQueueGetReady
    sec
.L1:
    rts

; @routine C2:2DC1 BattleLoadMonsterNature
; WHAT IT DOES: Gives a fighter a monster's nature: special attack, guards, elements and lasting states.
; HOW: From the monster's record. What it takes in, shrugs off or is weak to is added to what the fighter
; has, its guarded states are taken out of the open ones, its states go to those still to be laid on.
; The first bit of the third state byte goes to bit 7 of the fourth, the only one of that byte used
; besides bit 2. Bit 0 of the record's byte $1E marks two weapons (bit 6 of $3C58). A member who copies a
; monster's fury comes through here as well.
; WAITS: no.
; Entry: the record's offset from CF:0000, the fighter. Exit: nothing.
    %at($C22DC1, $C22DBC)
BattleLoadMonsterNature:
    php
    lda.l monster_records+31,x
    sta.w special_attack,y
    lda.l monster_records+25,x
    ora.w elements_doubled,y
    sta.w elements_doubled,y
    lda.l monster_records+22,x
    eor.b #$FF
    and.w open_states_2,y
    sta.w open_states_2,y
    lda.b #$FF
    and.w open_states_2+1,y
    sta.w open_states_2+1,y
    rep #$20
    lda.l monster_records+27,x
    sta.w states_set_marked_1,y
    lda.l monster_records+29,x
    pha
    and.w #$0001
    lsr a
    ror a
    ora.b 1,s
    and.w #$84FE
    sta.w states_set_marked_2,y
    pla
    xba
    lsr a
    bcc .L1
    lda.w fight_relics,y
    ora.w #$0040
    sta.w fight_relics,y
.L1:
    lda.l monster_records+28,x
    ora.w lasting_states,y
    sta.w lasting_states,y
    lda.l monster_records+20,x
    eor.w #$FFFF
    and.w open_states_1,y
    sta.w open_states_1,y
    lda.l monster_records+23,x
    ora.w elements_absorbed,y
    sta.w elements_absorbed,y
    lda.l monster_records+17,x
    sta.w change_item_kind,y
    plp
    rts

; @routine C2:2EE1 BattleLoadFormationMonsters
; WHAT IT DOES: Sets up the up to six monsters of the formation.
; HOW: The formation record at $3F44 holds one bit each for those there from the start, six low bytes of
; their numbers, and their ninth bits. $1FF is an empty place. In the arena ($3A97 bit 7) every
; place whose ninth bit is clear is the rival at $0206. $3A73 gets one bit for each: it is shifted before
; each place and counted up after each monster.
; WAITS: no.
; Entry: the formation's record. Exit: nothing.
    %at($C22EE1, $C22EDC)
BattleLoadFormationMonsters:
    php
    rep #$10
    lda.w formation_record+1
    ldx.w #$000A
    asl a
    asl a
.L1:
    stz.w fighter_marks_2+7,x
    asl a
    rol.w fighter_marks_2+7,x
    dex
    dex
    bpl .L1
    lda.w formation_record+14
    asl a
    asl a
    sta.b battle_scratch_1
    ldx.w #$0005
    ldy.w #$0012
.L2:
    tdc
    asl.w formation_monsters
    asl.b battle_scratch_1
    rol a
    xba
    lda.w colosseum_match
    asl a
    lda.w formation_record+2,x
    bcc .L3
    lda.w colosseum_rival
    bra .L4
.L3:
    cmp.b #$FF
    bne .L5
.L4:
    xba
    bne .L6
    xba
.L5:
    jsr.w BattleLoadMonster
    inc.w formation_monsters
.L6:
    dey
    dey
    dex
    bpl .L2
    plp
    rts
