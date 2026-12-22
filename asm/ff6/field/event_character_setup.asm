; Event commands that fill in a character's saved record: name, starting
; figures, equipment, and a level to match the others.

; @routine C0:9F32 EventRaiseToAverageLevel
; WHAT IT DOES: Event command $77: brings a character up to the average level of the characters
; found so far. Nobody is brought down.
; HOW: Adds the hit and magic points of the levels gained, fills both up, and teaches
; what those levels teach. The experience is set to the least the level needs, even if
; the level stays as it was.
; WAITS: no.
; Entry: the character in the byte after the command. Exit: what the script's next commands leave.
    %at($C09F32, $C09E67)
EventRaiseToAverageLevel:
    jsr.w EventAverageLevel
    pha
    jsr.w EventCharacterOffset
    lda.w character_level,y
    dec a
    sta.b field_scratch_4
    stz.b field_scratch_4+1
    pla
    cmp.w character_level,y
    bcc .L1
    sta.w character_level,y
    dec a
    sta.b field_scratch_5
    stz.b field_scratch_5+1
    jsr.w FieldAddLevelHitPoints
    jsr.w FieldAddLevelMagicPoints
    lda.w character_hp_most,y
    sta.w character_hp,y
    lda.w character_hp_most+1,y
    sta.w character_hp+1,y
    lda.w character_mp_most,y
    sta.w character_mp,y
    lda.w character_mp_most+1,y
    sta.w character_mp+1,y
    jsr.w EventLearnSkillsOfLevel
.L1:
    jsr.w EventExperienceForLevel
    lda.b #$02
    jmp.w EventNextCommand

; @routine C0:9F78 EventAverageLevel
; WHAT IT DOES: Works out the average level of the characters found so far.
; HOW: $1EDE has a bit for each of the fourteen. The levels are added up and divided
; by the hardware; with nobody found the answer is 3, and it is never over 99.
; WAITS: no.
; Entry: nothing. Exit: the level.
    %at($C09F78, $C09EAD)
EventAverageLevel:
    ldx.w event_roster_second
    stx.b field_scratch_4
    ldx.b zero_word
    txy
    stx.b field_scratch_3
    stz.b field_scratch_1+1
.L1:
    rep #$21
    lsr.b field_scratch_4
    tdc
    sep #$20
    bcc .L2
    lda.b field_scratch_3
    clc
    adc.w character_level,x
    sta.b field_scratch_3
    lda.b field_scratch_3+1
    adc.b #$00
    sta.b field_scratch_3+1
    inc.b field_scratch_1+1
.L2:
    iny
    rep #$21
    txa
    adc.w #$0025
    tax
    tdc
    sep #$20
    cpy.w #$000E
    bne .L1
    ldx.b field_scratch_3
    stx.w WRDIVL
    lda.b field_scratch_1+1
    beq .L3
    sta.w WRDIVB
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    lda.w RDDIVL
    bra .L4
.L3:
    lda.b #$03
.L4:
    cmp.b #$63
    bcc .L5
    lda.b #$63
.L5:
    rts

; @routine C0:9FCE EventTakeOffEquipment
; WHAT IT DOES: Event command $8D: takes everything a character wears and puts it in the bag.
; HOW: Empties the esper and the six places for gear; each thing is added to the ones of
; its kind, up to 99, or takes the first free place. Then the party's equipment is
; worked out again. The character's number is used as it is, so a party place will not do.
; WAITS: no.
; Entry: the character in the byte after the command. Exit: what the script's next commands leave.
    %at($C09FCE, $C09F03)
EventTakeOffEquipment:
    lda.b event_parameters
    sta.w WRMPYA
    lda.b #$25
    sta.w WRMPYB
    nop
    nop
    ldy.w #$0006
    ldx.w RDMPYL
    lda.b #$FF
    sta.w character_step_healing_stat+2,x
.L1:
    phy
    phx
    lda.w character_step_healing_stat+3,x
    cmp.b #$FF
    beq .L6
    sta.b field_scratch_1
    lda.b #$FF
    sta.w character_step_healing_stat+3,x
    ldx.b zero_word
.L2:
    lda.w bag_items,x
    cmp.b field_scratch_1
    beq .L5
    inx
    cpx.w #$0100
    bne .L2
    ldx.b zero_word
.L3:
    lda.w bag_items,x
    cmp.b #$FF
    beq .L4
    inx
    cpx.w #$0100
    bne .L3
    bra .L6
.L4:
    lda.b field_scratch_1
    sta.w bag_items,x
    lda.b #$01
    sta.w bag_counts,x
    bra .L6
.L5:
    lda.w bag_counts,x
    cmp.b #$63
    beq .L6
    inc a
    sta.w bag_counts,x
.L6:
    plx
    ply
    inx
    dey
    bne .L1
    jsr.w FieldGatherWornEffects
    lda.b #$02
    jmp.w EventNextCommand

; @routine C0:A03A EventSetCharacterName
; WHAT IT DOES: Event command $7F: gives a character one of the names in ROM.
; HOW: Copies the six letters from the list at C4:78C0.
; WAITS: no.
; Entry: the character and the name's number in the bytes after the command. Exit: what the
; script's next commands leave.
    %at($C0A03A, $C09F6F)
EventSetCharacterName:
    jsr.w EventCharacterOffset
    lda.b #$06
    sta.w WRMPYA
    lda.b event_parameters+1
    sta.w WRMPYB
    nop
    nop
    nop
    ldx.w RDMPYL
    lda.l character_names,x
    sta.w character_name,y
    lda.l character_names+1,x
    sta.w character_name+1,y
    lda.l character_names+2,x
    sta.w character_name+2,y
    lda.l character_names+3,x
    sta.w character_name+3,y
    lda.l character_names+4,x
    sta.w character_name+4,y
    lda.l character_names+5,x
    sta.w character_name+5,y
    lda.b #$03
    jmp.w EventNextCommand

; @routine C0:A07C EventSetUpCharacter
; WHAT IT DOES: Event command $40: makes a character record from a set of starting figures, at a
; level that suits the characters found so far.
; HOW: The sets are 22 bytes each at ED:7CA0: points, commands, strengths, gear and, in
; bits 2 and 3 of the last byte, a change of 0, 2, 5 or -3 to the average level. The
; level is kept from 1 to 99. The points are worked out for it and filled, the experience is
; set to the least it needs, the object is made ready to be shown and the level's skills are
; taught. For a party place the object lookup changes x, which should still hold the
; record's offset, so the skills are then looked up in the wrong record.
; WAITS: no.
; Entry: the character and the set in the bytes after the command. Exit: what the script's
; next commands leave.
    %at($C0A07C, $C09FB1)
EventSetUpCharacter:
    jsr.w EventCharacterOffset
    lda.b #$16
    sta.w WRMPYA
    lda.b event_parameters+1
    sta.w WRMPYB
    nop
    nop
    nop
    ldx.w RDMPYL
    lda.l character_starting_data+2,x
    sta.w character_status+2,y
    lda.l character_starting_data+3,x
    sta.w character_status+3,y
    lda.l character_starting_data+4,x
    sta.w character_status+4,y
    lda.l character_starting_data+5,x
    sta.w character_status+5,y
    lda.l character_starting_data+6,x
    sta.w character_status+6,y
    lda.l character_starting_data+7,x
    sta.w character_status+7,y
    lda.l character_starting_data+8,x
    sta.w character_step_healing_stat,y
    lda.l character_starting_data+9,x
    sta.w character_step_healing_stat+1,y
    lda.b #$FF
    sta.w character_step_healing_stat+2,y
    lda.l character_starting_data+15,x
    sta.w character_step_healing_stat+3,y
    lda.l character_starting_data+16,x
    sta.w character_step_healing_stat+4,y
    lda.l character_starting_data+17,x
    sta.w character_step_healing_stat+5,y
    lda.l character_starting_data+18,x
    sta.w character_step_healing_stat+6,y
    lda.l character_starting_data+19,x
    sta.w character_relic_1,y
    lda.l character_starting_data+20,x
    sta.w character_relic_2,y
    lda.l character_starting_data,x
    sta.w character_hp_most,y
    lda.l character_starting_data+1,x
    sta.w character_mp_most,y
    tdc
    sta.w character_hp_most+1,y
    sta.w character_mp_most+1,y
    phx
    phy
    lda.b event_parameters+1
    sta.w character_number,y
    jsr.w EventAverageLevel
    ply
    plx
    sta.w character_level,y
    lda.l start_run_factor,x
    and.b #$0C
    lsr a
    lsr a
    tax
    lda.l level_change_table,x
    clc
    adc.w character_level,y
    beq .L1
    bpl .L2
.L1:
    lda.b #$01
.L2:
    cmp.b #$63
    bcc .L3
    lda.b #$63
.L3:
    sta.w character_level,y
    jsr.w EventHitPointsForLevel
    lda.w character_hp_most,y
    sta.w character_hp,y
    lda.w character_hp_most+1,y
    sta.w character_hp+1,y
    jsr.w EventMagicPointsForLevel
    lda.w character_mp_most,y
    sta.w character_mp,y
    lda.w character_mp_most+1,y
    sta.w character_mp+1,y
    jsr.w EventExperienceForLevel
    tyx
    jsr.w EventObjectOffset
    lda.w object_movement,y
    and.b #$F0
    ora.b #$01
    sta.w object_movement,y
    lda.w object_look,y
    ora.b #$01
    sta.w object_look,y
    lda.b #$00
    sta.w object_flags,y
    txy
    jsr.w EventLearnSkillsOfLevel
    lda.b #$03
    jmp.w EventNextCommand

; @routine C0:A17F EventLearnSkillsOfLevel
; WHAT IT DOES: Teaches a character all that the present level should have taught.
; HOW: Character 0 (Terra) and 6 (Celes) get their spells, 2 (Cyan) the sword skills
; and 5 (Sabin) the blitzes; nobody else learns by level here.
; WAITS: no.
; Entry: the character record's offset. Exit: nothing.
    %at($C0A17F, $C0A0B4)
EventLearnSkillsOfLevel:
    lda.w character_number,y
    cmp.b #$00
    beq .L2
    cmp.b #$06
    beq .L5
    cmp.b #$02
    beq .L8
    cmp.b #$05
    bne .L1
    jmp.w .L12
.L1:
    rts
.L2:
    ldx.b zero_word
.L3:
    lda.l terra_spell_levels+1,x
    cmp.w character_level,y
    beq .L4
    bcs .L1
.L4:
    phy
    lda.l terra_spell_levels,x
    tay
    lda.b #$FF
    sta.w spells_known,y
    ply
    inx
    inx
    cpx.w #$0020
    beq .L1
    bra .L3
.L5:
    ldx.b zero_word
.L6:
    lda.l celes_spell_levels+1,x
    cmp.w character_level,y
    beq .L7
    bcs .L1
.L7:
    phy
    lda.l celes_spell_levels,x
    tay
    lda.b #$FF
    sta.w celes_spells,y
    ply
    inx
    inx
    cpx.w #$0020
    beq .L1
    bra .L6
.L8:
    stz.b field_scratch_1+1
    ldx.b zero_word
.L9:
    lda.l sword_skill_levels,x
    cmp.w character_level,y
    beq .L10
    bcs .L11
.L10:
    inc.b field_scratch_1+1
    inx
    cpx.w #$0008
    beq .L11
    bra .L9
.L11:
    lda.b field_scratch_1+1
    tax
    lda.w sword_techniques_known
    ora.l skill_bits_table,x
    sta.w sword_techniques_known
    rts
.L12:
    stz.b field_scratch_1+1
    ldx.b zero_word
.L13:
    lda.l blitz_levels,x
    cmp.w character_level,y
    beq .L14
    bcs .L15
.L14:
    inc.b field_scratch_1+1
    inx
    cpx.w #$0008
    beq .L15
    bra .L13
.L15:
    lda.b field_scratch_1+1
    tax
    lda.w blitzes_known
    ora.l skill_bits_table,x
    sta.w blitzes_known
    rts

; @routine C0:A235 EventExperienceForLevel
; WHAT IT DOES: Sets a character's experience to the least the level needs.
; HOW: Adds up the table at ED:8220 for each level below, 24 bits wide; the table is in
; eighths, so the sum is shifted up three times at the end.
; WAITS: no.
; Entry: the character record's offset. Exit: the top byte of the experience; the high
; byte of A is zero except at level 1, where it is as it came.
    %at($C0A235, $C0A16A)
EventExperienceForLevel:
    lda.w character_level,y
    sta.b field_scratch_1+1
    ldx.b zero_word
    stx.b field_scratch_pointer
    stz.b field_scratch_pointer+2
.L1:
    dec.b field_scratch_1+1
    beq .L2
    rep #$20
    lda.l level_experience,x
    clc
    adc.b field_scratch_pointer
    sta.b field_scratch_pointer
    tdc
    sep #$20
    lda.b field_scratch_pointer+2
    adc.b #$00
    sta.b field_scratch_pointer+2
    inx
    inx
    bra .L1
.L2:
    asl.b field_scratch_pointer
    rol.b field_scratch_pointer+1
    rol.b field_scratch_pointer+2
    asl.b field_scratch_pointer
    rol.b field_scratch_pointer+1
    rol.b field_scratch_pointer+2
    asl.b field_scratch_pointer
    rol.b field_scratch_pointer+1
    rol.b field_scratch_pointer+2
    lda.b field_scratch_pointer
    sta.w character_experience,y
    lda.b field_scratch_pointer+1
    sta.w character_experience+1,y
    lda.b field_scratch_pointer+2
    sta.w character_experience+2,y
    rts

; @routine C0:A27E EventHitPointsForLevel
; WHAT IT DOES: Works out the most hit points a character has at the present level.
; HOW: The starting figure plus the gains at E6:F4A0 for each level below.
; WAITS: no.
; Entry: the character record's offset. Exit: nothing.
    %at($C0A27E, $C0A1B3)
EventHitPointsForLevel:
    lda.b #$16
    sta.w WRMPYA
    lda.w character_number,y
    sta.w WRMPYB
    lda.w character_level,y
    sta.b field_scratch_1+1
    stz.b field_scratch_3+1
    ldx.w RDMPYL
    lda.l character_starting_data,x
    sta.b field_scratch_3
    ldx.b zero_word
.L1:
    dec.b field_scratch_1+1
    beq .L2
    lda.l level_hp_gains,x
    clc
    adc.b field_scratch_3
    sta.b field_scratch_3
    lda.b field_scratch_3+1
    adc.b #$00
    sta.b field_scratch_3+1
    inx
    bra .L1
.L2:
    rep #$21
    lda.b field_scratch_3
    sta.w character_hp_most,y
    tdc
    sep #$20
    rts

; @routine C0:A2BC EventMagicPointsForLevel
; WHAT IT DOES: Works out the most magic points a character has at the present level.
; HOW: The starting figure plus the gains at E6:F502 for each level below.
; WAITS: no.
; Entry: the character record's offset. Exit: zero.
    %at($C0A2BC, $C0A1F1)
EventMagicPointsForLevel:
    lda.b #$16
    sta.w WRMPYA
    lda.w character_number,y
    sta.w WRMPYB
    lda.w character_level,y
    sta.b field_scratch_1+1
    stz.b field_scratch_3+1
    ldx.w RDMPYL
    lda.l character_starting_data+1,x
    sta.b field_scratch_3
    ldx.b zero_word
.L1:
    dec.b field_scratch_1+1
    beq .L2
    lda.l level_mp_gains,x
    clc
    adc.b field_scratch_3
    sta.b field_scratch_3
    lda.b field_scratch_3+1
    adc.b #$00
    sta.b field_scratch_3+1
    inx
    bra .L1
.L2:
    rep #$21
    lda.b field_scratch_3
    sta.w character_mp_most,y
    tdc
    sep #$20
    rts
