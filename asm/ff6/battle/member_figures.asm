; A party member's battle figures, worked out from his record and his gear.

; @routine C2:27A8 BattleLoadMemberRecord
; WHAT IT DOES: Brings a member's points, states and level from his saved record into the battle.
; HOW: Points now as they are; the most he can have with his gear's bonus, up to 9999 and 999. Someone in
; $B8, a fighter set by the battle and not by the player, starts with full points and has wounds,
; stone, clear and zombie ($D2) taken off his record. The states his gear gives and the saved
; ones go to $3DD4 and $3DE8 as states still to be laid on; bit 0 of $3C6D stands for one kept in bit 7 of
; the fourth state byte. A member saved in magitek armour also gets $1D and $83 written at $3F20.
; WAITS: no.
; Entry: the member. Exit: nothing.
    %at($C227A8, $C227A3)
BattleLoadMemberRecord:
    php
    rep #$30
    ldy.w member_record,x
    lda.w character_hp,y
    sta.w fighter_hp,x
    lda.w character_mp,y
    sta.w fighter_mp,x
    lda.w character_hp_most,y
    jsr.w BattleAddGearBonus
    cmp.w #$2710
    bcc .L1
    lda.w #$270F
.L1:
    sta.w fighter_hp_most,x
    lda.w character_mp_most,y
    jsr.w BattleAddGearBonus
    cmp.w #$03E8
    bcc .L2
    lda.w #$03E7
.L2:
    sta.w fighter_mp_most,x
    lda.w battler_bit,x
    bit.b act_targets
    beq .L3
    lda.w fighter_hp_most,x
    sta.w fighter_hp,x
    lda.w fighter_mp_most,x
    sta.w fighter_mp,x
    lda.w character_status,y
    and.w #$FF2D
    sta.w character_status,y
.L3:
    lda.w lasting_states,x
    sep #$20
    sta.w states_set_marked_1+1,x
    lsr a
    bcc .L4
    lda.w battler_requests,x
    and.b #$EF
    sta.w battler_requests,x
.L4:
    lda.w character_status,y
    sta.w states_set_marked_1,x
    bit.b #$08
    beq .L5
    lda.b #$1D
    sta.w mimic_action
    lda.b #$83
    sta.w mimic_action+1
.L5:
    lda.w character_status+1,y
    and.b #$C0
    xba
    lsr a
    bcc .L6
    xba
    ora.b #$80
    xba
.L6:
    asl a
    sta.w states_set_marked_2,x
    xba
    sta.w states_set_marked_2+1,x
    lda.w character_level,y
    sta.w fighter_level,x
    plp
    rts

; @routine C2:283C BattleAddGearBonus
; WHAT IT DOES: Raises the most hit or magic points by what the gear gives.
; HOW: The low 14 bits are the points. The top two choose one of four bits of code: nothing, a quarter,
; a half or an eighth more. $EE holds the points in the meantime.
; WAITS: no.
; Entry: the saved word. Exit: the points with the bonus.
    %at($C2283C, $C22837)
BattleAddGearBonus:
    phx
    asl a
    rol a
    sta.b battle_scratch_1
    rol a
    rol a
    and.w #$0006
    tax
    lda.b battle_scratch_1
    lsr a
    lsr a
    sta.b battle_scratch_1
    jmp.w (BattleGearBonusTable,x)

; @routine C2:2850 BattleGearBonusNone
; WHAT IT DOES: The points as they are.
; HOW: A bonus of 0 goes down the same three halvings as the others.
; WAITS: no.
; Entry: the X that BattleAddGearBonus had put by; the points in $EE. Exit: the points.
    %at($C22850, $C2284B)
BattleGearBonusNone:
    tdc

; @routine C2:2851 BattleGearBonusEighth
; WHAT IT DOES: The points and an eighth.
; HOW: Halves the bonus once and goes on to the quarter.
; WAITS: no.
; Entry: the points, also in $EE, and the X put by. Exit: the sum.
    %at($C22851, $C2284C)
BattleGearBonusEighth:
    lsr a

; @routine C2:2852 BattleGearBonusQuarter
; WHAT IT DOES: The points and a quarter.
; HOW: Halves the bonus once and goes on to the half.
; WAITS: no.
; Entry: the points, also in $EE, and the X put by. Exit: the sum.
    %at($C22852, $C2284D)
BattleGearBonusQuarter:
    lsr a

; @routine C2:2853 BattleGearBonusHalf
; WHAT IT DOES: The points and a half.
; HOW: Halves the bonus and adds the points from $EE.
; WAITS: no.
; Entry: the points, also in $EE, and the X put by. Exit: the sum.
    %at($C22853, $C2284E)
BattleGearBonusHalf:
    lsr a
    clc
    adc.b battle_scratch_1
    plx
    rts

; @routine C2:2861 BattleTurnGuardOver
; WHAT IT DOES: Turns a guard figure into the share of blows it lets through.
; HOW: 256 less twice the figure, at least 1 and at most 255. A figure of 128 or more counts as 127.5.
; WAITS: no.
; Entry: the guard, 0 to 255. Exit: the share, 255 for no guard at all.
    %at($C22861, $C2285C)
BattleTurnGuardOver:
    asl a
    bcc .L1
    lda.b #$FF
.L1:
    eor.b #$FF
    inc a
    bne .L2
    dec a
.L2:
    rts

; @routine C2:286D BattleCopyMemberFigures
; WHAT IT DOES: Copies a member's worked out figures from $11A0 on to his places in the battle's tables.
; HOW: Strength is doubled, up to 255, evasion and magic guard are turned over into shares let through.
; The gear's special bits are spread over $3C44, $3C58, $3C95 and $3BA4, those that hold for the whole
; party are gathered in $3A6D, and guarded states are turned over into states that can be taken. Without
; the bit for it, the weapons lose the mark that lets them be held in both hands. Relic $9F puts picture
; $0A in the member's figure.
; WAITS: no.
; Entry: the member; his figures at $11A0 to $11DC. Exit: nothing.
    %at($C2286D, $C22868)
BattleCopyMemberFigures:
    phd
    pea.w $1100
    pld
    lda.b worn_items+3
    cmp.b #$9F
    bne .L1
    txa
    asl a
    asl a
    asl a
    asl a
    tay
    lda.b #$0A
    sta.w party_display_records,y
.L1:
    txa
    lsr a
    tay
    lda.b relic_effects_equipment
    and.b #$10
    sta.w two_weapons_allowed,y
    clc
    lda.b attack_power
    adc.b attack_power
    bcc .L2
    lda.b #$FF
.L2:
    sta.w fighter_strength,x
    lda.b attack_flags_3
    sta.w fighter_strength+1,x
    sta.w fighter_speed,x
    lda.b attack_flags_1
    sta.w fighter_stamina,x
    lda.b attack_aim
    sta.w fighter_magic,x
    lda.b attack_hit_rate
    jsr.w BattleTurnGuardOver
    sta.w evasion_let_through,x
    lda.b attack_states
    jsr.w BattleTurnGuardOver
    sta.w magic_let_through,x
    lda.b hands_hold+1
    trb.b relic_effects_equipment
    lda.b worn_states
    sta.w lasting_states,x
    lda.b worn_states_given
    sta.w lasting_states+1,x
    lda.b worn_run_speed
    sta.w run_speed,x
    lda.b relic_effects_near_death
    and.b #$80
    ora.b #$10
    sta.w battler_nature,x
    lda.b relic_effects_figures
    asl a
    xba
    lda.b relic_effects_commands
    tsb.w party_relic_bits
    asl a
    lda.b relic_effects_magic
    xba
    ror a
    rep #$20
    sta.w damage_relics,x
    lda.b hand_attack
    sta.w weapon_power,x
    lda.b attack_stat
    sta.w weapon_hit_rate,x
    lda.b hand_weapon_spell
    sta.w weapon_spell,x
    lda.b attack_strength
    sta.w weapon_element,x
    lda.b relic_effects_equipment
    bit.w #$0008
    bne .L3
    lda.w #$4040
    trb.b worn_weapon_effects
.L3:
    lda.b worn_weapon_effects
    sta.w weapon_abilities,x
    lda.b worn_defence
    sta.w fighter_defences,x
    lda.w #$FFFF
    sta.w open_states_1,x
    eor.b worn_states_barred
    sta.w open_states_1,x
    lda.b worn_absorbs
    sta.w elements_absorbed,x
    lda.b worn_weak
    sta.w elements_doubled,x
    lda.b worn_block_bytes
    sta.w weapon_effect,x
    lda.b worn_items
    sta.w weapon_held,x
    lda.b worn_items+4
    sta.w relics_worn,x
    lda.b worn_block_kinds
    sta.w block_kinds,x
    lda.b relic_effects_equipment
    sta.w fight_relics,x
    sep #$20
    asl.w member_character_bit+1,x
    asl a
    asl a
    asl a
    ror.w member_character_bit+1,x
    pld
    jmp.w BattleSetDeathAndPoisonGuards

; The jump table of BattleAddGearBonus.
    %at($C22859, $C22854)
BattleGearBonusTable:
    dw lo16(BattleGearBonusNone)
    dw lo16(BattleGearBonusQuarter)
    dw lo16(BattleGearBonusHalf)
    dw lo16(BattleGearBonusEighth)
