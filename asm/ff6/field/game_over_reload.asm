; After the party falls: load a save, but let the characters keep the experience they earned.

; @routine C0:BD20 FieldRestorePartyObjects
; WHAT IT DOES: Sets the 16 characters' map objects up again from the character records and
; makes the saved leader the one the player moves.
; HOW: Each object takes its character's first two bytes as its two graphics numbers, has no
; kind of movement and is switched on. The object whose offset was saved at $1FA6 becomes the
; leader, with movement kind 2 (the player's), and the other three party slots point at the
; empty object $07D9. Ends by asking for the map to be opened afresh.
; WAITS: no.
; Entry: nothing. Exit: the accumulator, low byte 1, high byte from the last routine called.
    %at($C0BD20, $C0BC55)
FieldRestorePartyObjects:
    stz.b field_same_map
    ldy.w leader_object
    lda.b #$01
    sta.w object_look,y
    jsr.w ObjectLoadCharacterFlags
    ldx.b zero_word
    txy
.L1:
    lda.w character_number,y
    sta.w object_character,x
    lda.w character_sprite,y
    sta.w object_picture_set,x
    tdc
    sta.w object_movement,x
    sta.w object_movement_kept,x
    lda.b #$01
    sta.w object_look,x
    rep #$21
    txa
    adc.w #$0029
    tax
    tya
    clc
    adc.w #$0025
    tay
    tdc
    sep #$20
    cpy.w #$0250
    bne .L1
    ldx.w saved_leader_object
    stx.w party_objects
    lda.b #$02
    sta.w object_movement,x
    lda.w return_facing
    sta.w arrival_facing
    jsr.w ObjectRestorePalettes
    ldy.w #$07D9
    sty.w party_objects+2
    sty.w party_objects+4
    sty.w party_objects+6
    jsr.w ObjectBuildOrder
    jsr.w ObjectResetCharacterFlags
    lda.b #$80
    sta.w map_open_flags
    lda.b #$01
    sta.b map_wanted
    rts

; @routine C0:C4B3 FieldReloadKeepExperience
; WHAT IT DOES: The load after a game over. The menu program lets the player pick a save; every
; character who is the same one in the save then gets back the level and experience he had when
; the party fell, and his greatest hit and magic points are raised to suit.
; HOW: Number, level and the three experience bytes of all 16 characters are put aside at
; $7F:F1C0 while the menu runs. If the menu's answer at $0205 is not 0 the game starts over
; from the top. Otherwise the level loaded and the level kept, each less one, go in $20 and $22
; for the two routines that add up the gains between them, and a third gives him what the level
; teaches. Original bug: those sums stop only where the two levels are equal, so a save with a
; higher level than the one kept goes on past the table, round nearly 65,536 steps.
; WAITS: as the menu does.
; Entry: nothing. Exit: nothing.
    %at($C0C4B3, $C0C3E5)
FieldReloadKeepExperience:
    ldx.b zero_word
    txy
    tdc
.L1:
    lda.w character_number,y
    sta.l kept_character,x
    lda.w character_level,y
    sta.l kept_level,x
    lda.w character_experience,y
    sta.l kept_experience_low,x
    lda.w character_experience+1,y
    sta.l kept_experience_middle,x
    lda.w character_experience+2,y
    sta.l kept_experience_high,x
    rep #$21
    tya
    adc.w #$0025
    tay
    tdc
    sep #$20
    inx
    cpx.w #$0010
    bne .L1
    jsr.w FieldSaveDirectPage
    phb
    phd
    php
    jsl MenuDoorReload
    plp
    pld
    plb
    jsr.w FieldRestoreDirectPage
    jsr.w ObjectRestoreMaps
    tdc
    lda.w menu_answer
    beq .L2
    jmp.w FieldSoftReset
.L2:
    ldx.b zero_word
    txy
.L3:
    lda.w character_number,y
    cmp.l kept_character,x
    beq .L4
    jmp.w .L5
.L4:
    phx
    lda.w character_level,y
    dec a
    sta.b field_scratch_4
    stz.b field_scratch_4+1
    lda.l kept_level,x
    sta.w character_level,y
    dec a
    sta.b field_scratch_5
    stz.b field_scratch_5+1
    jsr.w FieldAddLevelHitPoints
    jsr.w FieldAddLevelMagicPoints
    plx
    lda.l kept_experience_low,x
    sta.w character_experience,y
    lda.l kept_experience_middle,x
    sta.w character_experience+1,y
    lda.l kept_experience_high,x
    sta.w character_experience+2,y
    phx
    jsr.w EventLearnSkillsOfLevel
    plx
.L5:
    rep #$21
    tya
    adc.w #$0025
    tay
    tdc
    sep #$20
    inx
    cpx.w #$0010
    beq .L6
    jmp.w .L3
.L6:
    jsr.w FieldGatherWornEffects
    rts

; @routine C0:C562 FieldAddLevelHitPoints
; WHAT IT DOES: Raises a character's greatest hit points by what the levels gained bring, up to
; 9999.
; HOW: Drops the two flag bits on top of the number, then adds one byte of the gain table for
; each level from $20 until $22 is met.
; WAITS: no.
; Entry: y the character's offset from $1600; $20 the old level less one, $22 the new one less
; one. Exit: nothing.
    %at($C0C562, $C0C494)
FieldAddLevelHitPoints:
    rep #$20
    lda.w character_hp_most,y
    and.w #$3FFF
    sta.b field_scratch_3
    tdc
    sep #$20
    ldx.b field_scratch_4
.L1:
    cpx.b field_scratch_5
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
    ldx.w #$270F
    cpx.b field_scratch_3
    bcs .L3
    stx.b field_scratch_3
.L3:
    rep #$20
    lda.b field_scratch_3
    sta.w character_hp_most,y
    tdc
    sep #$20
    rts

; @routine C0:C59B FieldAddLevelMagicPoints
; WHAT IT DOES: Raises a character's greatest magic points by what the levels gained bring, up
; to 999.
; HOW: As for hit points, with the magic point table.
; WAITS: no.
; Entry: y the character's offset from $1600; $20 the old level less one, $22 the new one less
; one. Exit: 0.
    %at($C0C59B, $C0C4CD)
FieldAddLevelMagicPoints:
    rep #$20
    lda.w character_mp_most,y
    and.w #$3FFF
    sta.b field_scratch_3
    tdc
    sep #$20
    ldx.b field_scratch_4
.L1:
    cpx.b field_scratch_5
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
    ldx.w #$03E7
    cpx.b field_scratch_3
    bcs .L3
    stx.b field_scratch_3
.L3:
    rep #$20
    lda.b field_scratch_3
    sta.w character_mp_most,y
    tdc
    sep #$20
    rts

; @routine C0:FF00 FieldSoftReset
; WHAT IT DOES: Starts the game over from the top, as the reset button does.
; HOW: Interrupts off, the processor back in its 6502 mode, and a jump to the boot code, which
; sets everything else up itself.
; WAITS: no.
; Entry: nothing. Exit: does not come back.
    %at($C0FF00, $C0FF00)
FieldSoftReset:
    sei
    clc
    xce
    jml FieldPowerOn
