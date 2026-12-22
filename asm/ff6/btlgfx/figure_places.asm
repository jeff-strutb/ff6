; Where the enemies and the party's figures stand, and what the display knows of them.

; @routine C1:0659 BattleGfxUpdatePlaces
; WHAT IT DOES: Works out, every frame, the points on the screen that belong to each
; enemy and party member: the middle, the feet, and where a cursor beside them goes. It
; also gathers which enemies can be seen.
; HOW: Enemies from their corner and their size in tiles, party members from the three
; parts of their place (home, walking, and a sway). A party member who is among the
; bits $201D, $61AC and $2F47 share stands in as the sixth enemy: that place takes his
; points, 32 dots to one side, and bit 5 of $0092. $0092 is the enemies that are there,
; shown and not hidden.
; WAITS: no.
; Entry: nothing. Exit: the enemies seen, as in $0092.
    %at($C10659, $C10641)
BattleGfxUpdatePlaces:
    sep #$10
    stz.w targets_first_set
    tdc
    tax
    rep #$20
.L1:
    lda.w enemy_size_tiles,x
    and.w #$00FF
    asl a
    asl a
    asl a
    lsr a
    clc
    adc.w enemy_left_x,x
    sta.w enemy_middle_x,x
    lda.w enemy_size_tiles+1,x
    and.w #$00FF
    asl a
    asl a
    asl a
    sta.b battle_nmi_scratch_6
    lsr a
    clc
    adc.w enemy_top_y,x
    sta.w enemy_middle_y,x
    lda.b battle_nmi_scratch_6
    clc
    adc.w enemy_top_y,x
    sec
    sbc.w #$0008
    sta.w enemy_feet_y,x
    clc
    adc.w enemy_foot_offset,x
    sta.w enemy_depth_line,x
    lda.w enemy_left_x,x
    sec
    sbc.w #$0008
    clc
    adc.w enemy_hand_offset,x
    sta.w enemy_hand_x,x
    lda.w enemy_size_tiles+1,x
    and.w #$00FF
    asl a
    asl a
    asl a
    lsr a
    clc
    adc.w enemy_top_y,x
    sta.w enemy_hand_y,x
    inx
    inx
    cpx.b #$0C
    bne .L1
    tdc
    tax
    tay
.L2:
    lda.w member_x,x
    clc
    adc.w member_leap_x,x
    clc
    adc.w member_shift_x_b,x
    sta.b battle_nmi_scratch_6
    sec
    sbc.w #$0010
    clc
    adc.w member_hand_offset,y
    sta.w member_hand_x,y
    lda.b battle_nmi_scratch_6
    clc
    adc.w #$0008
    sta.w member_middle_x,y
    lda.w member_y,x
    clc
    adc.w member_leap_y,x
    clc
    adc.w #$0008
    sta.w member_hand_y,y
    sta.w member_middle_y,y
    adc.w #$0008
    sta.w member_feet_y,y
    txa
    clc
    adc.w #$0020
    tax
    iny
    iny
    cpy.b #$08
    bne .L2
    tdc
    sep #$20
    rep #$10
    lda.w members_turned_round
    eor.b #$FF
    sta.w members_targetable_c
    lda.w members_in_battle
    and.w members_targetable_a
    and.w members_turned_round
    beq .L5
    jsr.w BattleGfxNumberOfBit
    asl a
    tax
    lda.w battle_formation_kind
    rep #$20
    cmp.w #$0001
    bne .L3
    lda.w member_hand_x,x
    sec
    sbc.w #$0020
    bra .L4
.L3:
    lda.w member_hand_x,x
    clc
    adc.w #$0020
.L4:
    sta.w enemy_hand_x+10
    lda.w member_hand_y,x
    sta.w enemy_hand_y+10
    lda.w member_middle_x,x
    sta.w enemy_middle_x+10
    lda.w member_middle_y,x
    sta.w enemy_middle_y+10
    lda.w member_feet_y,x
    sta.w enemy_feet_y+10
    lda.w member_middle_x,x
    sec
    sbc.w #$000C
    sta.w enemy_left_x+10
    lda.w member_middle_y,x
    sec
    sbc.w #$0008
    sta.w enemy_top_y+10
    lda.w #$0032
    sta.w enemy_size_tiles+10
    lda.w battle_formation_kind
    and.w #$0001
    eor.w #$0001
    sta.w enemy_hand_offset+10
    tdc
    sep #$20
    lda.b #$20
    sta.w member_as_enemy_bit
    ora.w column_masks
    sta.w column_masks
    bra .L6
.L5:
    stz.w member_as_enemy_bit
.L6:
    lda.b #$FF
    and.w enemies_in_battle
    and.w enemies_shown
    and.w btlgfx_enemies_seen
    ora.w member_as_enemy_bit
    sta.w enemies_seen
    rts

; @routine C1:0DF3 BattleGfxTakePartyState
; WHAT IT DOES: Takes over what the battle program says of the four party members into
; their display records.
; HOW: Six words each, from lists at $2E78 on to records 32 bytes apart. While the
; display holds the battle ($E9EF) and $628D is not set, only three bits of the fifth
; word and nothing of the last come through, so that a figure does not change its state
; in the middle of a scene. $61AD gets one bit for each member who lacks bit 5 of the
; second byte of his last word.
; WAITS: no.
; Entry: nothing. Exit: the bits of $61AD.
    %at($C10DF3, $C10DD6)
BattleGfxTakePartyState:
    tdc
    tax
    dex
    stx.b display_scratch_1
    stx.b display_scratch_2
    lda.w after_win_begun
    bne .L1
    lda.w battle_held
    beq .L1
    inx
    stx.b display_scratch_2
    ldx.w #$0038
    stx.b display_scratch_1
.L1:
    rep #$20
    tdc
    tax
    tay
.L2:
    lda.w panel_hp,x
    sta.w party_display_records+7,y
    lda.w panel_hp_most,x
    sta.w party_display_records+9,y
    lda.w panel_mp,x
    sta.w party_display_records+11,y
    lda.w panel_mp_most,x
    sta.w party_display_records+13,y
    lda.w panel_ailments,x
    and.b display_scratch_1
    sta.w member_roulette_barred,y
    lda.w panel_states,x
    and.b display_scratch_2
    sta.w party_display_records+17,y
    inx
    inx
    tya
    clc
    adc.w #$0020
    tay
    cpx.w #$0008
    bne .L2
    tdc
    sep #$20
    stz.b display_scratch_1
    tdc
    tax
.L3:
    lda.w panel_states+1,x
    and.b #$20
    eor.b #$20
    lsr a
    ora.b display_scratch_1
    lsr a
    sta.b display_scratch_1
    inx
    inx
    cpx.w #$0008
    bne .L3
    lda.b display_scratch_1
    sta.w members_targetable_b
    rts

; @routine C1:0E67 BattleGfxRememberPartyState
; WHAT IT DOES: Remembers each party member's state words, so that a later change shows.
; HOW: Copies the last two words of the display record to the two after them.
; WAITS: no.
; Entry: nothing. Exit: 0.
    %at($C10E67, $C10E4A)
BattleGfxRememberPartyState:
    rep #$20
    tdc
    tax
.L1:
    lda.w member_roulette_barred,x
    sta.w party_display_records+19,x
    lda.w party_display_records+17,x
    sta.w party_display_records+21,x
    txa
    clc
    adc.w #$0020
    tax
    cpx.w #$0080
    bne .L1
    tdc
    sep #$20
    rts

; @routine C1:0E86 BattleGfxLoadFormation
; WHAT IT DOES: Reads the battle's formation: where each of the six enemies stands, who
; is there at the start, and the way the formation's pictures are laid out.
; HOW: The formation's number at $11E0 times 15 is its entry at CF:6200. Its bytes: the
; layout in the high half of the first, the enemies there in the second, the places as
; two half bytes each (across and down in steps of 8 dots) from the ninth, and in the
; last a bit for each enemy whose number is above 255. That bit is only taken out to
; $002A here. Six more bits, from the first two bytes, go to $80F4.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C10E86, $C10E69)
BattleGfxLoadFormation:
    ldx.w #$000F
    stx.b display_scratch_10
    ldx.w battle_formation
    stx.b display_scratch_11
    rep #$20
    jsr.w BattleGfxMultiplyWordByByteLow
    sep #$20
    ldx.b display_scratch_12
    lda.l battle_formations+14,x
    sta.b display_scratch_13
    rep #$20
    lda.l battle_formations,x
    xba
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    and.w #$003F
    sta.b display_scratch_1
    tdc
    sep #$20
    lda.l battle_formations,x
    lsr a
    lsr a
    lsr a
    lsr a
    sta.w formation_layout
    lda.l battle_formations+1,x
    and.b #$3F
    sta.w formation_enemies
    tdc
    tay
.L1:
    lsr.b display_scratch_13
    rol a
    and.b #$01
    sta.b display_scratch_14
    lda.l battle_formations+8,x
    and.b #$F0
    lsr a
    sta.w enemy_left_x,y
    tdc
    sta.w enemy_left_x+1,y
    lda.l battle_formations+8,x
    and.b #$0F
    asl a
    asl a
    asl a
    sta.w enemy_top_y,y
    tdc
    sta.w enemy_top_y+1,y
    lsr.b display_scratch_1
    rol a
    and.b #$01
    sta.w enemy_facing+1,y
    iny
    iny
    inx
    cpy.w #$000C
    bne .L1
    rts

; @routine C1:0F1F BattleGfxListParty
; WHAT IT DOES: Finds which of the four places in the party are filled, and in which
; order the party window shows them.
; HOW: $201D gets a bit for each filled place. $64D6 lists those whom neither $2F47 nor
; a cleared bit of $6192 keeps out, in order, with $FF after the last. If the entry of
; $2F4A in the 24 byte table at D0:FD00 has its lowest bit set the list is emptied:
; nobody is shown.
; WAITS: no.
; Entry: A, always 0, is the first place of the list to fill. Exit: nothing.
    %at($C10F1F, $C10F02)
BattleGfxListParty:
    ldx.w #$FFFF
    stx.w party_window_order
    stx.w party_window_order+2
    inx
    tay
    stz.b display_scratch_1
    stz.b display_scratch_2
    lda.w members_turned_round
    eor.b #$FF
    sta.b display_scratch_3
    lda.w members_seen
    and.b display_scratch_3
    sta.b display_scratch_3
.L1:
    lda.w party_display_records,x
    cmp.b #$FF
    beq .L2
    lda.b display_scratch_2
    ora.b #$10
    sta.b display_scratch_2
    lda.b display_scratch_3
    and.b #$01
    beq .L2
    lda.b display_scratch_1
    sta.w party_window_order,y
    iny
.L2:
    lsr.b display_scratch_3
    lsr.b display_scratch_2
    inc.b display_scratch_1
    txa
    clc
    adc.b #$20
    tax
    cmp.b #$80
    bne .L1
    lda.b display_scratch_2
    sta.w members_in_battle
    stz.w members_targetable_a
    stz.w members_targetable_b
    lda.w party_record_number
    sta.b display_scratch_10
    lda.b #$18
    sta.b display_scratch_11
    jsr.w BattleGfxMultiplyBytes
    ldx.b display_scratch_12
    lda.l party_battle_records,x
    and.b #$01
    beq .L3
    ldx.w #$FFFF
    stx.w party_window_order
    stx.w party_window_order+2
.L3:
    rts

; @routine C1:0F8F BattleGfxReadCharacterFlags
; WHAT IT DOES: Reads one flag from the starting data of each party member's character.
; HOW: The character's number at $2EC6 picks an entry of 22 bytes; bit 4 of its last
; byte goes to $6286.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C10F8F, $C10F72)
BattleGfxReadCharacterFlags:
    tdc
    tay
.L1:
    tya
    asl a
    asl a
    asl a
    asl a
    asl a
    tax
    lda.w member_character,x
    sta.b display_scratch_10
    lda.b #$16
    sta.b display_scratch_11
    jsr.w BattleGfxMultiplyBytes
    ldx.b display_scratch_12
    lda.l start_run_factor,x
    and.b #$10
    sta.w hands_locked,y
    iny
    cpy.w #$0004
    bne .L1
    rts

; @routine C1:0FB6 BattleGfxClearPartyRecords
; WHAT IT DOES: Clears the changing part of the four party members' display records, and
; notes whether anybody has bit 3 of his state set.
; HOW: Bytes 7 to 21 of each record. The bit, from any of the four, goes to $64BA.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C10FB6, $C10F99)
BattleGfxClearPartyRecords:
    ldx.w #$0007
.L1:
    stz.w party_display_records,x
    stz.w party_display_records+32,x
    stz.w party_display_records+64,x
    stz.w party_display_records+96,x
    inx
    cpx.w #$0016
    bne .L1
    lda.w panel_ailments
    ora.w panel_ailments+2
    ora.w panel_ailments+4
    ora.w panel_ailments+6
    and.b #$08
    lsr a
    lsr a
    lsr a
    sta.w party_in_armour
    rts
