; Random battles, on the world map and on the field's maps.

; @routine C0:C176 FieldWorldEncounter
; WHAT IT DOES: Decides, for a step on the world map, whether a random battle comes, and if so
; which formation and before which background.
; HOW: The world (0 or 1) and the ground's kind ($11F9) choose the background; world, 32 by 32
; tile square and the ground's class choose a group of formations and a 2-bit rate, 3
; being safe ground. The rate, bent by what the party wears, is added to the danger counter
; at $1F6E, and a random byte under its high byte brings the battle. Group $FF is the
; place where any formation met before can come back; its search goes on for ever if none
; has been met. The direct page is the field's while this runs, the world map's own
; having been put aside. The background is written even when no battle comes.
; WAITS: no.
; Entry: nothing. Exit: 1 for a battle, 0 for none.
    %at($C0C176, $C0C0A8)
FieldWorldEncounter:
    tdc
    jsr.w FieldRestoreDirectPage
    lda.w map_next
    asl a
    asl a
    asl a
    sta.b field_scratch_1
    lda.w world_ground_kind
    and.b #$07
    ora.b field_scratch_1
    tax
    lda.l world_battle_backgrounds,x
    sta.l bank0(battle_background)
    tdc
    sta.l bank0(battle_background)+1
    txa
    and.b #$07
    tax
    lda.l world_rate_shifts,x
    sta.b field_scratch_5
    stz.b field_scratch_5+1
    lda.l world_ground_classes,x
    sta.b field_scratch_4
    stz.b field_scratch_4+1
    lda.w map_next
    sta.b field_scratch_3+1
    stz.b field_scratch_3
    lda.w world_party_place+1
    and.b #$E0
    sta.b field_scratch_3
    lda.w world_party_place
    lsr a
    lsr a
    lsr a
    and.b #$1C
    ora.b field_scratch_3
    sta.b field_scratch_3
    rep #$20
    lda.b field_scratch_3
    ora.b field_scratch_4
    tax
    tdc
    sep #$20
    lda.l world_encounter_groups,x
    sta.b field_scratch_6
    cmp.b #$FF
    bne .L1
    lda.b #$0F
    sta.l bank0(battle_request_flags)
.L1:
    rep #$20
    lda.b field_scratch_3
    lsr a
    lsr a
    tax
    tdc
    sep #$20
    lda.l world_encounter_zones,x
    ldy.b field_scratch_5
    beq .L3
.L2:
    lsr a
    lsr a
    dey
    bne .L2
.L3:
    and.b #$03
    cmp.b #$03
    beq .L7
    sta.b field_scratch_1
    lda.w party_worn_effects
    and.b #$03
    asl a
    asl a
    ora.b field_scratch_1
    asl a
    tax
    lda.l world_encounter_rates,x
    ora.l world_encounter_rates+1,x
    beq .L7
    rep #$20
    lda.w encounter_danger
    clc
    adc.l world_encounter_rates,x
    bcc .L4
    lda.w #$FF00
.L4:
    sta.w encounter_danger
    tdc
    sep #$20
    jsr.w FieldRandomDanger
    cmp.w encounter_danger+1
    bcs .L7
    stz.w encounter_danger
    stz.w encounter_danger+1
    lda.b field_scratch_6
    cmp.b #$FF
    bne .L5
    jmp.w .L9
.L5:
    rep #$20
    asl a
    asl a
    asl a
    tax
    tdc
    sep #$20
    jsr.w FieldRandomFormation
    cmp.b #$50
    bcc .L6
    inx
    inx
    cmp.b #$A0
    bcc .L6
    inx
    inx
    cmp.b #$F0
    bcc .L6
    inx
    inx
.L6:
    rep #$20
    lda.l encounter_groups,x
    sta.l bank0(battle_formation)
    tdc
    sep #$20
    lda.w event_flags+87
    and.b #$10
    lsr a
    sta.l bank0(battle_request_flags)
    lda.b #$01
    bra .L8
.L7:
    tdc
.L8:
    pha
    jsr.w FieldSaveDirectPage
    pla
    rtl
    %at($C0C2DF, $C0C211)
.L9:
    inc.w formations_met_index
    lda.w formations_met_index
    and.b #$3F
    tax
.L10:
    lda.w formations_met,x
    bne .L11
    txa
    inc a
    and.b #$3F
    tax
    bra .L10
.L11:
    sta.b field_scratch_1
    txa
    sta.w formations_met_index
    rep #$20
    asl a
    asl a
    asl a
    sta.b field_scratch_3
    tdc
    sep #$20
    jsr.w FieldRandomFormation
    and.b #$07
    tax
.L12:
    lda.b field_scratch_1
    and.l bit_table,x
    bne .L13
    txa
    inc a
    and.b #$07
    tax
    bra .L12
.L13:
    rep #$21
    txa
    adc.b field_scratch_3
    sta.l bank0(battle_formation)
    tdc
    sep #$20
    pha
    jsr.w FieldSaveDirectPage
    pla
    lda.b #$01
    rtl

; @routine C0:C32D FieldStepEncounter
; WHAT IT DOES: Counts a finished step on a field map and decides whether a random battle comes.
; If one does, it chooses the formation and starts the event script that opens the battle.
; HOW: Nothing happens while a map is being opened, while a script runs, on a map without
; battles (bit 7 of $0525), with the leader between two tiles, or without a step taken ($57).
; The map's 2-bit rate goes through the same danger counter as on the world map. For a battle,
; the leader's place is put in the save block, his speed and the scroll speeds are cleared, and
; the script at CA:0018 is started with the leader under the script's hand (movement kind 4).
; Original bug: the count of shifts used for the rate is still in the register that should hold
; the leader's object when his speed is cleared, so object 0's is cleared instead.
; WAITS: no.
; Entry: the accumulator (only its high byte, 0 in the game, is read). Exit: nothing.
    %at($C0C32D, $C0C25F)
FieldStepEncounter:
    lda.b map_wanted
    bne .L1
    lda.w tile_event_started
    bne .L1
    lda.w event_flags+57
    and.b #$20
    bne .L1
    ldx.b event_pointer
    bne .L1
    lda.b event_pointer+2
    cmp.b #$CA
    bne .L1
    lda.w map_properties+5
    bpl .L1
    ldy.w leader_object
    lda.w object_x_part,y
    bne .L1
    lda.w object_x,y
    and.b #$0F
    bne .L1
    lda.w object_y_part,y
    bne .L1
    lda.w object_y,y
    and.b #$0F
    bne .L1
    lda.b field_step_taken
    bne .L2
.L1:
    rts
.L2:
    stz.b field_step_taken
    ldx.w map_step_count
    inx
    stx.w map_step_count
    lda.w map_number
    and.b #$03
    tay
    rep #$20
    lda.w map_number
    lsr a
    lsr a
    tax
    tdc
    sep #$20
    lda.l map_encounter_zones,x
    cpy.b zero_word
    beq .L4
.L3:
    lsr a
    lsr a
    dey
    bne .L3
.L4:
    and.b #$03
    sta.b field_scratch_1
    lda.w party_worn_effects
    and.b #$03
    asl a
    asl a
    ora.b field_scratch_1
    asl a
    tax
    lda.l map_encounter_rates,x
    ora.l map_encounter_rates+1,x
    bne .L5
    jmp.w .L8
.L5:
    rep #$21
    lda.w encounter_danger
    adc.l map_encounter_rates,x
    bcc .L6
    lda.w #$FF00
.L6:
    sta.w encounter_danger
    tdc
    sep #$20
    jsr.w FieldRandomDanger
    cmp.w encounter_danger+1
    bcs .L1
    stz.w encounter_danger
    stz.w encounter_danger+1
    ldx.w map_number
    lda.l map_encounter_groups,x
    rep #$20
    asl a
    asl a
    asl a
    tax
    tdc
    sep #$20
    jsr.w FieldRandomFormation
    cmp.b #$50
    bcc .L7
    inx
    inx
    cmp.b #$A0
    bcc .L7
    inx
    inx
    cmp.b #$F0
    bcc .L7
    inx
    inx
.L7:
    rep #$20
    lda.l encounter_groups,x
    sta.l bank0(battle_formation)
    tdc
    sep #$20
    lda.w map_battle_background
    and.b #$7F
    sta.l bank0(battle_background)
    tdc
    sta.l bank0(battle_background)+1
    ldx.w camera_tile_x
    stx.w camera_start_x
    ldx.w leader_tile_x
    stx.w arrival_tile_x
    lda.w event_flags+87
    and.b #$10
    lsr a
    sta.l bank0(battle_request_flags)
    inc.w map_battle_count
    rep #$20
    tdc
    sta.w object_speed_x,y
    sta.w object_speed_y,y
    sta.b scroll_speed_1_x
    sta.b scroll_speed_1_y
    sta.b scroll_speed_2_x
    sta.b scroll_speed_2_y
    sta.b scroll_speed_3_x
    sta.b scroll_speed_3_y
    sep #$20
    ldx.w #$0018
    stx.b event_pointer
    stx.w event_stack_begin
    lda.b #$CA
    sta.b event_pointer+2
    sta.w event_stack_begin+2
    ldx.w #$0000
    stx.w event_stack_return
    lda.b #$CA
    sta.w event_stack_return+2
    lda.b #$01
    sta.w event_stack_repeats+3
    ldx.w #$0003
    stx.b event_stack_depth
    ldy.w leader_object
    lda.w object_movement,y
    sta.w object_movement_kept,y
    lda.b #$04
    sta.w object_movement,y
    lda.b #$80
    sta.w map_open_flags
.L8:
    rts

; @routine C0:C479 FieldRandomDanger
; WHAT IT DOES: The random byte that decides whether a battle comes.
; HOW: Steps through the 256 byte table at C0:FD00 and adds a shift, which grows by $11
; each time round. Its place in the table is part of the save, so the same save meets the same
; battles.
; WAITS: no.
; Entry: the accumulator, whose high byte (0 in the game) goes into the index. Exit: the byte.
    %at($C0C479, $C0C3AB)
FieldRandomDanger:
    phx
    inc.w danger_random_index
    bne .L1
    lda.w danger_random_shift
    clc
    adc.b #$11
    sta.w danger_random_shift
.L1:
    lda.w danger_random_index
    tax
    lda.l random_table,x
    clc
    adc.w danger_random_shift
    plx
    rts

; @routine C0:C496 FieldRandomFormation
; WHAT IT DOES: The random byte that decides which formation is met.
; HOW: As the other, with its own place in the table and a shift that grows by $17.
; WAITS: no.
; Entry: the accumulator, whose high byte (0 in the game) goes into the index. Exit: the byte.
    %at($C0C496, $C0C3C8)
FieldRandomFormation:
    phx
    inc.w formation_random_index
    bne .L1
    lda.w formation_random_shift
    clc
    adc.b #$17
    sta.w formation_random_shift
.L1:
    lda.w formation_random_index
    tax
    lda.l random_table,x
    clc
    adc.w formation_random_shift
    plx
    rts
